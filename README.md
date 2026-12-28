# czmao_WCH

CZMao DS 系列 —— 基于 **WCH CH552T**（TSSOP20）的宏键盘 / 小键盘，**固件 + 硬件全部开源**。
CZMao DS series — macro keypads / numpads on the **WCH CH552T** (TSSOP20), with both **firmware and hardware open-sourced**.

当前固件为自写的轻量实现 `firmware/v2/`：**不依赖 QMK**，只复用芯片 SDK（ch55xduino core + SDCC + WS2812 汇编库），支持 VIA、4 层键位、WS2812 灯效与动态宏掉电保持。
The current firmware is the from-scratch lightweight `firmware/v2/`: **no QMK dependency**, only the chip SDK (ch55xduino core + SDCC + WS2812 asm lib). Supports VIA, 4 layers, WS2812 effects and power-off-retained dynamic macros.

## 板子 / Boards

| 板 Board | 键 Keys | 灯 LEDs | 矩阵 Matrix | PID | 拨盘 DIAL | 备注 Note |
|---|---:|---:|---|---|---|---|
| **DS22Lite** | 22 | 22 | 5×5 | `0x4A51` | 有 yes | 默认板 default board |
| **DS21Lite** | 22 | 21 | 6×4 | `0x4A53` | 无 no | NUM = LT(轻按/长按)；BACK 有键无灯 |
| **DS17Lite** | 17 | 17 | 5×4 | `0x4A52` | 无 no | 无拨盘，最小板 |

VID 统一 `0x4A17`。每板是完全不同的硬件，互不背对方的 ROM / 功能。
Single VID `0x4A17`; each board is genuinely different hardware and never pays ROM/features for another board.

## 固件构建 / Build firmware

工具链已随附在 `firmware/toolchain/`（SDCC 4.2.2 + ch55xduino 0.0.18），**无需全局安装 SDCC**。
The toolchain ships in `firmware/toolchain/` (SDCC 4.2.2 + ch55xduino 0.0.18) — **no global SDCC install needed**.

```powershell
cd firmware/v2
python build.py --clean                 # 默认 DS22Lite -> build/DS22Lite_v2.hex
python build.py --clean --board DS21Lite
python build.py --clean --board DS17Lite
python verify.py                        # 静态校验（逐板）
python verify.py --board DS21Lite
python verify.py --board DS17Lite
```

烧录 `build/*.hex`（补 0x00 空洞版）用 WCHISPTool 或 `vnproch55x`。详见 [`firmware/v2/README.md`](firmware/v2/README.md)。
Flash `build/*.hex` (the 0x00-hole-patched build) with WCHISPTool or `vnproch55x`. See [`firmware/v2/README.md`](firmware/v2/README.md) for details.

## VIA 改键 / Remap

在 [VIA](https://caniusevia.com) 的 Design 页导入对应板的定义：`firmware/v2/<板>_v2_via.json`。
Import the matching `firmware/v2/<board>_v2_via.json` in VIA's Design tab.

## 目录 / Layout

```
firmware/v2/        自写轻量固件（src + boards/<id> + via json + build/verify）
firmware/toolchain/ 便携工具链（SDCC + ch55xduino core），随仓库分发
pcb/                PCB STEP / 网表 / board_data
case/               OpenSCAD 外壳源 + 渲染脚本 + 生成 STL/DXF
fusion360/          Fusion 360 外壳参数化脚本 + 加载项
ds17lite/ ds21lite/ ds22lite/   各板网表 (.net) 与贴片坐标 (PnP xlsx)
tools/              辅助脚本（STEP 解析、诊断等）
```

## 硬件 / Hardware

每板提供网表、贴片坐标、PCB 3D（STEP）、外壳 CAD（OpenSCAD / Fusion360）与生成好的 STL/DXF。
Each board provides netlist, pick-and-place, PCB 3D (STEP), case CAD (OpenSCAD / Fusion360) and generated STL/DXF.

> 发布前建议补齐可编辑 EDA 源文件与 Gerber/BOM，见 issue 跟踪。
> Before full release, editable EDA sources and Gerber/BOM are still being added.

## 许可 / License

- **软件 / 固件源码 Software & firmware**: **MIT** — 见 [`LICENSE`](LICENSE)。
- **硬件设计 Hardware**（原理图/PCB/外壳/3D）: **CC BY 4.0** — 见 [`LICENSE-HARDWARE`](LICENSE-HARDWARE)。
- **第三方 Third-party**（SDCC GPL-2.0、ch55xduino LGPL-2.1、WCH SDK）各自保留原许可，归属见 [`NOTICE.md`](NOTICE.md)。

## 状态 / Status

固件可编译并通过随附的静态校验（三板 `verify.py` 全绿）。**USB 枚举、VIA 往返、灯链、宏回放、DataFlash 读写尚未逐板实机验证**——欢迎烧录后反馈，遇到问题请提 issue。
The firmware builds and passes the bundled static checks (all three boards green). Hardware-in-the-loop verification (USB enumeration, VIA round-trips, LED chain, macro playback, DataFlash) has **not** been done per-board yet — flashes and issue reports are welcome.

贡献请先读 [`CONTRIBUTING.md`](CONTRIBUTING.md)；版本历史见 [`CHANGELOG.md`](CHANGELOG.md)。
Read [`CONTRIBUTING.md`](CONTRIBUTING.md) before contributing; release history in [`CHANGELOG.md`](CHANGELOG.md).
