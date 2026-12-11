/**
 * @file page_settings.c
 * @brief 05 设置 — 菜单（含语言切换）+ 显示 / 网络 / 关于设备
 *
 * 交互：
 *  - 左侧菜单：点击切换选中项，高亮并把对应的右侧卡片描边提示
 *  - 菜单第 6 项「语言 / Language」对应菜单下方的语言卡，
 *    卡内「中文 / English」互斥选择，切换后整个界面重建为新语言
 *  - 显示卡：屏幕亮度滑条会真实调节背光（main 里注册了 BSP 回调），
 *            并同步预览图亮度；自动熄屏 / 主题筹码互斥切换
 */
#include "page_settings.h"
#include "ui_app.h"
#include "ui_statusbar.h"
#include "ui_common.h"
#include "ui_state.h"
#include "ui_i18n.h"
#include "ui_images.h"
#include "ui_icons.h"
#include "ui_wifi_panel.h"
#include "ui_net.h"

#include <string.h>

typedef struct {
    ui_str_t name;
    const lv_image_dsc_t * icon;
} menu_item_t;

static const menu_item_t MENU[6] = {
    {MENU_DISPLAY, &sun_orange},
    {MENU_NETWORK, &wifi_d},
    {MENU_SOUND,   &wave_d},
    {MENU_ROOMS,   &home_grey},
    {MENU_DEVICE,  &power_d},
    {MENU_LANG,    &globe_grey},
};
#define MENU_COUNT 6

static const ui_str_t THEME_CHIPS[3] = {CHIP_THEME0, CHIP_THEME1, CHIP_THEME2};

/* 主题筹码宽度按语言给：英文文案更短，收紧一点避免留白过大 */
static const lv_coord_t THEME_W[2][3] = {
    {112, 88, 88},
    { 80, 80, 80},
};

/* 自动熄屏筹码：只有「常亮」需要翻译 */
static const char * off_chip_txt(int i)
{
    if (i == 0) return "30s";
    if (i == 1) return "60s";
    return tr(CHIP_ALWAYS);
}

/* 菜单项 -> 对应卡片（没有卡片的项为 NULL） */
static lv_obj_t * s_menu_btn[MENU_COUNT];
static lv_obj_t * s_menu_lb[MENU_COUNT];
static lv_obj_t * s_cards[4];              /* 0 显示 / 1 网络 / 2 关于 / 3 语言 */
static const int  s_menu_card[MENU_COUNT] = {0, 1, -1, -1, 2, 3};

static lv_obj_t * s_bright_lb;
static lv_obj_t * s_bright_sl;
static lv_obj_t * s_prev_dim;
static lv_obj_t * s_off_chips[3];
static lv_obj_t * s_theme_chips[3];
static lv_obj_t * s_lang_row[2];
static lv_obj_t * s_lang_tick[2];
static lv_obj_t * s_lang_pill;
static lv_obj_t * s_topbar;
/* 网络卡实时字段 */
static lv_obj_t * s_net_pill;
static lv_obj_t * s_net_ssid;
static lv_obj_t * s_net_ip;
static lv_obj_t * s_net_time;
static lv_obj_t * s_net_tz;

static void refresh_settings(void);

/* 键值行：左灰右深，两端对齐；返回右侧值 label 便于实时刷新 */
static lv_obj_t * kv_row(lv_obj_t * parent, const char * key, const char * val,
                         lv_coord_t w)
{
    lv_obj_t * row = ui_row(parent, w, 10);
    ui_between(row);
    ui_label(row, key, UI_FONT_13, C_T2, 0);
    return ui_label(row, val, UI_FONT_13, C_T1, 0);
}

/* ---------------- 菜单 ---------------- */
static void menu_cb(lv_event_t * e)
{
    ui_state()->menu = (int)(intptr_t)lv_event_get_user_data(e);
    ui_state_notify();
}

/* ---------------- 语言切换 ---------------- */
static void lang_cb(lv_event_t * e)
{
    int lang = (int)(intptr_t)lv_event_get_user_data(e);
    ui_state_t * st = ui_state();
    if (st->lang == lang) return;

    st->lang = lang;
    st->menu = MENU_COUNT - 1;      /* 切完仍停在「语言」项 */
    ui_app_rebuild();               /* 延后一拍重建全部页面（不能在自身事件里删自己） */
}

