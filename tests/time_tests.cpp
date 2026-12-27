#include <cmath>
#include <cstdio>
#include <expected>
#include <string>

#include "tyme/time/time.h"

namespace {

struct ExpectedUtc {
    const char* label;
    tyme::time::CivilDateTime civil;
    double tt_jd;
    double tdb_jd;
};

// 参考值来自公开天文计算（Skyfield 1.55）与 IERS 闰秒表；与 qizheng 的
// time_test 共用同一组公开参考值。
constexpr ExpectedUtc kUtcReference[] = {
    {"1972 epoch", {1972, 1, 1, 0, 0, 0.0},
     2441317.5004882407, 2441317.50048824},
    {"1972 leap second", {1972, 6, 30, 23, 59, 60.0},
     2441499.5004882407, 2441499.5004882417},
    {"J2000", {2000, 1, 1, 12, 0, 0.0},
     2451545.0007428704, 2451545.0007428695},
    {"2016 leap second", {2016, 12, 31, 23, 59, 60.0},
     2457754.500789167, 2457754.500789166},
    {"2025", {2025, 8, 1, 12, 0, 0.0},
     2460889.000800741, 2460889.0008007325},
};

struct ExpectedUt1 {
    const char* label;
    tyme::time::CivilDateTime civil;
    double tt_jd;
};

constexpr ExpectedUt1 kUt1Reference[] = {
    {"1312 Julian date", {1312, 1, 1, 12, 0, 0.0},
     2200266.0054192846},
    {"J2000", {2000, 1, 1, 12, 0, 0.0},
     2451545.000738761},
    {"2025", {2025, 8, 1, 12, 0, 0.0},
     2460889.000800018},
};

struct ExpectedUtcUt1 {
    const char* label;
    tyme::time::CivilDateTime civil;
    double ut1_jd;
};

constexpr ExpectedUtcUt1 kUtcUt1Reference[] = {
    {"J2000", {2000, 1, 1, 12, 0, 0.0}, 2451545.0000041095},
    {"2025", {2025, 8, 1, 12, 0, 0.0}, 2460889.0000007767},
    {"2016 leap second", {2016, 12, 31, 23, 59, 60.0},
     2457754.49999527},
};

bool near(double actual, double expected, double tolerance) {
    return std::abs(actual - expected) <= tolerance;
}

template <typename T>
int expect_error(const char* label,
                 const std::expected<T, std::string>& result) {
    if (result) {
        std::fprintf(stderr, "%s: expected an error\n", label);
        return 1;
    }
    return 0;
}

}  // namespace

