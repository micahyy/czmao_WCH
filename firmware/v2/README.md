# czmao_WCH v2 —— 不依赖 QMK 的轻量 CH552 固件（多板共用 src）

在 CH552T 上从零写的键盘固件，只复用芯片 SDK（ch55xduino core + SDCC + WS2812 汇编库），**不依赖 QMK 框架**。

`src/` 一套共用，各板差异全部落在 `boards/<id>_config.h` + `boards/<id>_board.h`，由 `build.py --board <id>` 选中对应 `-D`。**每板是完全不同的硬件**，互不背对方的 ROM/功能。

## 支持的板

| 板 | 键 | 灯 | 矩阵 | PID | 拨盘(DIAL) | LT(轻按/长按) | 说明 |
|---|---:|---:|---|---|---|---|---|
| **DS22Lite** | 22 | 22 | 5×5 | 0x4A51 | 有 | 用 MO(1) | 默认板（不传 `--board` 即此板） |
| **DS21Lite** | 22 | 21 | 6×4 | 0x4A53 | 无(`NO_DIAL`) | NUM=LT(1,KC_NUM) | BACK 有键无灯 |
| **DS17Lite** | 17 | 17 | 5×4 | 0x4A52 | 无(`NO_DIAL`) | 用 MO(1) | 依据 `ds17lite/net/Netlist_DS17Lite` |

> 板级功能开关都按板隔离：DS21 的 LT 状态机用 `#ifdef ENABLE_LAYER_TAP` 圈在 `action.c` 里，只有 DS21Lite_config.h 定义它——不用 LT 的板（DS22/DS17，FN 走 MO）不为此付 ROM。DS21/DS17 无拨盘用 `#define NO_DIAL` 裁掉拨盘 HID 报告。

## 构建 / 校验

```bash
cd firmware/v2
# 默认 DS22Lite
python build.py --clean              # build/DS22Lite_v2.hex
python build.py --clean --rollback   # build/DS22Lite_v2_rollback.hex（回归基线）
python verify.py                     # 静态校验（读 boards/DS22Lite_config.h 现算）

# DS21Lite / DS17Lite
python build.py --clean --board DS21Lite
python build.py --clean --board DS17Lite
python verify.py --board DS21Lite
python verify.py --board DS17Lite
```

工具链复用 `../toolchain`。hex 用 WCHISPTool 烧录。

> **烧录 `build/*.hex`（补洞版）**。SDCC 的 ihx 会跳过值为 0x00 的字节留下地址空洞，
> 烧录工具遇空洞通常填 0xFF（擦除态）而非 NOP。`build.py` 按链接器真实镜像把空洞补成
> 0x00 再输出，原始输出保留为 `build/*_sdcc.hex`（只用于对比，不要烧）。

### 构建档位（每板各自成套，产物名 = `<板>_v2[_档]`）

| 档 | 命令 | 说明 |
|---|---|---|
| 完整版 | （无参数） | 全功能 + 宏掉电保持 |
| 回退基线 | `--rollback` | 不编译 `persist.c` 的骨架基线 |
| 对照档 | `--no-persist` | 与回退基线**字节相同** |

## 资源占用（本次实测，code-size 统一 14336B）

| 板 / 档 | ROM | XRAM |
|---|---:|---:|
| DS22Lite 完整 | 14293 / 14336 | 589 / 758 |
| DS22Lite rollback | 13917 / 14336 | 586 / 758 |
| DS21Lite 完整 | 14323 / 14336 | 577 / 758 |
| DS17Lite 完整 | 14322 / 14336 | 524 / 758 |

XRAM 吃得紧是因为加了宏缓存、`km_blob` 暂存、灯效缓冲。内部直接寻址 RAM（idata/direct）几乎无余量，新加代码优先用 `__idata`/`__xdata`。

## 功能对照