/* ---------------- 显示设置 ---------------- */
static void bright_cb(lv_event_t * e)
{
    ui_state_t * st = ui_state();
    st->scr_bright = lv_slider_get_value(lv_event_get_target_obj(e));
    ui_set_backlight(st->scr_bright);      /* 真实调节背光（BSP 回调） */
    ui_state_notify();
}

static void off_chip_cb(lv_event_t * e)
{
    ui_state()->scr_off = (int)(intptr_t)lv_event_get_user_data(e);
    ui_state_notify();
}

static void theme_chip_cb(lv_event_t * e)
{
    ui_state()->theme = (int)(intptr_t)lv_event_get_user_data(e);
    ui_state_notify();
}

/* 每秒刷新：只在本页仍有效时执行，页面被语言切换重建后自动退出。
 *
 * 这里额外做「状态签名」判断：refresh_settings() 里有几十处 style/label
 * 写入，哪怕值没变也会把 LVGL 对象标脏；而本屏是整帧 VSYNC 交换，
 * 一次标脏就要重刷 1.2MB 帧缓冲。Wi-Fi 开启后 PSRAM 带宽吃紧，
 * 静止页面必须完全不碰 LVGL，否则就是持续的撕裂/漂屏来源。 */
static void settings_tick_cb(lv_timer_t * t)
{
    lv_obj_t * scr = (lv_obj_t *)lv_timer_get_user_data(t);
    if (!lv_obj_is_valid(scr)) {
        lv_timer_delete(t);
        return;
    }
    ui_net_poll();

    const ui_net_info_t * n = ui_net_info();
    const ui_state_t * st = ui_state();
    struct tm tm;
    int minute = ui_net_local_time(&tm) ? (tm.tm_hour * 60 + tm.tm_min) : -1;

    static bool s_init;
    static int  s_min, s_state, s_tz, s_menu, s_lang, s_bright, s_off, s_theme;
    static bool s_synced;
    static char s_ssid[UI_NET_SSID_LEN];

    bool same = s_init
        && minute == s_min && n->state == s_state && n->tz == s_tz
        && n->time_synced == s_synced && st->menu == s_menu
        && st->lang == s_lang && st->scr_bright == s_bright
        && st->scr_off == s_off && st->theme == s_theme
        && strcmp(n->ssid, s_ssid) == 0;

    if (same) return;

    s_init = true;
    s_min = minute;  s_state = n->state;  s_tz = n->tz;
    s_synced = n->time_synced;
    s_menu = st->menu;  s_lang = st->lang;  s_bright = st->scr_bright;
    s_off = st->scr_off;  s_theme = st->theme;
    lv_snprintf(s_ssid, sizeof(s_ssid), "%s", n->ssid);

    refresh_settings();
}

static void net_card_cb(lv_event_t * e)
{
    (void)e;
    ui_wifi_panel_open();
}

