/**
 * @file ev_charging_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "ev_charging_gen.h"
#include "../lvgl_ui_project.h"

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

lv_obj_t * ev_charging_create(void)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if LVGL_UI_PROJECT_CHECK_COMPILE_TARGET(LVGL_UI_PROJECT_TARGET_ALL)
    if (lvgl_ui_project_check_target(LVGL_UI_PROJECT_TARGET_ALL)) {
        lv_obj_t * lv_obj_0 = lv_obj_create(NULL);
        lv_obj_set_name_static(lv_obj_0, "ev_charging_#");
        lv_obj_set_flex_flow(lv_obj_0, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_pad_all(lv_obj_0, 0, 0);
        lv_obj_set_style_pad_column(lv_obj_0, 0, 0);
        lv_obj_set_style_bg_color(lv_obj_0, CONST_LIGHTBLUE_GLOBAL, 0);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_add_style(lv_obj_0, &style_screen_base_global, 0);
        sidebar_create(lv_obj_0, false, true, false);

        lv_obj_t * column_0 = column_create(lv_obj_0, 16, 16, 8, 12, 12, 1, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        lv_obj_set_width(column_0, 0);
        lv_obj_set_height(column_0, lv_pct(100));
        lv_obj_t * image_0 = image_create(column_0);
        lv_obj_set_flag(image_0, LV_OBJ_FLAG_IGNORE_LAYOUT, true);
        lv_obj_set_align(image_0, LV_ALIGN_TOP_RIGHT);
        lv_obj_set_x(image_0, -8);
        lv_obj_set_y(image_0, 48);
        lv_obj_set_width(image_0, 360);
        lv_obj_set_height(image_0, 120);
        lv_image_set_src(image_0, image_car_large);
        lv_image_set_inner_align(image_0, LV_IMAGE_ALIGN_CONTAIN);

        titlebar_create(column_0);

        lv_obj_t * column_1 = column_create(column_0, 0, 0, 0, 0, 8, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        lv_obj_set_width(column_1, LV_SIZE_CONTENT);
        lv_obj_set_height(column_1, LV_SIZE_CONTENT);
        lv_obj_t * label_0 = label_create(column_1);
        lv_obj_set_height(label_0, LV_SIZE_CONTENT);
        lv_label_set_text(label_0, "EV Charging");
        lv_obj_set_style_text_font(label_0, font_outfit_medium_32, 0);
        lv_obj_set_style_text_color(label_0, CONST_DARKBRIGHTBLUR_GLOBAL, 0);
        lv_obj_set_style_text_align(label_0, LV_TEXT_ALIGN_RIGHT, 0);

        lv_obj_t * label_1 = label_create(column_1);
        lv_obj_set_height(label_1, LV_SIZE_CONTENT);
        lv_label_set_text(label_1, "Tesla Model 3");
        lv_obj_set_style_text_color(label_1, CONST_MENU_ITEM_COLOR_GLOBAL, 0);
        lv_obj_add_style(label_1, &style_pagetitle_global, 0);

        lv_obj_t * row_0 = row_create(column_0, 0, 0, 0, 0, 16, 1, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_END);
        lv_obj_set_width(row_0, lv_pct(100));
        lv_obj_set_height(row_0, 0);
        lv_obj_t * tile_2_0 = tile_2_create(row_0, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_START, false);
        lv_obj_set_style_pad_row(tile_2_0, 12, 0);
        lv_obj_set_width(tile_2_0, 0);
        lv_obj_set_height(tile_2_0, lv_pct(100));
        lv_obj_set_flex_grow(tile_2_0, 1);
        lv_obj_t * row_1 = row_create(tile_2_0, 0, 0, 0, 0, 8, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_width(row_1, LV_SIZE_CONTENT);
        lv_obj_set_height(row_1, LV_SIZE_CONTENT);
        lv_obj_t * image_1 = image_create(row_1);
        lv_obj_set_width(image_1, 40);
        lv_obj_set_height(image_1, 40);
        lv_image_set_src(image_1, image_icon_1561);
        lv_obj_set_flag(image_1, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * label_2 = label_create(row_1);
        lv_label_set_text(label_2, "Charging");
        lv_obj_set_style_text_color(label_2, CONST_DARKBRIGHTBLUR_GLOBAL, 0);
        lv_obj_add_style(label_2, &style_cardtitle_global, 0);

        lv_obj_t * column_2 = column_create(tile_2_0, 0, 0, 0, 0, 4, 0, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);
        lv_obj_set_width(column_2, lv_pct(100));
        lv_obj_set_height(column_2, LV_SIZE_CONTENT);
        lv_obj_t * row_2 = row_create(column_2, 0, 0, 0, 0, 8, 0, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_END);
        lv_obj_set_width(row_2, lv_pct(100));
        lv_obj_set_height(row_2, LV_SIZE_CONTENT);
        lv_obj_t * container_0 = container_create(row_2);
        lv_obj_set_flex_flow(container_0, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_cross_place(container_0, LV_FLEX_ALIGN_END, 0);
        lv_obj_set_style_pad_column(container_0, 2, 0);
        lv_obj_set_width(container_0, LV_SIZE_CONTENT);
        lv_obj_set_height(container_0, LV_SIZE_CONTENT);
        lv_obj_t * label_3 = label_create(container_0);
        lv_obj_set_height(label_3, LV_SIZE_CONTENT);
        lv_label_set_text(label_3, "78");
        lv_obj_set_style_text_font(label_3, font_outfit_medium_48, 0);
        lv_obj_set_style_text_color(label_3, CONST_DARKBRIGHTBLUR_GLOBAL, 0);

        lv_obj_t * label_4 = label_create(container_0);
        lv_obj_set_height(label_4, LV_SIZE_CONTENT);
        lv_label_set_text(label_4, "%");
        lv_obj_set_style_text_font(label_4, font_outfit_medium_20, 0);
        lv_obj_set_style_text_color(label_4, CONST_DARKBRIGHTBLUR_GLOBAL, 0);

        lv_obj_t * label_5 = label_create(row_2);
        lv_obj_set_height(label_5, 36);
        lv_label_set_text(label_5, "Full in ~2 h 15 min");
        lv_obj_set_style_text_font(label_5, font_outfit_medium_16, 0);
        lv_obj_set_style_text_color(label_5, CONST_DARKBRIGHTBLUR_GLOBAL, 0);

        lv_obj_t * lv_bar_c_0 = lv_bar_c_create(column_2, &subject_battery_pct);
        lv_obj_set_width(lv_bar_c_0, lv_pct(100));
        lv_obj_set_height(lv_bar_c_0, 13);

        lv_obj_t * label_6 = label_create(tile_2_0);
        lv_obj_set_height(label_6, 20);
        lv_label_set_text(label_6, "Started at 14:32");
        lv_obj_set_style_text_font(label_6, font_outfit_medium_16, 0);
        lv_obj_set_style_text_color(label_6, lv_color_hex(0x003199), 0);
        lv_obj_set_style_text_opa(label_6, 153, 0);

        lv_obj_t * card_0 = card_create(row_0);
        lv_obj_set_flex_flow(card_0, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_flex_main_place(card_0, LV_FLEX_ALIGN_SPACE_BETWEEN, 0);
        lv_obj_set_style_pad_all(card_0, 16, 0);
        lv_obj_set_style_pad_row(card_0, 8, 0);
        lv_obj_set_width(card_0, 0);
        lv_obj_set_height(card_0, lv_pct(100));
        lv_obj_set_flex_grow(card_0, 1);
        lv_obj_set_style_bg_color(card_0, CONST_MEDIUMGREEN_GLOBAL, 0);
        lv_obj_set_style_radius(card_0, 48, 0);
        lv_obj_t * row_3 = row_create(card_0, 0, 0, 0, 0, 8, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_width(row_3, LV_SIZE_CONTENT);
        lv_obj_set_height(row_3, LV_SIZE_CONTENT);
        lv_obj_t * image_2 = image_create(row_3);
        lv_obj_set_width(image_2, 40);
        lv_obj_set_height(image_2, 40);
        lv_image_set_src(image_2, image_icon_range_38345);
        lv_obj_set_flag(image_2, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * label_7 = label_create(row_3);
        lv_label_set_text(label_7, "Range");
        lv_obj_set_style_text_color(label_7, CONST_DARKGREEN_GLOBAL, 0);
        lv_obj_add_style(label_7, &style_cardtitle_global, 0);

        lv_obj_t * column_3 = column_create(card_0, 0, 0, 0, 0, 4, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        lv_obj_set_width(column_3, LV_SIZE_CONTENT);
        lv_obj_set_height(column_3, LV_SIZE_CONTENT);
        lv_obj_t * row_4 = row_create(column_3, 0, 0, 0, 0, 4, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_END);
        lv_obj_set_width(row_4, LV_SIZE_CONTENT);
        lv_obj_set_height(row_4, LV_SIZE_CONTENT);
        lv_obj_t * label_8 = label_create(row_4);
        lv_obj_set_height(label_8, LV_SIZE_CONTENT);
        lv_label_set_text(label_8, "234");
        lv_obj_set_style_text_font(label_8, font_outfit_regular_64, 0);
        lv_obj_set_style_text_color(label_8, CONST_DARKGREEN_GLOBAL, 0);

        lv_obj_t * label_9 = label_create(row_4);
        lv_obj_set_height(label_9, 28);
        lv_label_set_text(label_9, "km");
        lv_obj_set_style_text_font(label_9, font_outfit_medium_20, 0);
        lv_obj_set_style_text_color(label_9, CONST_DARKGREEN_GLOBAL, 0);

        lv_obj_t * label_10 = label_create(card_0);
        lv_obj_set_width(label_10, lv_pct(100));
        lv_obj_set_height(label_10, LV_SIZE_CONTENT);
        lv_label_set_text(label_10, "320 km after full charge");
        lv_obj_set_style_text_font(label_10, font_outfit_medium_16, 0);
        lv_obj_set_style_text_color(label_10, CONST_DARKGREEN_GLOBAL, 0);
        lv_obj_set_style_text_opa(label_10, 153, 0);

        lv_obj_t * card_1 = card_create(row_0);
        lv_obj_set_flex_flow(card_1, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_flex_main_place(card_1, LV_FLEX_ALIGN_SPACE_BETWEEN, 0);
        lv_obj_set_style_pad_all(card_1, 16, 0);
        lv_obj_set_style_pad_row(card_1, 8, 0);
        lv_obj_set_width(card_1, 0);
        lv_obj_set_height(card_1, lv_pct(100));
        lv_obj_set_flex_grow(card_1, 1);
        lv_obj_set_style_bg_color(card_1, CONST_MEDIUMBLUE_GLOBAL, 0);
        lv_obj_set_style_radius(card_1, 48, 0);
        lv_obj_t * row_5 = row_create(card_1, 0, 0, 0, 0, 8, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_width(row_5, lv_pct(100));
        lv_obj_set_height(row_5, LV_SIZE_CONTENT);
        lv_obj_t * image_3 = image_create(row_5);
        lv_obj_set_width(image_3, 40);
        lv_obj_set_height(image_3, 40);
        lv_image_set_src(image_3, image_icon_chart_38355);
        lv_obj_set_flag(image_3, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * label_11 = label_create(row_5);
        lv_obj_set_width(label_11, 0);
        lv_obj_set_flex_grow(label_11, 1);
        lv_label_set_long_mode(label_11, LV_LABEL_LONG_MODE_WRAP);
        lv_label_set_text(label_11, "Weekly consumption");
        lv_obj_set_style_text_color(label_11, CONST_DARKBRIGHTBLUR_GLOBAL, 0);
        lv_obj_add_style(label_11, &style_cardtitle_global, 0);

        lv_obj_t * column_4 = column_create(card_1, 0, 0, 0, 0, 4, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        lv_obj_set_width(column_4, lv_pct(100));
        lv_obj_set_height(column_4, LV_SIZE_CONTENT);

        the_root = lv_obj_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

