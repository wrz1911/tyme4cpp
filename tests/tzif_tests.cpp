#include <cmath>
#include <cstdint>
#include <cstdio>
#include <expected>
#include <string>
#include <utility>
#include <vector>

#include "tyme/time/local_time.h"
#include "tyme/time/tzif.h"

namespace {

void put_u32(std::string& out, std::uint32_t value) {
    out.push_back(static_cast<char>((value >> 24) & 0xFF));
    out.push_back(static_cast<char>((value >> 16) & 0xFF));
    out.push_back(static_cast<char>((value >> 8) & 0xFF));
    out.push_back(static_cast<char>(value & 0xFF));
}

struct TestType {
    int offset = 0;
    bool daylight_saving = false;
    std::uint8_t designation = 0;
};

struct TestTransition {
    std::int64_t time = 0;
    std::uint8_t type = 0;
};

// 自行构造一个最小 TZif 样本；不复制任何第三方时区数据。
std::string make_tzif(
    const std::vector<TestTransition>& transitions,
    const std::vector<TestType>& types,
    const std::string& chars, const std::string& posix,
    char version) {
    const auto header = [&](char ver) {
        std::string out;
        out.append("TZif");
        out.push_back(ver);
        out.append(15, '\0');
        put_u32(out, 0);
        put_u32(out, 0);
        put_u32(out, 0);
        put_u32(out,
                static_cast<std::uint32_t>(transitions.size()));
        put_u32(out, static_cast<std::uint32_t>(types.size()));
        put_u32(out, static_cast<std::uint32_t>(chars.size()));
        return out;
    };
    const auto block = [&](bool wide) {
        std::string out;
        for (const auto& transition : transitions) {
            if (wide) {
                const auto value =
                    static_cast<std::uint64_t>(transition.time);
                put_u32(out,
                        static_cast<std::uint32_t>(value >> 32));
                put_u32(out, static_cast<std::uint32_t>(value));
            } else {
                put_u32(out,
                        static_cast<std::uint32_t>(
                            static_cast<std::int32_t>(
                                transition.time)));
            }
        }
        for (const auto& transition : transitions) {
            out.push_back(static_cast<char>(transition.type));
        }
        for (const auto& type : types) {
            put_u32(out,
                    static_cast<std::uint32_t>(
                        static_cast<std::int32_t>(type.offset)));
            out.push_back(
                static_cast<char>(type.daylight_saving ? 1 : 0));
            out.push_back(static_cast<char>(type.designation));
        }
        out.append(chars);
        return out;
    };
    std::string out;
    if (version == '\0') {
        out += header('\0');
        out += block(false);
        return out;
    }
    out += header('2');
    out += block(false);
    out += header(version);
    out += block(true);
    out += "\n" + posix + "\n";
    return out;
}

std::string sample_tzif(char version = '2') {
    return make_tzif(
        {
            {1710054000, 1},  // 2024-03-10T07:00:00Z
            {1730613600, 0},  // 2024-11-03T06:00:00Z
        },
        {
            {-18000, false, 0},
            {-14400, true, 4},
        },
        std::string("EST\0EDT\0", 8),
        "EST5EDT,M3.2.0,M11.1.0", version);
}

std::string sample_posix_tzif(const std::string& posix) {
    return make_tzif(
        {
            {1710054000, 1},
            {1730613600, 0},
        },
        {
            {-18000, false, 0},
            {-14400, true, 4},
        },
        std::string("EST\0EDT\0", 8), posix, '2');
}

bool same_civil(const tyme::time::CivilDateTime& first,
                const tyme::time::CivilDateTime& second) {
    return first.year == second.year &&
           first.month == second.month &&
           first.day == second.day &&
           first.hour == second.hour &&
           first.minute == second.minute &&
           std::abs(first.second - second.second) < 1e-9;
}

}  // namespace

