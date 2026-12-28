#include <cstddef>
#include <type_traits>

#include "tyme/time/time.h"
#include "tyme/time/local_time.h"
#include "tyme/time/tzif.h"
#include "tyme/time/sidereal.h"

// 新增公共时间类型的 ABI/布局回归。CivilDateTime 由 5 个 int 字段与 1 个
// double 字段按顺序组成；CivilTimeBasis 使用固定 uint8_t 底层类型。
// 标准布局/可平凡复制对任何 ABI 成立；具体大小与偏移在 LP64 平台锁定。
static_assert(std::is_standard_layout_v<tyme::time::CivilDateTime>);
static_assert(std::is_trivially_copyable_v<tyme::time::CivilDateTime>);
static_assert(offsetof(tyme::time::CivilDateTime, year) == 0);
static_assert(offsetof(tyme::time::CivilDateTime, month) > offsetof(tyme::time::CivilDateTime, year));
static_assert(offsetof(tyme::time::CivilDateTime, day) > offsetof(tyme::time::CivilDateTime, month));
static_assert(offsetof(tyme::time::CivilDateTime, hour) > offsetof(tyme::time::CivilDateTime, day));
static_assert(offsetof(tyme::time::CivilDateTime, minute) > offsetof(tyme::time::CivilDateTime, hour));
static_assert(offsetof(tyme::time::CivilDateTime, second) > offsetof(tyme::time::CivilDateTime, minute));
#if defined(__LP64__) || defined(_WIN64)
static_assert(sizeof(tyme::time::CivilDateTime) == 32);
static_assert(offsetof(tyme::time::CivilDateTime, second) == 24);
#endif
static_assert(sizeof(tyme::time::CivilTimeBasis) == 1);
static_assert(std::is_standard_layout_v<tyme::time::CivilTimeBasis>);
static_assert(static_cast<int>(tyme::time::CivilTimeBasis::Utc) == 0);
static_assert(static_cast<int>(tyme::time::CivilTimeBasis::Ut1) == 1);

static_assert(std::is_standard_layout_v<tyme::time::MonthWeekday>);
static_assert(std::is_trivially_copyable_v<tyme::time::MonthWeekday>);
static_assert(std::is_standard_layout_v<tyme::time::LocalTimeRule>);
static_assert(std::is_trivially_copyable_v<tyme::time::LocalTimeRule>);
static_assert(std::is_standard_layout_v<tyme::time::LocalTimeOptions>);
static_assert(std::is_trivially_copyable_v<tyme::time::LocalTimeOptions>);
static_assert(std::is_standard_layout_v<tyme::time::LocalTimeConversion>);
static_assert(std::is_trivially_copyable_v<tyme::time::LocalTimeConversion>);
static_assert(sizeof(tyme::time::LocalTimeAmbiguity) == 1);
static_assert(sizeof(tyme::time::LocalTimeGap) == 1);
static_assert(static_cast<int>(
                  tyme::time::LocalTimeAmbiguity::Reject) == 0);
static_assert(static_cast<int>(
                  tyme::time::LocalTimeAmbiguity::Earlier) == 1);
static_assert(static_cast<int>(
                  tyme::time::LocalTimeAmbiguity::Later) == 2);
static_assert(static_cast<int>(
                  tyme::time::LocalTimeGap::Reject) == 0);
static_assert(static_cast<int>(
                  tyme::time::LocalTimeGap::ShiftForward) == 1);

static_assert(sizeof(tyme::time::TzifDateRuleKind) == 1);
static_assert(std::is_standard_layout_v<tyme::time::TzifDateRuleKind>);
static_assert(static_cast<int>(
                  tyme::time::TzifDateRuleKind::JulianDayNoLeap) == 0);
static_assert(static_cast<int>(
                  tyme::time::TzifDateRuleKind::JulianDay) == 1);
static_assert(static_cast<int>(
                  tyme::time::TzifDateRuleKind::MonthWeekday) == 2);
static_assert(std::is_standard_layout_v<tyme::time::TzifDateRule>);
static_assert(std::is_trivially_copyable_v<tyme::time::TzifDateRule>);
static_assert(offsetof(tyme::time::TzifDateRule, month) >
              offsetof(tyme::time::TzifDateRule, day));
static_assert(offsetof(tyme::time::TzifDateRule, time_seconds) >
              offsetof(tyme::time::TzifDateRule, weekday));
static_assert(std::is_standard_layout_v<tyme::time::TzifTransition>);
static_assert(std::is_standard_layout_v<tyme::time::TzifPosixRule>);
static_assert(std::is_standard_layout_v<tyme::time::TzifZone>);
static_assert(std::is_standard_layout_v<tyme::time::TzifOffset>);
static_assert(std::is_standard_layout_v<tyme::time::TzifConversion>);
static_assert(std::is_trivially_copyable_v<tyme::time::TzifConversion>);

int main() {
    return 0;
}

// 1.6.0 地球定向：三个 double 字段按顺序组成。
static_assert(std::is_standard_layout_v<tyme::time::EarthOrientation>);
static_assert(std::is_trivially_copyable_v<tyme::time::EarthOrientation>);
static_assert(offsetof(tyme::time::EarthOrientation, gmst_deg) == 0);
static_assert(offsetof(tyme::time::EarthOrientation, gast_deg) ==
              offsetof(tyme::time::EarthOrientation, gmst_deg) +
                  sizeof(double));
static_assert(offsetof(tyme::time::EarthOrientation,
                       true_obliquity_deg) ==
              offsetof(tyme::time::EarthOrientation, gast_deg) +
                  sizeof(double));
#if defined(__LP64__) || defined(_WIN64)
static_assert(sizeof(tyme::time::EarthOrientation) == 24);
#endif
