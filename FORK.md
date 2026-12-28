# tyme4cpp fork 说明

本仓库是 [6tail/tyme4cpp](https://github.com/6tail/tyme4cpp) v1.2.1 的独立
fork（当前 fork 版本 1.6.0），最初在阴盘奇门项目（libqimen）的历法、排盘与命理需求中演进，现作为
独立项目发布。上游署名、MIT 许可、上游 README 与 CHANGELOG 均保留。

## 上游

| 项 | 值 |
|---|---|
| 原作者 | 6tail |
| 上游版本 | v1.2.1 |
| 上游提交 | `a95c11d21c7f82ae1aa5aef2698bad3080757002` |
| 上游日期 | 2026-11-05 |
| 许可证 | MIT，见 `LICENSE` |

**本 fork 不再跟随上游更新。** 上游中的缺陷和边界修复在下文单独记录；
公共 API 在共同范围内保持可对拍，差异和范围见
[`docs/REGRESSION-TEST-REPORT.md`](docs/REGRESSION-TEST-REPORT.md)。

## 为什么 fork

1. **历法可靠性**：上游在 `DT_AT` 表长度、`LunarYear::get_months()`、
   `LunarMonth::validate()` 等边界存在可复现问题；本 fork 需要 HKO 全日期
   回归、独立星历对照，以及可追溯的测试记录。
2. **性能**：节气、农历、八字等路径需要表驱动快路径、线程本地缓存和更少的
   临时对象；同时保留表外天文算法回退，不把“只查表”当作正确性捷径。
3. **结构**：按 `calendar` / `bazi` / `culture` / `core` / `internal` 分层，
   公共头不泄漏内部缓存细节，便于独立构建与集成。
4. **工程边界**：CMake target、测试、许可与回归文档一起维护；不依赖 Qt 或
   其他 UI/业务框架。

## 主要变更

### 历法正确性与精度

- `DT_AT` 长度改为真实表长；2012–2024 ΔT 节点改为 PCHIP 连续插值，
  2024–2036 平滑过渡到 Stephenson–Morrison–Hohenkerk 2016 长期式；
- 章动由截断 10 项升级为 IAU 2000B（77 项），系数与算法改编自 ERFA
  `src/nut00b.c`（BSD-3-Clause，见 `licenses/`）；
- `LunarYear::get_months()` 只从 1 月开始取月并正确插入闰月；
  `LunarMonth::validate()` 不再使用危险的字面量下标；
- 日期级节气/农历表与精确节气表分开；1890–2210 表驱动快路径，
  表外回退天文算法；
- 历法表带 FNV-1a 64 位指纹，编译期和测试中校验。

### 结构与接口

- 按领域拆分头文件与编译单元，聚合入口仍为 `#include "tyme/tyme.h"`；
- 名称参数尽量使用 `std::string_view`，移除解析路径中的 `std::regex`；
- 通用八字、童限、大运、小运与神煞放入 `tyme::bazi`，其中通用神煞位于
  `tyme::bazi::shensha`；
- 使用 `#pragma once`、`std::numbers::pi`、`std::format` 等现代 C++ 写法，
  不使用 `using namespace std`。

### 时间尺度（fork 1.3.0）

- 新增公共模块 `tyme/time/time.h`（`tyme::time`）：`CivilDateTime`、
  `CivilTimeBasis`，以及 UTC/UT1/TT/TDB 儒略日换算、TDB−TT 级数、
  `delta_t_seconds`；错误以 `std::expected` 返回。
- 闰秒采用 IERS 公开闰秒表（1972 起）；UT1 采用 GoodStar `qizheng-data`
  v1.0.0 的 ΔT 年表与 Catmull-Rom 插值（CC BY 4.0，署名 GoodStar）；
  数据原件在 `data/goodstar-delta-t.json`，生成表在
  `tyme/time/goodstar_delta_t.inc`，生成器在
  `tools/generate_goodstar_delta_t.py`；详细口径见
  [`docs/TIME-SCALES.md`](docs/TIME-SCALES.md)。
- 既有 `tyme::util::ShouXingUtil::dt_calc` 寿星 ΔT 模型与其他历法接口
  保持不变；新模块为纯新增，不改变既有调用的语义。
- 新增 `tests/time_tests.cpp` 与 `tests/abi_tests.cpp`，覆盖闰秒/ΔT/
  TDB−TT 参考值、错误路径与新增公共类型的布局断言。

### 本地时区与夏令时规则（fork 1.4.0）

- 新增公共模块 `tyme/time/local_time.h`（`tyme::time`）：`MonthWeekday`、
  `LocalTimeRule`、`LocalTimeAmbiguity`、`LocalTimeGap`、`LocalTimeOptions`、
  `LocalTimeConversion` 与 `local_time_to_utc`/`utc_to_local_time`；
  显式偏移与每年重复的月周星期几规则，支持跨年（南半球）规则；
- 不内置时区数据库、不处理闰秒；重复本地时按 Reject/Earlier/Later，
  缺失本地时按 Reject/ShiftForward；规则与输入校验沿用
  `CivilDateTime` 的 1582 改历与 1..3000 年范围；
- 新增 `tests/local_time_tests.cpp` 与 ABI 布局断言；模块为纯新增，
  既有时间尺度与其他历法接口不变。

### IANA TZif 时区数据读取（fork 1.5.0）

- 新增公共模块 `tyme/time/tzif.h`（`tyme::time`）：`TzifDateRuleKind`、
  `TzifDateRule`、`TzifPosixRule`、`TzifTransition`、`TzifZone`、
  `TzifOffset`、`TzifConversion` 与 `parse_tzif`/`load_tzif_file`/
  `tzif_offset_at`/`tzif_utc_to_local`/`tzif_local_to_utc`；
- 解析调用方提供的 TZif v1–v4 字节或文件（如系统 `tzdata` 的
  `/usr/share/zoneinfo/...`）：32/64 位转换表、类型与缩写表、v2+ 尾部
  POSIX TZ 规则；不内置时区数据库、不访问网络或系统时区环境变量、不
  处理闰秒；重复/缺失本地时策略复用 `LocalTimeOptions`；
- 新增 `tests/tzif_tests.cpp` 与 ABI 布局断言；模块为纯新增，既有时间
  尺度、本地规则与其他历法接口不变。

### 地球定向与恒星时（fork 1.6.0）

- 新增公共模块 `tyme/time/sidereal.h`（`tyme::time`）：`EarthOrientation`、
  `earth_orientation(jd_ut1, jd_tt)` 与
  `local_apparent_sidereal_time_deg(gast_deg, east_longitude_deg)`；
- GMST 采用 IAU 2006 的 ERA 多项式；章动使用本仓库已有的 IAU 2000B
  （`tyme/core/nutation2000b.h`）；视恒星时包含 Δψ cos ε 与主补充项
  （Ω、2Ω）；返回 GMST/GAST（[0,360)）与真黄赤交角；需要显式 UT1/TT，
  不使用系统时钟或隐藏 ΔT 状态；非有限输入返回错误；
- 新增 `tests/sidereal_tests.cpp` 与 ABI 布局断言；模块为纯新增，既有
  时间尺度、本地时区与 TZif 接口不变。

### 性能与验证

- 节气/农历表、线程本地缓存、名称表视图化、直接字段比较与固定容量级数缓存；
- 回归报告记录 HKO、Zenodo/DE421、Swiss/DE441 的日期级与秒级对照，以及
  与上游 v1.2.1 的共同 API 对拍和性能数据；
- 完整回归数据与第三方星历不进入仓库，按报告说明自行准备。

## 构建与使用

见仓库根目录的 [`README.md`](README.md)。独立构建只需要支持 C++26 的编译器
和 CMake；历法库本身不依赖 Qt、UI 或网络。

## 上游同步

本仓库保留上游基线记录，但不自动同步上游，也不把本地修改提交给上游。
引用或分发时请同时保留上游署名、`LICENSE`、本 fork 的修改说明及 ERFA 许可。
本仓库以独立发布时的公共 API/ABI 为兼容性基线，后续默认只做向后兼容新增；
详见 [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md)。
