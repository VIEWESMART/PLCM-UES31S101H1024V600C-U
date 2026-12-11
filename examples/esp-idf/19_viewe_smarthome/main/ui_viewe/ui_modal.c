/**
 * @file ui_modal.c
 * @brief 浮层实现：遮罩 + 居中白底容器
 */
#include "ui_modal.h"
#include "ui_common.h"

static void backdrop_cb(lv_event_t * e)
{
    /* 只有点到遮罩本身才关闭，点容器内部不关 */
    if (lv_event_get_target_obj(e) != lv_event_get_current_target_obj(e)) return;
    lv_obj_t * bd = lv_event_get_current_target_obj(e);
    lv_obj_delete(bd);
}

lv_obj_t * ui_modal_open(lv_coord_t w, lv_coord_t h, bool opaque)
{
    lv_obj_t * bd = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(bd);
    lv_obj_set_size(bd, UI_SCR_W, UI_SCR_H);
    lv_obj_set_pos(bd, 0, 0);
    lv_obj_set_style_bg_color(bd, opaque ? C_BG : lv_color_black(), 0);
    lv_obj_set_style_bg_opa(bd, opaque ? LV_OPA_COVER : LV_OPA_50, 0);
    lv_obj_set_style_pad_all(bd, 0, 0);
    lv_obj_clear_flag(bd, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(bd, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(bd, backdrop_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t * sheet = lv_obj_create(bd);
    lv_obj_remove_style_all(sheet);
    lv_obj_set_size(sheet, w, h);
    lv_obj_center(sheet);
    lv_obj_set_style_bg_color(sheet, C_CARD, 0);
    lv_obj_set_style_bg_opa(sheet, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(sheet, (w >= UI_SCR_W) ? 0 : 28, 0);
    lv_obj_set_style_pad_all(sheet, (w >= UI_SCR_W) ? 0 : 24, 0);
    lv_obj_set_style_shadow_width(sheet, (w >= UI_SCR_W) ? 0 : 40, 0);
    lv_obj_set_style_shadow_color(sheet, C_SHADOW, 0);
    lv_obj_set_style_shadow_opa(sheet, LV_OPA_40, 0);
    lv_obj_clear_flag(sheet, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(sheet, LV_OBJ_FLAG_CLICKABLE);
    return sheet;
}

void ui_modal_close(lv_obj_t * sheet)
{
    if (!sheet) return;
    lv_obj_t * bd = lv_obj_get_parent(sheet);
    if (bd) lv_obj_delete(bd);
}

bool ui_modal_is_open(void)
{
    return lv_obj_get_child_count(lv_layer_top()) > 0;
}
