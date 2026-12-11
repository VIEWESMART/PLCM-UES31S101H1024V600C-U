/**
 * @file ui_color_sheet.c
 * @brief 单灯调色浮层
 *
 * 左：当前颜色大圆（带同色光晕）+ 名称 / 十六进制
 * 中：色相彩虹条（可点可拖）+ 饱和度 + 亮度
 * 右：10 个预设色（暖白 / 中性 / 冷白 / 珊瑚 / 玫瑰 / 琥珀 / 森林 / 湖蓝 / 靛蓝 / 紫罗兰）
 * 所有改动即时生效，板载 RGB 灯同步渐变（真机）。
 */
#include "ui_color_sheet.h"
#include "ui_common.h"
#include "ui_modal.h"
#include "ui_rgb.h"
#include "ui_state.h"
#include "ui_i18n.h"

#include <stdio.h>

#define HUE_BAR_W 300
#define HUE_SEG   20

static const ui_str_t ROOM_NAME[UI_LIGHT_COUNT] = {
    LIGHT_MAIN, LIGHT_DINING, LIGHT_BED,
};

static lv_obj_t * s_sheet;
static int        s_room;

static lv_obj_t * s_prev;        /* 大圆预览 */
static lv_obj_t * s_name;        /* 颜色名 */
static lv_obj_t * s_hex;
static lv_obj_t * s_mark;        /* 色相条指示环 */
static lv_obj_t * s_sat_lb;
static lv_obj_t * s_br_lb;
static lv_obj_t * s_sat_sl;
static lv_obj_t * s_br_sl;
static lv_obj_t * s_swatch[UI_COLOR_PRESET_COUNT];

/* ---------------- 刷新 ---------------- */
static void sheet_refresh(void)
{
    ui_state_t * st = ui_state();
    uint32_t c = ui_rgb_hsv_to_rgb(st->light_hue[s_room], st->light_sat[s_room],
                                   100);
    lv_color_t col = lv_color_hex(c);

    lv_obj_set_style_bg_color(s_prev, col, 0);
    lv_obj_set_style_shadow_color(s_prev, col, 0);

    int preset = ui_rgb_room_preset(s_room);
    lv_label_set_text(s_name, preset >= 0 ? ui_color_preset_name(preset)
                                          : tr(COLOR_CUSTOM));
    lv_label_set_text_fmt(s_hex, "#%02X%02X%02X · %d° / %d%%",
                          (unsigned)((c >> 16) & 0xFF),
                          (unsigned)((c >> 8) & 0xFF),
                          (unsigned)(c & 0xFF),
                          st->light_hue[s_room], st->light_sat[s_room]);

    char buf[32];
    lv_snprintf(buf, sizeof(buf), "%d%%", st->light_sat[s_room]);
    lv_label_set_text(s_sat_lb, buf);
    lv_snprintf(buf, sizeof(buf), "%d%%", st->light_br[s_room]);
    lv_label_set_text(s_br_lb, buf);

    if (lv_slider_get_value(s_sat_sl) != st->light_sat[s_room]) {
        lv_slider_set_value(s_sat_sl, st->light_sat[s_room], LV_ANIM_OFF);
    }
    if (lv_slider_get_value(s_br_sl) != st->light_br[s_room]) {
        lv_slider_set_value(s_br_sl, st->light_br[s_room], LV_ANIM_OFF);
    }

    lv_coord_t x = (lv_coord_t)((long)st->light_hue[s_room] * HUE_BAR_W / 360);
    if (x > HUE_BAR_W - 26) x = HUE_BAR_W - 26;
    lv_obj_set_pos(s_mark, x, 0);

    for (int i = 0; i < UI_COLOR_PRESET_COUNT; i++) {
        lv_obj_set_style_border_width(s_swatch[i], i == preset ? 3 : 0, 0);
        lv_obj_set_style_border_color(s_swatch[i], C_WARM, 0);
        lv_obj_set_style_border_opa(s_swatch[i], LV_OPA_COVER, 0);
    }
}

