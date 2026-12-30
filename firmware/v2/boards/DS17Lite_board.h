#pragma once
/* ============================================================================
 * DS17Lite v2 —— 4 层出厂默认键表 + 灯位映射（17 键 / 17 灯）
 *
 * 电气矩阵（r=ROW 0..4，c=COL 0..3），依据 Netlist_DS17Lite 反推：
 *        col0    col1    col2    col3
 * row0   P-      NUM     P/      P*
 * row1   P+      P7      P8      P9
 * row2   --      P4      P5      P6      (2,0) 空位
 * row3   P0      P1      P2      P3      (3,0)=宽平 P0，现做普通数字 0
 * row4   --      --      PDOT    PENT    (4,0)(4,1) 空位
 * FN 触发键 = NUM (0,1)，用 LT(1,KC_NUM)（同 DS17/DS21）：短按切 NumLock、长按进层 1；
 * 宽平 “0” 键 (3,0) 层 0=数字 0、层 1=切换灯效（FN+0=RGB_MOD）。
 *
 * 灯链（DIN 首进 RGB5=逻辑 0，RGB n = 逻辑 n-1）：17 颗；NO_LED 只落在
 *   3 个物理空位 (2,0)(4,0)(4,1)。
 * ==========================================================================*/
#include "src/v2_keycodes.h"

#define LAYER_0 {                                            \
   {KC_PMNS,  LT(1, KC_NUM), KC_PSLS, KC_PAST},             \
   {KC_PPLS,  KC_P7,    KC_P8,    KC_P9},                    \
   {KC_NO,    KC_P4,    KC_P5,    KC_P6},                    \
   {KC_P0,    KC_P1,    KC_P2,    KC_P3},                    \
   {KC_NO,    KC_NO,    KC_PDOT,  KC_PENT},                  \
}

/* 层 1 = 灯光（按 docs.micah.vip/zh/2_wired/DS17.html §3 逐数字位）：
 *   FN+0=切换灯效(RGB_MOD)  FN+8=饱和+  FN+2=饱和-
 *   FN+4=色相+(HUD)  FN+6=色相-(HUI)  FN+-=亮度+  FN++=亮度-
 *   （触发键已换为 NUM，宽平 “0” 键腾出来放 RGB_MOD，与 DS17 一致）。
 *   FN+7 开关灯(RGB_TOG) / FN+*+- NK_TOGG / 恢复出厂层因与 LT 争 ROM 已删，
 *   恢复出厂、Bootloader 保留在驱动“系统”页按钮。*/
#define LAYER_1 {                                            \
   {RGB_VAI_U,  KC_NO,      KC_NO,      KC_NO},              \
   {RGB_VAD_U,  KC_NO,      RGB_SAI_U,  KC_NO},              \
   {KC_NO,      RGB_HUD_U,  KC_NO,      RGB_HUI_U},          \
   {RGB_MODE_U, KC_NO,      RGB_SAD_U,  KC_NO},              \
   {KC_NO,      KC_NO,      KC_NO,      KC_NO},              \
}

/* 层 2 = 本板按 DS17 文档无系统层（Bootloader 走驱动“系统”菜单），整层留空供用户自编。*/
#define LAYER_2 {                                            \
   {KC_NO,      KC_NO,      KC_NO,      KC_NO},              \
   {KC_NO,      KC_NO,      KC_NO,      KC_NO},              \
   {KC_NO,      KC_NO,      KC_NO,      KC_NO},              \
   {KC_NO,      KC_NO,      KC_NO,      KC_NO},              \
   {KC_NO,      KC_NO,      KC_NO,      KC_NO},              \
}

/* 层 3 = 预留空层（恢复出厂键因与 LT 争 ROM 已删，改由驱动“系统”页按钮触发）。*/
#define LAYER_3 {                                            \
   {KC_NO,      KC_NO,      KC_NO,      KC_NO},              \
   {KC_NO,      KC_NO,      KC_NO,      KC_NO},              \
   {KC_NO,      KC_NO,      KC_NO,      KC_NO},              \
   {KC_NO,      KC_NO,      KC_NO,      KC_NO},              \
   {KC_NO,      KC_NO,      KC_NO,      KC_NO},              \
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

#define RGB_FN_LED  0         /* FN 触发键 = NUM (0,1) 那颗灯（层 1 激活时亮白）*/

#define RGB_MODE_DEFAULT    3
#define RGB_HUE_DEFAULT     120
#define RGB_SAT_DEFAULT     255
#define RGB_VAL_DEFAULT     100
#define RGB_SPD_DEFAULT     50
