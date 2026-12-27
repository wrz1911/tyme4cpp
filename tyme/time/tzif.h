#pragma once

// tyme::time：IANA TZif（tzfile）时区数据读取与本地/UTC 换算。
// 本模块只解析调用方提供的 TZif 字节或文件，不内置时区数据库、
// 不访问网络、不依赖系统时区环境变量；不处理闰秒（时间戳按 POSIX
// 秒计）。TZif 格式为公开规范（tzfile(5) / RFC 8536），数据本身由
// 调用方按其许可提供。

#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "tyme/time/local_time.h"

namespace tyme::time {

/// 一条 TZif 转换记录：自 `utc_unix_seconds` 起生效的偏移与状态。
struct TzifTransition {
    /// 生效时刻，Unix 秒（1970-01-01T00:00:00Z 起）。
    std::int64_t utc_unix_seconds = 0;
    /// 本地相对 UTC 的偏移秒（UTC + 偏移 = 本地钟点，东区为正）。
    int offset_seconds = 0;
    bool daylight_saving = false;
    /// 时区缩写（如 "EST"、"EDT"）。
    std::string abbreviation;
};

/// TZif 尾部 POSIX TZ 日期规则的种类。
enum class TzifDateRuleKind : std::uint8_t {
    /// `Jn`：1..365，不计 2 月 29 日。
    JulianDayNoLeap,
    /// `n`：0..365，计 2 月 29 日。
    JulianDay,
    /// `Mm.w.d`：第 w 个星期 d（w=5 为该月最后一个）。
    MonthWeekday,
};

/// TZif 尾部 POSIX TZ 的一条切换日期规则。
struct TzifDateRule {
    TzifDateRuleKind kind = TzifDateRuleKind::MonthWeekday;
    /// `JulianDayNoLeap`/`JulianDay` 的日序号；`MonthWeekday` 未用。
    int day = 1;
    /// `MonthWeekday` 的月（1..12）、第几个周（1..5）、星期（0=周日）。
    int month = 1;
    int week = 1;
    int weekday = 0;
    /// 切换时刻的本地当天秒（可为负或超过 24 小时，默认 7200）。
    int time_seconds = 7200;
};

/// TZif v2+ 尾部 POSIX TZ 规则（用于最后一个转换之后）。
struct TzifPosixRule {
    std::string standard_abbreviation;
    int standard_offset_seconds = 0;
    bool has_daylight = false;
    std::string daylight_abbreviation;
    int daylight_offset_seconds = 0;
    TzifDateRule daylight_start{};
    TzifDateRule daylight_end{};
};

/// 解析后的 TZif 时区。
struct TzifZone {
    /// 第一个转换之前采用的偏移（TZif 类型 0）。
    TzifTransition initial{};
    /// 转换记录，按 `utc_unix_seconds` 严格升序。
    std::vector<TzifTransition> transitions;
    /// v2+ 尾部 POSIX TZ 规则；无则为空（v1 文件或尾部字符串为空）。
    std::optional<TzifPosixRule> posix_rule;
};

/// 某 UTC 时刻采用的偏移、夏令时状态与缩写。
struct TzifOffset {
    int offset_seconds = 0;
    bool daylight_saving = false;
    std::string abbreviation;
};

/// 一次 TZif 本地/UTC 民用时换算结果。
struct TzifConversion {
    CivilDateTime local{};
    CivilDateTime utc{};
    /// UTC + 偏移 = local（秒）。
    int offset_seconds = 0;
    bool daylight_saving = false;
};

/// 解析 TZif 字节（v1/v2/v3/v4）。
///
/// 读取 32 位（v1）或 64 位（v2+）转换表、类型与缩写表及 v2+ 尾部
/// POSIX TZ 规则；忽略闰秒记录（leapcnt）与 isstd/isut 标志。格式
/// 非法（magic、版本、计数越界、类型索引越界、缩写缺失、转换时间
/// 非升序、POSIX TZ 语法不支持等）时返回错误，带 `tzif` 上下文。
/// 不读取文件、不访问网络或系统时区。
[[nodiscard]] std::expected<TzifZone, std::string>
parse_tzif(std::string_view data);

/// 读取并解析一个 TZif 文件（如 `/usr/share/zoneinfo/America/New_York`）。
///
/// 读取失败或解析失败返回错误，带 `tzif` 上下文；不内置数据、不缓存。
[[nodiscard]] std::expected<TzifZone, std::string>
load_tzif_file(const std::string& path);

/// 某 UTC Unix 秒采用的偏移、夏令时状态与缩写。
///
/// 落在转换表内取对应转换；早于第一个转换取 `zone.initial`；晚于
/// 最后一个转换时，若存在尾部 POSIX 规则则按规则求（规则无法求值时
/// 返回错误），否则取最后一个转换（或 `initial`）。不校验时间范围。
[[nodiscard]] std::expected<TzifOffset, std::string>
tzif_offset_at(const TzifZone& zone,
               std::int64_t utc_unix_seconds);

/// 把 UTC 民用时按 TZif 时区换算为本地民用时。
///
/// 输入沿用 `CivilDateTime` 校验（年份 1..3000、既有 1582 改历、秒
/// 有限且在 [0, 60)）；输出年份须在 1..3000 内。输出 `local` 与
/// `utc`、实际 `offset_seconds` 与 `daylight_saving`。错误带
/// `tzif` 上下文。
[[nodiscard]] std::expected<TzifConversion, std::string>
tzif_utc_to_local(const CivilDateTime& utc,
                  const TzifZone& zone);

/// 把本地民用时按 TZif 时区换算为 UTC 民用时。
///
/// 由该本地时刻可能采用的偏移（初始类型与全部转换类型）反推 UTC
/// 候选，再按对应 UTC 时刻的偏移验证：两个有效候选（夏令时结束造成
/// 重复）按 `options.ambiguity` 处理；无有效候选（夏令时开始造成
/// 缺失）按 `options.gap` 处理，`ShiftForward` 顺延一个夏令时差值。
/// 输入与输出校验、错误上下文同 `tzif_utc_to_local`。
[[nodiscard]] std::expected<TzifConversion, std::string>
tzif_local_to_utc(const CivilDateTime& local,
                  const TzifZone& zone,
                  const LocalTimeOptions& options = {});

}  // namespace tyme::time
