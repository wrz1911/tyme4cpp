#include "tyme/time/tzif.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <limits>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace tyme::time {
namespace {

constexpr std::int64_t kUnixEpochJdn = 2440588;  // 1970-01-01
constexpr std::int64_t kSecondsPerDay = 86400;

[[nodiscard]] bool is_gregorian_date(int year, int month,
                                     int day) noexcept {
    return year > 1582 ||
           (year == 1582 &&
            (month > 10 || (month == 10 && day >= 15)));
}

[[nodiscard]] int days_in_month(int year, int month) noexcept {
    static constexpr int kDays[12] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31,
    };
    if (month == 2) {
        const bool gregorian = year > 1582;
        const bool leap =
            gregorian
                ? ((year % 4 == 0 && year % 100 != 0) ||
                   year % 400 == 0)
                : (year % 4 == 0);
        return leap ? 29 : 28;
    }
    return kDays[month - 1];
}

[[nodiscard]] std::int64_t jdn_from_civil(
    int year, int month, int day) noexcept {
    const std::int64_t a = (14 - month) / 12;
    const std::int64_t y =
        static_cast<std::int64_t>(year) + 4800 - a;
    const std::int64_t m = month + 12 * a - 3;
    const std::int64_t common =
        day + (153 * m + 2) / 5 + 365 * y + y / 4;
    if (is_gregorian_date(year, month, day)) {
        return common - y / 100 + y / 400 - 32045;
    }
    return common - 32083;
}

void civil_from_jdn(std::int64_t jdn, int& year, int& month,
                    int& day) noexcept {
    std::int64_t a = 0;
    std::int64_t b = 0;
    std::int64_t c = 0;
    if (jdn >= 2299161) {
        a = jdn + 32044;
        b = (4 * a + 3) / 146097;
        c = a - (146097 * b) / 4;
    } else {
        c = jdn + 32082;
    }
    const std::int64_t d = (4 * c + 3) / 1461;
    const std::int64_t e = c - (1461 * d) / 4;
    const std::int64_t m = (5 * e + 2) / 153;
    day = static_cast<int>(e - (153 * m + 2) / 5 + 1);
    month = static_cast<int>(m + 3 - 12 * (m / 10));
    year = static_cast<int>(100 * b + d - 4800 + m / 10);
}

[[nodiscard]] int weekday_sunday0(std::int64_t jdn) noexcept {
    const std::int64_t r = (jdn + 1) % 7;
    return static_cast<int>(r < 0 ? r + 7 : r);
}

[[nodiscard]] bool validate_civil(
    const CivilDateTime& civil,
    std::string& error) {
    if (civil.year < 1 || civil.year > 3000) {
        error = "tzif year must be in 1..3000";
        return false;
    }
    if (civil.month < 1 || civil.month > 12) {
        error = "tzif month must be in 1..12";
        return false;
    }
    if (!std::isfinite(civil.second) ||
        civil.second < 0.0 || civil.second >= 60.0) {
        error =
            "tzif second must be finite and in [0, 60)";
        return false;
    }
    if (civil.hour < 0 || civil.hour > 23) {
        error = "tzif hour must be in 0..23";
        return false;
    }
    if (civil.minute < 0 || civil.minute > 59) {
        error = "tzif minute must be in 0..59";
        return false;
    }
    const int length =
        days_in_month(civil.year, civil.month);
    if (civil.day < 1 || civil.day > length) {
        error = "tzif day is outside its month";
        return false;
    }
    if (civil.year == 1582 && civil.month == 10 &&
        civil.day >= 5 && civil.day <= 14) {
        error = "tzif 1582-10-05..14 does not exist";
        return false;
    }
    return true;
}

// 一个瞬时：Unix 整秒 + 小数秒 [0, 1)。
struct Stamp {
    std::int64_t seconds = 0;
    double fraction = 0.0;
};

[[nodiscard]] std::int64_t floor_div(std::int64_t value,
                                     std::int64_t divisor) noexcept {
    std::int64_t quotient = value / divisor;
    const std::int64_t remainder = value % divisor;
    if (remainder < 0) {
        --quotient;
    }
    return quotient;
}

[[nodiscard]] Stamp to_stamp(
    const CivilDateTime& civil) noexcept {
    const double whole =
        std::floor(civil.second);
    Stamp stamp;
    stamp.seconds =
        (jdn_from_civil(civil.year, civil.month, civil.day) -
         kUnixEpochJdn) *
            kSecondsPerDay +
        static_cast<std::int64_t>(civil.hour) * 3600 +
        static_cast<std::int64_t>(civil.minute) * 60 +
        static_cast<std::int64_t>(whole);
    stamp.fraction = civil.second - whole;
    return stamp;
}

