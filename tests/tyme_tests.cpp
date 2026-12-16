#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>

#include "tyme/calendar/tables.h"
#include "tyme/tyme.h"

namespace {
    int failures = 0;

    void expect(bool condition, const char *message) {
        if (!condition) {
            std::cerr << "FAIL: " << message << '\n';
            ++failures;
        }
    }
}

int main() {
    // 公历与农历的基本转换。
    const auto solar = tyme::SolarDay::from_ymd(1986, 5, 29);
    const auto lunar = solar.get_lunar_day();
    expect(lunar.get_lunar_month().get_lunar_year().get_year() == 1986,
           "1986-05-29 lunar year");
    expect(lunar.get_lunar_month().get_month() == 4, "1986-05-29 lunar month");
    expect(lunar.get_day() == 21, "1986-05-29 lunar day");

    // 农历年的月份数量、闰月与全年天数不变量。
    for (const int year : {1901, 2023, 2033, 2100}) {
        const tyme::LunarYear lunar_year = tyme::LunarYear::from_year(year);
        const auto months = lunar_year.get_months();
        const int leap = lunar_year.get_leap_month();
        expect(months.size() == static_cast<std::size_t>(leap > 0 ? 13 : 12),
               "lunar year month count");
        int total = 0;
        for (const auto &month : months) {
            expect(month.get_day_count() == 29 || month.get_day_count() == 30,
                   "lunar month day count");
            total += month.get_day_count();
        }
        expect(lunar_year.get_day_count() == total, "lunar year day sum");
        expect(months.front().get_month() == 1, "lunar year starts at month 1");
        expect(months.back().get_month() == 12, "lunar year ends at month 12");
    }

    // ΔT 模型：节点连续性与公开参考值。
    using tyme::util::ShouXingUtil;
    constexpr double epsilon = 1e-6;
    for (const double year : {2012.0, 2016.0, 2020.0, 2024.0, 2025.0, 2028.0,
                              2032.0, 2036.0, 2040.0, 2044.0, 2048.0, 2050.0}) {
        expect(std::abs(ShouXingUtil::dt_calc(year - epsilon) -
                        ShouXingUtil::dt_calc(year)) < 0.01,
               "dt_calc continuous at node");
    }
    expect(std::abs(ShouXingUtil::dt_calc(2016.0) - 68.1024) < 1e-9,
           "dt_calc 2016 observed node");
    expect(std::abs(ShouXingUtil::dt_calc(2020.0) - 69.3612) < 1e-9,
           "dt_calc 2020 observed node");
    expect(std::abs(ShouXingUtil::dt_calc(2024.0) - 69.1752) < 1e-9,
           "dt_calc 2024 observed node");
    expect(std::abs(ShouXingUtil::dt_calc(2036.0) -
                    (64.0 + 36.0 * 521.0 / 3000.0 + 36.0 * 36.0 / 1250.0 +
                     36.0 * 36.0 * 36.0 * 121.0 / 30000000.0)) < 1e-9,
           "dt_calc 2036 SHM 2016 transition");
    expect(std::abs(ShouXingUtil::dt_calc(2100.0) - 93.4) < 1e-9,
           "dt_calc 2100 SHM 2016");

    // IAU 2000B 章动的参考值（弧度），取自 ERFA eraNut00b()。
    expect(std::abs(ShouXingUtil::nutation_lon2(0.0) - (-0.000067542612540)) < 1e-12,
           "IAU 2000B nutation J2000");
    expect(std::abs(ShouXingUtil::nutation_lon2(1.0) - 0.000015866778139) < 1e-12,
           "IAU 2000B nutation J2100");

    // 编译期内置的历法表指纹。
    using tyme::calendar_table::kTableFingerprint;
    using tyme::calendar_table::table_fingerprint;
    expect(table_fingerprint() == kTableFingerprint, "calendar table fingerprint");
    expect(kTableFingerprint != 0, "calendar table fingerprint nonzero");

    if (failures == 0) {
        std::cout << "tyme tests: all passed\n";
    } else {
        std::cerr << "tyme tests: " << failures << " failure(s)\n";
    }
    return failures == 0 ? 0 : 1;
}
