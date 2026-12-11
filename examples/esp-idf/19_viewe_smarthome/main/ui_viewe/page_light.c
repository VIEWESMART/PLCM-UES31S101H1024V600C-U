/**
 * @file page_light.c
 * @brief 02 灯光 — 三张灯具实景卡 + 全屋情景光效
 *
 * 交互：
 *  - 每张卡的开关：开/关该灯（照片压暗 + 文案同步）
 *  - 亮度滑条：调整该灯亮度（拖到 0 自动关灯，从 0 拖起来自动开灯）
 *  - 点卡片：打开调色浮层（色相/饱和度/亮度 + 10 个预设色）
 *  - 卡片左下角圆点 = 该灯当前颜色；亮灯时照片叠一层同色氛围光
 *  - 情景光效筹码：5 种全屋氛围，一键套用亮度 + 颜色
 *  - 与首页灯光卡共享同一份状态，两边始终一致
 */
#include "page_light.h"
#include "ui_app.h"
#include "ui_statusbar.h"
#include "ui_common.h"
#include "ui_state.h"
#include "ui_i18n.h"
#include "ui_images.h"
#include "ui_icons.h"
#include "ui_rgb.h"
#include "ui_color_sheet.h"

typedef struct {
    ui_str_t     name;
    int          max_watt;
    const lv_image_dsc_t * photo;
} light_card_t;

static const light_card_t CARDS[UI_LIGHT_COUNT] = {
    {LIGHT_MAIN,   54, &img_light_living},
    {LIGHT_DINING, 40, &img_light_dining},
    {LIGHT_BED,    22, &img_light_bed},
};

typedef struct {
    lv_obj_t * card;
    lv_obj_t * dim;
    lv_obj_t * sub;
    lv_obj_t * sw;
    lv_obj_t * sl;
    lv_obj_t * dot;
    lv_obj_t * lb_left;
    lv_obj_t * lb_right;
} light_ui_t;

static light_ui_t s_ui[UI_LIGHT_COUNT];
static lv_obj_t * s_chips[UI_GLOW_COUNT];
static lv_obj_t * s_topbar;

/* ---------------- 单灯控件回调 ---------------- */
static void light_sw_cb(lv_event_t * e)
{
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    ui_state()->light_on[idx] = lv_obj_has_state(lv_event_get_target_obj(e),
                                                 LV_STATE_CHECKED);
    ui_state_notify();
}

static void light_slider_cb(lv_event_t * e)
{
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    int v = lv_slider_get_value(lv_event_get_target_obj(e));
    ui_state_t * st = ui_state();
    st->light_br[idx] = v;
    if (v == 0)       st->light_on[idx] = false;   /* 拖到 0 = 关灯 */
    else if (!st->light_on[idx]) st->light_on[idx] = true;   /* 拖动即开灯 */

    /* 触摸 10ms 采样 -> VALUE_CHANGED 每秒能来上百次，而这里会触发整页
     * 刷新（6 个标签 + 滑条 + 顶栏）。滑钮本身由 LVGL 原生跟手，
     * 文案晚 50ms 更新看不出来，松手时再补一次终值。 */
    if (lv_event_get_code(e) == LV_EVENT_RELEASED || ui_state_notify_gate(50)) {
        ui_state_notify();
    }
}

/* ---------------- 情景光效 ---------------- */
static void glow_cb(lv_event_t * e)
{
    int mode = (int)(intptr_t)lv_event_get_user_data(e);
    ui_rgb_apply_mood(mode);
    ui_state_notify();
}

/* 点卡片空白处 -> 给这盏灯调色 */
static void card_cb(lv_event_t * e)
{
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    ui_color_sheet_open(idx);
}

/* ---------------- 统一刷新 ---------------- */
static void refresh_light(void)
{
    ui_state_t * st = ui_state();
    int on_cnt = 0;

    for (int i = 0; i < UI_LIGHT_COUNT; i++) {
        bool on = st->light_on[i];
        char sub[24], right[24];

        if (on) {
            on_cnt++;
            lv_snprintf(sub,   sizeof(sub),   tr(LIGHT_ON_PCT), st->light_br[i]);
            lv_snprintf(right, sizeof(right), tr(LIGHT_WATT),
                        (int)(CARDS[i].max_watt * st->light_br[i] / 100));
        }
        else {
            lv_snprintf(sub,   sizeof(sub),   "%s", tr(ST_OFF));
            lv_snprintf(right, sizeof(right), "%s", tr(LIGHT_WATT0));
        }

        lv_label_set_text(s_ui[i].sub, sub);
        lv_label_set_text(s_ui[i].lb_right, right);

        /* 当前灯色：圆点 + 照片上的同色氛围光 */
        uint32_t c = ui_rgb_room_color(i);
        int preset = ui_rgb_room_preset(i);
        lv_obj_set_style_bg_color(s_ui[i].dot,
            on ? lv_color_hex(c) : C_SOFT2, 0);
        lv_label_set_text(s_ui[i].lb_left,
            on ? (preset >= 0 ? ui_color_preset_name(preset) : tr(COLOR_CUSTOM))
               : tr(ST_OFF));

        if (on) {
            lv_obj_set_style_bg_color(s_ui[i].dim, lv_color_hex(c), 0);
            lv_obj_set_style_bg_opa(s_ui[i].dim, LV_OPA_20, 0);
        } else {
            lv_obj_set_style_bg_color(s_ui[i].dim, lv_color_hex(0x30261A), 0);
            lv_obj_set_style_bg_opa(s_ui[i].dim, LV_OPA_60, 0);
        }
        if (on) lv_obj_add_state(s_ui[i].sw, LV_STATE_CHECKED);
        else    lv_obj_clear_state(s_ui[i].sw, LV_STATE_CHECKED);

        if (lv_slider_get_value(s_ui[i].sl) != st->light_br[i]) {
            lv_slider_set_value(s_ui[i].sl, st->light_br[i], LV_ANIM_OFF);
        }
    }

    for (int i = 0; i < UI_GLOW_COUNT; i++) {
        ui_chip_set_active(s_chips[i], i == st->glow);
    }

    char sub[64];
    lv_snprintf(sub, sizeof(sub), tr(LIGHT_SUB_ALL),
                on_cnt, ui_glow_name(st->glow));
    ui_topbar_set_sub(s_topbar, sub);
}

