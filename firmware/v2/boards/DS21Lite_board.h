#pragma once
/* ============================================================================
 * DS21Lite v2 —— 4 层出厂默认键表 + 灯位映射（22 键 / 21 灯）
 *
 * 电气矩阵（r=ROW 0..5，c=COL 0..3）：
 *        col0    col1    col2    col3
 * row0   DEL     NUM     P/      P*
 * row1   HOME    P7      P8      P9
 * row2   BACK    P4      P5      P6      BACK 有键无灯
 * row3   P-      P1      P2      P3
 * row4   P+      P0      PDOT    PENT
 * row5   PGUP    PGDN    --      --      (5,2)(5,3) 空位
 *
 * FN 键位：(0,1) NUM 做 LT(1, KC_NUM)——轻按 NumLock，长按切层 1。
 *
 * 灯链（DIN 首进 RGB1=逻辑 0，RGB n = 逻辑 n-1）：21 颗；NO_LED 落在
 *   无灯键 BACK(2,0) 与 2 个物理空位 (5,2)(5,3)。
 * ==========================================================================*/
#include "src/v2_keycodes.h"

#define LAYER_0 {                                            \
   {KC_DEL,   LT(1, KC_NUM), KC_PSLS,  KC_PAST},                  \
   {KC_HOME,  KC_P7,    KC_P8,    KC_P9},                    \
   {KC_BSPC,  KC_P4,    KC_P5,    KC_P6},                    \
   {KC_PMNS,  KC_P1,    KC_P2,    KC_P3},                    \
   {KC_PPLS,  KC_P0,    KC_PDOT,  KC_PENT},                  \
   {KC_PGUP,  KC_PGDN,  KC_NO,    KC_NO},                    \
}

#define LAYER_1 {                                            \
   {KC_TO_0,  KC_MO_1,  KC_VOLD,  KC_VOLU},                  \
   {KC_UP,    KC_PGUP,  KC_PGDN,  KC_BSPC},                  \
   {KC_LEFT,  KC_HOME,  KC_END,   KC_ENT},                   \
   {KC_DOWN,  KC_DEL,   KC_PSCR,  KC_CAPS},                  \
   {KC_PPLS,  KC_P0,    KC_INS,   KC_MPLY},                  \
   {KC_TAB,   KC_ESC,   KC_NO,    KC_NO},                    \
}

#define LAYER_2 {                                            \
   {KC_TO_0,  KC_TO_0,  KC_F2,    KC_F3},                    \
   {KC_F4,    KC_F5,    KC_F6,    KC_F7},                    \
   {KC_F8,    KC_F9,    KC_F10,   KC_F11},                   \
   {KC_F12,   KC_PSCR,  KC_SCRL,  KC_PAUS},                  \
   {KC_PPLS,  KC_INS,   KC_HOME,  KC_END},                   \
   {KC_PGUP,  KC_PGDN,  KC_NO,    KC_NO},                    \
}

#define LAYER_3 {                                            \
   {KC_TO_0,      KC_TO_0,      RGB_MODE_U, RGB_HUI_U},       \
   {RGB_HUD_U,    RGB_SAI_U,    RGB_SAD_U,  RGB_VAI_U},       \
   {RGB_VAD_U,    RGB_SPI_U,    RGB_SPD_U,  KC_MS_UP},        \
   {KC_MS_LEFT,   KC_MS_RIGHT,  KC_MS_BTN1, KC_MS_BTN2},      \
   {KC_PPLS,      KC_MS_BTN3,   KC_MS_WH_UP,KC_MS_WH_DOWN},   \
   {KC_MPLY,      KC_MUTE,      KC_NO,      KC_NO},           \
}

#define KEY_MAPS { LAYER_0, LAYER_1, LAYER_2, LAYER_3, }

#define NO_LED  0xFF

#define RGB_LED_MAP {                                        \
    { 0,  4,  5,  6},                                        \
    { 1,  8,  9, 10},                                        \
    {NO_LED, 12, 13, 14},                                    \
    { 7, 15, 16, 17},                                        \
    {11, 19, 20, 18},                                        \
    { 2,  3, NO_LED, NO_LED},                                \
}

/* LED 编号 -> 物理 [row][col]（RGB_LED_MAP 转置，21 项） */
#define RGB_LEDS_RC {                                        \
    {0, 0}, {1, 0}, {5, 0}, {5, 1},                          \
    {0, 1}, {0, 2}, {0, 3},                                  \
    {3, 0},                                                  \
    {1, 1}, {1, 2}, {1, 3},                                  \
    {4, 0},                                                  \
    {2, 1}, {2, 2}, {2, 3},                                  \
    {3, 1}, {3, 2}, {3, 3},                                  \
    {4, 3}, {4, 1}, {4, 2},                                  \
}

#define RGB_FN_LED  11        /* FN 键 (4,0) 那颗灯 */

#define RGB_MODE_DEFAULT    3
#define RGB_HUE_DEFAULT     120
#define RGB_SAT_DEFAULT     255
#define RGB_VAL_DEFAULT     100
#define RGB_SPD_DEFAULT     50