/* ---------------- 交互 ---------------- */
static void hue_pick(lv_event_t * e)
{
    /* 松手：只做一次收尾刷新，不再读触点（此时 indev 可能已释放） */
    if (lv_event_get_code(e) == LV_EVENT_RELEASED) {
        ui_state_notify();
        return;
    }

    lv_obj_t * wrap = lv_event_get_current_target_obj(e);
    lv_point_t p;
    lv_indev_t * indev = lv_indev_active();
    if (!indev) return;
    lv_indev_get_point(indev, &p);

    lv_area_t a;
    lv_obj_get_coords(wrap, &a);
    int rel = p.x - a.x1;
    if (rel < 0) rel = 0;
    if (rel > HUE_BAR_W) rel = HUE_BAR_W;

    ui_state_t * st = ui_state();
    int hue = (int)((long)rel * 360 / HUE_BAR_W);
    if (hue >= 360) hue = 359;
    st->light_hue[s_room] = hue;
    /* 纯黑/纯白都由饱和度控制，色相单独调时不改饱和度 */
    ui_rgb_room_set(s_room, hue, st->light_sat[s_room]);
    /* 浮层自身的预览色 / 色标必须跟手（sheet_refresh 只动本浮层几个对象）；
     * 底下那张灯光页有 3 张卡 + 3 张照片要重画，PRESSING 期间按 50ms 限流。 */
    if (ui_state_notify_gate(50)) {
        ui_state_notify();
    }
    sheet_refresh();
}

static void sat_cb(lv_event_t * e)
{
    ui_state_t * st = ui_state();
    st->light_sat[s_room] = lv_slider_get_value(lv_event_get_target_obj(e));
    ui_rgb_room_set(s_room, st->light_hue[s_room], st->light_sat[s_room]);
    if (lv_event_get_code(e) == LV_EVENT_RELEASED || ui_state_notify_gate(50)) {
        ui_state_notify();
    }
    sheet_refresh();
}

static void br_cb(lv_event_t * e)
{
    ui_state_t * st = ui_state();
    int v = lv_slider_get_value(lv_event_get_target_obj(e));
    st->light_br[s_room] = v;
    if (v == 0)      st->light_on[s_room] = false;
    else             st->light_on[s_room] = true;
    if (lv_event_get_code(e) == LV_EVENT_RELEASED || ui_state_notify_gate(50)) {
        ui_state_notify();
    }
    sheet_refresh();
}

static void preset_cb(lv_event_t * e)
{
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    ui_rgb_room_set_preset(s_room, idx);
    ui_state_notify();
    sheet_refresh();
}

static void close_cb(lv_event_t * e)
{
    (void)e;
    ui_modal_close(s_sheet);
    s_sheet = NULL;
}

/* 浮层可能被遮罩的 backdrop_cb 连带删除（点遮罩关闭），此时 close_cb 不会跑。
 * 挂 LV_EVENT_DELETE 清空 s_sheet，避免悬空句柄：
 *   - 不清 -> ui_color_sheet_open 的 if (s_sheet) return 让浮层永远打不开；
 *   - 再点 X/完成 -> ui_modal_close 对已释放对象 get_parent + delete，
 *     use-after-free。与 ui_wifi_panel 的 panel_deleted_cb 同一套路。 */
static void sheet_deleted_cb(lv_event_t * e)
{
    (void)e;
    s_sheet = NULL;
}

