/**
 * @file page_scene.c
 * @brief 04 场景 — 2 行 x 3 列大图卡
 *
 * 交互：点击任意卡片即执行该场景（互斥，再次点击可执行中的场景即停止）。
 *      选中态：橙色描边 + 右上角勾徽标 + 描述文字变橙 + 角标变橙底白字。
 *      选中结果与首页 2x2 场景格共享状态，两处永远一致。
 */
#include "page_scene.h"
#include "ui_app.h"
#include "ui_statusbar.h"
#include "ui_common.h"
#include "ui_state.h"
#include "ui_i18n.h"
#include "ui_images.h"
#include "ui_icons.h"
#include "ui_rgb.h"

typedef struct {
    lv_obj_t * card;
    lv_obj_t * tag;
    lv_obj_t * tag_lb;
    lv_obj_t * badge;
    lv_obj_t * desc;
} scene_ui_t;

static scene_ui_t s_scene[UI_SCENE_COUNT];
static lv_obj_t * s_topbar;

/* 照片左上角标签 pill */
static lv_obj_t * scene_tag(lv_obj_t * photo, const char * txt)
{
    lv_obj_t * tag = lv_obj_create(photo);
    lv_obj_remove_style_all(tag);
    lv_obj_set_size(tag, LV_SIZE_CONTENT, 24);
    lv_obj_set_style_pad_hor(tag, 9, 0);
    lv_obj_set_style_pad_gap(tag, 0, 0);
    lv_obj_set_style_radius(tag, 10, 0);
    lv_obj_align(tag, LV_ALIGN_TOP_LEFT, 10, 10);

    lv_obj_t * lb = lv_label_create(tag);
    lv_label_set_text(lb, txt);
    lv_obj_set_style_text_font(lb, UI_FONT_13, 0);
    lv_obj_center(lb);
    return tag;
}

/* 选中态：右上角打勾徽标 */
static lv_obj_t * scene_badge(lv_obj_t * photo)
{
    lv_obj_t * badge = lv_obj_create(photo);
    lv_obj_remove_style_all(badge);
    lv_obj_set_size(badge, 28, 28);
    lv_obj_set_style_radius(badge, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(badge, C_WARM, 0);
    lv_obj_set_style_bg_opa(badge, LV_OPA_COVER, 0);
    lv_obj_align(badge, LV_ALIGN_TOP_RIGHT, -10, 10);

    lv_obj_t * ck = lv_image_create(badge);
    lv_image_set_src(ck, &check_white);
    lv_obj_center(ck);
    return badge;
}

static void scene_click_cb(lv_event_t * e)
{
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    ui_state_t * st = ui_state();
    st->scene = (st->scene == idx) ? -1 : idx;     /* 再点一次 = 停止执行 */
    ui_rgb_apply_scene(st->scene);                 /* 场景联动 RGB 灯效 */
    ui_state_notify();
}

static void refresh_scene(void)
{
    int cur = ui_state()->scene;

    for (int i = 0; i < UI_SCENE_COUNT; i++) {
        bool on = (cur == i);
        lv_obj_set_style_border_width(s_scene[i].card, on ? 2 : 0, 0);
        lv_obj_set_style_border_color(s_scene[i].card, C_WARM, 0);
        lv_obj_set_style_border_opa(s_scene[i].card, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(s_scene[i].tag, on ? C_WARM : lv_color_white(), 0);
        lv_obj_set_style_bg_opa(s_scene[i].tag, on ? LV_OPA_COVER : LV_OPA_80, 0);
        lv_obj_set_style_text_color(s_scene[i].tag_lb,
                                    on ? lv_color_white() : C_T1, 0);
        lv_obj_set_style_text_color(s_scene[i].desc, on ? C_WARM : C_T2, 0);
        lv_label_set_text(s_scene[i].desc, ui_scene_desc(i));
        if (on) lv_obj_remove_flag(s_scene[i].badge, LV_OBJ_FLAG_HIDDEN);
        else    lv_obj_add_flag(s_scene[i].badge, LV_OBJ_FLAG_HIDDEN);
    }

    char sub[48];
    if (cur >= 0) lv_snprintf(sub, sizeof(sub), tr(SCENE_SUB_RUN),
                              ui_scene_name(cur));
    else          lv_snprintf(sub, sizeof(sub), "%s", tr(SCENE_SUB_IDLE));
    ui_topbar_set_sub(s_topbar, sub);
}

lv_obj_t * page_scene_create(void)
{
    lv_obj_t * scr = ui_base_screen();
    ui_nav_build(scr, UI_PAGE_SCENE);
    char sub0[48];
    lv_snprintf(sub0, sizeof(sub0), tr(SCENE_SUB_IDLE));
    s_topbar = ui_topbar_build(scr, tr(T_SCENE), sub0);

    const lv_image_dsc_t * PHOTOS[UI_SCENE_COUNT] = {
        &img_scene_home, &img_scene_away,   &img_scene_movie,
        &img_scene_morning, &img_scene_guest, &img_scene_night,
    };

    lv_coord_t cx[3] = {114, 413, 712};
    lv_coord_t cy[2] = {72, 330};
    for (int i = 0; i < UI_SCENE_COUNT; i++) {
        lv_obj_t * card = ui_card(scr, cx[i % 3], cy[i / 3], 285, 246);  /* 内容区 249x210 */
        lv_obj_add_event_cb(card, scene_click_cb, LV_EVENT_CLICKED,
                            (void *)(intptr_t)i);
        s_scene[i].card = card;

        /* 照片（圆角裁剪）+ 角标 */
        lv_obj_t * photo = ui_photo(card, PHOTOS[i], 249, 140, 16);
        lv_obj_set_style_margin_bottom(photo, 8, 0);
        s_scene[i].tag = scene_tag(photo, ui_scene_name(i));
        s_scene[i].tag_lb = lv_obj_get_child(s_scene[i].tag, 0);
        s_scene[i].badge = scene_badge(photo);

        ui_label(card, ui_scene_name(i), UI_FONT_16, C_T1, 0);

        s_scene[i].desc = ui_label(card, ui_scene_desc(i), UI_FONT_13,
                                   C_T2, lv_pct(100));
        lv_obj_set_style_margin_top(s_scene[i].desc, 4, 0);
    }

    ui_state_subscribe_scr(refresh_scene, scr);
    refresh_scene();
    return scr;
}