[[nodiscard]] std::expected<CivilDateTime, std::string>
from_stamp(Stamp stamp) {
    const std::int64_t days =
        floor_div(stamp.seconds, kSecondsPerDay);
    std::int64_t rem =
        stamp.seconds - days * kSecondsPerDay;
    if (rem < 0) {
        rem += kSecondsPerDay;
    }
    int year = 0;
    int month = 0;
    int day = 0;
    civil_from_jdn(kUnixEpochJdn + days, year, month, day);
    if (year < 1 || year > 3000) {
        return std::unexpected(
            "tzif conversion leaves years 1..3000");
    }
    const int hour = static_cast<int>(rem / 3600);
    const int minute =
        static_cast<int>((rem % 3600) / 60);
    const int second = static_cast<int>(rem % 60);
    return CivilDateTime{year, month, day, hour, minute,
                         static_cast<double>(second) +
                             stamp.fraction};
}

// ---- TZif 字节解析 ----

struct Counts {
    std::uint32_t isutcnt = 0;
    std::uint32_t isstdcnt = 0;
    std::uint32_t leapcnt = 0;
    std::uint32_t timecnt = 0;
    std::uint32_t typecnt = 0;
    std::uint32_t charcnt = 0;
};

[[nodiscard]] std::uint32_t read_u32(
    const char* bytes) noexcept {
    return (static_cast<std::uint32_t>(
                static_cast<unsigned char>(bytes[0]))
            << 24) |
           (static_cast<std::uint32_t>(
                static_cast<unsigned char>(bytes[1]))
            << 16) |
           (static_cast<std::uint32_t>(
                static_cast<unsigned char>(bytes[2]))
            << 8) |
           static_cast<std::uint32_t>(
               static_cast<unsigned char>(bytes[3]));
}

[[nodiscard]] std::int64_t read_i64(
    const char* bytes) noexcept {
    const std::uint64_t high =
        read_u32(bytes);
    const std::uint64_t low = read_u32(bytes + 4);
    return static_cast<std::int64_t>((high << 32) | low);
}

[[nodiscard]] bool parse_counts(
    std::string_view data, std::size_t offset, Counts& counts,
    std::string& error) {
    if (offset > data.size() || data.size() - offset < 44) {
        error = "tzif header is truncated";
        return false;
    }
    if (data.substr(offset, 4) != "TZif") {
        error = "tzif magic must be TZif";
        return false;
    }
    const char version = data[offset + 4];
    if (version != '\0' && version != '2' && version != '3' &&
        version != '4') {
        error = "tzif version is not supported";
        return false;
    }
    const char* base = data.data() + offset + 20;
    counts.isutcnt = read_u32(base);
    counts.isstdcnt = read_u32(base + 4);
    counts.leapcnt = read_u32(base + 8);
    counts.timecnt = read_u32(base + 12);
    counts.typecnt = read_u32(base + 16);
    counts.charcnt = read_u32(base + 20);
    if (counts.typecnt == 0) {
        error = "tzif requires at least one local time type";
        return false;
    }
    if (counts.isstdcnt != 0 &&
        counts.isstdcnt != counts.typecnt) {
        error =
            "tzif isstd count must be 0 or typecnt";
        return false;
    }
    if (counts.isutcnt != 0 &&
        counts.isutcnt != counts.typecnt) {
        error =
            "tzif isut count must be 0 or typecnt";
        return false;
    }
    return true;
}

[[nodiscard]] bool block_size(const Counts& counts,
                              int time_bytes,
                              std::size_t& size) {
    std::uint64_t total = 0;
    const auto add = [&total](std::uint64_t value) {
        if (value >
            static_cast<std::uint64_t>(
                static_cast<std::size_t>(-1)) -
                total) {
            return false;
        }
        total += value;
        return true;
    };
    const std::uint64_t timecnt = counts.timecnt;
    const std::uint64_t typecnt = counts.typecnt;
    const std::uint64_t leapcnt = counts.leapcnt;
    if (!add(timecnt * static_cast<std::uint64_t>(time_bytes)) ||
        !add(timecnt) ||
        !add(typecnt * 6) ||
        !add(counts.charcnt) ||
        !add(leapcnt *
             static_cast<std::uint64_t>(time_bytes + 4)) ||
        !add(counts.isstdcnt) || !add(counts.isutcnt)) {
        return false;
    }
    if (total >
        static_cast<std::uint64_t>(
            static_cast<std::size_t>(-1))) {
        return false;
    }
    size = static_cast<std::size_t>(total);
    return true;
}