/* ---------------- 构建 ---------------- */
static lv_obj_t * hue_bar(lv_obj_t * parent)
{
    lv_obj_t * wrap = lv_obj_create(parent);
    lv_obj_remove_style_all(wrap);
    lv_obj_set_size(wrap, HUE_BAR_W, 26);
    lv_obj_clear_flag(wrap, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(wrap, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(wrap, hue_pick, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(wrap, hue_pick, LV_EVENT_PRESSING, NULL);
    lv_obj_add_event_cb(wrap, hue_pick, LV_EVENT_RELEASED, NULL);   /* 收尾一次全量刷新 */

    lv_obj_t * bar = lv_obj_create(wrap);
    lv_obj_remove_style_all(bar);
    lv_obj_set_pos(bar, 0, 2);
    lv_obj_set_size(bar, HUE_BAR_W, 22);
    lv_obj_set_style_radius(bar, 11, 0);
    lv_obj_set_style_clip_corner(bar, true, 0);
    lv_obj_clear_flag(bar, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(bar, LV_OBJ_FLAG_CLICKABLE);

    for (int i = 0; i < HUE_SEG; i++) {
        lv_obj_t * seg = lv_obj_create(bar);
        lv_obj_remove_style_all(seg);
        lv_obj_set_size(seg, HUE_BAR_W / HUE_SEG + 1, 22);
        lv_obj_set_pos(seg, i * (HUE_BAR_W / HUE_SEG), 0);
        lv_obj_set_style_bg_color(seg,
            lv_color_hex(ui_rgb_hsv_to_rgb(i * 360 / HUE_SEG, 85, 100)), 0);
        lv_obj_set_style_bg_opa(seg, LV_OPA_COVER, 0);
        lv_obj_clear_flag(seg, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_clear_flag(seg, LV_OBJ_FLAG_CLICKABLE);
    }

    lv_obj_t * mark = lv_obj_create(wrap);
    lv_obj_remove_style_all(mark);
    lv_obj_set_size(mark, 26, 26);
    lv_obj_set_style_radius(mark, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(mark, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(mark, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(mark, 3, 0);
    lv_obj_set_style_border_color(mark, lv_color_white(), 0);
    lv_obj_set_style_shadow_width(mark, 8, 0);
    lv_obj_set_style_shadow_color(mark, lv_color_black(), 0);
    lv_obj_set_style_shadow_opa(mark, LV_OPA_30, 0);
    lv_obj_clear_flag(mark, LV_OBJ_FLAG_CLICKABLE);
    s_mark = mark;

    return wrap;
}

void ui_color_sheet_open(int room)
{
    if (room < 0 || room >= UI_LIGHT_COUNT) return;
    if (s_sheet) return;
    s_room = room;

    lv_obj_t * sheet = ui_modal_open(880, 500, false);
    s_sheet = sheet;
    lv_obj_add_event_cb(sheet, sheet_deleted_cb, LV_EVENT_DELETE, NULL);
    /* 内容自上而下：标题 / 三列主体 / 底部按钮 */
    lv_obj_set_flex_flow(sheet, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_gap(sheet, 10, 0);

    /* ---------- 标题 ---------- */
    lv_obj_t * head = ui_row(sheet, lv_pct(100), 12);
    lv_obj_set_style_margin_bottom(head, 10, 0);
    ui_between(head);

    lv_obj_t * lg = ui_row(head, LV_SIZE_CONTENT, 10);
    ui_label(lg, tr(COLOR_TITLE), UI_FONT_20, C_T1, 0);
    ui_label(lg, tr(ROOM_NAME[room]), UI_FONT_13, C_T2, 0);

    lv_obj_t * close = lv_button_create(head);
    lv_obj_remove_style_all(close);
    lv_obj_set_size(close, 38, 38);
    lv_obj_set_style_radius(close, 12, 0);
    lv_obj_set_style_bg_color(close, C_SOFT, 0);
    lv_obj_set_style_bg_opa(close, LV_OPA_COVER, 0);
    lv_obj_add_event_cb(close, close_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t * xlb = lv_label_create(close);
    lv_label_set_text(xlb, "X");
    lv_obj_set_style_text_font(xlb, UI_FONT_16, 0);
    lv_obj_set_style_text_color(xlb, C_T2, 0);
    lv_obj_center(xlb);

    /* ---------- 主体三列 ---------- */
    lv_obj_t * body = ui_row(sheet, lv_pct(100), 24);
    lv_obj_set_height(body, 338);
    lv_obj_set_flex_align(body, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START,
                          LV_FLEX_ALIGN_START);

    /* 左：大圆预览 */
    lv_obj_t * left = ui_col(body, 210, 8);
    lv_obj_t * pw = lv_obj_create(left);
    lv_obj_remove_style_all(pw);
    lv_obj_set_size(pw, 210, 190);
    lv_obj_clear_flag(pw, LV_OBJ_FLAG_SCROLLABLE);

    s_prev = lv_obj_create(pw);
    lv_obj_remove_style_all(s_prev);
    lv_obj_set_size(s_prev, 158, 158);
    lv_obj_set_style_radius(s_prev, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(s_prev, LV_OPA_COVER, 0);
    lv_obj_set_style_shadow_width(s_prev, 34, 0);
    lv_obj_set_style_shadow_opa(s_prev, LV_OPA_40, 0);
    lv_obj_center(s_prev);

    s_name = ui_label(left, "", UI_FONT_16, C_T1, lv_pct(100));
    lv_obj_set_style_text_align(s_name, LV_TEXT_ALIGN_CENTER, 0);
    s_hex = ui_label(left, "", UI_FONT_13, C_T3, lv_pct(100));
    lv_obj_set_style_text_align(s_hex, LV_TEXT_ALIGN_CENTER, 0);

    /* 中：色相 / 饱和度 / 亮度 */
    lv_obj_t * mid = ui_col(body, 316, 6);

    lv_obj_t * hrow = ui_row(mid, lv_pct(100), 8);
    ui_between(hrow);
    ui_label(hrow, tr(COLOR_HUE), UI_FONT_13, C_T1, 0);
    ui_label(hrow, "0-360", UI_FONT_13, C_T3, 0);
    hue_bar(mid);

    lv_obj_t * srow = ui_row(mid, lv_pct(100), 8);
    lv_obj_set_style_margin_top(srow, 16, 0);
    ui_between(srow);
    ui_label(srow, tr(COLOR_SAT), UI_FONT_13, C_T1, 0);
    s_sat_lb = ui_label(srow, "", UI_FONT_13, C_T2, 0);
    s_sat_sl = ui_slider(mid, 30, lv_pct(100), sat_cb, NULL);
    lv_obj_add_event_cb(s_sat_sl, sat_cb, LV_EVENT_RELEASED, NULL);

    lv_obj_t * brow = ui_row(mid, lv_pct(100), 8);
    lv_obj_set_style_margin_top(brow, 16, 0);
    ui_between(brow);
    ui_label(brow, tr(COLOR_BR), UI_FONT_13, C_T1, 0);
    s_br_lb = ui_label(brow, "", UI_FONT_13, C_T2, 0);
    s_br_sl = ui_slider(mid, 60, lv_pct(100), br_cb, NULL);
    lv_obj_add_event_cb(s_br_sl, br_cb, LV_EVENT_RELEASED, NULL);

    /* 右：预设色 3x4 */
    lv_obj_t * right = ui_col(body, 230, 8);
    ui_label(right, tr(COLOR_PRESET), UI_FONT_13, C_T1, 0);

    for (int r = 0; r < 4; r++) {
        lv_obj_t * line = ui_row(right, 214, 8);
        if (r) lv_obj_set_style_margin_top(line, 8, 0);
        for (int c = 0; c < 3; c++) {
            int idx = r * 3 + c;
            if (idx >= UI_COLOR_PRESET_COUNT) continue;

            lv_obj_t * sw = lv_button_create(line);
            lv_obj_remove_style_all(sw);
            lv_obj_set_size(sw, 66, 66);
            lv_obj_set_style_radius(sw, 18, 0);
            lv_obj_set_style_bg_color(sw,
                lv_color_hex(ui_rgb_preset_color(idx)), 0);
            lv_obj_set_style_bg_opa(sw, LV_OPA_COVER, 0);
            lv_obj_set_style_border_width(sw, 1, 0);
            lv_obj_set_style_border_color(sw, C_LINE, 0);
            lv_obj_set_style_border_opa(sw, LV_OPA_COVER, 0);
            lv_obj_set_style_shadow_width(sw, 12, 0);
            lv_obj_set_style_shadow_color(sw, C_SHADOW, 0);
            lv_obj_set_style_shadow_opa(sw, LV_OPA_10, 0);
            lv_obj_add_event_cb(sw, preset_cb, LV_EVENT_CLICKED,
                                (void *)(intptr_t)idx);
            s_swatch[idx] = sw;
        }
    }

    /* ---------- 底部 ---------- */
    lv_obj_t * foot = ui_row(sheet, lv_pct(100), 12);
    ui_between(foot);
    ui_label(foot, tr(COLOR_HINT), UI_FONT_13, C_T3, 0);

    lv_obj_t * done = lv_button_create(foot);
    lv_obj_remove_style_all(done);
    lv_obj_set_size(done, 120, 40);
    lv_obj_set_style_radius(done, 20, 0);
    lv_obj_set_style_bg_color(done, C_WARM, 0);
    lv_obj_set_style_bg_opa(done, LV_OPA_COVER, 0);
    lv_obj_add_event_cb(done, close_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t * dlb = lv_label_create(done);
    lv_label_set_text(dlb, tr(WIFI_DONE));
    lv_obj_set_style_text_font(dlb, UI_FONT_16, 0);
    lv_obj_set_style_text_color(dlb, lv_color_white(), 0);
    lv_obj_center(dlb);

    sheet_refresh();
}
