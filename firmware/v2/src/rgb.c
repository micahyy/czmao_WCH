#include <stdint.h>
#include <string.h>
#include "config.h"
#include "board.h"
#include "storage.h"
#include "rgb.h"
#include "host.h"
#include "usb/USBHID.h"
#include <WS2812.h>
#include <Arduino.h>

/* ============================================================================
 * 22 颗 WS2812：复用旧板验证过的 WS2812 汇编库，色相环灯效。
 * 配置 5B 存 DataFlash addr 2..6：mode/h/s/v/speed。
 * ==========================================================================*/
#define LED_COUNT   RGB_LED_COUNT

/* 灯光模式上限：DS21/DS22 统一 7 档（mode 0..6）逐字节不变；DS17Lite 因要同时容纳
 * LT/开关灯/呼吸灯，把“全局循环”删掉、删“上下循环”、并把“单色”改成呼吸灯，降为 5 档（mode 0..4）。*/
#ifdef RGB_EXTRA_EFFECTS
#define RGB_MODE_COUNT   5
#define RGB_MODE_MAX     4
#else
#define RGB_MODE_COUNT   7
#define RGB_MODE_MAX     6
#endif

typedef struct { uint8_t g, r, b; } LED_TYPE;   /* GRB 顺序，与 WS2812 库一致 */

typedef struct {
    uint8_t mode, hue, sat, val, speed;
} rgb_cfg_t;

/* 直接寻址内部 RAM（DSEG/OSEG）已顶满：本文件全部静态量改 __idata，
 * 把 128B 直接寻址区让给链接器的 overlay 分析（历史经验见旧注释）。 */
static __idata rgb_cfg_t cfg;
static __xdata LED_TYPE leds[LED_COUNT];
static __idata uint8_t layer_hue = 0;
static __idata uint16_t tick_count = 0;
static __idata uint8_t dirty = 1;
__idata uint8_t rgb_fn_flag = 0;      /* MO(FN) 按住标志：LED19 白色（action.c 直接赋值，不开函数省 ROM） */
#ifdef RGB_EXTRA_EFFECTS
static __xdata uint8_t rgb_prev = 0;  /* 开关灯前记住的灯效（仅 DS17Lite）；XRAM 充裕，不占已顶满的直接寻址区 */
static const __code uint8_t rgb_breath[8] = {40, 90, 150, 220, 255, 220, 150, 90}; /* 呼吸幅度查表，anim&7 取相位 */
#endif

/* 键位 -> LED 编号：来自 board.h 的 RGB_LED_MAP（各板不同），保留备查 */
#if 0  /* led_map 未被任何函数引用，关链接省 ROM */
static const __code uint8_t led_map[MATRIX_ROWS][MATRIX_COLS] = RGB_LED_MAP;
#endif

/* LED 编号 -> 物理 [row][col]（led_map 的转置）：方向类灯效必须按物理位置算，
 * 此前直接拿 LED 序号当坐标，序号顺序与行列不一致导致左右/上下全乱 */
static const __code uint8_t led_rc[LED_COUNT][2] = RGB_LEDS_RC;

static void hsv2rgb(uint8_t h, uint8_t s, uint8_t v, __idata uint8_t *out) {
    uint16_t hh = (uint16_t)h * 6;
    uint8_t sector = (uint8_t)(hh >> 8);
    uint8_t frac = (uint8_t)hh;
    uint8_t p = (uint8_t)(v * (255 - s) / 255);
    uint8_t q = (uint8_t)(v * (255 - (uint16_t)s * frac / 255) / 255);
    uint8_t t = (uint8_t)(v * (255 - (uint16_t)s * (255 - frac) / 255) / 255);
    switch (sector) {
        case 0: out[0]=v; out[1]=t; out[2]=p; break;
        case 1: out[0]=q; out[1]=v; out[2]=p; break;
        case 2: out[0]=p; out[1]=v; out[2]=t; break;
        case 3: out[0]=p; out[1]=q; out[2]=v; break;
        case 4: out[0]=t; out[1]=p; out[2]=v; break;
        default:out[0]=v; out[1]=p; out[2]=q; break;
    }
}