[[nodiscard]] std::string abbreviation_at(
    const std::string& chars, std::size_t index) {
    const std::size_t end = chars.find('\0', index);
    if (end == std::string::npos) {
        return std::string{};
    }
    return chars.substr(index, end - index);
}

[[nodiscard]] bool parse_block(std::string_view data,
                               std::size_t start,
                               const Counts& counts,
                               int time_bytes, TzifZone& zone,
                               std::size_t& end, std::string& error) {
    std::size_t block = 0;
    if (!block_size(counts, time_bytes, block)) {
        error = "tzif block size overflows";
        return false;
    }
    if (start > data.size() || data.size() - start < block) {
        error = "tzif data block is truncated";
        return false;
    }
    const char* base = data.data() + start;
    std::size_t pos = 0;

    std::vector<std::int64_t> times(
        static_cast<std::size_t>(counts.timecnt));
    for (std::size_t index = 0; index < times.size();
         ++index) {
        if (time_bytes == 4) {
            times[index] = static_cast<std::int32_t>(
                read_u32(base + pos));
        } else {
            times[index] = read_i64(base + pos);
        }
        pos += static_cast<std::size_t>(time_bytes);
    }
    std::vector<std::uint8_t> indices(
        static_cast<std::size_t>(counts.timecnt));
    for (std::size_t index = 0; index < indices.size();
         ++index) {
        indices[index] =
            static_cast<std::uint8_t>(
                static_cast<unsigned char>(base[pos]));
        ++pos;
    }
    struct RawType {
        std::int32_t offset = 0;
        bool daylight_saving = false;
        std::uint8_t designation = 0;
    };
    std::vector<RawType> types(
        static_cast<std::size_t>(counts.typecnt));
    for (std::size_t index = 0; index < types.size();
         ++index) {
        RawType type;
        type.offset = static_cast<std::int32_t>(
            read_u32(base + pos));
        const auto isdst =
            static_cast<unsigned char>(base[pos + 4]);
        if (isdst != 0 && isdst != 1) {
            error = "tzif isdst flag must be 0 or 1";
            return false;
        }
        type.daylight_saving = isdst != 0;
        type.designation =
            static_cast<std::uint8_t>(
                static_cast<unsigned char>(base[pos + 5]));
        types[index] = type;
        pos += 6;
    }
    std::string chars(base + pos, counts.charcnt);
    pos += counts.charcnt;
    pos += static_cast<std::size_t>(counts.leapcnt) *
           static_cast<std::size_t>(time_bytes + 4);
    pos += counts.isstdcnt;
    pos += counts.isutcnt;
    if (pos != block) {
        error = "tzif block layout mismatch";
        return false;
    }
    for (const RawType& type : types) {
        if (type.designation >= chars.size() ||
            chars.find('\0', type.designation) ==
                std::string::npos) {
            error =
                "tzif abbreviation index is invalid";
            return false;
        }
    }
    for (std::size_t index = 0;
         index < indices.size(); ++index) {
        if (indices[index] >= types.size()) {
            error = "tzif transition type index is invalid";
            return false;
        }
        if (index > 0 && times[index] <= times[index - 1]) {
            error =
                "tzif transition times must be strictly "
                "increasing";
            return false;
        }
    }
    const RawType& initial = types[0];
    zone.initial = TzifTransition{
        std::numeric_limits<std::int64_t>::min(),
        initial.offset,
        initial.daylight_saving,
        abbreviation_at(chars, initial.designation),
    };
    zone.transitions.clear();
    zone.transitions.reserve(times.size());
    for (std::size_t index = 0; index < times.size();
         ++index) {
        const RawType& type = types[indices[index]];
        zone.transitions.push_back(TzifTransition{
            times[index],
            type.offset,
            type.daylight_saving,
            abbreviation_at(chars, type.designation),
        });
    }
    end = start + block;
    return true;
}

// ---- POSIX TZ 尾部规则 ----

struct Parser {
    std::string_view text;
    std::size_t pos = 0;

    [[nodiscard]] bool end() const noexcept {
        return pos >= text.size();
    }
    [[nodiscard]] char peek() const noexcept {
        return text[pos];
    }
};

