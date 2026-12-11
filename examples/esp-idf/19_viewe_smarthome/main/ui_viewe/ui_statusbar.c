/**
 * @file ui_statusbar.c
 * @brief 左侧导航栏 + 顶部状态栏（5 页共用）
 *
 * 顶栏布局（与设计稿一致）：
 *   [标题 20px][副标题 13px]                 [☀ 26°C 晴] [WiFi] [18:06][周五 10/30]
 *   左组与右组之间 space-between，组内用固定 gap，杜绝互相叠压。
 *
 * 时钟与 WiFi 图标是"活"的：
 *   ui_statusbar_start_clock() 起一个 1s 定时器，把所有页面顶栏的
 *   时间/日期/WiFi 指示一起刷新（页面重建后重新登记，见 ui_statusbar_reset）。
 */
#include "ui_statusbar.h"
#include "ui_app.h"
#include "ui_common.h"
#include "ui_icons.h"
#include "ui_i18n.h"
#include "ui_net.h"

#include <string.h>

#define SB_MAX 8

typedef struct {
    lv_obj_t * clock;
    lv_obj_t * date;
    lv_obj_t * wifi;
    /* 每个条目记住自己已经写进去的值：分钟没变就不要碰 LVGL。
     * RGB 屏是整帧 VSYNC 交换，一次无谓标脏就要重刷 1.2MB 帧缓冲，
     * 开 Wi-Fi 后 PSRAM 带宽吃紧，这种"每秒 15 次空刷新"必须去掉。 */
    char clk[8];
    char day[24];
    int  online;
    bool inited;
} sb_entry_t;

static sb_entry_t s_sb[SB_MAX];
static int        s_sbn;

/* ---------------- 侧导航 ---------------- */
static void nav_click_cb(lv_event_t * e)
{
    ui_app_goto((ui_page_t)(intptr_t)lv_event_get_user_data(e));
}

static void nav_btn(lv_obj_t * nav, const lv_image_dsc_t * icon_off,
                    const lv_image_dsc_t * icon_on, bool active,
                    lv_coord_t y, ui_page_t page)
{
    lv_obj_t * b = lv_button_create(nav);
    lv_obj_remove_style_all(b);
    lv_obj_set_pos(b, 18, y);
    lv_obj_set_size(b, 52, 52);
    lv_obj_set_style_radius(b, 17, 0);
    lv_obj_set_style_pad_all(b, 0, 0);
    if (active) {
        lv_obj_set_style_bg_color(b, lv_color_white(), 0);
        lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
        lv_obj_set_style_shadow_width(b, SHADOW_W, 0);
        lv_obj_set_style_shadow_color(b, C_SHADOW, 0);
        lv_obj_set_style_shadow_opa(b, SHADOW_OPA, 0);
        lv_obj_set_style_shadow_offset_y(b, SHADOW_OFS_Y, 0);
    } else {
        lv_obj_set_style_bg_opa(b, LV_OPA_TRANSP, 0);
        lv_obj_set_style_bg_color(b, C_SOFT2, LV_STATE_PRESSED);
        lv_obj_set_style_bg_opa(b, LV_OPA_COVER, LV_STATE_PRESSED);
    }

    lv_obj_t * img = lv_image_create(b);
    lv_image_set_src(img, active ? icon_on : icon_off);
    lv_obj_center(img);

    lv_obj_add_event_cb(b, nav_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)page);
}

