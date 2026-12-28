# AGENTS.md

本仓库是 `tyme4cpp` v1.2.1 的独立 C++26 历法库 fork，最初由
`yinpanqimen-qt` 的历法需求驱动，现作为独立开源项目维护。

## 硬约束

- 公开透明：不隐瞒已知问题、失败数据或与上游的差异；修改通过新提交记录，
  公开历史不重写。
- 边界：历法库不依赖 Qt、UI 框架、网络或业务项目；不把测试数据、
  第三方星历或本机路径提交进仓库。
- 许可：保留上游 `LICENSE`、`UPSTREAM-README.md` 署名和 ERFA/BSD-3-Clause
  全文；新增或修改文件继续以 MIT 发布，变更写进 `NOTICE.md` / `FORK.md`。
- 验证：任何历法或性能改动都必须通过 `ctest`，并同步核对回归报告；不把
  局部对照写成全局结论。
- 兼容性：本仓库是供多个程序复用的公共库。以当前独立发布的公共 API/ABI 为
  基线，后续默认只做向后兼容的新增；不改已有签名、公共类型/布局/虚表、
  include 路径与既有输入语义。必须破坏时走 major 版本，先弃用并提供迁移说明。
  上游差异属于历史分叉，不是后续破坏兼容性的理由。完整规则见
  [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md)。兼容性约定不限制内部重构，
  不得以“保持兼容”为理由拒绝整理内部实现或补测试。
- 构建：CMake 3.25+、C++26；安装/导出目标使用 `GNUInstallDirs`、
  `install(EXPORT ...)` 和 `CMakePackageConfigHelpers`，已在本机用
  `find_package(tyme CONFIG REQUIRED)` 验证。
- 上游同步：本 fork 不自动跟随上游；引用上游代码或数据前必须确认许可与来源。

## 构建与验证

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

## 公开经验记录

- CMake 官方 `install()` 文档：<https://cmake.org/cmake/help/latest/command/install.html>
  与 `CMakePackageConfigHelpers`：
  <https://cmake.org/cmake/help/latest/module/CMakePackageConfigHelpers.html>
  ——独立 C++ 静态库应使用 `GNUInstallDirs`、导出 target、生成 package config，
  并实际用 `find_package()` 验证；本仓库已按此实现并验证。
- 衍生作品发布经验：保留原项目版权/许可证，延长 README/NOTICE 明确上游来源、
  许可证与修改说明；本仓库已落实到 `NOTICE.md`、`LICENSE` 和依赖许可文件。

- 公共新增（如 1.3.0 的 `tyme::time`、1.4.0 的 `tyme/time/local_time.h`、
  1.5.0 的 `tyme/time/tzif.h`、1.6.0 的 `tyme/time/sidereal.h`）需要同步
  更新 CMake 版本、README、FORK/NOTICE/COMPATIBILITY、`tyme/README.md`
  与测试；本轮新增 `tests/time_tests.cpp` 与 `tests/abi_tests.cpp`。
  GoodStar ΔT 年表按
  CC BY 4.0 在 NOTICE 与 licenses 中记录，原始 JSON 与生成器一并下沉。

## 相关文档

- [`README.md`](README.md)
- [`FORK.md`](FORK.md)
- [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md)
- [`docs/REGRESSION-TEST-REPORT.md`](docs/REGRESSION-TEST-REPORT.md)