static void refresh_settings(void)
{
    ui_state_t * st = ui_state();
    char buf[40];

    /* 菜单选中态 + 对应卡片描边 */
    for (int i = 0; i < 4; i++) {
        lv_obj_set_style_border_width(s_cards[i], 0, 0);
    }
    for (int i = 0; i < MENU_COUNT; i++) {
        bool sel = (st->menu == i);
        lv_obj_set_style_bg_color(s_menu_btn[i], sel ? C_WARM_LIGHT : C_CARD, 0);
        lv_obj_set_style_bg_opa(s_menu_btn[i], LV_OPA_COVER, 0);
        lv_obj_set_style_text_color(s_menu_lb[i], sel ? C_WARM : C_T2, 0);
        int c = s_menu_card[i];
        if (c >= 0) {
            lv_obj_set_style_border_width(s_cards[c], sel ? 2 : 0, 0);
            lv_obj_set_style_border_color(s_cards[c], C_WARM, 0);
            lv_obj_set_style_border_opa(s_cards[c], LV_OPA_COVER, 0);
        }
    }
    lv_snprintf(buf, sizeof(buf), "%s · %s", tr(SET_BRAND), tr(MENU[st->menu].name));
    ui_topbar_set_sub(s_topbar, buf);

    /* 亮度：文案 + 预览图同步变暗，让效果一眼可见 */
    lv_snprintf(buf, sizeof(buf), tr(SET_BRIGHT), st->scr_bright);
    lv_label_set_text(s_bright_lb, buf);
    if (lv_slider_get_value(s_bright_sl) != st->scr_bright) {
        lv_slider_set_value(s_bright_sl, st->scr_bright, LV_ANIM_OFF);
    }
    lv_obj_set_style_bg_opa(s_prev_dim, (lv_opa_t)((100 - st->scr_bright) * 190 / 100), 0);

    for (int i = 0; i < 3; i++) {
        ui_chip_set_active(s_off_chips[i],   i == st->scr_off);
        ui_chip_set_active(s_theme_chips[i], i == st->theme);
    }

    /* 语言互斥选中 + 卡头 pill 显示当前语言 */
    for (int i = 0; i < 2; i++) {
        bool sel = (i == st->lang);
        lv_obj_set_style_bg_color(s_lang_row[i], sel ? C_WARM_LIGHT : C_SOFT, 0);
        lv_obj_t * lb = lv_obj_get_child(s_lang_row[i], 0);
        if (lb) lv_obj_set_style_text_color(lb, sel ? C_WARM : C_T2, 0);
        if (sel) lv_obj_remove_flag(s_lang_tick[i], LV_OBJ_FLAG_HIDDEN);
        else     lv_obj_add_flag(s_lang_tick[i], LV_OBJ_FLAG_HIDDEN);
    }
    ui_pill_set_text(s_lang_pill, ui_lang_name(st->lang));

    /* ---------- 网络卡：实时状态 ---------- */
    const ui_net_info_t * n = ui_net_info();
    bool online = (n->state == UI_NET_CONNECTED);
    if (s_net_pill) {
        ui_pill_set_text(s_net_pill, ui_net_status_text());
        lv_obj_t * plb = lv_obj_get_child(s_net_pill, 0);
        lv_color_t bg = online ? C_GREEN_LIGHT :
                        (n->state == UI_NET_FAILED ? C_WARM_LIGHT : C_SOFT2);
        lv_color_t fg = online ? C_GREEN :
                        (n->state == UI_NET_FAILED ? C_WARM : C_T2);
        lv_obj_set_style_bg_color(s_net_pill, bg, 0);
        if (plb) lv_obj_set_style_text_color(plb, fg, 0);
    }
    if (s_net_ssid) {
        lv_label_set_text(s_net_ssid, online && n->ssid[0] ? n->ssid
                                        : tr(WIFI_NO_SAVED));
    }
    if (s_net_ip) {
        lv_label_set_text(s_net_ip, (online && n->ip[0]) ? n->ip : "--");
    }
    if (s_net_time) {
        struct tm tm;
        if (ui_net_local_time(&tm)) {
            char tb[40];
            lv_snprintf(tb, sizeof(tb), "%02d:%02d · %s %d/%d",
                        tm.tm_hour, tm.tm_min, ui_weekday_name(tm.tm_wday),
                        tm.tm_mon + 1, tm.tm_mday);
            lv_label_set_text(s_net_time, tb);
        } else {
            lv_label_set_text(s_net_time, "--:--");
        }
    }
    if (s_net_tz) {
        lv_label_set_text(s_net_tz, ui_tz_name(st->tz));
    }
}