[[nodiscard]] bool parse_name(Parser& parser,
                              std::string& name,
                              std::string& error) {
    if (parser.end()) {
        error = "tzif POSIX TZ is missing a zone name";
        return false;
    }
    if (parser.peek() == '<') {
        const std::size_t close =
            parser.text.find('>', parser.pos + 1);
        if (close == std::string_view::npos ||
            close == parser.pos + 1) {
            error = "tzif POSIX TZ quoted name is invalid";
            return false;
        }
        name.assign(parser.text.substr(
            parser.pos + 1, close - parser.pos - 1));
        parser.pos = close + 1;
        if (name.size() < 3) {
            error =
                "tzif POSIX TZ name must have at least 3 "
                "characters";
            return false;
        }
        return true;
    }
    const std::size_t start = parser.pos;
    while (!parser.end() &&
           ((parser.peek() >= 'A' && parser.peek() <= 'Z') ||
            (parser.peek() >= 'a' && parser.peek() <= 'z'))) {
        ++parser.pos;
    }
    if (parser.pos - start < 3) {
        error =
            "tzif POSIX TZ name must have at least 3 "
            "characters";
        return false;
    }
    name.assign(parser.text.substr(start, parser.pos - start));
    return true;
}

// 解析 `[+|-]hh[:mm[:ss]]`；`max_hours` 为 24（偏移）或 167（规则时刻）。
[[nodiscard]] bool parse_clock(Parser& parser, int max_hours,
                               int& seconds, std::string& error) {
    if (parser.end()) {
        error = "tzif POSIX TZ is missing a time value";
        return false;
    }
    int sign = 1;
    if (parser.peek() == '+' || parser.peek() == '-') {
        sign = parser.peek() == '-' ? -1 : 1;
        ++parser.pos;
    }
    if (parser.end() || parser.peek() < '0' ||
        parser.peek() > '9') {
        error = "tzif POSIX TZ time value is invalid";
        return false;
    }
    const auto read_component = [&parser, &error](
                                    int& value,
                                    bool last) -> bool {
        const std::size_t start = parser.pos;
        while (!parser.end() && parser.peek() >= '0' &&
               parser.peek() <= '9') {
            ++parser.pos;
        }
        if (parser.pos == start ||
            parser.pos - start > 3) {
            error = "tzif POSIX TZ time value is invalid";
            return false;
        }
        value = 0;
        for (std::size_t i = start; i < parser.pos; ++i) {
            value = value * 10 + (parser.text[i] - '0');
        }
        if (!last) {
            if (!parser.end() && parser.peek() == ':') {
                ++parser.pos;
                return true;
            }
            return true;
        }
        return true;
    };
    int hours = 0;
    int minutes = 0;
    int secs = 0;
    if (!read_component(hours, false)) {
        return false;
    }
    if (!parser.end() && parser.peek() == ':') {
        ++parser.pos;
        if (!read_component(minutes, false)) {
            return false;
        }
        if (!parser.end() && parser.peek() == ':') {
            ++parser.pos;
            if (!read_component(secs, true)) {
                return false;
            }
        }
    }
    if (hours > max_hours || minutes > 59 || secs > 59 ||
        (hours == max_hours && (minutes != 0 || secs != 0))) {
        error = "tzif POSIX TZ time value is out of range";
        return false;
    }
    seconds = sign *
              (hours * 3600 + minutes * 60 + secs);
    return true;
}

[[nodiscard]] bool parse_date_rule(Parser& parser,
                                   TzifDateRule& rule,
                                   std::string& error) {
    if (parser.end()) {
        error = "tzif POSIX TZ is missing a transition date";
        return false;
    }
    const auto read_number = [&parser, &error](
                                 int& value) -> bool {
        if (parser.end() || parser.peek() < '0' ||
            parser.peek() > '9') {
            error = "tzif POSIX TZ date value is invalid";
            return false;
        }
        const std::size_t start = parser.pos;
        while (!parser.end() && parser.peek() >= '0' &&
               parser.peek() <= '9') {
            ++parser.pos;
        }
        if (parser.pos - start > 3) {
            error = "tzif POSIX TZ date value is invalid";
            return false;
        }
        value = 0;
        for (std::size_t i = start; i < parser.pos; ++i) {
            value = value * 10 + (parser.text[i] - '0');
        }
        return true;
    };
    const char first = parser.peek();
    if (first == 'M') {
        ++parser.pos;
        int month = 0;
        int week = 0;
        int weekday = 0;
        if (!read_number(month) || parser.end() ||
            parser.peek() != '.') {
            error = "tzif POSIX TZ M rule is invalid";
            return false;
        }
        ++parser.pos;
        if (!read_number(week) || parser.end() ||
            parser.peek() != '.') {
            error = "tzif POSIX TZ M rule is invalid";
            return false;
        }
        ++parser.pos;
        if (!read_number(weekday) || month < 1 ||
            month > 12 || week < 1 || week > 5 ||
            weekday > 6) {
            error = "tzif POSIX TZ M rule is out of range";
            return false;
        }
        rule.kind = TzifDateRuleKind::MonthWeekday;
        rule.month = month;
        rule.week = week;
        rule.weekday = weekday;
    } else if (first == 'J') {
        ++parser.pos;
        int day = 0;
        if (!read_number(day) || day < 1 || day > 365) {
            error = "tzif POSIX TZ J rule is out of range";
            return false;
        }
        rule.kind = TzifDateRuleKind::JulianDayNoLeap;
        rule.day = day;
    } else {
        int day = 0;
        if (!read_number(day) || day < 0 || day > 365) {
            error =
                "tzif POSIX TZ Julian day rule is out of range";
            return false;
        }
        rule.kind = TzifDateRuleKind::JulianDay;
        rule.day = day;
    }
    rule.time_seconds = 7200;
    if (!parser.end() && parser.peek() == '/') {
        ++parser.pos;
        if (!parse_clock(parser, 167, rule.time_seconds,
                         error)) {
            return false;
        }
    }
    return true;
}

