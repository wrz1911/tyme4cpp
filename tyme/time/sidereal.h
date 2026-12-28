#pragma once

// tyme::time：地球定向与恒星时。
// GMST 采用 IAU 2006 的 ERA 多项式；章动使用 tyme 的 IAU 2000B
// （`tyme/core/nutation2000b.h`）；视恒星时包含 Δψ cos ε 与主补充项
// （Ω、2Ω）。错误通过 std::expected 返回，不抛异常；不依赖 Qt、网络、
// 系统时钟或隐藏的 ΔT 状态。

#include <expected>
#include <string>

namespace tyme::time {

/// 日期真赤道/真春分点的地球定向与恒星时。
struct EarthOrientation {
    /// 格林尼治平恒星时，[0, 360)。
    double gmst_deg = 0.0;
    /// 格林尼治视恒星时，[0, 360)。
    double gast_deg = 0.0;
    /// 真黄赤交角（度）。
    double true_obliquity_deg = 0.0;
};

/// 由 UT1 与 TT 求地球定向、格林尼治平/视恒星时和真黄赤交角。
///
/// 需要显式提供 UT1 和 TT，不使用系统时钟或隐藏的 ΔT 状态；两者须
/// 有限，否则返回错误。GMST/GAST 归一到 [0, 360)。
[[nodiscard]] std::expected<EarthOrientation, std::string>
earth_orientation(double jd_ut1, double jd_tt);

/// 由格林尼治视恒星时与东经求地方视恒星时，归一到 [0, 360)。
///
/// 输入应为有限值；东经为正、西经为负；与 `earth_orientation` 的
/// `gast_deg` 配合使用。
[[nodiscard]] double local_apparent_sidereal_time_deg(
    double gast_deg, double east_longitude_deg) noexcept;

}  // namespace tyme::time
