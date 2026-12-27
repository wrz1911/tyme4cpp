# 时间尺度（tyme::time）

`tyme/time/time.h` 提供 UTC、UT1、TT、TDB 的儒略日换算；它属于通用
历法/编时基础，不依赖 Qt、UI 或业务库。

## API

```cpp
#include "tyme/time/time.h"

tyme::time::CivilDateTime civil{2025, 8, 1, 12, 0, 0.0};
auto tt = tyme::time::tt_jd_from_civil(
    civil, tyme::time::CivilTimeBasis::Utc);
```

- `CivilDateTime`：`year`、`month`、`day`、`hour`、`minute`、`second`；
  秒可带小数；1582-10-15 以前按儒略历，之后按格里历；
- `CivilTimeBasis`：`Utc` 或 `Ut1`；
- `tt_jd_from_civil` / `tdb_jd_from_civil` / `ut1_jd_from_civil`：民用时
  到 TT/TDB/UT1 儒略日；
- `tt_jd_from_tdb` / `tt_jd_from_ut1` / `tdb_jd_from_ut1` /
  `ut1_jd_from_tdb`：尺度之间的互转；
- `civil_from_ut1_jd`：UT1 儒略日到民用 UT1 时刻（秒取整到最后整数秒），
  仅用于显示，不处理闰秒；
- `delta_t_seconds`：GoodStar qizheng-data ΔT 年表（Catmull-Rom 插值，
  单位秒）；有限输入、超表范围按端点、非有限返回 NaN；
- `tdb_minus_tt_seconds`：USNO Circular 179 第 2.6 节级数。

错误通过 `std::expected<T, std::string>` 返回，不抛异常。支持年份
1..3000；`Utc` 输入只支持 1972-01-01 起并使用已知闰秒表；闰秒只接受在
已知闰秒日的 23:59:60；`Ut1` 不接受秒 ≥ 60。

## 数据与口径

- **UTC 闰秒**：依据 IERS Bulletin C 的公开生效日期（1972–2017）的
  TAI−UTC 表；闰秒发生在生效日前一日 23:59:60。未来闰秒需要同步更新
  `tyme/time/time.cpp`。
- **UT1/ΔT**：使用 GoodStar `qizheng-data` v1.0.0 的年度 ΔT 年表，按
  该数据的 Catmull-Rom 规则插值；这是离线 ΔT 模型，不是 IERS EOP/DUT1。
  数据与许可记录见 `data/goodstar-delta-t.json`、
  `tyme/time/goodstar_delta_t.inc`、`tools/generate_goodstar_delta_t.py`、
  `NOTICE.md` 与 `licenses/CC-BY-4.0.txt`。
- **与寿星 ΔT 的关系**：既有的 `tyme::util::ShouXingUtil::dt_calc`
  寿星/Stephenson–Morrison–Hohenkerk 模型保持不变，服务于原有历法
  计算；`tyme::time::delta_t_seconds` 是另一套公开年表模型，供本模块的
  时间尺度换算与调用方显式选择，不替换既有 `dt_calc`。
- **日期历法**：复用 `tyme::JulianDay` 的儒略/格里历规则；1582-10-05
  至 1582-10-14 的改历空隙被拒绝。

## 测试与 ABI

- `tests/time_tests.cpp`：UTC 参考值（1972 闰秒、J2000、2016 闰秒、2025）、
  UT1 参考值（1312/2000/2025）、UTC→UT1、TDB↔TT/UT1 互转、
  `civil_from_ut1_jd`、ΔT 模型端点/非有限值以及错误路径；
- `tests/abi_tests.cpp`：`CivilDateTime` 的标准布局、可平凡复制性、字段
  偏移与 LP64 大小（32 字节、`second` 偏移 24），以及
  `CivilTimeBasis` 的 1 字节底层类型和枚举值；
- 本轮为 1.3.0 的纯兼容新增，既有公共头与行为不变；兼容规则见
  [`COMPATIBILITY.md`](COMPATIBILITY.md)。