[[nodiscard]] std::expected<TzifPosixRule, std::string>
parse_posix_rule(std::string_view text) {
    Parser parser{text};
    TzifPosixRule rule;
    std::string error;
    if (!parse_name(parser, rule.standard_abbreviation, error)) {
        return std::unexpected(error);
    }
    int raw_offset = 0;
    if (!parse_clock(parser, 24, raw_offset, error)) {
        return std::unexpected(error);
    }
    rule.standard_offset_seconds = -raw_offset;
    if (parser.end()) {
        return rule;
    }
    if (parser.peek() == ',') {
        return std::unexpected(
            "tzif POSIX TZ is missing a daylight zone name");
    }
    if (!parse_name(parser, rule.daylight_abbreviation,
                    error)) {
        return std::unexpected(error);
    }
    rule.has_daylight = true;
    if (!parser.end() && parser.peek() != ',') {
        int raw_daylight = 0;
        if (!parse_clock(parser, 24, raw_daylight, error)) {
            return std::unexpected(error);
        }
        rule.daylight_offset_seconds = -raw_daylight;
    } else {
        rule.daylight_offset_seconds =
            rule.standard_offset_seconds + 3600;
    }
    if (parser.end() || parser.peek() != ',') {
        return std::unexpected(
            "tzif POSIX TZ daylight saving requires "
            "start and end rules");
    }
    ++parser.pos;
    if (!parse_date_rule(parser, rule.daylight_start, error)) {
        return std::unexpected(error);
    }
    if (parser.end() || parser.peek() != ',') {
        return std::unexpected(
            "tzif POSIX TZ daylight saving requires "
            "start and end rules");
    }
    ++parser.pos;
    if (!parse_date_rule(parser, rule.daylight_end, error)) {
        return std::unexpected(error);
    }
    if (!parser.end()) {
        return std::unexpected(
            "tzif POSIX TZ has trailing characters");
    }
    return rule;
}

[[nodiscard]] bool is_leap_year(int year) noexcept {
    const bool gregorian = year > 1582;
    return gregorian
               ? ((year % 4 == 0 && year % 100 != 0) ||
                  year % 400 == 0)
               : (year % 4 == 0);
}

// 某年某 POSIX 切换规则的本地日期（儒略日数）。
[[nodiscard]] bool rule_day_jdn(int year,
                                const TzifDateRule& rule,
                                std::int64_t& jdn,
                                std::string& error) {
    if (rule.kind == TzifDateRuleKind::MonthWeekday) {
        const std::int64_t first =
            jdn_from_civil(year, rule.month, 1);
        const int length =
            days_in_month(year, rule.month);
        const int first_weekday =
            weekday_sunday0(first);
        int day = 1 +
                  ((rule.weekday - first_weekday + 7) % 7) +
                  (rule.week - 1) * 7;
        if (rule.week == 5 || day > length) {
            const int last_weekday =
                weekday_sunday0(
                    jdn_from_civil(year, rule.month, length));
            day = length -
                  ((last_weekday - rule.weekday + 7) % 7);
        }
        if (day < 1 || day > length) {
            error =
                "tzif POSIX TZ transition date is invalid";
            return false;
        }
        jdn = jdn_from_civil(year, rule.month, day);
        return true;
    }
    if (rule.kind == TzifDateRuleKind::JulianDayNoLeap) {
        int day_of_year = rule.day;
        if (is_leap_year(year) && rule.day >= 60) {
            day_of_year += 1;
        }
        jdn = jdn_from_civil(year, 1, 1) +
              (day_of_year - 1);
        return true;
    }
    jdn = jdn_from_civil(year, 1, 1) + rule.day;
    return true;
}

