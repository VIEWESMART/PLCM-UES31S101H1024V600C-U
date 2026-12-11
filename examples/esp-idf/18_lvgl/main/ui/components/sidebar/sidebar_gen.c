/**
 * @file sidebar_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "sidebar_gen.h"
#include "../../lvgl_ui_project.h"

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/***********************
 *  STATIC VARIABLES
 **********************/

/***********************
 *  STATIC PROTOTYPES
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

lv_obj_t * sidebar_create(lv_obj_t * parent, bool smarthome_active, bool evcharging_active, bool messages_active)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if LVGL_UI_PROJECT_CHECK_COMPILE_TARGET(LVGL_UI_PROJECT_TARGET_ALL)
    if (lvgl_ui_project_check_target(LVGL_UI_PROJECT_TARGET_ALL)) {
        lv_obj_t * panel_0 = panel_create(parent);
        lv_obj_set_name_static(panel_0, "sidebar_#");
        lv_obj_set_flex_flow(panel_0, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_flex_main_place(panel_0, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(panel_0, 20, 0);
        lv_obj_set_style_pad_row(panel_0, 16, 0);
        lv_obj_set_width(panel_0, 240);
        lv_obj_set_height(panel_0, lv_pct(100));
        lv_obj_set_style_bg_color(panel_0, CONST_WHITE_GLOBAL, 0);

        lv_obj_t * container_0 = container_create(panel_0);
        lv_obj_set_flex_flow(container_0, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_cross_place(container_0, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_track_place(container_0, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(container_0, 0, 0);
        lv_obj_set_style_pad_column(container_0, 8, 0);
        lv_obj_set_width(container_0, lv_pct(100));
        lv_obj_set_height(container_0, LV_SIZE_CONTENT);
        lv_obj_t * image_0 = image_create(container_0);
        lv_obj_set_width(image_0, 40);
        lv_obj_set_height(image_0, 40);
        lv_image_set_src(image_0, image_icon_back_078104);
        lv_obj_set_flag(image_0, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * label_0 = label_create(container_0);
        lv_label_set_text(label_0, "Main");
        lv_obj_set_style_text_font(label_0, font_outfit_medium_20, 0);
        lv_obj_set_style_text_color(label_0, CONST_MENU_ITEM_COLOR_GLOBAL, 0);

        lv_obj_add_screen_create_event(container_0, LV_EVENT_CLICKED, frame_7_create, LV_SCREEN_LOAD_ANIM_NONE, 0, 0);

        lv_obj_t * smarthome_0 = smarthome_create(panel_0, smarthome_active);
        lv_obj_add_screen_create_event(smarthome_0, LV_EVENT_CLICKED, smart_home_create, LV_SCREEN_LOAD_ANIM_NONE, 0, 0);

        lv_obj_t * evcharging_0 = evcharging_create(panel_0, evcharging_active);
        lv_obj_add_screen_create_event(evcharging_0, LV_EVENT_CLICKED, ev_charging_create, LV_SCREEN_LOAD_ANIM_NONE, 0, 0);

        lv_obj_t * messages_b_0 = messages_b_create(panel_0, messages_active);
        lv_obj_add_screen_create_event(messages_b_0, LV_EVENT_CLICKED, messages_create, LV_SCREEN_LOAD_ANIM_NONE, 0, 0);

        the_root = panel_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

