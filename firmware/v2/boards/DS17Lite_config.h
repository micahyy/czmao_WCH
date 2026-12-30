#pragma once
/* ============================================================================
 * DS17Lite v2 —— 板级配置（17 键 / 17 灯 / CH552T TSSOP20）
 *
 * 电气矩阵与灯链依据 Netlist_DS17Lite_2026-12-16.net 逐 Pin + BAT54C 反推，
 * 与已验证的 QMK 版 firmware/keyboards/DS17Lite/config.h 一致：
 *   ROW（共阴极侧 / 输出拉低）= P3.3 P3.4 P3.5 P1.3 P1.2
 *   COL（开关直连 / 输入上拉）= P3.2 P1.4 P1.5 P1.6
 *   WS2812 DIN = P1.0，链序 17 颗（2812_PWM 首进 RGB5 = 逻辑 0 号灯）
 *   ⚠ 键数 = 灯数 = 17；NO_LED 只落在 3 个物理空位 (2,0)(4,0)(4,1)。
 *
 * USB：VID 统一 0x4A17；v2 系列 DS22=0x4A51、DS21=0x4A53，本板取 0x4A52
 *      （见 DS21Lite_config.h 的登记；QMK 版占用 0x4A51，v2 与之区分）。
 * ==========================================================================*/

/* ---- USB 身份 ------------------------------------------------------------ */
#define VENDOR_ID               0x4A17
#define PRODUCT_ID              0x4A52
#define MANUFACTURER            'M','a','i','k','u'
#define PRODUCT                 'D','S','1','7','L','i','t','e',' ','v','2'

/* ---- 矩阵：5x4，COL2ROW -------------------------------------------------- */
#define MATRIX_ROWS             5
#define MATRIX_COLS             4
#define MATRIX_ROW_PINS         { 33, 34, 35, 13, 12 }  /* P3.3 P3.4 P3.5 P1.3 P1.2 */
#define MATRIX_COL_PINS         { 32, 14, 15, 16 }       /* P3.2 P1.4 P1.5 P1.6 */
#define MATRIX_IO_DELAY         3
#define DEBOUNCE_MS             5

/* ---- RGB：17 颗 WS2812，DIN = P1.0 -------------------------------------- */
#define RGB_ENABLE              1
#define WS2812_DI_PIN           10
#define RGB_LED_COUNT           17

/* ---- 功能开关 ------------------------------------------------------------ */
#define LAYER_COUNT             4
/* 精简键码表：无拨盘、TD 已移除，调色板共 17 项（TO/MO/RGB + 开关灯）；
 * Bootloader/恢复出厂 未做键（只留驱动「系统」页按钮）以省 ROM 容纳 LT+呼吸灯。
 * 与 DS17Lite_v2_via.json 的 customKeycodes 下标一一对应（action.c 走符号化分发） */
#define COMPACT_KEYMAP
#define CUSTOM_KEYCODE_COUNT    17         /* 与 DS17Lite_v2_via.json 下标一一对应 */
#define MACRO_COUNT             8
#define MACRO_LEN               8
#define TAP_DANCE_COUNT         5
/* DS17Lite 无拨盘，禁用 DIAL 以省 ROM */
#define NO_DIAL
/* 灯效：LT(176B) 后 ROM 很紧，保持基础 7 档（无扩展档）；RGB_EXTRA_EFFECTS 隔离
 * “MODE_U 循环跳过全关 / 开关灯(FN+7)” 代码（呼吸灯因与 LT 互斥已删）*/
#define RGB_EXTRA_EFFECTS
/* FN 触发键 = LT(1,KC_NUM) 放在 NUM (0,1)（同 DS17/DS21）：短按切 NumLock、长按进层 1。
 * LT 实测吃 176B，本板 ROM 不够同时容纳呼吸灯，故按用户选择保 LT、删呼吸灯。*/
#define ENABLE_LAYER_TAP

/* 空位：(2,0) (4,0) (4,1) 物理不装键 */
#define IS_EMPTY_CELL(r, c)     (((r) == 2 && (c) == 0) || ((r) == 4 && (c) == 0) || ((r) == 4 && (c) == 1))

/* ---- DataFlash 128B 分区（各板共用同一布局）------------------------------ */
#define DF_SIZE                 128
#define DF_OFF_MAGIC            0
#define DF_OFF_RGB              2
#define DF_OFF_KEYMAP           7
#define DF_KEYMAP_CAP           48
#define DF_OFF_MACRO            (DF_OFF_KEYMAP + DF_KEYMAP_CAP)   /* 55 */
#define DF_MACRO_CAP            (DF_SIZE - DF_OFF_MACRO)          /* 73 */
#define DF_MAGIC                0x5E

#define VIA_PROTOCOL_VERSION    0x000C
#define VIA_MAGIC_CODE          0x5E
#define VIA_EEPROM_CONFIG_END   DF_OFF_KEYMAP

#define RAW_HID_SIZE            32
#define EP2_SIZE                32