// 某年 POSIX 切换点的 UTC 秒（`offset_before` 为该切换前采用的偏移）。
[[nodiscard]] bool rule_switch_utc(int year,
                                   const TzifDateRule& rule,
                                   int offset_before,
                                   std::int64_t& utc_seconds,
                                   std::string& error) {
    std::int64_t jdn = 0;
    if (!rule_day_jdn(year, rule, jdn, error)) {
        return false;
    }
    const std::int64_t local_seconds =
        (jdn - kUnixEpochJdn) * kSecondsPerDay +
        rule.time_seconds;
    utc_seconds =
        local_seconds - static_cast<std::int64_t>(offset_before);
    return true;
}

[[nodiscard]] bool local_year_from_utc(
    std::int64_t utc_seconds, int offset_seconds,
    int& year) noexcept {
    std::int64_t local =
        utc_seconds + static_cast<std::int64_t>(offset_seconds);
    const std::int64_t days =
        floor_div(local, kSecondsPerDay);
    int month = 0;
    int day = 0;
    civil_from_jdn(kUnixEpochJdn + days, year, month, day);
    return year >= 1 && year <= 3000;
}

[[nodiscard]] std::expected<TzifOffset, std::string>
evaluate_posix_rule(const TzifPosixRule& rule,
                    std::int64_t utc_seconds) {
    std::string error;
    if (!rule.has_daylight) {
        return TzifOffset{rule.standard_offset_seconds, false,
                          rule.standard_abbreviation};
    }
    int year = 0;
    if (!local_year_from_utc(
            utc_seconds, rule.standard_offset_seconds, year)) {
        return std::unexpected(
            "tzif POSIX TZ rule cannot resolve the year");
    }
    for (int candidate = year + 1;
         candidate >= year - 1; --candidate) {
        if (candidate < 1 || candidate > 3000) {
            continue;
        }
        std::int64_t start = 0;
        std::int64_t end = 0;
        if (!rule_switch_utc(
                candidate, rule.daylight_start,
                rule.standard_offset_seconds, start, error) ||
            !rule_switch_utc(
                candidate, rule.daylight_end,
                rule.daylight_offset_seconds, end, error)) {
            return std::unexpected(error);
        }
        const bool inside =
            start < end
                ? (utc_seconds >= start && utc_seconds < end)
                : (utc_seconds >= start || utc_seconds < end);
        if (inside) {
            return TzifOffset{rule.daylight_offset_seconds, true,
                              rule.daylight_abbreviation};
        }
    }
    return TzifOffset{rule.standard_offset_seconds, false,
                      rule.standard_abbreviation};
}

[[nodiscard]] TzifOffset offset_from_transition(
    const TzifTransition& transition) {
    return TzifOffset{transition.offset_seconds,
                      transition.daylight_saving,
                      transition.abbreviation};
}

// 一个会改变偏移的边界。
struct Boundary {
    std::int64_t utc_seconds = 0;
    int offset_before = 0;
    int offset_after = 0;
    bool daylight_after = false;
};

void append_boundaries(const TzifZone& zone,
                       int local_year, bool include_rule,
                       std::vector<Boundary>& out) {
    for (std::size_t index = 0;
         index < zone.transitions.size(); ++index) {
        const TzifTransition& transition =
            zone.transitions[index];
        const int before =
            index == 0 ? zone.initial.offset_seconds
                       : zone.transitions[index - 1]
                             .offset_seconds;
        out.push_back(Boundary{
            transition.utc_unix_seconds,
            before,
            transition.offset_seconds,
            transition.daylight_saving,
        });
    }
    if (!include_rule || !zone.posix_rule ||
        !zone.posix_rule->has_daylight) {
        return;
    }
    const TzifPosixRule& rule = *zone.posix_rule;
    for (int year = local_year - 1;
         year <= local_year + 1; ++year) {
        if (year < 1 || year > 3000) {
            continue;
        }
        std::string error;
        std::int64_t start = 0;
        std::int64_t end = 0;
        if (!rule_switch_utc(
                year, rule.daylight_start,
                rule.standard_offset_seconds, start, error) ||
            !rule_switch_utc(
                year, rule.daylight_end,
                rule.daylight_offset_seconds, end, error)) {
            continue;
        }
        out.push_back(Boundary{
            start, rule.standard_offset_seconds,
            rule.daylight_offset_seconds, true});
        out.push_back(Boundary{
            end, rule.daylight_offset_seconds,
            rule.standard_offset_seconds, false});
    }
}

}  // namespace