| 功能 | v1（QMK Lite） | v2（自写） |
|---|---|---|
| 4 层键表、VIA 全部可改 | 有（压缩） | **有**（同算法，修了 3B 高低字节 bug） |
| RGB（按灯数） | 有 | **有**（DS21/DS22 7 种灯效；DS17Lite 经 `RGB_EXTRA_EFFECTS` 拓到 **12 种**，按层变色，物理坐标算方向） |
| 动态宏 + 掉电保持 | 砍掉 | **恢复**，VIA 命令 0x0C~0x10，存 DataFlash |
| 鼠标键 / F13~F21→鼠标 | 砍掉 | **恢复** |
| 拨盘（Dial）HID 报告 | 砍掉 | **仅 DS22 有**；DS21/DS17 无拨盘硬件，`NO_DIAL` 裁掉省 ROM |
| System/Consumer 媒体键 | 部分 | **完整** |
| 掉电保存键位 + 灯效 + 宏 | 有 | 有（DataFlash 128B 分区） |

## 目录

- `build.py` / `verify.py` / `hexdiff.py` —— 构建 / 静态校验 / 两 hex 布局差异对比
- `config.h` / `board.h` —— 转发头，按 `-D BOARD_<id>` 选 `boards/<id>_*.h`（默认 DS22Lite）
- `boards/<id>_config.h` —— 每板：USB 身份、矩阵引脚、灯数、功能开关（`NO_DIAL`/`ENABLE_LAYER_TAP`）、空位、DataFlash 分区
- `boards/<id>_board.h` —— 每板：4 层出厂默认键表 + `RGB_LED_MAP`/`RGB_LEDS_RC`/`RGB_FN_LED`
- `src/` —— 全板共用（`keymap.c`/`rgb.c` 等只认板级宏，不写死某板参数）
- `src/usb/` —— USB 描述符与端点收发（去掉 QMK 依赖）
- `<id>_v2_via.json` —— 每板的 VIA 网页定义

## 新增一块板

1. 复制 `boards/DS22Lite_config.h` → `boards/<New>_config.h`，改 USB PID、`MATRIX_*`/引脚、`RGB_LED_COUNT`、`IS_EMPTY_CELL`，按需加 `#define NO_DIAL` / `#define ENABLE_LAYER_TAP`。
2. 依网表/PnP 写 `boards/<New>_board.h`：`LAYER_0..3` + `RGB_LED_MAP` + 转置 `RGB_LEDS_RC` + `RGB_FN_LED`（灯位必须按物理 PCB 坐标，不能按矩阵行列）。
3. `config.h`、`board.h` 转发头各加一条 `#elif defined(BOARD_<NEW>)` 分支。
4. `build.py` 的 `BOARDS` 加 `"<New>": ("<New>_v2", "BOARD_<NEW>")`。
5. 写 `<New>_v2_via.json`（PID 与 config 一致）。
6. `python build.py --clean --board <New>` 且 `python verify.py --board <New>` 全绿；**烧录后必须实机验证 USB 枚举 / VIA 往返 / 灯链 / 宏回放后才算交付**。

## VIA / 服务器协议（Raw HID 32B，command 在 data[0]）

标准 VIA 命令 `0x01`~`0x15` 全部兼容，特别地：

- `0x11` 返回层数 = 4
- `0x0C~0x10` 动态宏读写
- `0x12/0x13` 整包键表读写（返回/写入 `LAYER_COUNT×ROWS×COLS×2` 线性展开）

## 已知限制

- **持久化走 DataFlash 128B**（`storage_read/write`，非 CodeFlash IAP）：magic/RGB@0..6，压缩键表 48B@7..54，宏区 73B@55..127。应用内不能擦 CodeFlash，旧版把宏放 CodeFlash 是断电不保存的真凶，已迁 DataFlash。
- **ROM/XRAM/直接寻址 RAM 已顶到边缘**（尤其 DS22 满档 14293/14336）；再加功能前先裁 core 里用不到的 ISR，或确认目标板有余量。
- **不识别根因（已修）**：SDCC 只把中断向量表生成在**定义了 `main` 的编译单元**里。入口沿用 core `main()`，`build.py` 绝不裁它，`verify.py` 每板验向量表守卫（reset@0x0000 / Timer0@0x000B / USB@0x0043 均为 LJMP）。
- **WS2812 刷新期间关全局中断（一帧约 700us）**：`rgb_tick()` 用 `usb_configured()` 门控，枚举完成前不点灯（枚举失败时灯全灭）。
- **未经实机验证**：以上为静态构建/校验结论；USB 枚举、VIA 往返、灯链、宏回放、DataFlash 读写需烧录后逐板实测。
