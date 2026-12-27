#pragma once

// tyme::time：UTC/UT1/TT/TDB 时间尺度换算。
// 闰秒采用 IERS 公开闰秒表；UT1 采用 GoodStar qizheng-data ΔT 年表
// （CC BY 4.0，见 docs/TIME-SCALES.md、NOTICE.md 与 licenses/）；
// TDB−TT 采用 USNO Circular 179 第 2.6 节级数。错误通过 std::expected
// 返回，不抛异常；本模块不依赖 Qt、网络或业务库。

#include <cstdint>
#include <expected>
#include <string>

namespace tyme::time {

/// 民用日期时间，不含时区；秒可带小数。
///
/// 1582-10-15 以前按儒略历，之后按格里历；1582-10-05 至 1582-10-14
/// 不存在。当前支持 1..3000 年。
struct CivilDateTime {
    int year = 2000;
    int month = 1;
    int day = 1;
    int hour = 0;
    int minute = 0;
    double second = 0.0;
};

/// 民用时的尺度。历史民用时不应冒充 UTC。
enum class CivilTimeBasis : std::uint8_t {
    /// 协调世界时；当前支持 1972-01-01 起，使用已知闰秒表。
    Utc,
    /// 世界时 UT1；任意支持年代，用 ΔT 换算到 TT。
    Ut1,
};

/// 民用时 → TT 儒略日。
[[nodiscard]] std::expected<double, std::string>
tt_jd_from_civil(const CivilDateTime& civil, CivilTimeBasis basis);

/// 民用时 → TDB 儒略日。
[[nodiscard]] std::expected<double, std::string>
tdb_jd_from_civil(const CivilDateTime& civil, CivilTimeBasis basis);

/// 民用时 → UT1 儒略日。
///
/// `Utc` 先按闰秒转为 TT，再用 GoodStar ΔT 年表求 UT1；这是离线 ΔT 模型，
/// 不是 IERS 发布的 DUT1/EOP。`Ut1` 直接返回输入的民用 UT1 儒略日。
[[nodiscard]] std::expected<double, std::string>
ut1_jd_from_civil(const CivilDateTime& civil, CivilTimeBasis basis);

/// TDB − TT，单位秒；参数为 TT 儒略日。
[[nodiscard]] double tdb_minus_tt_seconds(double jd_tt) noexcept;

/// GoodStar qizheng-data ΔT 年表（Catmull-Rom 插值），单位秒。
///
/// 这是本模块 UT1↔TT 采用的离线模型，与 `tyme::util::ShouXingUtil::dt_calc`
/// 的寿星/Stephenson–Morrison–Hohenkerk 模型不同；两者均保留。输入须
/// 为有限值，非有限返回 NaN；超出年表范围按端点值处理。它是公开年表的
/// 近似模型，不是 IERS EOP/DUT1 数据。
[[nodiscard]] double delta_t_seconds(double decimal_year) noexcept;

/// TDB 儒略日 → TT 儒略日（按 `tdb_minus_tt_seconds` 迭代求逆）。
[[nodiscard]] std::expected<double, std::string>
tt_jd_from_tdb(double jd_tdb);

/// UT1 儒略日 → TT 儒略日（按离线 ΔT 年表）。
///
/// 以 UT1 历日年份处的 ΔT 求 TT，并对 ΔT 用 TT 年份再迭代一次；年份须在
/// 1..3000 内，非有限输入、越界或结果非有限返回错误。这是离线模型，不是
/// IERS EOP/DUT1。
[[nodiscard]] std::expected<double, std::string>
tt_jd_from_ut1(double jd_ut1);

/// UT1 儒略日 → TDB 儒略日（先求 TT，再加 TDB−TT 级数）。
[[nodiscard]] std::expected<double, std::string>
tdb_jd_from_ut1(double jd_ut1);

/// TDB 儒略日 → UT1 儒略日（离线 ΔT 年表模型）。
///
/// 先按 `tt_jd_from_tdb` 求 TT，再在 UT1 历日年份处用 ΔT 年表迭代求
/// `TT − ΔT`。这是离线模型，不是 IERS EOP/DUT1；年份须在 1..3000 内，
/// 非有限输入或越界返回错误。
[[nodiscard]] std::expected<double, std::string>
ut1_jd_from_tdb(double jd_tdb);

/// UT1 儒略日 → UT1 民用时（秒取整到最近整数秒）。
///
/// 仅用于显示已求出的 UT1 时刻；年份须在 1..3000 内，非有限 JD 返回
/// 错误。它不是 UTC 转换，也不处理闰秒。
[[nodiscard]] std::expected<CivilDateTime, std::string>
civil_from_ut1_jd(double jd_ut1);

}  // namespace tyme::time