void ui_nav_build(lv_obj_t * scr, ui_page_t active)
{
    lv_obj_t * nav = lv_obj_create(scr);
    lv_obj_remove_style_all(nav);
    lv_obj_set_pos(nav, 0, 0);
    lv_obj_set_size(nav, UI_NAV_W, UI_SCR_H);
    lv_obj_set_style_bg_color(nav, C_NAV_BG, 0);
    lv_obj_set_style_bg_opa(nav, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(nav, 0, 0);
    /* 右侧 1px 分隔线 */
    lv_obj_set_style_border_width(nav, 1, 0);
    lv_obj_set_style_border_side(nav, LV_BORDER_SIDE_RIGHT, 0);
    lv_obj_set_style_border_color(nav, C_LINE, 0);
    lv_obj_clear_flag(nav, LV_OBJ_FLAG_SCROLLABLE);

    /* logo：橙色渐变圆角方块 + 白色房子 */
    lv_obj_t * logo = lv_obj_create(nav);
    lv_obj_remove_style_all(logo);
    lv_obj_set_pos(logo, 23, 22);
    lv_obj_set_size(logo, 42, 42);
    lv_obj_set_style_radius(logo, 14, 0);
    lv_obj_set_style_bg_color(logo, lv_color_hex(0xF0A45C), 0);
    lv_obj_set_style_bg_opa(logo, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_grad_color(logo, lv_color_hex(0xE07A3F), 0);
    lv_obj_set_style_bg_grad_dir(logo, LV_GRAD_DIR_LINEAR, 0);
    lv_obj_t * lg = lv_image_create(logo);
    lv_image_set_src(lg, &home_white);
    lv_obj_center(lg);

    nav_btn(nav, &home_grey,  &home_orange,  active == UI_PAGE_HOME,     98,  UI_PAGE_HOME);
    nav_btn(nav, &bulb_grey,  &bulb_orange,  active == UI_PAGE_LIGHT,    158, UI_PAGE_LIGHT);
    nav_btn(nav, &leaf_grey,  &leaf_orange,  active == UI_PAGE_AIR,      218, UI_PAGE_AIR);
    nav_btn(nav, &grid_grey,  &grid_orange,  active == UI_PAGE_SCENE,    278, UI_PAGE_SCENE);
    nav_btn(nav, &gear_grey,  &gear_orange,  active == UI_PAGE_SETTINGS, 528, UI_PAGE_SETTINGS);
}

/* ---------------- 顶部状态栏 ---------------- */
lv_obj_t * ui_topbar_build(lv_obj_t * scr, const char * title, const char * sub)
{
    const lv_coord_t bar_w = UI_SCR_W - UI_NAV_W - UI_PAD * 2;   /* 884 */

    lv_obj_t * bar = ui_row(scr, bar_w, UI_GAP);
    lv_obj_set_pos(bar, UI_NAV_W + UI_PAD, 0);
    lv_obj_set_height(bar, UI_TOPBAR_H);
    lv_obj_set_flex_align(bar, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);

    /* 左：标题 + 副标题（同一行，副标题紧跟标题，间距 10）
     * 副标题始终创建（可能为空串），便于后续 ui_topbar_set_sub 动态更新 */
    lv_obj_t * left = ui_row(bar, LV_SIZE_CONTENT, 10);
    ui_label(left, title, FONT_TITLE, C_T1, 0);
    ui_label(left, (sub && sub[0]) ? sub : "", UI_FONT_13, C_T2, 0);

    /* 右：天气 → WiFi → 时钟，组间距 16 */
    lv_obj_t * stat = ui_row(bar, LV_SIZE_CONTENT, 16);

    lv_obj_t * weather = ui_row(stat, LV_SIZE_CONTENT, 7);
    ui_icon_sz(weather, &sun_orange, 20);
    ui_label(weather, tr(S_WEATHER), UI_FONT_13, C_T2, 0);

    lv_obj_t * wifi = ui_icon_sz(stat, &wifi_grey, 20);

    lv_obj_t * clock = ui_row(stat, LV_SIZE_CONTENT, 7);
    lv_obj_t * ct = ui_label(clock, "--:--", UI_FONT_16, C_T1, 0);
    lv_obj_t * cd = ui_label(clock, "", UI_FONT_13, C_T3, 0);

    if (s_sbn < SB_MAX) {
        s_sb[s_sbn].clock = ct;
        s_sb[s_sbn].date  = cd;
        s_sb[s_sbn].wifi  = wifi;
        s_sbn++;
    }
    ui_statusbar_refresh();

    return bar;
}

void ui_topbar_set_sub(lv_obj_t * bar, const char * sub)
{
    if (!bar) return;
    lv_obj_t * left = lv_obj_get_child(bar, 0);
    lv_obj_t * lb   = left ? lv_obj_get_child(left, 1) : NULL;
    if (lb) lv_label_set_text(lb, sub ? sub : "");
}

/* ---------------- 实时时钟 / WiFi 指示 ---------------- */
void ui_statusbar_reset(void)
{
    /* 页面重建后所有 label 都是新对象，缓存必须一起作废 */
    memset(s_sb, 0, sizeof(s_sb));
    s_sbn = 0;
}

void ui_statusbar_refresh(void)
{
    const ui_net_info_t * n = ui_net_info();
    struct tm tm;
    bool has = ui_net_local_time(&tm);

    char clk[8] = "--:--";
    char day[24] = "";
    if (has) {
        lv_snprintf(clk, sizeof(clk), "%02d:%02d", tm.tm_hour, tm.tm_min);
        lv_snprintf(day, sizeof(day), "%s %d/%d", ui_weekday_name(tm.tm_wday),
                    tm.tm_mon + 1, tm.tm_mday);
    }

    const int online = (n->state == UI_NET_CONNECTED) ? 1 : 0;
    for (int i = 0; i < s_sbn; i++) {
        sb_entry_t * e = &s_sb[i];
        if (!lv_obj_is_valid(e->clock)) continue;

        if (!e->inited || strcmp(e->clk, clk) != 0) {
            lv_label_set_text(e->clock, clk);
            lv_snprintf(e->clk, sizeof(e->clk), "%s", clk);
        }
        if (!e->inited || strcmp(e->day, day) != 0) {
            lv_label_set_text(e->date, day);
            lv_snprintf(e->day, sizeof(e->day), "%s", day);
        }
        if (e->wifi && lv_obj_is_valid(e->wifi) &&
            (!e->inited || e->online != online)) {
            /* 已连网：橙色高亮；未连：灰色 */
            lv_obj_set_style_img_recolor(e->wifi,
                online ? C_WARM : C_T3, 0);
            lv_obj_set_style_img_recolor_opa(e->wifi, LV_OPA_COVER, 0);
            e->online = online;
        }
        e->inited = true;
    }
}

static void sb_tick_cb(lv_timer_t * t)
{
    (void)t;
    ui_statusbar_refresh();
}

void ui_statusbar_start_clock(void)
{
    static bool on;
    if (on) return;
    on = true;
    lv_timer_create(sb_tick_cb, 1000, NULL);
}
