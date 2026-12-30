# 更新记录 / Changelog

本项目所有值得注意的改动都记录在此。
格式遵循 [Keep a Changelog](https://keepachangelog.com/zh-CN/1.1.0/)，版本号遵循 [语义化版本](https://semver.org/lang/zh-CN/)。

> ⚠️ 版本号与发布日期请你补全；下面 `Unreleased` 是本轮已落地的改动，正式发版时挪到一个带日期的小节。

## [Unreleased]

### Added
- v2 轻量固件新增 **DS17Lite** 板级支持（`firmware/v2/boards/DS17Lite_{config,board}.h` + `DS17Lite_v2_via.json`）：5×4 矩阵、17 键 / 17 灯、无拨盘、PID `0x4A52`。
- `verify.py` 支持 `--board <id>`，从各板 `boards/<id>_config.h` 现读现算（矩阵尺寸、灯数、空位、DataFlash 分区），不再写死 DS22。
- 仓库元文件：`.gitignore`、`NOTICE.md`、`CONTRIBUTING.md`、issue / PR 模板。

### Changed
- v2 三块板（DS22Lite / DS21Lite / DS17Lite）彻底独立：共享 `src/` + 各板独立工具链入口。
- README 由单板文档改为多板总览（板对比表、各板构建/校验命令、新增板流程）。
- **DS17Lite** 功能层重排以对齐 DS17：层[1]=灯光、层[2]=系统（进 Bootloader）、层[3]=恢复出厂设置（本板不支持的 NKRO 等留空）；新增 `KC_V2_FACTORY` / `KC_V2_BOOT` 两个精简键码（仅 COMPACT 分支，DS21/DS22 逐字节不变）。ROM 14322/14336。
- **DS17Lite** 灯效经 `RGB_EXTRA_EFFECTS` 由 7 档拓到 12 档（新增对角流水/棋盘闪烁/双色横带/逐行阶梯/左右双色）；DS21/DS22 保持 7 档不变。

### Fixed
- **DS22Lite 满档 ROM 溢出**：DS21 引入的 LT 状态机此前无条件编入共用 `action.c`，把不用 LT 的 DS22 顶到 14469 > 14336 链接失败。用 `#ifdef ENABLE_LAYER_TAP` 按板隔离后，DS22 满档回到 14293，DS21（启用 LT）保持 14323。

### Removed
- 移除 v2 的 `--diag` 诊断档（`build.py` / `verify.py` / `main.c` / `rgb.c` / `rgb.h` / README 中的 DIAG 全部清除），并删除相关构建产物。
- **从仓库移除整个 QMK-Lite 固件树**（`firmware/` 下的 `src`/`keyboards`/示例板 KeyKey・NKey・NKnob・NRGB・RP17 及构建脚本），仅保留自写的 `firmware/v2/` 与 `firmware/toolchain/`。

### Licensing
- 代码改为 **MIT**（根 `LICENSE` 与 `firmware/v2/LICENSE`）；硬件设计改为 **CC BY 4.0**（`LICENSE-HARDWARE`）；第三方归属见 `NOTICE.md`。

<!-- 更早的历史请补：QMK Lite 版首发、DS21Lite 加入、各 VIA 定义发布等 -->

## [x.y.z] - YYYY-MM-DD
### Added / Changed / Fixed / Removed
- …
