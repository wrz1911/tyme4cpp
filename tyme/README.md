# tyme 库目录

`tyme` 是本仓库的通用历法/干支库。目录按领域分类，不再平铺。

```text
tyme/
  tyme.h                聚合头；外部通常只 include 这一行
  core/
    core.h/.cpp          基础枚举、单位、LoopTyme
    loop_types.h/.cpp    干支/五行/星宿/神煞等循环类型
    util.h/.cpp          天文级数、ΔT、解码
    forward.h            公共前向声明
  calendar/
    calendar.h           历法聚合头
    solar.h/.cpp         太阳历/节气/儒略日/时间
    lunar.h/.cpp         农历
    extra.h              同时依赖太阳历与农历的辅助类型
    misc.cpp             月相/物候/民俗辅助实现
    tables.h             生成的历法表
  bazi/
    bazi.h/.cpp          童限/大运/小运
    bazi_shensha.h/.cpp  通用八字神煞
  culture/
    optional.h/.cpp      节日/RabByung/Hijri/Event
  time/
    time.h/.cpp          时间尺度（UTC/UT1/TT/TDB、闰秒、ΔT）
    local_time.h/.cpp    本地时区/夏令时规则（显式规则，无内置时区库）
    tzif.h/.cpp          IANA TZif（tzfile）时区数据读取（不内置数据）
    sidereal.h/.cpp      地球定向与恒星时（IAU 2006 ERA/GMST、IAU 2000B）
  internal/
    cache.h/.cpp         线程本地历法缓存
    calendar_helpers.h   表索引与缓存键
```

## include 规则

外部代码：

```cpp
#include "tyme/tyme.h"
```

需要单模块时：

```cpp
#include "tyme/core/core.h"
#include "tyme/calendar/lunar.h"
#include "tyme/bazi/bazi.h"
#include "tyme/bazi/bazi_shensha.h"
#include "tyme/culture/optional.h"
#include "tyme/time/time.h"
#include "tyme/time/local_time.h"
```

`internal/` 不对外公开。

## 边界

- tyme 不依赖 Qt 或其他 UI/业务库；
- 通用八字神煞在 `tyme::bazi::shensha`；
- 时间尺度在 `tyme::time`；其 GoodStar ΔT 年表为离线模型，与
  `tyme::util::ShouXingUtil::dt_calc` 的寿星模型并存；本地时区/夏令时
  规则也在 `tyme::time`，不内置时区数据库；
- 外部入口为 `tyme/tyme.h`，`internal/` 不对外公开。

## 相关文档

- [项目 README](../README.md)
- [`docs/REGRESSION-TEST-REPORT.md`](../docs/REGRESSION-TEST-REPORT.md)
