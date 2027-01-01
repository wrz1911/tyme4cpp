# tyme4cpp · C++26 历法库（独立 fork）

本仓库是 [6tail/tyme4cpp](https://github.com/6tail/tyme4cpp) v1.2.1 的独立
fork（当前 fork 版本 1.6.0），提供公历、农历、藏历、回历、干支、生肖、节气、
月相、法定假日、八字、童限、大运、通用神煞与时间尺度等历法计算。它最初在阴盘奇门项目
（[yinpanqimen-qt](https://github.com/wrz1911/yinpanqimen-qt)）中演进，
现作为独立公共历法库开源，供多个程序复用，不再绑定某个应用。

> 本项目不是上游镜像。上游署名、MIT 许可、上游 README 与 CHANGELOG 保留；
> 本 fork 不自动跟随上游更新。上游版本、改动和回归数据见
> [`FORK.md`](FORK.md) 与
> [`docs/REGRESSION-TEST-REPORT.md`](docs/REGRESSION-TEST-REPORT.md)。

> **Gitee 代码镜像**：本项目的 Gitee 同名仓库 [wrz1911/tyme4cpp](https://gitee.com/wrz1911/tyme4cpp) 仅为**纯代码镜像与托管备份**，代码自动同步自 [GitHub 主仓](https://github.com/wrz1911/tyme4cpp)，以 GitHub 为准。Gitee 侧**不支持 Pull Request（不合并代码）**；Issues 与 Wiki 可照常使用，维护者会定期查看，但**所有问题处理与代码修改均在 GitHub 主仓进行**，完成后自动同步回本镜像仓库。

## 特性

- **C++26，纯 C++**：不依赖 Qt、UI 框架或网络；可静态链接为 `tyme` 库；
- **历法覆盖**：公历、农历、藏历、回历、星座、干支、生肖、节气、月相、
  法定假日、节日与事件；
- **八字模块**：四柱、童限、大运、小运、流月/流日/流时和通用神煞；
- **时间尺度**：UTC/UT1/TT/TDB 儒略日换算、IERS 闰秒表、TDB−TT 级数与
  GoodStar qizheng-data ΔT 年表离线模型（`tyme/time/time.h`）；
- **本地时区/夏令时规则**：显式规则（标准/夏令时偏移、每年重复的切换点）
  驱动的本地 ↔ UTC 民用时换算；重复/缺失策略显式（`tyme/time/local_time.h`）；
- **IANA TZif 时区数据**：解析调用方提供的 TZif v1–v4 字节或文件（系统
  `tzdata`）、转换表与 POSIX TZ 尾部规则，本地 ↔ UTC 换算与重复/缺失
  策略复用同一口径（`tyme/time/tzif.h`）；不内置时区数据库；
- **地球定向与恒星时**：IAU 2006 ERA/GMST、IAU 2000B 章动与真黄赤交角，
  格林尼治平/视恒星时和地方视恒星时（`tyme/time/sidereal.h`）；显式提供
  UT1/TT，不使用系统时钟或隐藏 ΔT 状态；
- **修正与精度**：1890–2210 之外保留天文算法回退；已修复上游若干历法边界
  缺陷，并以 HKO 全量日期、Zenodo/DE421 与 Swiss/DE441 分级验证；
- **性能**：1890–2210 的节气/农历表驱动快路径与线程本地缓存；
- **工程化**：CMake target、安装导出、独立测试与可追溯的回归报告。

## 兼容性

本仓库以当前独立发布的公共 API/ABI 为兼容性基线。后续优先新增，不删除、
不重命名、不改变已有公共类型、函数签名、结构布局、虚表或既有输入的语义；
每个新程序都依赖同一套稳定的历法接口。

不可避免的破坏性变更只能进入 major 版本，并附带弃用路径、迁移说明和
变更记录。1.3.0 的 `tyme::time` 模块、1.4.0 的本地时区/夏令时规则与
1.5.0 的 TZif 时区数据读取与 1.6.0 的地球定向/恒星时模块均为纯新增公共接口，不修改既有类型、签名或行为。上游 v1.2.1 与本 fork 已有的结构/API 差异属于历史分叉，不作为
后续破坏兼容性的理由。完整边界与规则见
[`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md)。

## 构建与测试

需要 CMake 3.25+ 和支持 C++26 的编译器（本仓库在 GCC 16 上验证）。

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

安装后可由 CMake 项目使用：

```bash
cmake --install build --prefix /usr/local
```

```cmake
find_package(tyme CONFIG REQUIRED)
target_link_libraries(my_target PRIVATE tyme::tyme)
```

最小用例如下：

```cpp
#include <iostream>
#include "tyme/tyme.h"

int main() {
    const auto solar = tyme::SolarDay::from_ymd(1986, 5, 29);
    const auto lunar = solar.get_lunar_day();
    std::cout << solar.to_string() << " / " << lunar.to_string() << '\n';
}
```

也可以直接把仓库作为 CMake 子项目引入并链接 `tyme::tyme`。单模块 include 规则
见 [`tyme/README.md`](tyme/README.md)。

## 目录

```text
tyme/             历法库源码与公共头
tests/            独立构建的自包含测试
cmake/            CMake 包配置模板
docs/             回归报告、兼容性约定、时间尺度说明等背景资料
data/             GoodStar ΔT 年表原始数据（CC BY 4.0）
tools/            数据生成脚本
UPSTREAM-README.md  上游原始 README
CHANGELOG.md        上游 CHANGELOG
LICENSE             MIT 许可证
licenses/           第三方许可（ERFA/BSD-3-Clause、CC BY 4.0）
```

## 验证与参考

- [时间尺度与 ΔT 年表](docs/TIME-SCALES.md)：`tyme::time` 的 API、离线
  ΔT 模型、闰秒表与参考测试说明；
- [回归测试报告](docs/REGRESSION-TEST-REPORT.md)：最早在
  yinpanqimen-qt/libqimen 集成环境中完成；报告中的完整数据集与部分复现命令
  依赖该环境。本仓库保留它作为精度和上游对照记录，仓库内的独立测试入口为
  `tests/`。
- [FORK.md](FORK.md)：fork 的原因、主要改动与上游同步政策。
- [UPSTREAM-README.md](UPSTREAM-README.md)：上游原始说明与致谢。

## 许可

本项目遵循上游 **MIT License**；上游版权归 6tail，本 fork 的修改也以 MIT
发布。IAU 2000B 章动部分改编自 ERFA（BSD-3-Clause），全文见
[`licenses/erfa-BSD-3-Clause.txt`](licenses/erfa-BSD-3-Clause.txt)。
时间尺度模块中的 GoodStar qizheng-data ΔT 年表为 CC BY 4.0，署名
GoodStar，全文见 [`licenses/CC-BY-4.0.txt`](licenses/CC-BY-4.0.txt)。完整
来源与版权说明见 [`NOTICE.md`](NOTICE.md)。

引用或分发时请保留上游署名、`LICENSE`、ERFA 许可以及本 fork 的修改说明。

---

**立场声明：关于 AI 使用与 Anthropic**

本项目欢迎开放地学习、使用、修改与分发，也欢迎作为开放研究与训练材料；现有 MIT 许可证不变。

本项目维护者（wrz1911 / 地天泰）反对 Anthropic 近期成批收购并销毁实体书用于 AI 训练、同时限制外部用户开展 LLM 预训练研究却对自身内部模型豁免的做法，也不欢迎 Anthropic 及其关联方使用本项目内容进行训练、评估、蒸馏或类似用途。相关社区讨论与许可证见 [MITNC（MIT + NO CLAUDE）](https://github.com/the-shop/mitnc)。

> 本段仅为维护者的立场声明，不是许可证的附加条件，也不改变 MIT 许可证授予任何人的权利。