int main() {
    using tyme::time::CivilDateTime;
    using tyme::time::LocalTimeAmbiguity;
    using tyme::time::LocalTimeConversion;
    using tyme::time::LocalTimeGap;
    using tyme::time::LocalTimeOptions;
    using tyme::time::LocalTimeRule;
    using tyme::time::TzifConversion;
    using tyme::time::TzifZone;

    int failures = 0;
    const auto check = [&failures](const char* label, bool ok) {
        if (!ok) {
            std::fprintf(stderr, "%s failed\n", label);
            ++failures;
        }
    };
    const auto expect_error = [&failures](const char* label,
                                          const auto& result) {
        if (result) {
            std::fprintf(stderr, "%s: expected error\n", label);
            ++failures;
        }
    };

    {
        const auto parsed = tyme::time::parse_tzif(sample_tzif());
        if (!parsed) {
            std::fprintf(stderr, "parse sample: %s\n",
                         parsed.error().c_str());
            return 1;
        }
        const TzifZone& zone = *parsed;
        check("transition count", zone.transitions.size() == 2);
        check("initial offset",
              zone.initial.offset_seconds == -18000);
        check("initial abbreviation",
              zone.initial.abbreviation == "EST");
        check("transition 0 offset",
              zone.transitions[0].offset_seconds == -14400);
        check("transition 0 dst",
              zone.transitions[0].daylight_saving);
        check("transition 0 abbreviation",
              zone.transitions[0].abbreviation == "EDT");
        check("posix rule present", zone.posix_rule.has_value());
        if (zone.posix_rule) {
            check("posix std offset",
                  zone.posix_rule->standard_offset_seconds ==
                      -18000);
            check("posix dst offset",
                  zone.posix_rule->daylight_offset_seconds ==
                      -14400);
            check("posix std name",
                  zone.posix_rule->standard_abbreviation ==
                      "EST");
            check("posix dst name",
                  zone.posix_rule->daylight_abbreviation ==
                      "EDT");
            const auto& start = zone.posix_rule->daylight_start;
            check("posix start date",
                  start.kind ==
                          tyme::time::TzifDateRuleKind::
                              MonthWeekday &&
                      start.month == 3 && start.week == 2 &&
                      start.weekday == 0 &&
                      start.time_seconds == 7200);
            const auto& end = zone.posix_rule->daylight_end;
            check("posix end date",
                  end.month == 11 && end.week == 1 &&
                      end.weekday == 0 &&
                      end.time_seconds == 7200);
        }

        const auto before =
            tyme::time::tzif_offset_at(zone, 1710053999);
        check("before first transition",
              before && before->offset_seconds == -18000 &&
                  !before->daylight_saving &&
                  before->abbreviation == "EST");
        const auto at =
            tyme::time::tzif_offset_at(zone, 1710054000);
        check("at transition",
              at && at->offset_seconds == -14400 &&
                  at->daylight_saving &&
                  at->abbreviation == "EDT");
        const auto after =
            tyme::time::tzif_offset_at(zone, 1730613600);
        check("at end transition",
              after && after->offset_seconds == -18000 &&
                  !after->daylight_saving);

        // 超出转换表：由 POSIX TZ 尾部规则求。
        const auto summer_2030 =
            tyme::time::tzif_offset_at(zone, 1909000000);
        check("posix rule summer",
              summer_2030 &&
                  summer_2030->offset_seconds == -14400 &&
                  summer_2030->daylight_saving);
        const auto winter_2030 =
            tyme::time::tzif_offset_at(zone, 1894000000);
        check("posix rule winter",
              winter_2030 &&
                  winter_2030->offset_seconds == -18000 &&
                  !winter_2030->daylight_saving);

        const auto spring = tyme::time::tzif_utc_to_local(
            CivilDateTime{2024, 3, 10, 7, 0, 0.0}, zone);
        check("utc to local spring",
              spring &&
                  same_civil(spring->local,
                             CivilDateTime{2024, 3, 10, 3, 0,
                                           0.0}) &&
                  spring->offset_seconds == -14400 &&
                  spring->daylight_saving);
        const auto normal = tyme::time::tzif_utc_to_local(
            CivilDateTime{2024, 7, 1, 12, 0, 0.0}, zone);
        check("utc to local normal",
              normal &&
                  same_civil(normal->local,
                             CivilDateTime{2024, 7, 1, 8, 0,
                                           0.0}) &&
                  normal->offset_seconds == -14400 &&
                  normal->daylight_saving);

        const auto local_normal =
            tyme::time::tzif_local_to_utc(
                CivilDateTime{2024, 7, 1, 12, 0, 0.0}, zone);
        check("local to utc normal",
              local_normal &&
                  same_civil(local_normal->utc,
                             CivilDateTime{2024, 7, 1, 16, 0,
                                           0.0}) &&
                  local_normal->offset_seconds == -14400 &&
                  local_normal->daylight_saving);

        LocalTimeOptions reject;
        expect_error(
            "ambiguous reject",
            tyme::time::tzif_local_to_utc(
                CivilDateTime{2024, 11, 3, 1, 30, 0.0}, zone,
                reject));
        LocalTimeOptions earlier;
        earlier.ambiguity = LocalTimeAmbiguity::Earlier;
        const auto ambiguous_earlier =
            tyme::time::tzif_local_to_utc(
                CivilDateTime{2024, 11, 3, 1, 30, 0.0}, zone,
                earlier);
        check("ambiguous earlier",
              ambiguous_earlier &&
                  same_civil(ambiguous_earlier->utc,
                             CivilDateTime{2024, 11, 3, 5, 30,
                                           0.0}) &&
                  ambiguous_earlier->offset_seconds == -14400 &&
                  ambiguous_earlier->daylight_saving);
        LocalTimeOptions later;
        later.ambiguity = LocalTimeAmbiguity::Later;
        const auto ambiguous_later =
            tyme::time::tzif_local_to_utc(
                CivilDateTime{2024, 11, 3, 1, 30, 0.0}, zone,
                later);
        check("ambiguous later",
              ambiguous_later &&
                  same_civil(ambiguous_later->utc,
                             CivilDateTime{2024, 11, 3, 6, 30,
                                           0.0}) &&
                  ambiguous_later->offset_seconds == -18000 &&
                  !ambiguous_later->daylight_saving);

        expect_error(
            "gap reject",
            tyme::time::tzif_local_to_utc(
                CivilDateTime{2024, 3, 10, 2, 30, 0.0}, zone,
                reject));
        LocalTimeOptions shift;
        shift.gap = LocalTimeGap::ShiftForward;
        const auto gap_shifted =
            tyme::time::tzif_local_to_utc(
                CivilDateTime{2024, 3, 10, 2, 30, 0.0}, zone,
                shift);
        check("gap shift forward",
              gap_shifted &&
                  same_civil(gap_shifted->utc,
                             CivilDateTime{2024, 3, 10, 7, 30,
                                           0.0}) &&
                  same_civil(gap_shifted->local,
                             CivilDateTime{2024, 3, 10, 3, 30,
                                           0.0}) &&
                  gap_shifted->offset_seconds == -14400 &&
                  gap_shifted->daylight_saving);

        // 与显式规则入口在相同口径下互相对照。
        LocalTimeRule rule;
        rule.standard_offset_minutes = -300;
        rule.daylight_saving = true;
        rule.daylight_offset_minutes = -240;
        rule.daylight_start = {3, 2, 0, 120};
        rule.daylight_end = {11, 1, 0, 120};
        const auto explicit_spring =
            tyme::time::utc_to_local_time(
                CivilDateTime{2024, 3, 10, 7, 0, 0.0}, rule);
        check("explicit spring matches",
              explicit_spring && spring &&
                  same_civil(explicit_spring->local,
                             spring->local) &&
                  explicit_spring->offset_minutes ==
                      spring->offset_seconds / 60);
        const auto explicit_amb_earlier =
            tyme::time::local_time_to_utc(
                CivilDateTime{2024, 11, 3, 1, 30, 0.0}, rule,
                earlier);
        check("explicit ambiguous earlier matches",
              explicit_amb_earlier && ambiguous_earlier &&
                  same_civil(explicit_amb_earlier->utc,
                             ambiguous_earlier->utc));
        const auto explicit_gap =
            tyme::time::local_time_to_utc(
                CivilDateTime{2024, 3, 10, 2, 30, 0.0}, rule,
                shift);
        check("explicit gap shift matches",
              explicit_gap && gap_shifted &&
                  same_civil(explicit_gap->utc,
                             gap_shifted->utc) &&
                  same_civil(explicit_gap->local,
                             gap_shifted->local));

        // v1 与 v3 文件同样可解析（结构相同）。
        for (const char version : {'\0', '3', '4'}) {
            const auto parsed_version =
                tyme::time::parse_tzif(
                    sample_tzif(version));
            check("version parse",
                  parsed_version &&
                      parsed_version->transitions.size() == 2 &&
                      (version == '\0'
                           ? !parsed_version->posix_rule
                           : parsed_version->posix_rule
                                 .has_value()));
        }
    }

    {
        // 错误路径。
        expect_error("empty data",
                     tyme::time::parse_tzif(""));
        std::string bad_magic = sample_tzif();
        bad_magic[0] = 'X';
        expect_error("bad magic",
                     tyme::time::parse_tzif(bad_magic));
        std::string bad_version = sample_tzif();
        bad_version[4] = '9';
        expect_error("bad version",
                     tyme::time::parse_tzif(bad_version));
        expect_error("truncated",
                     tyme::time::parse_tzif(
                         std::string(
                             sample_tzif().substr(0, 40))));
        expect_error("posix missing rules",
                     tyme::time::parse_tzif(
                         sample_posix_tzif("EST5EDT")));
        expect_error("posix short name",
                     tyme::time::parse_tzif(
                         sample_posix_tzif("ES5")));
        expect_error("posix trailing",
                     tyme::time::parse_tzif(
                         sample_posix_tzif(
                             "EST5EDT,M3.2.0,M11.1.0X")));

        std::string bad_type = sample_tzif();
        // 第二个数据块（v2+ 的 64 位块）中第一个转换的类型索引。
        const std::size_t first_header = 44;
        const std::size_t first_block =
            2 * 4 + 2 + 2 * 6 + 8;
        const std::size_t second_block =
            first_header + first_block + 44;
        bad_type[second_block + 2 * 8] =
            static_cast<char>(9);
        expect_error("bad type index",
                     tyme::time::parse_tzif(bad_type));

        const auto zone =
            tyme::time::parse_tzif(sample_tzif());
        if (zone) {
            expect_error(
                "invalid civil month",
                tyme::time::tzif_utc_to_local(
                    CivilDateTime{2024, 13, 1, 0, 0, 0.0},
                    *zone));
            expect_error(
                "invalid civil leap second",
                tyme::time::tzif_local_to_utc(
                    CivilDateTime{2024, 1, 1, 0, 0, 60.0},
                    *zone));
            expect_error(
                "invalid civil 1582 gap",
                tyme::time::tzif_utc_to_local(
                    CivilDateTime{1582, 10, 10, 0, 0, 0.0},
                    *zone));
        }
        expect_error(
            "nonexistent file",
            tyme::time::load_tzif_file(
                "/nonexistent/tyme-tzif-test"));
        expect_error(
            "empty zone local to utc error unaffected",
            [&]() -> std::expected<TzifConversion, std::string> {
                const auto parsed =
                    tyme::time::parse_tzif("not a tzif file");
                return parsed
                           ? std::expected<TzifConversion,
                                           std::string>(
                                 TzifConversion{})
                           : std::unexpected(parsed.error());
            }());
    }

    {
        // 本机 tzdata 存在时，用公开已知事实核对真实文件。
        struct RealCase {
            const char* path;
            int year;
            int month;
            int day;
            int hour;
            int expected_hour;
            int expected_minute;
            int expected_offset;
            bool expected_dst;
        };
        const RealCase cases[] = {
            {"/usr/share/zoneinfo/America/New_York", 2024, 3,
             10, 7, 3, 0, -14400, true},
            {"/usr/share/zoneinfo/America/New_York", 2024, 11,
             3, 6, 1, 0, -18000, false},
            {"/usr/share/zoneinfo/Asia/Shanghai", 2024, 7, 1,
             0, 8, 0, 28800, false},
            {"/usr/share/zoneinfo/Australia/Sydney", 2024, 1,
             15, 0, 11, 0, 39600, true},
            {"/usr/share/zoneinfo/Australia/Sydney", 2024, 7,
             15, 0, 10, 0, 36000, false},
            {"/usr/share/zoneinfo/Pacific/Chatham", 2024, 1,
             15, 0, 13, 45, 49500, true},
            {"/usr/share/zoneinfo/Pacific/Chatham", 2024, 7,
             15, 0, 12, 45, 45900, false},
            {"/usr/share/zoneinfo/Europe/London", 2024, 7, 1,
             12, 13, 0, 3600, true},
        };
        for (const auto& item : cases) {
            const auto loaded =
                tyme::time::load_tzif_file(item.path);
            if (!loaded) {
                // 系统未安装对应 tzdata 时不视为失败。
                continue;
            }
            const auto converted =
                tyme::time::tzif_utc_to_local(
                    CivilDateTime{item.year, item.month,
                                  item.day, item.hour, 0, 0.0},
                    *loaded);
            const bool ok =
                converted &&
                converted->local.hour == item.expected_hour &&
                converted->local.minute ==
                    item.expected_minute &&
                converted->offset_seconds ==
                    item.expected_offset &&
                converted->daylight_saving ==
                    item.expected_dst;
            if (!ok) {
                std::fprintf(
                    stderr,
                    "real tzif case %s %04d-%02d-%02dT%02d: %s\n",
                    item.path, item.year, item.month, item.day,
                    item.hour,
                    converted ? "mismatch"
                              : converted.error().c_str());
                ++failures;
            }
        }
        if (const auto chatham = tyme::time::load_tzif_file(
                "/usr/share/zoneinfo/Pacific/Chatham");
            chatham && chatham->posix_rule) {
            check("chatham quoted names",
                  chatham->posix_rule
                              ->standard_abbreviation ==
                          "+1245" &&
                      chatham->posix_rule
                              ->daylight_abbreviation ==
                          "+1345" &&
                      chatham->posix_rule
                              ->standard_offset_seconds ==
                          45900 &&
                      chatham->posix_rule
                              ->daylight_offset_seconds ==
                          49500);
        }
    }

    return failures == 0 ? 0 : 1;
}
