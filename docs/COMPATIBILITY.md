# 兼容性约定

tyme4cpp fork 是独立公共历法库，不是某个应用的内部实现。自本仓库独立发布起
（2026-12-16），以仓库当前的公共 API/ABI 作为后续版本的兼容性基线。
当前 fork 版本为 1.6.0（在 1.5.0 基线上新增地球定向与恒星时模块 `tyme/time/sidereal.h`；1.5.0 新增 IANA TZif 时区数据读取模块 `tyme/time/tzif.h`；1.4.0 新增 `tyme/time/local_time.h`；1.3.0 在 1.2.1 基线上新增 `tyme::time` 时间尺度模块）。

> 兼容性约定不冻结实现。这个 fork 此前的彻底重构，正是为了把目录、公共头、
> 测试、文档和构建拆成便于长期维护的形态；受保护的是公共 API/ABI，内部模块、
> 算法实现、缓存、表生成和编译单元布局仍可随维护需要继续重构。

## 1. 范围

受兼容性承诺保护的是：

- `tyme/` 下的公共头文件；
- 通过 CMake target `tyme::tyme` 和安装导出的 `tyme` 包提供的公共接口；
- 这些接口的类型、名称、签名、语义和二进制布局。

`tyme/internal/`、`.cpp` 实现细节、内部缓存/表生成细节，以及测试和工具的内部
实现不属于公共兼容承诺范围，可以随实现需要调整。

上游 v1.2.1 的 API 被本 fork 明确替换或扩展过；**上游 API 不是本仓库的兼容性
基线**。当前基线以本仓库独立发布的公共头为准；历史上的上游差异不构成未来
破坏现有接口的理由。

## 2. 默认规则：只做向后兼容的新增

公共 API/ABI 默认只允许增量和向后兼容的改动：

- 新增类型、函数、重载、公共常量或枚举值，前提是不制造歧义；
- 新增不影响现有调用的可选接口；不通过修改现有函数签名来表达可选功能；
- 改进内部实现、缓存、性能或修复实现错误，但不改变已有公开输入下的语义；
- 保留已有 include 路径、命名空间、CMake target 名称和包导入方式。

以下操作视为破坏性变更，不得在 minor/patch 版本中发生：

- 删除、重命名或隐藏现有公共符号、类型或枚举；
- 修改现有函数签名、返回类型、参数默认值、异常规格、`const`/`noexcept` 等
  契约；
- 改变公共类的基类、成员顺序、大小、对齐或虚表布局；
- 新增虚函数、公共数据成员或改变既有继承层次；
- 改变现有公共 API 在既有输入下的返回值、错误行为或业务语义；
- 改变公共 include 路径、命名空间或 CMake target/export 名称。

公共 API 的行为修复也可能改变调用方结果；若修改会改变既有输入的结果或
错误语义，按破坏性变更处理并在发布说明中明确写出。

## 3. 不可避免的破坏性变更

只有在收益明确且无法通过新增接口兼容时，才考虑破坏性变更，并且必须：

1. 进入新的 major 版本；
2. 在 `CHANGELOG.md`、相关文档和提交说明中明确记录影响面与迁移方法；
3. 尽可能先提供弃用路径和替代接口，让调用方有升级窗口；
4. 更新测试，保证新接口覆盖替换旧接口所需的行为。

## 4. 版本与验证

- 版本遵循语义化版本：兼容修复走 patch，向后兼容新增走 minor，破坏性变更走
  major；
- 改动公共头时必须先运行现有测试与独立构建；涉及公共布局/契约的改动应补充
  能编译并执行的 API 用例；
- 当前仓库没有 CI，兼容性由维护者/Agent 在提交前按上述规则人工核对并记录；
- 关键 ABI 相关的 `static_assert`、布局测试或 ABI 对比工具可以后续补充，
  但不得把“未接入工具”当作忽略兼容性的理由。

## 4.1 1.3.0 新增公共接口

- 新增公共头 `tyme/time/time.h`，由聚合头 `tyme/tyme.h` 一并包含；
- 新增 `tyme::time::CivilDateTime`（标准布局；字段顺序与默认值与
  `qizheng::CivilDateTime` 同构）、`tyme::time::CivilTimeBasis`
  （`Utc`/`Ut1`，底层 `std::uint8_t`）、`delta_t_seconds` 与
  `tt_jd_from_civil` / `tdb_jd_from_civil` / `ut1_jd_from_civil` /
  `tdb_minus_tt_seconds` / `tt_jd_from_tdb` / `tt_jd_from_ut1` /
  `tdb_jd_from_ut1` / `ut1_jd_from_tdb` / `civil_from_ut1_jd`；