std::expected<TzifZone, std::string>
parse_tzif(std::string_view data) {
    if (data.size() < 44) {
        return std::unexpected("tzif data is shorter than a header");
    }
    if (data.substr(0, 4) != "TZif") {
        return std::unexpected("tzif magic must be TZif");
    }
    const char version = data[4];
    if (version != '\0' && version != '2' && version != '3' &&
        version != '4') {
        return std::unexpected("tzif version is not supported");
    }
    Counts first_counts;
    std::string error;
    if (!parse_counts(data, 0, first_counts, error)) {
        return std::unexpected(error);
    }
    std::size_t first_block = 0;
    if (!block_size(first_counts, 4, first_block)) {
        return std::unexpected(
            "tzif block size overflows");
    }
    std::size_t first_end = 44;
    if (data.size() - first_end < first_block) {
        return std::unexpected(
            "tzif data block is truncated");
    }
    first_end += first_block;
    TzifZone zone;
    if (version == '\0') {
        if (!parse_block(data, 44, first_counts, 4, zone,
                         first_end, error)) {
            return std::unexpected(error);
        }
        return zone;
    }
    // v2+：跳过 32 位块，再读 64 位块。
    std::size_t second_start = first_end;
    Counts second_counts;
    if (!parse_counts(data, second_start, second_counts,
                      error)) {
        return std::unexpected(error);
    }
    std::size_t second_block = 0;
    if (!block_size(second_counts, 8, second_block)) {
        return std::unexpected(
            "tzif block size overflows");
    }
    const std::size_t second_data = second_start + 44;
    if (data.size() - second_data < second_block) {
        return std::unexpected(
            "tzif data block is truncated");
    }
    std::size_t second_end = second_data;
    if (!parse_block(data, second_data, second_counts, 8,
                     zone, second_end, error)) {
        return std::unexpected(error);
    }
    // 尾部：换行 + POSIX TZ 字符串 + 换行（可省略）。
    std::string_view tail = data.substr(second_end);
    if (!tail.empty() && tail.front() == '\n') {
        tail.remove_prefix(1);
    }
    const std::size_t newline = tail.find('\n');
    if (newline != std::string_view::npos) {
        tail = tail.substr(0, newline);
    }
    if (!tail.empty()) {
        auto rule = parse_posix_rule(tail);
        if (!rule) {
            return std::unexpected(rule.error());
        }
        zone.posix_rule = std::move(*rule);
    }
    return zone;
}

std::expected<TzifZone, std::string>
load_tzif_file(const std::string& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        return std::unexpected(
            "tzif cannot open file: " + path);
    }
    std::string data(
        (std::istreambuf_iterator<char>(input)),
        std::istreambuf_iterator<char>());
    if (!input.good() && !input.eof()) {
        return std::unexpected(
            "tzif cannot read file: " + path);
    }
    return parse_tzif(data);
}

std::expected<TzifOffset, std::string>
tzif_offset_at(const TzifZone& zone,
               std::int64_t utc_unix_seconds) {
    if (zone.transitions.empty()) {
        if (zone.posix_rule) {
            return evaluate_posix_rule(*zone.posix_rule,
                                       utc_unix_seconds);
        }
        return offset_from_transition(zone.initial);
    }
    if (utc_unix_seconds <
        zone.transitions.front().utc_unix_seconds) {
        return offset_from_transition(zone.initial);
    }
    if (utc_unix_seconds <=
        zone.transitions.back().utc_unix_seconds) {
        const auto it = std::upper_bound(
            zone.transitions.begin(),
            zone.transitions.end(), utc_unix_seconds,
            [](std::int64_t value,
               const TzifTransition& transition) {
                return value <
                       transition.utc_unix_seconds;
            });
        const auto& transition = *(it - 1);
        return offset_from_transition(transition);
    }
    if (zone.posix_rule) {
        return evaluate_posix_rule(*zone.posix_rule,
                                   utc_unix_seconds);
    }
    return offset_from_transition(zone.transitions.back());
}

std::expected<TzifConversion, std::string>
tzif_utc_to_local(const CivilDateTime& utc,
                  const TzifZone& zone) {
    std::string error;
    if (!validate_civil(utc, error)) {
        return std::unexpected(error);
    }
    const Stamp stamp = to_stamp(utc);
    const auto offset = tzif_offset_at(zone, stamp.seconds);
    if (!offset) {
        return std::unexpected(offset.error());
    }
    const auto local = from_stamp(Stamp{
        stamp.seconds + offset->offset_seconds,
        stamp.fraction});
    if (!local) {
        return std::unexpected(local.error());
    }
    return TzifConversion{
        *local, utc, offset->offset_seconds,
        offset->daylight_saving};
}