/* ---------- 语言卡：中文 / English ---------- */
static void build_lang_card(lv_obj_t * scr)
{
    lv_obj_t * card = ui_card(scr, 114, 420, 240, 152);   /* 内容区 204x116 */
    s_cards[3] = card;
    s_lang_pill = ui_head_pill(ui_card_head(card, tr(LANG_TITLE),
                                            ui_lang_name(ui_state()->lang), 0));

    for (int i = 0; i < 2; i++) {
        lv_obj_t * b = lv_button_create(card);
        lv_obj_remove_style_all(b);
        lv_obj_set_size(b, lv_pct(100), 38);
        lv_obj_set_style_radius(b, 12, 0);
        lv_obj_set_style_pad_all(b, 0, 0);
        lv_obj_set_style_bg_color(b, C_SOFT, 0);
        lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
        if (i == 0) lv_obj_set_style_margin_bottom(b, 8, 0);
        lv_obj_add_event_cb(b, lang_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);

        lv_obj_t * lb = lv_label_create(b);
        lv_label_set_text(lb, ui_lang_name(i));
        lv_obj_set_style_text_font(lb, UI_FONT_13, 0);
        lv_obj_set_style_text_color(lb, C_T2, 0);
        lv_obj_align(lb, LV_ALIGN_LEFT_MID, 12, 0);

        lv_obj_t * tick = lv_image_create(b);
        lv_image_set_src(tick, &check_white);
        ui_img_colorize(tick, C_WARM, LV_OPA_COVER);
        lv_obj_align(tick, LV_ALIGN_RIGHT_MID, -12, 0);
        lv_obj_add_flag(tick, LV_OBJ_FLAG_HIDDEN);

        s_lang_row[i]  = b;
        s_lang_tick[i] = tick;
    }
}