- 不修改任何既有公共类型、签名、布局、include 路径或行为；本轮为 minor
  版本 1.3.0；
- 新增 `tests/abi_tests.cpp` 对 `CivilDateTime` 的标准布局、可平凡复制性、
  字段偏移与 LP64 大小（32 字节、`second` 偏移 24）以及 `CivilTimeBasis`
  的 1 字节底层类型做编译期断言；新增 `tests/time_tests.cpp` 覆盖参考值
  与错误路径。

## 4.2 1.4.0 新增公共接口

- 新增公共头 `tyme/time/local_time.h`，由聚合头 `tyme/tyme.h` 一并包含；
- 新增 `tyme::time::MonthWeekday`、`LocalTimeRule`、`LocalTimeAmbiguity`、
  `LocalTimeGap`、`LocalTimeOptions`、`LocalTimeConversion` 与
  `local_time_to_utc` / `utc_to_local_time`：显式时区与夏令时规则的本地
  民用时 ↔ UTC 民用时换算；偏移分钟、每年重复的月周星期几切换点、重复
  与缺失策略；不内置时区数据库，不处理闰秒；
- 不修改任何既有公共类型、签名、布局、include 路径或行为；本轮为 minor
  版本 1.4.0；
- 新增 `tests/local_time_tests.cpp` 覆盖固定偏移、北美/南半球规则、
  歧义/缺失与错误路径；`tests/abi_tests.cpp` 追加新公共类型的标准布局、
  可平凡复制性与枚举底层类型断言。

## 4.3 1.5.0 新增公共接口

- 新增公共头 `tyme/time/tzif.h`，由聚合头 `tyme/tyme.h` 一并包含；
- 新增 `tyme::time::TzifDateRuleKind`、`TzifDateRule`、`TzifPosixRule`、
  `TzifTransition`、`TzifZone`、`TzifOffset`、`TzifConversion` 与
  `parse_tzif` / `load_tzif_file` / `tzif_offset_at` /
  `tzif_utc_to_local` / `tzif_local_to_utc`：解析调用方提供的 TZif
  v1–v4 时区数据（转换表、类型/缩写表与 v2+ 尾部 POSIX TZ 规则），
  提供 UTC Unix 秒偏移查询与本地 ↔ UTC 民用时换算；重复/缺失策略复用
  `LocalTimeOptions`；不内置时区数据库、不处理闰秒；
- 不修改任何既有公共类型、签名、布局、include 路径或行为；本轮为 minor
  版本 1.5.0；
- 新增 `tests/tzif_tests.cpp` 覆盖自构造 TZif 样本、POSIX TZ 规则、
  真实系统 tzdata 对照、重复/缺失与错误路径；`tests/abi_tests.cpp`
  追加新公共类型的标准布局/可平凡复制性与枚举底层类型断言。

## 4.4 1.6.0 新增公共接口

- 新增公共头 `tyme/time/sidereal.h`，由聚合头 `tyme/tyme.h` 一并包含；
- 新增 `tyme::time::EarthOrientation`（`gmst_deg`/`gast_deg`/
  `true_obliquity_deg`）、`earth_orientation(jd_ut1, jd_tt)` 与
  `local_apparent_sidereal_time_deg(gast_deg, east_longitude_deg)`：IAU 2006
  ERA/GMST、IAU 2000B 章动与真黄赤交角，格林尼治平/视恒星时与地方视恒星时；
  显式 UT1/TT，非有限输入报错；
- 不修改任何既有公共类型、签名、布局、include 路径或行为；本轮为 minor
  版本 1.6.0；
- 新增 `tests/sidereal_tests.cpp` 覆盖 J2000/2025 地球定向参考值、地方视恒星
  时归一化与错误路径；`tests/abi_tests.cpp` 追加新公共类型的标准布局/
  可平凡复制性与字段偏移断言。

## 5. 与上游的关系

本仓库不再自动同步上游，也不承诺与上游 v1.2.1 的 API/ABI 兼容；上游只作为
来源、署名、MIT 许可和历法算法比较基线。调用方如果需要稳定依赖，应依赖本仓库
的公开版本，而不是上游或主应用内的未发布快照。
