/**
 * @file page_air.c
 * @brief 03 空气质量 — AQI 大卡 / PM2.5 趋势 / 新风系统
 *
 * 交互：新风开关、风速滑条联动并显示预计滤芯可用天数；
 *      滤芯剩余百分比由演示时钟缓慢消耗；照片按开关状态压暗。
 */
#include "page_air.h"
#include "ui_app.h"
#include "ui_statusbar.h"
#include "ui_common.h"
#include "ui_state.h"
#include "ui_i18n.h"
#include "ui_images.h"
#include "ui_icons.h"

/* 名称随语言变化，单位与数值保持一致 */
static const ui_str_t METRIC_NAME[4] = {AIR_M_PM25, AIR_M_CO2, AIR_M_HUM, AIR_M_NOISE};
static const char * METRIC_TXT[4][3] = {
    {"12", "ug/m3", ""},
    {"620", "ppm",  ""},
    {"52", "%",     ""},
    {"34", "dB",    ""},
};

static lv_obj_t * s_head_pill;
static lv_obj_t * s_tips;
static lv_obj_t * s_win_dim;
static lv_obj_t * s_speed_lb;
static lv_obj_t * s_speed_sw;
static lv_obj_t * s_slider;
static lv_obj_t * s_filter_lb;

/* 单个指标格：图标 + 数值 + 单位 + 名称（容器内绝对定位，边界固定） */
static lv_obj_t * metric_cell(lv_obj_t * parent, int idx, lv_coord_t w, lv_coord_t h)
{
    lv_obj_t * cell = lv_obj_create(parent);
    lv_obj_remove_style_all(cell);
    lv_obj_set_size(cell, w, h);
    lv_obj_set_style_radius(cell, 16, 0);
    lv_obj_set_style_bg_color(cell, C_SOFT, 0);
    lv_obj_set_style_bg_opa(cell, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(cell, 0, 0);
    lv_obj_set_style_margin_all(cell, 0, 0);
    lv_obj_clear_flag(cell, LV_OBJ_FLAG_SCROLLABLE);

    const lv_image_dsc_t * ic = (idx == 0) ? &wind_grey :
                                (idx == 1) ? &leaf_grey :
                                (idx == 2) ? &drop_grey : &wave_grey;
    lv_obj_t * im = lv_image_create(cell);
    lv_image_set_src(im, ic);
    lv_obj_align(im, LV_ALIGN_LEFT_MID, 14, 0);

    lv_obj_t * val  = lv_label_create(cell);
    lv_label_set_text(val, METRIC_TXT[idx][0]);
    lv_obj_set_style_text_font(val, UI_FONT_16, 0);
    lv_obj_set_style_text_color(val, C_T1, 0);
    lv_obj_set_pos(val, 56, 14);

    lv_obj_t * unit = lv_label_create(cell);
    lv_label_set_text(unit, METRIC_TXT[idx][1]);
    lv_obj_set_style_text_font(unit, UI_FONT_13, 0);
    lv_obj_set_style_text_color(unit, C_T3, 0);
    lv_obj_set_pos(unit, 56, 38);

    lv_obj_t * desc = lv_label_create(cell);
    lv_label_set_text(desc, tr(METRIC_NAME[idx]));
    lv_obj_set_style_text_font(desc, UI_FONT_13, 0);
    lv_obj_set_style_text_color(desc, C_T2, 0);
    lv_obj_set_pos(desc, 56, 58);
    return cell;
}

/* ---------------- 新风系统交互 ---------------- */
static void fan_sw_cb(lv_event_t * e)
{
    ui_state_t * st = ui_state();
    st->fan_on = lv_obj_has_state(lv_event_get_target_obj(e), LV_STATE_CHECKED);
    if (st->fan_on && st->fan_speed == 0) st->fan_speed = 45;   /* 开时给个默认风速 */
    ui_state_notify();
}

static void fan_slider_cb(lv_event_t * e)
{
    ui_state_t * st = ui_state();
    int v = lv_slider_get_value(lv_event_get_target_obj(e));
    st->fan_speed = v;
    if (v == 0)       st->fan_on = false;
    else if (!st->fan_on) st->fan_on = true;
    ui_state_notify();
}

static void refresh_air(void)
{
    ui_state_t * st = ui_state();
    char buf[48];

    ui_pill_set_text(s_head_pill, st->fan_on ? tr(ST_AUTO) : tr(ST_OFF));

    if (st->fan_on) {
        lv_snprintf(buf, sizeof(buf), tr(AIR_SPEED), st->fan_speed);
        lv_label_set_text(s_speed_lb, buf);
        lv_obj_add_state(s_speed_sw, LV_STATE_CHECKED);
        lv_obj_add_flag(s_win_dim, LV_OBJ_FLAG_HIDDEN);
        lv_label_set_text_fmt(s_tips, tr(AIR_TIPS_ON), st->fan_speed);
    }
    else {
        lv_label_set_text(s_speed_lb, tr(ST_OFF));
        lv_obj_clear_state(s_speed_sw, LV_STATE_CHECKED);
        lv_obj_remove_flag(s_win_dim, LV_OBJ_FLAG_HIDDEN);
        lv_label_set_text(s_tips, tr(AIR_TIPS_OFF));
    }

    if (lv_slider_get_value(s_slider) != st->fan_speed) {
        lv_slider_set_value(s_slider, st->fan_speed, LV_ANIM_OFF);
    }

    /* 风速越高滤芯消耗越快，这里给一个直观的估算 */
    int days = 60 + (100 - st->fan_speed) * 2;
    lv_snprintf(buf, sizeof(buf), tr(AIR_FILTER), st->filter_left, days);
    lv_label_set_text(s_filter_lb, buf);
}

lv_obj_t * page_air_create(void)
{
    lv_obj_t * scr = ui_base_screen();
    ui_nav_build(scr, UI_PAGE_AIR);
    ui_topbar_build(scr, tr(T_AIR), tr(SUB_AIR));

    /* ---------- 左侧 AQI 大卡（内容区 500x468） ---------- */
    lv_obj_t * card = ui_card(scr, 114, 72, 536, 504);
    ui_card_head(card, tr(AIR_TITLE), tr(AIR_LIVE), 2);

    lv_obj_t * hero = ui_photo(card, &img_air_plant, 500, 160, 16);
    lv_obj_set_style_margin_bottom(hero, 12, 0);

    /* AQI 数值 + 提示，同一行左右分列，不再相互叠压 */
    lv_obj_t * aqirow = ui_row(card, lv_pct(100), 16);
    lv_obj_set_style_margin_bottom(aqirow, 12, 0);

    lv_obj_t * lcol = ui_col(aqirow, LV_SIZE_CONTENT, 4);
    lv_obj_t * nrow = ui_row(lcol, LV_SIZE_CONTENT, 6);
    ui_label(nrow, "32", FONT_NUM_L, C_T1, 0);
    ui_label(nrow, "AQI", UI_FONT_13, C_T2, 0);
    ui_label(lcol, tr(AIR_INDEX), UI_FONT_13, C_T2, 0);

    s_tips = ui_label(aqirow, "", UI_FONT_13, C_T2, 300);
    lv_obj_set_style_text_line_space(s_tips, 6, 0);

    /* 2x2 指标格：244 + 12 = 500，行高 84 */
    for (int r = 0; r < 2; r++) {
        lv_obj_t * line = ui_row(card, lv_pct(100), 12);
        lv_obj_set_style_margin_bottom(line, r == 0 ? 12 : 0, 0);
        metric_cell(line, r * 2 + 0, 244, 84);
        metric_cell(line, r * 2 + 1, 244, 84);
    }

    /* ---------- 右上：PM2.5 趋势（内容区 298x214） ---------- */
    lv_obj_t * trend = ui_card(scr, 664, 72, 334, 250);
    ui_card_head(trend, tr(AIR_TREND), tr(AIR_TREND_AVG), 1);

    static const lv_coord_t PM[24] = {
        18, 17, 17, 16, 16, 15, 15, 14, 14, 13, 13, 13,
        14, 14, 13, 13, 12, 12, 13, 13, 14, 14, 14, 14 };

    lv_obj_t * chart = lv_chart_create(trend);
    lv_obj_set_width(chart, lv_pct(100));
    lv_obj_set_height(chart, 150);
    lv_obj_set_style_margin_all(chart, 0, 0);
    lv_chart_set_type(chart, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(chart, 24);
    lv_chart_set_range(chart, LV_CHART_AXIS_PRIMARY_Y, 0, 40);
    lv_obj_set_style_pad_all(chart, 4, 0);
    lv_obj_set_style_border_width(chart, 0, 0);
    lv_obj_set_style_bg_opa(chart, LV_OPA_TRANSP, 0);
    lv_obj_set_style_line_color(chart, C_SOFT2, LV_PART_MAIN);
    lv_chart_set_div_line_count(chart, 2, 0);

    lv_chart_series_t * ser = lv_chart_add_series(chart, C_GREEN, LV_CHART_AXIS_PRIMARY_Y);
    lv_obj_set_style_line_width(chart, 3, LV_PART_ITEMS);
    for (int i = 0; i < 24; i++) lv_chart_set_next_value(chart, ser, PM[i]);
    lv_chart_refresh(chart);

    lv_obj_t * ax = ui_row(trend, lv_pct(100), 0);
    ui_between(ax);
    lv_obj_set_style_margin_top(ax, 6, 0);
    ui_label(ax, "00", UI_FONT_13, C_T3, 0);
    ui_label(ax, "06", UI_FONT_13, C_T3, 0);
    ui_label(ax, "12", UI_FONT_13, C_T3, 0);
    ui_label(ax, "18", UI_FONT_13, C_T3, 0);
    ui_label(ax, tr(HOME_NOW), UI_FONT_13, C_T3, 0);

    /* ---------- 右下：新风系统（内容区 298x204） ---------- */
    lv_obj_t * fan = ui_card(scr, 664, 336, 334, 240);
    s_head_pill = ui_head_pill(ui_card_head(fan, tr(AIR_FAN), tr(ST_AUTO), 1));

    lv_obj_t * shot = ui_photo(fan, &img_air_window, 298, 88, 16);
    lv_obj_set_style_margin_bottom(shot, 10, 0);
    s_win_dim = ui_photo_dim(shot, 298, 88);

    /* 风速 + 电源开关，同一行不重叠 */
    lv_obj_t * flt = ui_row(fan, lv_pct(100), 10);
    ui_between(flt);
    lv_obj_set_style_margin_bottom(flt, 8, 0);
    s_speed_lb = ui_label(flt, "", UI_FONT_16, C_T1, 0);
    s_speed_sw = ui_switch(flt, false, fan_sw_cb, NULL);

    s_slider = ui_slider(fan, 0, lv_pct(100), fan_slider_cb, NULL);
    lv_obj_set_style_margin_bottom(s_slider, 10, 0);

    s_filter_lb = ui_label(fan, "", UI_FONT_13, C_T2, lv_pct(100));

    ui_state_subscribe_scr(refresh_air, scr);
    refresh_air();
    return scr;
}