lv_obj_t * page_light_create(void)
{
    lv_obj_t * scr = ui_base_screen();
    ui_nav_build(scr, UI_PAGE_LIGHT);
    char sub0[64];
    lv_snprintf(sub0, sizeof(sub0), tr(LIGHT_SUB_ALL), 2, ui_glow_name(0));
    s_topbar = ui_topbar_build(scr, tr(T_LIGHT), sub0);

    /* 三张灯具卡：x=114 / 413 / 712, w=285, h=368（内容区 249x332） */
    lv_coord_t cx[3] = {114, 413, 712};
    for (int i = 0; i < UI_LIGHT_COUNT; i++) {
        lv_obj_t * card = ui_card(scr, cx[i], 72, 285, 368);
        s_ui[i].card = card;
        lv_obj_add_event_cb(card, card_cb, LV_EVENT_CLICKED,
                            (void *)(intptr_t)i);

        /* 灯具照片（关闭时叠加半透明遮罩） */
        lv_obj_t * photo = ui_photo(card, CARDS[i].photo, 249, 212, 16);
        lv_obj_set_style_margin_bottom(photo, 12, 0);
        s_ui[i].dim = ui_photo_dim(photo, 249, 212);

        /* 名称 + 开关 */
        lv_obj_t * head = ui_row(card, lv_pct(100), 10);
        ui_between(head);
        lv_obj_set_style_margin_bottom(head, 6, 0);
        ui_label(head, tr(CARDS[i].name), UI_FONT_16, C_T1, 0);
        s_ui[i].sw = ui_switch(head, false, light_sw_cb, (void *)(intptr_t)i);

        s_ui[i].sub = ui_label(card, "", UI_FONT_13, C_T2, 0);

        /* 亮度滑条 */
        s_ui[i].sl = ui_slider(card, 0, lv_pct(100), light_slider_cb,
                               (void *)(intptr_t)i);
        /* 松手再刷一次终值：拖动过程被 ui_state_notify_gate 限流，
         * 保证松开手指时标签 / 圆点 / 照片氛围光一定是最终样子。 */
        lv_obj_add_event_cb(s_ui[i].sl, light_slider_cb, LV_EVENT_RELEASED,
                            (void *)(intptr_t)i);
        lv_obj_set_style_margin_top(s_ui[i].sl, 12, 0);

        ui_spacer(card);

        /* 底部：左边是当前灯色圆点 + 颜色名，右边是功率 */
        lv_obj_t * foot = ui_row(card, lv_pct(100), 10);
        ui_between(foot);

        lv_obj_t * lft = ui_row(foot, LV_SIZE_CONTENT, 6);
        s_ui[i].dot = lv_obj_create(lft);
        lv_obj_remove_style_all(s_ui[i].dot);
        lv_obj_set_size(s_ui[i].dot, 11, 11);
        lv_obj_set_style_radius(s_ui[i].dot, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(s_ui[i].dot, C_SOFT2, 0);
        lv_obj_set_style_bg_opa(s_ui[i].dot, LV_OPA_COVER, 0);
        lv_obj_clear_flag(s_ui[i].dot, LV_OBJ_FLAG_CLICKABLE);

        s_ui[i].lb_left  = ui_label(lft, "", UI_FONT_13, C_T2, 0);
        s_ui[i].lb_right = ui_label(foot, "", UI_FONT_13, C_T2, 0);
    }

    /* 全屋情景光效条：x=114 y=454 w=884 h=122（内容区 848x86） */
    lv_obj_t * bar = ui_card(scr, 114, 454, 884, 122);

    lv_obj_t * inner = ui_row(bar, lv_pct(100), 16);
    ui_between(inner);

    lv_obj_t * left = ui_row(inner, LV_SIZE_CONTENT, 14);
    ui_photo(left, &img_glow_bar, 152, 86, 14);
    lv_obj_t * txt = ui_col(left, LV_SIZE_CONTENT, 8);
    ui_label(txt, tr(LIGHT_GLOW_BAR), UI_FONT_16, C_T1, 0);
    ui_label(txt, tr(LIGHT_GLOW_SUB), UI_FONT_13, C_T2, 0);

    lv_obj_t * chips = ui_row(inner, LV_SIZE_CONTENT, 10);
    for (int i = 0; i < UI_GLOW_COUNT; i++) {
        s_chips[i] = ui_chip(chips, ui_glow_name(i), 78, false);
        lv_obj_add_event_cb(s_chips[i], glow_cb, LV_EVENT_CLICKED,
                            (void *)(intptr_t)i);
    }

    ui_state_subscribe_scr(refresh_light, scr);
    refresh_light();
    return scr;
}
