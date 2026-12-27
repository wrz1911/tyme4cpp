# 来源与许可说明

- **tyme4cpp 上游**：Copyright (c) 2025 6tail，MIT License。
  上游项目：<https://github.com/6tail/tyme4cpp>，基线为 v1.2.1
  （commit `a95c11d21c7f82ae1aa5aef2698bad3080757002`）。
- **本 fork 的修改与新增文件**：Copyright (c) 2026 地天泰，同样以 MIT License
  发布。上游署名与原始 `LICENSE` 保持保留。
- **IAU 2000B 章动**：改编自 ERFA `nut00b.c`（SOFA 派生），BSD-3-Clause；
  全文见 [`licenses/erfa-BSD-3-Clause.txt`](licenses/erfa-BSD-3-Clause.txt)。
  对应源码在 `tyme/core/nutation2000b.cpp` 保留版权与出处声明。

- **GoodStar `qizheng-data` ΔT 年表**：CC BY 4.0。
  来源：<https://github.com/goodstar-app/qizheng-data>，版本 1.0.0
  （2026-12-22），commit `cca4d5b4c23e5298b96c6f4dbe46bf5dfd566bf3`，
  DOI <https://doi.org/10.5281/zenodo.25520779>；署名 GoodStar
  （<https://goodstar.app>）。原始文件为 `data/goodstar-delta-t.json`
  （`data/delta-t.json` 的原样副本；SHA-256
  `923b9578eb44e90131c2f2677bdcd1aeaff08d3cc153b6224b2dc2abcd4f1033`），
  生成表为 `tyme/time/goodstar_delta_t.inc`（仅转换为 C++ 数组，数值不变），
  许可全文见 [`licenses/CC-BY-4.0.txt`](licenses/CC-BY-4.0.txt)。
  该表用于 `tyme::time` 的离线 ΔT 模型；模型说明见
  [`docs/TIME-SCALES.md`](docs/TIME-SCALES.md)。
- **IANA TZif 时区数据读取**：模块只实现公开的 TZif 格式（RFC 8536 /
  tzfile(5)）解析，不内置、不随仓库分发任何 IANA tzdata 数据文件；调用方
  自行提供数据文件并遵守其许可（tzdata 为公共领域）。见
  `tyme/time/tzif.h`。
- **IERS 闰秒表**：UTC 的 TAI−UTC 闰秒偏移依据 IERS Bulletin C 的公开
  生效日期（1972–2017），不是第三方源代码或数据文件；未来闰秒需要同步
  更新 `tyme/time/time.cpp` 中的表。来源见
  <https://www.iers.org/IERS/EN/Publications/Bulletins/bulletins.html>。

上游 README 中列出的寿星天文历与藏历数据来源致谢继续保留在本仓库的
[`UPSTREAM-README.md`](UPSTREAM-README.md)。