void rgb_init(void) {
    cfg.mode  = storage_read(DF_OFF_RGB + 0);
    cfg.hue   = storage_read(DF_OFF_RGB + 1);
    cfg.sat   = storage_read(DF_OFF_RGB + 2);
    cfg.val   = storage_read(DF_OFF_RGB + 3);
    cfg.speed = storage_read(DF_OFF_RGB + 4);
    /* 未初始化或旧版 6 档留下的越界 mode（>=7）：一律回到默认并重存 */
    if (cfg.mode > RGB_MODE_MAX) {
        cfg.mode = RGB_MODE_DEFAULT; cfg.hue = RGB_HUE_DEFAULT;
        cfg.sat = RGB_SAT_DEFAULT; cfg.val = RGB_VAL_DEFAULT; cfg.speed = RGB_SPD_DEFAULT;
        rgb_save();
    }
    memset(leds, 0, sizeof(leds));
    pinMode(WS2812_DI_PIN, OUTPUT);
    digitalWrite(WS2812_DI_PIN, LOW);
}

void rgb_save(void) {
    storage_write(DF_OFF_RGB + 0, cfg.mode);
    storage_write(DF_OFF_RGB + 1, cfg.hue);
    storage_write(DF_OFF_RGB + 2, cfg.sat);
    storage_write(DF_OFF_RGB + 3, cfg.val);
    storage_write(DF_OFF_RGB + 4, cfg.speed);
}

void rgb_set_layer(uint8_t layer) { layer_hue = (uint8_t)(layer * 48); dirty = 1; }

void rgb_key_action(uint8_t act) {
    switch (act) {
        case 0:
#ifdef RGB_EXTRA_EFFECTS
            cfg.mode++; if (cfg.mode > RGB_MODE_MAX) cfg.mode = 1; /* MODE_U：循环跳过全关 */
#else
            cfg.mode++; if (cfg.mode > RGB_MODE_MAX) cfg.mode = 0; /* MODE_U：全档循环 */
#endif
            break;
        case 1: cfg.hue += 8; break;
        case 2: cfg.hue -= 8; break;
        case 3: cfg.sat += 8; break;
        case 4: cfg.sat -= 8; break;
        case 5: cfg.val += 8; break;
        case 6: cfg.val -= 8; break;
        case 7: cfg.speed += 5; break;                    /* Spd+ */
        case 8: if (cfg.speed >= 5) cfg.speed -= 5; break;/* Spd-：曾缺失，u=20 被误当成 TO2 */
#ifdef RGB_EXTRA_EFFECTS
        case 9:                                            /* RGB_TOG(FN+7)：开关轴灯，关↔恢复上次（仅 DS17Lite）*/
            if (cfg.mode) { rgb_prev = cfg.mode; cfg.mode = 0; }
            else cfg.mode = rgb_prev ? rgb_prev : RGB_MODE_DEFAULT;
            break;
#endif
        default: return;
    }
    dirty = 1;
    rgb_save();
}

/* VIA custom-value 通道：0=模式 1=色相 2=饱和 3=亮度 4=速度 */
void rgb_set_value(uint8_t channel, uint8_t value) {
    switch (channel) {
        case 0: cfg.mode = value % RGB_MODE_COUNT; break;
        case 1: cfg.hue = value; break;
        case 2: cfg.sat = value; break;
        case 3: cfg.val = value; break;
        case 4: cfg.speed = value; break;
        default: return;
    }
    dirty = 1;
    rgb_save();
}

uint8_t rgb_get_value(uint8_t channel) {
    switch (channel) {
        case 0: return cfg.mode;
        case 1: return cfg.hue;
        case 2: return cfg.sat;
        case 3: return cfg.val;
        case 4: return cfg.speed;
        default: return 0;
    }
}