lv_obj_t * page_settings_create(void)
{
    lv_obj_t * scr = ui_base_screen();
    ui_nav_build(scr, UI_PAGE_SETTINGS);
    s_topbar = ui_topbar_build(scr, tr(T_SETTINGS), tr(SET_BRAND));

    /* ---------- 左侧菜单（6 项，间距 56） ---------- */
    for (int i = 0; i < MENU_COUNT; i++) {
        lv_obj_t * item = lv_button_create(scr);
        lv_obj_remove_style_all(item);
        lv_obj_set_pos(item, 114, 72 + i * 56);
        lv_obj_set_size(item, 240, 52);
        lv_obj_set_style_radius(item, 16, 0);
        lv_obj_set_style_pad_all(item, 0, 0);
        lv_obj_set_style_shadow_width(item, SHADOW_W, 0);
        lv_obj_set_style_shadow_color(item, C_SHADOW, 0);
        lv_obj_set_style_shadow_opa(item, SHADOW_OPA, 0);
        lv_obj_set_style_shadow_offset_y(item, SHADOW_OFS_Y, 0);
        lv_obj_add_event_cb(item, menu_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        s_menu_btn[i] = item;

        lv_obj_t * ic = lv_image_create(item);
        lv_image_set_src(ic, MENU[i].icon);
        lv_obj_align(ic, LV_ALIGN_LEFT_MID, 14, 0);

        s_menu_lb[i] = lv_label_create(item);
        lv_label_set_text(s_menu_lb[i], tr(MENU[i].name));
        lv_obj_set_style_text_font(s_menu_lb[i], UI_FONT_13, 0);
        lv_obj_align(s_menu_lb[i], LV_ALIGN_LEFT_MID, 44, 0);

        lv_obj_t * ch = lv_image_create(item);
        lv_image_set_src(ch, &chev_grey);
        lv_obj_align(ch, LV_ALIGN_RIGHT_MID, -14, 0);
    }

    /* ---------- 语言卡（菜单列下方，与「语言」菜单项联动） ---------- */
    build_lang_card(scr);

    /* ---------- 显示卡（内容区 594x214）：左设置 + 右预览图 ---------- */
    lv_obj_t * disp = ui_card(scr, 368, 72, 630, 250);
    s_cards[0] = disp;
    ui_card_head(disp, tr(MENU_DISPLAY), tr(SET_SCREEN_SUB), 1);
    lv_obj_t * dbody = ui_row(disp, lv_pct(100), 16);

    lv_obj_t * left = ui_col(dbody, 338, 8);
    s_bright_lb = ui_label(left, "", UI_FONT_13, C_T1, 0);
    s_bright_sl = ui_slider(left, 0, lv_pct(100), bright_cb, NULL);

    ui_label(left, tr(SET_AUTOSLEEP), UI_FONT_13, C_T1, 0);
    lv_obj_t * offs = ui_row(left, LV_SIZE_CONTENT, 10);
    for (int i = 0; i < 3; i++) {
        s_off_chips[i] = ui_chip(offs, off_chip_txt(i), 58, false);
        lv_obj_add_event_cb(s_off_chips[i], off_chip_cb, LV_EVENT_CLICKED,
                            (void *)(intptr_t)i);
    }

    ui_label(left, tr(SET_THEME), UI_FONT_13, C_T1, 0);
    lv_obj_t * themes = ui_row(left, LV_SIZE_CONTENT, 10);
    int li = (ui_state()->lang == UI_LANG_EN) ? UI_LANG_EN : UI_LANG_ZH;
    for (int i = 0; i < 3; i++) {
        s_theme_chips[i] = ui_chip(themes, tr(THEME_CHIPS[i]), THEME_W[li][i], false);
        lv_obj_add_event_cb(s_theme_chips[i], theme_chip_cb, LV_EVENT_CLICKED,
                            (void *)(intptr_t)i);
    }

    lv_obj_t * prev = ui_photo(dbody, &img_set_preview, 240, 170, 16);
    s_prev_dim = lv_obj_create(prev);
    lv_obj_remove_style_all(s_prev_dim);
    lv_obj_set_size(s_prev_dim, 240, 170);
    lv_obj_set_style_bg_color(s_prev_dim, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s_prev_dim, LV_OPA_TRANSP, 0);

    /* ---------- 网络卡（内容区 274x204）：实时状态，整卡可点 ---------- */
    lv_obj_t * net = ui_card(scr, 368, 336, 310, 240);
    s_cards[1] = net;
    lv_obj_add_event_cb(net, net_card_cb, LV_EVENT_CLICKED, NULL);
    s_net_pill = ui_head_pill(ui_card_head(net, tr(MENU_NETWORK),
                                            ui_net_status_text(), 1));

    lv_obj_t * ssid = ui_row(net, lv_pct(100), 7);
    lv_obj_set_style_margin_bottom(ssid, 6, 0);
    ui_icon_sz(ssid, &wifi_d, 16);
    s_net_ssid = ui_label_line(ssid, "", UI_FONT_16, C_T1, 200);

    s_net_ip   = kv_row(net, tr(NET_IP_KEY), "--", lv_pct(100));
    s_net_time = kv_row(net, tr(TIME_SYNC), "--:--", lv_pct(100));
    s_net_tz   = kv_row(net, tr(TIME_TZ), "", lv_pct(100));

    ui_spacer(net);

    /* 底部按钮：打开 Wi-Fi 与时间面板 */
    lv_obj_t * manage = lv_button_create(net);
    lv_obj_remove_style_all(manage);
    lv_obj_set_size(manage, lv_pct(100), 36);
    lv_obj_set_style_radius(manage, 18, 0);
    lv_obj_set_style_bg_color(manage, C_WARM_LIGHT, 0);
    lv_obj_set_style_bg_opa(manage, LV_OPA_COVER, 0);
    lv_obj_add_event_cb(manage, net_card_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t * mlb = lv_label_create(manage);
    lv_label_set_text(mlb, tr(NET_MANAGE));
    lv_obj_set_style_text_font(mlb, UI_FONT_13, 0);
    lv_obj_set_style_text_color(mlb, C_WARM, 0);
    lv_obj_center(mlb);

    /* ---------- 关于设备卡（内容区 270x204） ---------- */
    lv_obj_t * about = ui_card(scr, 692, 336, 306, 240);
    s_cards[2] = about;
    ui_card_head(about, tr(SET_ABOUT), tr(SET_ABOUT_ONLINE), 2);

    lv_obj_t * ashop = ui_photo(about, &img_set_about, 270, 84, 14);
    lv_obj_set_style_margin_bottom(ashop, 8, 0);

    kv_row(about, tr(ABOUT_MODEL), "VIEWE Hub 10.1", lv_pct(100));
    kv_row(about, tr(ABOUT_FW), "v2.4.1", lv_pct(100));

    ui_state_subscribe_scr(refresh_settings, scr);
    refresh_settings();

    /* 网络卡上的时间要自己走：1s 刷一次整卡（页面很轻，代价可忽略） */
    lv_timer_create(settings_tick_cb, 1000, scr);

    return scr;
}