std::expected<TzifConversion, std::string>
tzif_local_to_utc(const CivilDateTime& local,
                  const TzifZone& zone,
                  const LocalTimeOptions& options) {
    std::string error;
    if (!validate_civil(local, error)) {
        return std::unexpected(error);
    }
    const Stamp stamp = to_stamp(local);
    std::vector<int> offsets;
    offsets.push_back(zone.initial.offset_seconds);
    for (const auto& transition : zone.transitions) {
        offsets.push_back(transition.offset_seconds);
    }
    if (zone.posix_rule) {
        offsets.push_back(
            zone.posix_rule->standard_offset_seconds);
        if (zone.posix_rule->has_daylight) {
            offsets.push_back(
                zone.posix_rule->daylight_offset_seconds);
        }
    }
    std::sort(offsets.begin(), offsets.end());
    offsets.erase(std::unique(offsets.begin(), offsets.end()),
                  offsets.end());

    struct Candidate {
        Stamp utc;
        TzifOffset offset;
    };
    std::vector<Candidate> candidates;
    for (const int offset : offsets) {
        const Stamp utc_stamp{
            stamp.seconds - offset, stamp.fraction};
        const auto actual =
            tzif_offset_at(zone, utc_stamp.seconds);
        if (!actual) {
            return std::unexpected(actual.error());
        }
        if (actual->offset_seconds == offset) {
            candidates.push_back(Candidate{utc_stamp, *actual});
        }
    }
    std::sort(candidates.begin(), candidates.end(),
              [](const Candidate& first,
                 const Candidate& second) {
                  return first.utc.seconds <
                         second.utc.seconds;
              });

    if (candidates.size() >= 2) {
        if (options.ambiguity ==
            LocalTimeAmbiguity::Reject) {
            return std::unexpected(
                "tzif local time is ambiguous: repeated at "
                "daylight saving end");
        }
        const Candidate& chosen =
            options.ambiguity == LocalTimeAmbiguity::Earlier
                ? candidates.front()
                : candidates.back();
        const auto utc = from_stamp(chosen.utc);
        if (!utc) {
            return std::unexpected(utc.error());
        }
        return TzifConversion{
            local, *utc, chosen.offset.offset_seconds,
            chosen.offset.daylight_saving};
    }
    if (candidates.size() == 1) {
        const Candidate& chosen = candidates.front();
        const auto utc = from_stamp(chosen.utc);
        if (!utc) {
            return std::unexpected(utc.error());
        }
        return TzifConversion{
            local, *utc, chosen.offset.offset_seconds,
            chosen.offset.daylight_saving};
    }
    // 没有有效候选：本地时间落在跳过区间。
    if (options.gap == LocalTimeGap::Reject) {
        return std::unexpected(
            "tzif local time does not exist: skipped at "
            "daylight saving start");
    }
    int year = 0;
    int month = 0;
    int day = 0;
    civil_from_jdn(kUnixEpochJdn + floor_div(stamp.seconds,
                                             kSecondsPerDay),
                   year, month, day);
    std::vector<Boundary> boundaries;
    append_boundaries(zone, year, true, boundaries);
    for (const Boundary& boundary : boundaries) {
        if (boundary.offset_after <= boundary.offset_before) {
            continue;
        }
        if (stamp.seconds >=
                boundary.utc_seconds + boundary.offset_before &&
            stamp.seconds <
                boundary.utc_seconds + boundary.offset_after) {
            const Stamp utc_stamp{
                stamp.seconds - boundary.offset_before,
                stamp.fraction};
            const auto actual = tzif_offset_at(
                zone, utc_stamp.seconds);
            if (!actual) {
                return std::unexpected(actual.error());
            }
            const Stamp shifted_local{
                utc_stamp.seconds + actual->offset_seconds,
                stamp.fraction};
            const auto utc = from_stamp(utc_stamp);
            if (!utc) {
                return std::unexpected(utc.error());
            }
            const auto local_out = from_stamp(shifted_local);
            if (!local_out) {
                return std::unexpected(local_out.error());
            }
            return TzifConversion{
                *local_out, *utc, actual->offset_seconds,
                actual->daylight_saving};
        }
    }
    return std::unexpected(
        "tzif local time gap cannot be resolved");
}

}  // namespace tyme::time