void rgb_tick(void) {
    uint8_t i, r, c, anim;
    __idata uint8_t rgb[3];            /* hsv2rgb 形参是 idata 指针 */
    /* 枚举完成前禁止刷新 WS2812：一帧要关全局中断 ~700µs，
     * 会打断 USB 枚举事务，导致主机完全不识别设备 */
    if (!usb_configured()) return;
    if (++tick_count % 12) return;       /* 每 12ms 更新一次 */
    /* 动画相位：speed(0..255) 映射到每 1..11 帧 +1，色相 256 帧一轮 ≈ 3..33s */
    anim = (uint8_t)(tick_count / (12 - (cfg.speed >> 5)));
    for (i = 0; i < LED_COUNT; i++) {
        uint8_t base;
        if (cfg.mode == 0) { leds[i].g = leds[i].r = leds[i].b = 0; continue; }
        r = led_rc[i][0]; c = led_rc[i][1];
#ifdef RGB_EXTRA_EFFECTS
        /* DS17Lite：删“全局循环”与“上下循环”，单色→呼吸灯（共 5 档）*/
        uint8_t v = cfg.val;
        switch (cfg.mode) {
            case 1: base = cfg.hue; v = rgb_breath[anim & 7]; break; /* 呼吸灯：固定亮度包络表，无乘法 */
            case 2: base = (uint8_t)(cfg.hue + c * 48 + anim); break; /* 左右循环 */
            case 3: base = (uint8_t)(cfg.hue + anim + (uint8_t)(r * 10 + c * 14)); break; /* 彩虹流动 */
            default: base = (uint8_t)(cfg.hue + anim + (c > 2 ? 4 - c : c) * 40); break;  /* 色相波浪 */
        }
        hsv2rgb(base, cfg.sat, v, rgb);
#else
        switch (cfg.mode) {
            case 1: base = cfg.hue; break;                          /* 单色 */
            case 2: base = (uint8_t)(cfg.hue + anim); break;         /* 全局循环：整板同色流转 */
            case 3: base = (uint8_t)(cfg.hue + c * 48 + anim); break; /* 左右循环 */
            case 4: base = (uint8_t)(cfg.hue + r * 48 + (c & 1) * 128 + anim); break; /* 上下循环 */
            case 5: base = (uint8_t)(cfg.hue + anim + (uint8_t)(r * 10 + c * 14)); break; /* 彩虹流动 */
            default: base = (uint8_t)(cfg.hue + anim + (c > 2 ? 4 - c : c) * 40); break;  /* 色相波浪 */
        }
        hsv2rgb(base, cfg.sat, cfg.val, rgb);
#endif
        leds[i].g = rgb[1]; leds[i].r = rgb[0]; leds[i].b = rgb[2];  /* hsv 出 R,G,B；WS2812 上线 GRB，曾把 R 写进 G 槽→红显绿 */
    }
#ifdef RGB_EXTRA_EFFECTS
    /* DS17Lite：LED0（NUM 键那颗灯）改作 NumLock 指示灯，取消层指示灯。
     * host_leds 由 main 循环每 50ms 从 HID LED 报告刷新，bit0=NumLock。
     * cfg.mode==0（全关/开关灯熄灭）时指示灯一并熄灭。*/
    if (cfg.mode && (host_leds & 0x01)) { leds[RGB_FN_LED].g = leds[RGB_FN_LED].r = leds[RGB_FN_LED].b = 60; }
#else
    if (rgb_fn_flag) { leds[RGB_FN_LED].g = leds[RGB_FN_LED].r = leds[RGB_FN_LED].b = 60; }  /* FN 按住：该板指定灯白色 */
#endif
    neopixel_show_P1_0((__xdata uint8_t *)leds, LED_COUNT * 3);
    dirty = 0;
}
