#pragma once
/* ============================================================================
 * DS17Lite v2 —— 4 层出厂默认键表 + 灯位映射（17 键 / 17 灯）
 *
 * 电气矩阵（r=ROW 0..4，c=COL 0..3），依据 Netlist_DS17Lite 反推：
 *        col0    col1    col2    col3
 * row0   P-      NUM     P/      P*
 * row1   P+      P7      P8      P9
 * row2   --      P4      P5      P6      (2,0) 空位
 * row3   FN      P1      P2      P3      FN 实体键丝印是 P0，做 MO(1)
 * row4   --      --      PDOT    PENT    (4,0)(4,1) 空位
 *
 * 灯链（DIN 首进 RGB5=逻辑 0，RGB n = 逻辑 n-1）：17 颗；NO_LED 只落在
 *   3 个物理空位 (2,0)(4,0)(4,1)。
 * ==========================================================================*/
#include "src/v2_keycodes.h"

#define LAYER_0 {                                            \
   {KC_PMNS,  KC_NUM,   KC_PSLS,  KC_PAST},                  \
   {KC_PPLS,  KC_P7,    KC_P8,    KC_P9},                    \
   {KC_NO,    KC_P4,    KC_P5,    KC_P6},                    \
   {KC_MO_1,  KC_P1,    KC_P2,    KC_P3},                    \
   {KC_NO,    KC_NO,    KC_PDOT,  KC_PENT},                  \
}

#define LAYER_1 {                                            \
   {KC_TO_0,  KC_MUTE,  KC_VOLD,  KC_VOLU},                  \
   {KC_DEL,   KC_UP,    KC_END,   KC_BSPC},                  \
   {KC_NO,    KC_LEFT,  KC_DOWN,  KC_RIGHT},                 \
   {KC_MO_1,  KC_ENT,   KC_PGDN,  KC_PGUP},                  \
   {KC_NO,    KC_NO,    KC_DEL,   KC_SPC},                   \
}

#define LAYER_2 {                                            \
   {KC_TO_0,  KC_F1,    KC_F2,    KC_F3},                    \
   {KC_F4,    KC_F5,    KC_F6,    KC_F7},                    \
   {KC_NO,    KC_F8,    KC_F9,    KC_F10},                   \
   {KC_TO_0,  KC_F11,   KC_F12,   KC_PSCR},                  \
   {KC_NO,    KC_NO,    KC_INS,   KC_CAPS},                  \
}

#define LAYER_3 {                                            \
   {KC_TO_0,      RGB_MODE_U, RGB_HUI_U,  RGB_HUD_U},        \
   {RGB_SAI_U,    RGB_SAD_U,  RGB_VAI_U,  RGB_VAD_U},        \
   {KC_NO,        RGB_SPI_U,  RGB_SPD_U,  KC_MS_UP},         \
   {KC_TO_0,      KC_MS_BTN1, KC_MS_BTN2, KC_MS_BTN3},       \
   {KC_NO,        KC_NO,      KC_MS_WH_UP,KC_MS_WH_DOWN},    \
}

#define KEY_MAPS { LAYER_0, LAYER_1, LAYER_2, LAYER_3, }

#define NO_LED  0xFF

/* 键位 -> LED 编号（[row][col]） */
#define RGB_LED_MAP {                                        \
    { 3,  0,  1,  2},                                        \
    { 7,  4,  5,  6},                                        \
    {NO_LED, 8,  9, 10},                                     \
    {15, 11, 12, 13},                                        \
    {NO_LED, NO_LED, 16, 14},                                \
}

/* LED 编号 -> 物理 [row][col]（RGB_LED_MAP 转置，17 项） */
#define RGB_LEDS_RC {                                        \
    {0, 1}, {0, 2}, {0, 3}, {0, 0},                          \
    {1, 1}, {1, 2}, {1, 3}, {1, 0},                          \
    {2, 1}, {2, 2}, {2, 3},                                  \
    {3, 1}, {3, 2}, {3, 3}, {4, 3},                          \
    {3, 0}, {4, 2},                                          \
}

#define RGB_FN_LED  15        /* FN 键 (3,0) 那颗灯（丝印 P0 = RGB20） */

#define RGB_MODE_DEFAULT    3
#define RGB_HUE_DEFAULT     120
#define RGB_SAT_DEFAULT     255
#define RGB_VAL_DEFAULT     100
#define RGB_SPD_DEFAULT     50
