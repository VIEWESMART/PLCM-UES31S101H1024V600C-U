/**
 * @file evcharging_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "evcharging_gen.h"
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

lv_obj_t * evcharging_create(lv_obj_t * parent, bool checked)
{
    LV_TRACE_OBJ_CREATE("begin");

    static lv_style_t style_desc_0_checked;
    static lv_style_t style_desc_1_checked;

    static bool style_inited = false;

    if (!style_inited) {
        /*Init all styles*/
        lv_style_init(&style_desc_0_checked);
        lv_style_init(&style_desc_1_checked);

        lv_style_set_image_recolor(&style_desc_0_checked, CONST_ACTIVE_MENU_COLOR_GLOBAL);
        lv_style_set_image_recolor_opa(&style_desc_0_checked, (255 * 100 / 100));
        lv_style_set_text_color(&style_desc_1_checked, CONST_ACTIVE_MENU_COLOR_GLOBAL);

        style_inited = true;
    }


    lv_obj_t * the_root = NULL;

    #if LVGL_UI_PROJECT_CHECK_COMPILE_TARGET(LVGL_UI_PROJECT_TARGET_ALL)
    if (lvgl_ui_project_check_target(LVGL_UI_PROJECT_TARGET_ALL)) {
        lv_obj_t * container_0 = container_create(parent);
        lv_obj_set_name_static(container_0, "evcharging_#");
        lv_obj_set_flex_flow(container_0, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_cross_place(container_0, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_track_place(container_0, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(container_0, 0, 0);
        lv_obj_set_style_pad_column(container_0, 8, 0);
        lv_obj_set_width(container_0, LV_SIZE_CONTENT);
        lv_obj_set_height(container_0, LV_SIZE_CONTENT);

        lv_obj_t * image_0 = image_create(container_0);
        lv_obj_set_width(image_0, 40);
        lv_obj_set_height(image_0, 40);
        lv_image_set_src(image_0, image_icon_207890);
        lv_obj_set_flag(image_0, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_state(image_0, LV_STATE_CHECKED, checked);
        lv_obj_add_style(image_0, &style_desc_0_checked, LV_STATE_CHECKED);

        lv_obj_t * label_0 = label_create(container_0);
        lv_label_set_text(label_0, "EV Charging");
        lv_obj_set_style_text_font(label_0, font_outfit_medium_20, 0);
        lv_obj_set_style_text_color(label_0, CONST_MENU_ITEM_COLOR_GLOBAL, 0);
        lv_obj_set_state(label_0, LV_STATE_CHECKED, checked);
        lv_obj_add_style(label_0, &style_desc_1_checked, LV_STATE_CHECKED);

        the_root = container_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

