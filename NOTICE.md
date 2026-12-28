# 第三方归属 / Third-Party Notices

本仓库自写代码以 MIT 授权（见 `LICENSE`），硬件设计以 CC BY 4.0 授权（见 `LICENSE-HARDWARE`）。
但固件编译链接了下列第三方组件，它们**各自保留原始许可**，MIT/CC BY 不重新授权这些第三方内容。
各上游文件的原始版权与许可头以源文件为准。

## 工具链 / Toolchain（`firmware/toolchain/`，随仓库分发）

| 组件 | 版本 | 许可 | 上游 |
|---|---|---|---|
| SDCC（mcs51 编译器） | 4.2.2 #13407 (MINGW32) | GPL-2.0-or-later（编译器）；运行时 libsdcc/libmcs51 带 **运行库例外**，不使你的固件被迫 GPL | https://sdcc.sourceforge.net |
| ch55xduino（CH55x Arduino core） | 0.0.18 | LGPL-2.1 | https://github.com/DeqingSun/ch55xduino |
| ch55xduino tools (mingw32) | 2023.06.01 | 随 ch55xduino（LGPL-2.1） | 同上 |
| WCH CH55x SDK / SFR 头（CH552SFR.H 等） | — | WCH（南京沁恒）自带许可，可再分发须保留出处 | https://www.wch.cn |

> 本仓库选择**把工具链随附进 `firmware/toolchain/`**（含上游 `.tar.bz2` 源码包），clone 即可编译。
> 这同时满足 SDCC/GPL 与 ch55xduino/LGPL 的「随附源码」要求：上游源码包就在目录内。

## 固件 v2（`firmware/v2/`）

- 本项目自写源码，采用 **MIT**（见 `firmware/v2/LICENSE` 与根 `LICENSE`）。
- 静态链接 ch55xduino core（LGPL-2.1）。为履行 LGPL 义务：core 源码随 `firmware/toolchain/` 提供，
  且本固件为可重链接的目标形式；修改后的 core（若有）以同名补丁保留在 `build.py` 里可追溯。

## 硬件 / Hardware（`pcb/`、`ds*lite/`、`case/`、`fusion360/`）

- 原理图 / PCB / 外壳 / 3D 为本项目原创设计，采用 **CC BY 4.0**（见 `LICENSE-HARDWARE`）。
- `fusion360/` 加载项调用 Autodesk Fusion 360 API；Fusion 360 本体为 Autodesk 专有软件，
  不随本仓库分发，仅分发本项目脚本与数据。

## 其它

- SignalRGB：专有软件；`*_signalrgb.js` 插件为本项目原创，SignalRGB 本体不含在内。
- VIA：桌面/网页端由 https://caniusevia.com 提供，不含在本仓库内，仅在文档中引用。

---

> 历史说明：本仓库早期含一套基于 `lbtrobit/CH55x_QMK_Lite` 的 QMK-Lite 固件（LGPL），
> 现已从开源仓库移除（仅保留自写的 v2）。如需查阅，见发布记录或维护者本地存档。

如发现本清单遗漏或误标了某个上游组件，请提 issue 或直接 PR 修正。