int main() {
    namespace t = tyme::time;
    int failures = 0;

    for (const auto& expected : kUtcReference) {
        const auto tt =
            t::tt_jd_from_civil(expected.civil, t::CivilTimeBasis::Utc);
        const auto tdb =
            t::tdb_jd_from_civil(expected.civil, t::CivilTimeBasis::Utc);
        if (!tt || !tdb ||
            !near(*tt, expected.tt_jd, 5e-10) ||
            !near(*tdb, expected.tdb_jd, 5e-10)) {
            std::fprintf(stderr, "%s: %s\n", expected.label,
                         !tt ? tt.error().c_str()
                         : (!tdb ? tdb.error().c_str()
                                 : "value mismatch"));
            ++failures;
        }
    }
    for (const auto& expected : kUt1Reference) {
        const auto tt =
            t::tt_jd_from_civil(expected.civil, t::CivilTimeBasis::Ut1);
        if (!tt || !near(*tt, expected.tt_jd, 0.1 / 86400.0)) {
            std::fprintf(stderr, "%s: %s\n", expected.label,
                         tt ? "value mismatch" : tt.error().c_str());
            ++failures;
        }
    }
    for (const auto& expected : kUtcUt1Reference) {
        const auto ut1 =
            t::ut1_jd_from_civil(expected.civil, t::CivilTimeBasis::Utc);
        if (!ut1 || !near(*ut1, expected.ut1_jd, 5e-10)) {
            std::fprintf(stderr, "%s: %s\n", expected.label,
                         ut1 ? "value mismatch" : ut1.error().c_str());
            ++failures;
        }
    }
    const auto ut1_j2000 =
        t::ut1_jd_from_civil({2000, 1, 1, 12, 0, 0.0},
                             t::CivilTimeBasis::Ut1);
    if (!ut1_j2000 || !near(*ut1_j2000, 2451545.0, 5e-10)) {
        std::puts("UT1 civil passthrough mismatch");
        ++failures;
    }

    // 1582 改历空隙与 15 日起接受。
    failures += expect_error(
        "1582 gap", t::tt_jd_from_civil({1582, 10, 10, 12, 0, 0.0},
                                        t::CivilTimeBasis::Ut1));
    if (!t::tt_jd_from_civil({1582, 10, 15, 12, 0, 0.0},
                             t::CivilTimeBasis::Ut1)) {
        std::puts("1582-10-15 should be accepted");
        ++failures;
    }
    failures += expect_error(
        "UTC before 1972",
        t::tt_jd_from_civil({1312, 1, 1, 12, 0, 0.0},
                            t::CivilTimeBasis::Utc));
    failures += expect_error(
        "UT1 leap second",
        t::tt_jd_from_civil({2000, 1, 1, 12, 0, 60.0},
                            t::CivilTimeBasis::Ut1));
    failures += expect_error(
        "leap second at noon",
        t::tt_jd_from_civil({2016, 12, 31, 12, 0, 60.0},
                            t::CivilTimeBasis::Utc));
    failures += expect_error(
        "leap second on a normal day",
        t::tt_jd_from_civil({2016, 12, 30, 23, 59, 60.0},
                            t::CivilTimeBasis::Utc));
    failures += expect_error(
        "invalid month",
        t::tt_jd_from_civil({2025, 13, 1, 0, 0, 0.0},
                            t::CivilTimeBasis::Ut1));

    const auto j2000_tt = t::tt_jd_from_tdb(2451545.0007428695);
    if (!j2000_tt || !near(*j2000_tt, 2451545.0007428704, 5e-10) ||
        t::tt_jd_from_tdb(std::nan(""))) {
        std::puts("TDB-to-TT inverse mismatch");
        ++failures;
    }
    for (const auto& expected : kUtcReference) {
        const auto utc =
            t::ut1_jd_from_civil(expected.civil, t::CivilTimeBasis::Utc);
        const auto from_tdb = t::ut1_jd_from_tdb(expected.tdb_jd);
        if (!utc || !from_tdb || !near(*from_tdb, *utc, 2e-9)) {
            std::fprintf(stderr, "%s: TDB-to-UT1 mismatch\n",
                         expected.label);
            ++failures;
        }
        if (utc) {
            const auto tt = t::tt_jd_from_ut1(*utc);
            const auto tdb = t::tdb_jd_from_ut1(*utc);
            if (!tt || !tdb || !near(*tt, expected.tt_jd, 2e-9) ||
                !near(*tdb, expected.tdb_jd, 2e-9)) {
                std::fprintf(stderr, "%s: UT1-to-TT/TDB mismatch\n",
                             expected.label);
                ++failures;
            }
        }
    }
    failures += expect_error("non-finite TDB-to-UT1",
                             t::ut1_jd_from_tdb(std::nan("")));
    failures += expect_error("non-finite UT1 to TT",
                             t::tt_jd_from_ut1(std::nan("")));
    failures += expect_error("out-of-range UT1 to TT",
                             t::tt_jd_from_ut1(0.0));

    const auto ut1_civil_2025 = t::civil_from_ut1_jd(2460889.0);
    const auto ut1_civil_2000 = t::civil_from_ut1_jd(2451545.0);
    if (!ut1_civil_2025 || !ut1_civil_2000 ||
        ut1_civil_2025->year != 2025 || ut1_civil_2025->month != 8 ||
        ut1_civil_2025->day != 1 || ut1_civil_2025->hour != 12 ||
        ut1_civil_2025->minute != 0 ||
        !near(ut1_civil_2025->second, 0.0, 1e-12) ||
        ut1_civil_2000->year != 2000 || ut1_civil_2000->month != 1 ||
        ut1_civil_2000->day != 1 || ut1_civil_2000->hour != 12 ||
        ut1_civil_2000->minute != 0 ||
        !near(ut1_civil_2000->second, 0.0, 1e-12) ||
        t::civil_from_ut1_jd(std::nan(""))) {
        std::puts("UT1-JD-to-civil mismatch");
        ++failures;
    }

    // GoodStar ΔT 年表为公开数据；在 2000/2025 处应为已知量级，非有限
    // 输入返回 NaN，超表范围按端点值。
    const double dt_2000 = t::delta_t_seconds(2000.0);
    const double dt_2025 = t::delta_t_seconds(2025.0);
    if (!std::isfinite(dt_2000) || !std::isfinite(dt_2025) ||
        std::abs(dt_2000 - 63.86) > 1.0 ||
        std::abs(dt_2025 - 69.2) > 1.0 ||
        !std::isnan(t::delta_t_seconds(std::nan(""))) ||
        t::delta_t_seconds(-5000.0) !=
            t::delta_t_seconds(-1000.0) ||
        t::delta_t_seconds(5000.0) !=
            t::delta_t_seconds(3000.0)) {
        std::puts("GoodStar Delta T table mismatch");
        ++failures;
    }

    if (failures != 0) {
        std::fprintf(stderr, "%d time-scale test(s) failed\n", failures);
        return 1;
    }
    std::puts("tyme time-scale tests passed");
    return 0;
}
