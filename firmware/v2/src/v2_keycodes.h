#pragma once
/* ============================================================================
 * DS22Lite v2 自定义键码 —— 数值与 QMK/VIA 完全一致，保证旧 VIA 网页能直接改键
 * ==========================================================================*/
#include "config.h"      /* COMPACT_KEYMAP / NO_DIAL 等板级开关需先可见 */
#include "keycodes.h"

/* QMK 自定义键区起点；VIA 的 customKeycodes 下标 = 0x7E00 + i */
#define QK_KB_0                 0x7E00

/* COMPACT_KEYMAP（仅 DS17Lite 定义）：本板无拨盘、TD 已整链路移除，
 * 把这些占位从枚举里彻底剔除，让 VIA 调色板只剩真正可用的键。
 * 精简后下标与全量不同，故 action.c 用符号化分发（非硬编 12..20）。
 * DS21Lite/DS22Lite 不定义此宏，走全量枚举，产物与旧版逐字节一致、
 * 无需重刷。 */
enum v2_user_keycodes {
#ifdef COMPACT_KEYMAP
    KC_TO_0 = QK_KB_0,
    KC_TO_1,
    KC_MO_1,

    RGB_MODE_U,
    RGB_HUI_U,
    RGB_HUD_U,
    RGB_SAI_U,
    RGB_SAD_U,
    RGB_VAI_U,
    RGB_VAD_U,
    RGB_SPI_U,
    RGB_SPD_U,

    KC_TO_2,
    KC_TO_3,
    KC_MO_2,
    KC_MO_3,

    KC_V2_FACTORY,   /* 16：恢复出厂设置（本板原来只能从菜单触发，现可做键）*/
    KC_V2_BOOT,      /* 17：进入 Bootloader */

    RGB_TOG_U,       /* 18：开关轴灯（关↔恢复上次灯效），对应 DS17 的 RGB_TOG */
#else
    DIAL_CCW = QK_KB_0,
    DIAL_BUTTON,
    DIAL_CW,

    KC_TO_0,
    KC_TO_1,
    KC_MO_0,
    KC_MO_1,

    KC_TD_0,
    KC_TD_1,
    KC_TD_2,
    KC_TD_3,
    KC_TD_4,

    RGB_MODE_U,
    RGB_HUI_U,
    RGB_HUD_U,
    RGB_SAI_U,
    RGB_SAD_U,
    RGB_VAI_U,
    RGB_VAD_U,
    RGB_SPI_U,
    RGB_SPD_U,

    /* 只能追加在末尾：VIA 按下标取键码 */
    KC_TO_2,
    KC_TO_3,
    KC_MO_2,
    KC_MO_3,
#endif
};

/* 动态宏：QMK QK_MACRO 区 */
#define QK_MACRO                0x7700
#define KC_M0                   (QK_MACRO + 0)
#define KC_M1                   (QK_MACRO + 1)
#define KC_M2                   (QK_MACRO + 2)
#define KC_M3                   (QK_MACRO + 3)
#define KC_M4                   (QK_MACRO + 4)
#define KC_M5                   (QK_MACRO + 5)
#define KC_M6                   (QK_MACRO + 6)
#define KC_M7                   (QK_MACRO + 7)

/* 编码用：C(kc) = 左 Ctrl + kc（与 QMK LCTL 数值一致） */
#define C(kc)                   (0x0100 | (kc))

/* Layer Tap：轻按=kc，长按=切到 layer */
#define LT(layer, kc)           (0x4000 | ((layer) << 8) | (kc))

/* F13..F21 用 keycodes.h 里的标值（0x68..0x70）。
 * 这里曾经重定义成 0x46..0x4E —— 那是 PRINT/SCRLK/PAUSE/INSERT/HOME/PGUP/
 * DEL/END/PGDN 的地盘，press_code 的 F13..F21→鼠标劫持会把整个导航键区
 * （含 Col0 的 HOME/PGUP/PGDN）吞掉不发键报 —— Col0“无触发”的真因。*/
