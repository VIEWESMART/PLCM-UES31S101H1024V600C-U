/**
 * @file ui_state.c
 * @brief 共享状态实现：初值、订阅分发、演示时钟
 */
#include "ui_state.h"
#include "ui_i18n.h"
#include "ui_rgb.h"
#include "lvgl.h"

/* 场景名 / 描述、情景光效、曲目名均已改为双语，实现见 ui_i18n.c */

/* 五种全屋情景光效：亮度 + 色相 + 饱和度（三盏灯各自一组） */
const int ui_glow_br[UI_GLOW_COUNT][UI_LIGHT_COUNT] = {
    {78, 45, 30},     /* 暖光 */
    {90, 70, 55},     /* 自然 */
    {12,  8, 10},     /* 夜灯 */
    {15, 10,  8},     /* 影院：深蓝低亮 */
    {85, 75, 60},     /* 派对：多彩高亮 */
};

const int ui_glow_hue[UI_GLOW_COUNT][UI_LIGHT_COUNT] = {
    {32, 30, 28},     /* 2700K 暖白 */
    {40, 40, 40},     /* 4000K 自然白 */
    {26, 26, 26},     /* 2200K 夜灯 */
    {225, 220, 232},  /* 深蓝 */
    {320, 190, 275},  /* 品红 / 青 / 紫 */
};

const int ui_glow_sat[UI_GLOW_COUNT][UI_LIGHT_COUNT] = {
    {28, 26, 24},
    {10,  8,  8},
    {45, 42, 40},
    {72, 70, 68},
    {75, 68, 70},
};

#define MAX_SUBSCRIBERS 8

static ui_state_t      S;
static bool            S_inited;
static ui_state_cb_t   S_cbs[MAX_SUBSCRIBERS];
static void *          S_cb_scr[MAX_SUBSCRIBERS];   /* NULL = 无条件刷新 */
static int             S_ncb;
static ui_backlight_cb_t S_bl_cb;
static unsigned        S_gate_tick;
static bool            S_gate_valid;

ui_state_t * ui_state(void)
{
    if (!S_inited) {
        S.scene        = 2;              /* 默认「观影」执行中 */
        S.glow         = 0;              /* 暖光 */
        S.light_on[0]  = true;   S.light_br[0] = 78;
        S.light_on[1]  = true;   S.light_br[1] = 45;
        S.light_on[2]  = false;  S.light_br[2] = 30;
        for (int i = 0; i < UI_LIGHT_COUNT; i++) {
            S.light_hue[i] = ui_glow_hue[0][i];
            S.light_sat[i] = ui_glow_sat[0][i];
        }
        S.hvac_mode    = 0;
        S.target_temp  = 260;
        S.playing      = false;         /* 音乐状态由 ui_music 轮询镜像写入 */
        S.track        = 0;
        S.progress     = 0;
        S.fan_on       = true;
        S.fan_speed    = 45;
        S.filter_left  = 68;
        S.scr_bright   = 72;
        S.scr_off      = 1;
        S.theme        = 0;
        S.menu         = 0;
        S.lang         = UI_LANG_ZH;    /* 默认中文，设置页可切换 */
        S.tz           = 0;             /* 默认中国 UTC+8 */
        S_inited       = true;
    }
    return &S;
}

void ui_state_subscribe(ui_state_cb_t cb)
{
    ui_state_subscribe_scr(cb, NULL);
}

void ui_state_subscribe_scr(ui_state_cb_t cb, void * scr)
{
    if (!cb || S_ncb >= MAX_SUBSCRIBERS) return;
    /* 去重：切换语言会重建全部页面，同一刷新函数不应重复登记，
     * 否则订阅槽会被很快占满（每页一个，5 页共 5 个槽）。
     * 命中时顺手把屏幕指针换成新对象——重建后旧 scr 已经失效。 */
    for (int i = 0; i < S_ncb; i++) {
        if (S_cbs[i] == cb) {
            S_cb_scr[i] = scr;
            return;
        }
    }
    S_cb_scr[S_ncb] = scr;
    S_cbs[S_ncb++]  = cb;
}

void ui_state_reset_subscribers(void)
{
    S_ncb = 0;
}

bool ui_state_notify_gate(unsigned min_ms)
{
    unsigned now = lv_tick_get();
    if (S_gate_valid && (unsigned)(now - S_gate_tick) < min_ms) return false;
    S_gate_valid = true;
    S_gate_tick  = now;
    return true;
}

void ui_state_notify(void)
{
    /* 任何灯光变化都顺带刷新一次板载 RGB 灯（混色 + 渐变，见 ui_rgb.c） */
    ui_rgb_sync_led();

    /* 只刷新当前可见的页面：后台页的刷新函数会去做 lv_label_set_text +
     * flex 重排，虽然标脏会被 LVGL 丢掉，但布局计算是白烧的 CPU。 */
    void * active = (void *)lv_screen_active();

    for (int i = 0; i < S_ncb; i++) {
        if (!S_cbs[i]) continue;
        if (S_cb_scr[i] && active && S_cb_scr[i] != active) continue;
        S_cbs[i]();
    }
}

void ui_set_backlight_cb(ui_backlight_cb_t cb)
{
    S_bl_cb = cb;
}

void ui_set_backlight(int percent)
{
    if (percent < 0)   percent = 0;
    if (percent > 100) percent = 100;
    if (S_bl_cb) S_bl_cb(percent);
}

/* ---------------- 演示时钟：滤芯消耗 ----------------
 * 注意：播放进度不再由这里推进，改由 ui_music 的 200ms 轮询把
 * 真机（或 PC 演示）播放器的进度镜像进来。 */
static void ticker_cb(lv_timer_t * t)
{
    (void)t;
    ui_state_t * st = ui_state();

    /* 新风运行消耗滤芯：约 100 秒掉 1%，便于演示时看到变化 */
    static int acc = 0;
    if (st->fan_on) {
        if (++acc >= 100) {
            acc = 0;
            if (st->filter_left > 0) {
                st->filter_left -= 1;
                ui_state_notify();
            }
        }
    }
}

void ui_state_start_ticker(void)
{
    lv_timer_create(ticker_cb, 1000, NULL);
}
