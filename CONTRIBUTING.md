# 贡献指南 / Contributing

欢迎为 czmao_WCH 提 issue 和 PR。改动前请先读本文。

## 环境

- 固件编译需要便携工具链 `firmware/toolchain/`（SDCC 4.2.2 + ch55xduino 0.0.18），仓库已随附，无需全局安装 SDCC。
- 脚本用 Python 3（`build.py` / `verify.py`）。
- 烧录用 WCHISPTool 或 `vnproch55x`。

## 固件只有一套（v2）

- `firmware/v2/`：**自写轻量版**，不依赖 QMK，共用 `src/` + 每板 `boards/<id>_config.h`、`boards/<id>_board.h`，用 `--board <id>` 选择。
- `firmware/toolchain/`：随仓库分发的便携工具链（SDCC + ch55xduino core），v2 构建依赖它。
- （早期的 QMK-Lite 版已从本仓库移除，不再接受相关 PR。）

## 构建与校验（提交前必须全绿）

```bash
cd firmware/v2
python build.py --clean                     # 默认 DS22Lite
python build.py --clean --board DS21Lite
python build.py --clean --board DS17Lite
python verify.py                            # 逐板静态校验
python verify.py --board DS21Lite
python verify.py --board DS17Lite
```

任何一块板 build 链接失败或 verify 出现 FAIL 都不能提 PR。CH552T 的 ROM 上限是 14336B，改共用 `src/` 时注意别把某块顶满的板挤爆（DS22/DS21 已接近上限）。

## 新增一块板（v2）

1. `boards/<id>_config.h`：矩阵行列与引脚、`RGB_LED_COUNT`、`IS_EMPTY_CELL`、`PRODUCT_ID`（VID 统一 `0x4A17`，PID 顺延）、DataFlash 分区；无拨盘加 `NO_DIAL`，用到 LT 才加 `ENABLE_LAYER_TAP`。
2. `boards/<id>_board.h`：各层键表 + `RGB_LED_MAP` / `RGB_LEDS_RC` / `RGB_FN_LED`。
3. `<id>_v2_via.json`：matrix 尺寸、layout、customKeycodes。
4. 在 `build.py`、`verify.py` 的板清单里注册 `<id>`。
5. 跑 `build.py --board <id>` + `verify.py --board <id>` 全绿。
6. 在 `README.md` 板对比表和资源表补一行。

## 代码约定

- 8051 资源紧张：优先 `__idata` / `__xdata` 限定符；直接寻址内部 RAM 几乎无余量，新函数局部变量易挤爆 OSEG，慎用。
- 板级差异一律走 `boards/` 的头 + 条件编译，不要把某块板专属逻辑无条件写进共用 `src/`。
- 注释与文档保持中英双语风格，与现有文件一致。
- WS2812 刷新会关全局中断，`rgb_tick()` 必须用 `usb_configured()` 门控，枚举完成前不点灯。

## 提交与 PR

- commit message 用Conventional Commits：`feat: ...` / `fix: ...` / `docs: ...` / `refactor: ...` / `chore: ...`。
- 一个 PR 只做一件事；改动固件行为时同步更新 `CHANGELOG.md` 与相关 README。
- PR 描述里写清：影响哪些板、`build`/`verify` 结果、是否已实机验证（未验证请明确标注，不要谎报）。
- 实机验证由维护者完成后才会打 tag / 发 Release。

## 别提交

- 构建产物（`build/`）、临时探针（`_p_*`）、`__pycache__`、旧打包 zip——见 `.gitignore`。
- 发布用 hex 走 GitHub Releases，不放仓库。
- 任何未发布板子的保密资料、他人凭据。
