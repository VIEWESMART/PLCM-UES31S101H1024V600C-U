/**
 * @file list_item_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "list_item_gen.h"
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

lv_obj_t * list_item_create(lv_obj_t * parent)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if LVGL_UI_PROJECT_CHECK_COMPILE_TARGET(LVGL_UI_PROJECT_TARGET_ALL)
    if (lvgl_ui_project_check_target(LVGL_UI_PROJECT_TARGET_ALL)) {
        lv_obj_t * container_0 = container_create(parent);
        lv_obj_set_name_static(container_0, "list_item_#");
        lv_obj_set_flex_flow(container_0, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_cross_place(container_0, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_track_place(container_0, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_hor(container_0, 0, 0);
        lv_obj_set_style_pad_ver(container_0, 6, 0);
        lv_obj_set_style_pad_column(container_0, 12, 0);
        lv_obj_set_width(container_0, lv_pct(100));
        lv_obj_set_height(container_0, LV_SIZE_CONTENT);
        lv_obj_set_style_border_color(container_0, lv_color_hex(0x484242), 0);
        lv_obj_set_style_border_opa(container_0, 7, 0);
        lv_obj_set_style_border_width(container_0, 1, 0);
        lv_obj_set_style_border_side(container_0, LV_BORDER_SIDE_BOTTOM, 0);

        lv_obj_t * container_1 = container_create(container_0);
        lv_obj_set_flex_flow(container_1, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_flex_main_place(container_1, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_cross_place(container_1, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_track_place(container_1, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(container_1, 0, 0);
        lv_obj_set_style_pad_row(container_1, 0, 0);
        lv_obj_set_width(container_1, 40);
        lv_obj_set_height(container_1, 40);
        lv_obj_set_style_radius(container_1, 24, 0);
        lv_obj_set_style_clip_corner(container_1, true, 0);
        lv_obj_t * image_0 = image_create(container_1);
        lv_obj_set_flag(image_0, LV_OBJ_FLAG_IGNORE_LAYOUT, true);
        lv_obj_set_align(image_0, LV_ALIGN_CENTER);
        lv_obj_set_x(image_0, 0);
        lv_obj_set_y(image_0, 0);
        lv_obj_set_width(image_0, 40);
        lv_obj_set_height(image_0, 40);
        lv_image_set_src(image_0, image_img_b104a28a);

        lv_obj_t * container_2 = container_create(container_0);
        lv_obj_set_flex_flow(container_2, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_all(container_2, 0, 0);
        lv_obj_set_style_pad_row(container_2, 0, 0);
        lv_obj_set_width(container_2, 0);
        lv_obj_set_height(container_2, LV_SIZE_CONTENT);
        lv_obj_set_flex_grow(container_2, 1);
        lv_obj_t * label_0 = label_create(container_2);
        lv_obj_set_height(label_0, 20);
        lv_label_set_text(label_0, "Frank La Roux");
        lv_obj_set_style_text_font(label_0, font_outfit_medium_16, 0);
        lv_obj_set_style_text_color(label_0, lv_color_hex(0x484242), 0);

        lv_obj_t * label_1 = label_create(container_2);
        lv_obj_set_height(label_1, 22);
        lv_label_set_text(label_1, "frank@myway.com");
        lv_obj_set_style_text_font(label_1, font_outfit_medium_14, 0);
        lv_obj_set_style_text_color(label_1, lv_color_hex(0x484242), 0);
        lv_obj_set_style_text_opa(label_1, 153, 0);
        lv_obj_set_style_pad_top(label_1, 2, 0);

        the_root = container_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

