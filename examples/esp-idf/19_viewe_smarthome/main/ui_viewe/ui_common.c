/**
 * @file ui_common.c
 * @brief 通用 UI 构件（v2 flex 版）
 */
#include "ui_common.h"
#include "ui_icons.h"
#include "ui_images.h"

/* ---------------- 根屏幕 ---------------- */
lv_obj_t * ui_base_screen(void)
{
    lv_obj_t * scr = lv_obj_create(NULL);
    lv_obj_remove_style_all(scr);
    lv_obj_set_size(scr, UI_SCR_W, UI_SCR_H);
    lv_obj_set_style_bg_color(scr, C_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    return scr;
}

/* ---------------- flex 容器 ---------------- */
lv_obj_t * ui_flex(lv_obj_t * parent, bool row, lv_coord_t w, lv_coord_t h,
                   lv_coord_t gap)
{
    lv_obj_t * c = lv_obj_create(parent);
    lv_obj_remove_style_all(c);
    lv_obj_set_style_pad_all(c, 0, 0);
    lv_obj_set_style_pad_gap(c, gap, 0);
    lv_obj_set_style_border_width(c, 0, 0);
    lv_obj_set_flex_flow(c, row ? LV_FLEX_FLOW_ROW : LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(c, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_START);
    /* 关键：必须显式把尺寸设为 LV_SIZE_CONTENT。
     * lv_obj 的类默认尺寸是 LV_DPI_DEF(130x130)，不显式设置就会变成 130x130，
     * 导致 flex 行/列被撑高、内容整体下移、顶栏被推出屏幕。 */
    lv_obj_set_width(c, w);
    lv_obj_set_height(c, h);
    lv_obj_clear_flag(c, LV_OBJ_FLAG_SCROLLABLE);
    return c;
}

/* ---------------- 卡片 ---------------- */
lv_obj_t * ui_card(lv_obj_t * parent, lv_coord_t x, lv_coord_t y,
                   lv_coord_t w, lv_coord_t h)
{
    lv_obj_t * card = lv_obj_create(parent);
    lv_obj_remove_style_all(card);
    lv_obj_set_pos(card, x, y);
    lv_obj_set_size(card, w, h);
    lv_obj_set_style_bg_color(card, C_CARD, 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(card, CARD_RADIUS, 0);
    lv_obj_set_style_border_width(card, 0, 0);
    lv_obj_set_style_pad_all(card, 18, 0);
    lv_obj_set_style_pad_gap(card, 0, 0);
    lv_obj_set_style_shadow_width(card, SHADOW_W, 0);
    lv_obj_set_style_shadow_color(card, C_SHADOW, 0);
    lv_obj_set_style_shadow_opa(card, SHADOW_OPA, 0);
    lv_obj_set_style_shadow_offset_y(card, SHADOW_OFS_Y, 0);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    /* 子元素自动上下流式排布 */
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(card, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START,
                          LV_FLEX_ALIGN_START);
    return card;
}

/* ---------------- 文本 ---------------- */
lv_obj_t * ui_label(lv_obj_t * parent, const char * txt,
                    const lv_font_t * font, lv_color_t color, lv_coord_t w)
{
    lv_obj_t * lb = lv_label_create(parent);
    lv_label_set_text(lb, txt);
    lv_obj_set_style_text_font(lb, font, 0);
    lv_obj_set_style_text_color(lb, color, 0);
    if (w > 0) {
        lv_obj_set_width(lb, w);
        lv_label_set_long_mode(lb, LV_LABEL_LONG_MODE_WRAP);
    }
    else {
        lv_label_set_long_mode(lb, LV_LABEL_LONG_MODE_CLIP);
    }
    return lb;
}

lv_obj_t * ui_label_line(lv_obj_t * parent, const char * txt,
                         const lv_font_t * font, lv_color_t color, lv_coord_t w)
{
    lv_obj_t * lb = ui_label(parent, txt, font, color, w);
    lv_label_set_long_mode(lb, LV_LABEL_LONG_MODE_DOTS);
    return lb;
}

/* ---------------- 胶囊标签 ---------------- */
lv_obj_t * ui_pill(lv_obj_t * parent, const char * txt, int kind)
{
    lv_obj_t * p = lv_obj_create(parent);
    lv_obj_remove_style_all(p);
    lv_obj_set_size(p, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_hor(p, 9, 0);
    lv_obj_set_style_pad_ver(p, 4, 0);
    lv_obj_set_style_pad_gap(p, 0, 0);
    lv_obj_set_style_radius(p, 8, 0);
    lv_obj_set_style_border_width(p, 0, 0);

    lv_color_t bgc, fgc;
    if (kind == 0)      { bgc = C_WARM_LIGHT;  fgc = C_WARM;  }
    else if (kind == 1) { bgc = C_SOFT2;       fgc = C_T2;    }
    else                { bgc = C_GREEN_LIGHT; fgc = C_GREEN; }

    lv_obj_set_style_bg_color(p, bgc, 0);
    lv_obj_set_style_bg_opa(p, LV_OPA_COVER, 0);

    lv_obj_t * lb = lv_label_create(p);
    lv_label_set_text(lb, txt);
    lv_obj_set_style_text_font(lb, UI_FONT_13, 0);
    lv_obj_set_style_text_color(lb, fgc, 0);
    lv_obj_center(lb);
    return p;
}

void ui_pill_set_text(lv_obj_t * pill, const char * txt)
{
    if (!pill) return;
    lv_obj_t * lb = lv_obj_get_child(pill, 0);
    if (lb) lv_label_set_text(lb, txt);
}

/* 卡片标题行：pill 永远创建（文案为空时隐藏），
 * 这样 ui_head_pill() 恒取得到对象，页面可以随时改它的文案。 */
lv_obj_t * ui_card_head(lv_obj_t * card, const char * title,
                        const char * pill, int kind)
{
    lv_obj_t * head = ui_row(card, lv_pct(100), 10);
    lv_obj_set_flex_align(head, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_margin_bottom(head, 10, 0);
    ui_label(head, title, UI_FONT_13, C_T1, 0);
    lv_obj_t * p = ui_pill(head, (pill && pill[0]) ? pill : "", kind);
    if (!(pill && pill[0])) lv_obj_add_flag(p, LV_OBJ_FLAG_HIDDEN);
    return head;
}

/* ---------------- 图标 ---------------- */
lv_obj_t * ui_icon(lv_obj_t * parent, const lv_image_dsc_t * src)
{
    lv_obj_t * img = lv_image_create(parent);
    lv_image_set_src(img, src);
    return img;
}

lv_obj_t * ui_icon_sz(lv_obj_t * parent, const lv_image_dsc_t * src, lv_coord_t size)
{
    lv_obj_t * img = ui_icon(parent, src);
    if (src->header.w > 0) lv_image_set_scale(img, size * 256 / src->header.w);
    return img;
}

lv_obj_t * ui_icon_badge(lv_obj_t * parent, const lv_image_dsc_t * src, lv_coord_t size)
{
    lv_obj_t * box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    lv_obj_set_size(box, size, size);
    lv_obj_set_style_radius(box, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(box, C_SOFT, 0);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    lv_obj_clear_flag(box, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t * im = lv_image_create(box);
    lv_image_set_src(im, src);
    lv_obj_center(im);
    return box;
}

/* ---------------- 分隔线 ---------------- */
lv_obj_t * ui_divider(lv_obj_t * parent)
{
    lv_obj_t * line = lv_obj_create(parent);
    lv_obj_remove_style_all(line);
    lv_obj_set_width(line, lv_pct(100));
    lv_obj_set_height(line, 1);
    lv_obj_set_style_bg_color(line, C_LINE, 0);
    lv_obj_set_style_bg_opa(line, LV_OPA_COVER, 0);
    return line;
}

/* ---------------- 开关 ---------------- */
static void sw_dummy_cb(lv_event_t * e) { (void)e; }

lv_obj_t * ui_switch(lv_obj_t * parent, bool on,
                     lv_event_cb_t cb, void * user_data)
{
    lv_obj_t * sw = lv_switch_create(parent);
    lv_obj_set_size(sw, 38, 22);
    lv_obj_set_style_radius(sw, 11, LV_PART_MAIN);
    /* LVGL 9 开关的轨道颜色在 INDICATOR 部分，只设 MAIN 会落到主题默认蓝 */
    lv_obj_set_style_bg_color(sw, C_SWITCH_OFF, LV_PART_MAIN);
    lv_obj_set_style_bg_color(sw, C_WARM, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(sw, C_SWITCH_OFF, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(sw, C_WARM, LV_PART_INDICATOR | LV_STATE_CHECKED);
    lv_obj_set_style_radius(sw, 11, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(sw, lv_color_white(), LV_PART_KNOB);
    lv_obj_set_style_pad_all(sw, 3, LV_PART_KNOB);
    /* 开关不放后影、边距清零，避免 flex 里被默认样式挤位 */
    lv_obj_set_style_shadow_width(sw, 0, LV_PART_MAIN);
    lv_obj_set_style_margin_all(sw, 0, 0);
    if (on) lv_obj_add_state(sw, LV_STATE_CHECKED);
    lv_obj_add_event_cb(sw, cb ? cb : sw_dummy_cb, LV_EVENT_VALUE_CHANGED, user_data);
    return sw;
}

/* ---------------- 滑条 ---------------- */
static void slider_dummy_cb(lv_event_t * e) { (void)e; }

lv_obj_t * ui_slider(lv_obj_t * parent, int val, lv_coord_t w,
                     lv_event_cb_t cb, void * user_data)
{
    lv_obj_t * s = lv_slider_create(parent);
    lv_obj_set_width(s, w);
    lv_obj_set_height(s, 14);
    lv_obj_set_style_margin_all(s, 0, 0);
    lv_slider_set_range(s, 0, 100);
    lv_slider_set_value(s, val, LV_ANIM_OFF);

    lv_obj_set_style_bg_color(s, C_SOFT2, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(s, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_pad_ver(s, 5, LV_PART_MAIN);
    lv_obj_set_style_radius(s, 2, LV_PART_MAIN);

    lv_obj_set_style_bg_color(s, C_WARM, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(s, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_radius(s, 2, LV_PART_INDICATOR);

    lv_obj_set_style_bg_color(s, lv_color_white(), LV_PART_KNOB);
    lv_obj_set_style_border_color(s, lv_color_hex(0xD8CFC2), LV_PART_KNOB);
    lv_obj_set_style_border_width(s, 1, LV_PART_KNOB);
    lv_obj_set_style_pad_all(s, 5, LV_PART_KNOB);
    lv_obj_set_style_shadow_width(s, 8, LV_PART_KNOB);
    lv_obj_set_style_shadow_opa(s, LV_OPA_40, LV_PART_KNOB);

    lv_obj_add_event_cb(s, cb ? cb : slider_dummy_cb, LV_EVENT_VALUE_CHANGED, user_data);
    return s;
}

/* ---------------- 圆形按钮 ---------------- */
lv_obj_t * ui_round_btn(lv_obj_t * parent, const lv_image_dsc_t * icon,
                        lv_event_cb_t cb, void * user_data)
{
    lv_obj_t * b = lv_button_create(parent);
    lv_obj_remove_style_all(b);
    lv_obj_set_size(b, 46, 46);
    lv_obj_set_style_radius(b, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(b, C_SOFT, 0);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(b, C_WARM_LIGHT, LV_STATE_PRESSED);
    lv_obj_set_style_margin_all(b, 0, 0);

    lv_obj_t * img = lv_image_create(b);
    lv_image_set_src(img, icon);
    lv_obj_center(img);

    if (cb) lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, user_data);
    return b;
}

/* ---------------- 筹码按钮 ---------------- */
lv_obj_t * ui_chip(lv_obj_t * parent, const char * txt, lv_coord_t w, bool on)
{
    lv_obj_t * chip = lv_button_create(parent);
    lv_obj_remove_style_all(chip);
    lv_obj_set_size(chip, w, 32);
    lv_obj_set_style_radius(chip, 16, 0);
    lv_obj_set_style_bg_color(chip, on ? C_WARM_LIGHT : C_SOFT, 0);
    lv_obj_set_style_bg_opa(chip, LV_OPA_COVER, 0);
    lv_obj_set_style_margin_all(chip, 0, 0);

    lv_obj_t * lb = lv_label_create(chip);
    lv_label_set_text(lb, txt);
    lv_obj_set_style_text_font(lb, UI_FONT_13, 0);
    lv_obj_set_style_text_color(lb, on ? C_WARM : C_T2, 0);
    lv_obj_set_width(lb, w - 16);
    lv_obj_set_style_text_align(lb, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_center(lb);
    ui_chip_set_active(chip, on);
    return chip;
}

void ui_chip_set_active(lv_obj_t * chip, bool on)
{
    lv_obj_set_style_bg_color(chip, on ? C_WARM_LIGHT : C_SOFT, 0);
    lv_obj_t * lb = lv_obj_get_child(chip, 0);
    if (lb) lv_obj_set_style_text_color(lb, on ? C_WARM : C_T2, 0);
}

/* ---------------- 照片 ---------------- */
lv_obj_t * ui_photo(lv_obj_t * parent, const lv_image_dsc_t * src,
                    lv_coord_t w, lv_coord_t h, lv_coord_t radius)
{
    lv_obj_t * holder = lv_obj_create(parent);
    lv_obj_remove_style_all(holder);
    lv_obj_set_size(holder, w, h);
    lv_obj_set_style_radius(holder, radius, 0);
    lv_obj_set_style_clip_corner(holder, true, 0);
    lv_obj_set_style_margin_all(holder, 0, 0);
    lv_obj_clear_flag(holder, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t * img = lv_image_create(holder);
    lv_image_set_src(img, src);   /* 资源已按显示尺寸生成，无需缩放 */
    lv_obj_center(img);
    return holder;
}

lv_obj_t * ui_photo_dim(lv_obj_t * photo, lv_coord_t w, lv_coord_t h)
{
    lv_obj_t * dim = lv_obj_create(photo);
    lv_obj_remove_style_all(dim);
    lv_obj_set_size(dim, w, h);
    lv_obj_set_style_bg_color(dim, lv_color_hex(0x30261A), 0);
    lv_obj_set_style_bg_opa(dim, LV_OPA_50, 0);
    lv_obj_set_style_margin_all(dim, 0, 0);
    return dim;
}

lv_obj_t * ui_photo_text(lv_obj_t * parent, const lv_image_dsc_t * src,
                         lv_coord_t w, lv_coord_t h, lv_coord_t radius,
                         const char * txt, bool bottom_bar)
{
    lv_obj_t * holder = ui_photo(parent, src, w, h, radius);

    if (bottom_bar) {
        lv_obj_t * bar = lv_obj_create(holder);
        lv_obj_remove_style_all(bar);
        lv_obj_set_size(bar, w, 26);
        lv_obj_set_style_bg_color(bar, lv_color_hex(0x281A0E), 0);
        lv_obj_set_style_bg_opa(bar, LV_OPA_60, 0);
        lv_obj_align(bar, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    }

    lv_obj_t * lb = lv_label_create(holder);
    lv_label_set_text(lb, txt);
    lv_obj_set_style_text_font(lb, UI_FONT_13, 0);
    lv_obj_set_style_text_color(lb, lv_color_white(), 0);
    lv_obj_align(lb, LV_ALIGN_BOTTOM_LEFT, 12, -6);
    return holder;
}
