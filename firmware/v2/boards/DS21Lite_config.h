#pragma once
/* ============================================================================
 * DS21Lite v2 —— 板级配置（22 键 / 21 灯 / CH552T TSSOP20）
 *
 * 电气矩阵与灯链依据 Netlist_DS21Lite 逐 Pin + BAT54C 二极管反推：
 *   ROW（共阴极侧 / 输出拉低）= P3.3 P3.4 P3.5 P1.3 P1.2 P1.7
 *   COL（开关直连 / 输入上拉）= P3.2 P1.4 P1.5 P1.6
 *   WS2812 DIN = P1.0，链序 21 颗（RGB n = 逻辑 n-1）
 *   ⚠ 键 22 > 灯 21：BACK(2,0) 有键无灯（键表填有效码，灯表标 NO_LED）
 *
 * USB：VID 统一 0x4A17；v2 系列 DS22=0x4A51、DS17=0x4A52，本板取 0x4A53。
 * ==========================================================================*/

/* ---- USB 身份 ------------------------------------------------------------ */
#define VENDOR_ID               0x4A17
#define PRODUCT_ID              0x4A53
#define MANUFACTURER            'M','a','i','k','u'
#define PRODUCT                 'D','S','2','1','L','i','t','e',' ','v','2'

/* ---- 矩阵：6x4，COL2ROW -------------------------------------------------- */
#define MATRIX_ROWS             6
#define MATRIX_COLS             4
#define MATRIX_ROW_PINS         { 33, 34, 35, 13, 12, 17 }  /* +P1.7 作第 6 行 */
#define MATRIX_COL_PINS         { 32, 14, 15, 16 }           /* P3.2 P1.4 P1.5 P1.6 */
#define MATRIX_IO_DELAY         3
#define DEBOUNCE_MS             5

/* ---- RGB：21 颗 WS2812，DIN = P1.0 -------------------------------------- */
#define RGB_ENABLE              1
#define WS2812_DI_PIN           10
#define RGB_LED_COUNT           21

/* ---- 功能开关 ------------------------------------------------------------ */
#define LAYER_COUNT             4
#define CUSTOM_KEYCODE_COUNT    25         /* 与 DS21Lite_v2_via.json 下标一一对应 */
#define MACRO_COUNT             8
#define MACRO_LEN               8
#define TAP_DANCE_COUNT         5
/* DS21Lite 无拨盘，禁用 DIAL 以省 ROM */
#define NO_DIAL
/* DS21Lite 的 NUM 键用 LT(1, KC_NUM)（轻按 NumLock / 长按切层 1），启用 LT 状态机 */
#define ENABLE_LAYER_TAP

/* 空位：(5,2) (5,3) 物理不装键（BACK(2,0) 是有效键，不算空位） */
#define IS_EMPTY_CELL(r, c)     (((r) == 5 && (c) == 2) || ((r) == 5 && (c) == 3))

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
