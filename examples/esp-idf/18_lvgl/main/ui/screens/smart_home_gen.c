/**
 * @file smart_home_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "smart_home_gen.h"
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

lv_obj_t * smart_home_create(void)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if LVGL_UI_PROJECT_CHECK_COMPILE_TARGET(LVGL_UI_PROJECT_TARGET_ALL)
    if (lvgl_ui_project_check_target(LVGL_UI_PROJECT_TARGET_ALL)) {
        lv_obj_t * lv_obj_0 = lv_obj_create(NULL);
        lv_obj_set_name_static(lv_obj_0, "smart_home_#");
        lv_obj_set_flex_flow(lv_obj_0, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_pad_all(lv_obj_0, 0, 0);
        lv_obj_set_style_pad_column(lv_obj_0, 0, 0);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_add_style(lv_obj_0, &style_screen_base_global, 0);
        sidebar_create(lv_obj_0, true, false, false);

        lv_obj_t * column_0 = column_create(lv_obj_0, 16, 16, 8, 12, 12, 1, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        lv_obj_set_width(column_0, 0);
        lv_obj_set_height(column_0, lv_pct(100));
        titlebar_create(column_0);

        lv_obj_t * column_1 = column_create(column_0, 0, 0, 0, 0, 8, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        lv_obj_set_width(column_1, LV_SIZE_CONTENT);
        lv_obj_set_height(column_1, LV_SIZE_CONTENT);
        lv_obj_t * label_0 = label_create(column_1);
        lv_obj_set_height(label_0, LV_SIZE_CONTENT);
        lv_label_set_text(label_0, "Smart Home");
        lv_obj_set_style_text_color(label_0, lv_color_hex(0x484242), 0);
        lv_obj_add_style(label_0, &style_pagetitle_global, 0);

        lv_obj_t * row_0 = row_create(column_0, 0, 0, 0, 0, 16, 1, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_END);
        lv_obj_set_width(row_0, lv_pct(100));
        lv_obj_set_height(row_0, 0);
        lv_obj_t * column_2 = column_create(row_0, 0, 0, 0, 0, 16, 0, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_START);
        lv_obj_set_width(column_2, 250);
        lv_obj_set_height(column_2, lv_pct(100));
        lv_obj_t * tile_2_0 = tile_2_create(column_2, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, false);
        lv_obj_set_style_pad_row(tile_2_0, 12, 0);
        lv_obj_set_width(tile_2_0, lv_pct(100));
        lv_obj_set_height(tile_2_0, 0);
        lv_obj_set_flex_grow(tile_2_0, 1);
        lv_obj_t * row_1 = row_create(tile_2_0, 0, 0, 0, 0, 8, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_width(row_1, LV_SIZE_CONTENT);
        lv_obj_set_height(row_1, LV_SIZE_CONTENT);
        lv_obj_t * image_0 = image_create(row_1);
        lv_obj_set_width(image_0, 40);
        lv_obj_set_height(image_0, 40);
        lv_image_set_src(image_0, image_icon_temp_39463);
        lv_obj_set_flag(image_0, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * label_1 = label_create(row_1);
        lv_label_set_text(label_1, "Thermostat");
        lv_obj_set_style_text_color(label_1, lv_color_hex(0x484242), 0);
        lv_obj_add_style(label_1, &style_cardtitle_global, 0);

        lv_obj_t * card_0 = card_create(column_2);
        lv_obj_set_flex_flow(card_0, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_flex_main_place(card_0, LV_FLEX_ALIGN_SPACE_BETWEEN, 0);
        lv_obj_set_style_pad_all(card_0, 16, 0);
        lv_obj_set_style_pad_row(card_0, 8, 0);
        lv_obj_set_width(card_0, lv_pct(100));
        lv_obj_set_height(card_0, 200);
        lv_obj_set_style_bg_color(card_0, CONST_DARKYELLOW_GLOBAL, 0);
        lv_obj_set_style_radius(card_0, 24, 0);
        lv_obj_t * image_1 = image_create(card_0);
        lv_obj_set_flag(image_1, LV_OBJ_FLAG_IGNORE_LAYOUT, true);
        lv_obj_set_align(image_1, LV_ALIGN_BOTTOM_MID);
        lv_obj_set_x(image_1, 0);
        lv_obj_set_y(image_1, 0);
        lv_obj_set_width(image_1, lv_pct(100));
        lv_obj_set_height(image_1, 90);
        lv_image_set_src(image_1, image_gemini_generated_image_brfua5brfua5brfu_1_39415);
        lv_image_set_inner_align(image_1, LV_IMAGE_ALIGN_CONTAIN);

        lv_obj_t * row_2 = row_create(card_0, 0, 0, 0, 0, 8, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_width(row_2, lv_pct(100));
        lv_obj_set_height(row_2, LV_SIZE_CONTENT);
        lv_obj_t * image_2 = image_create(row_2);
        lv_obj_set_width(image_2, 40);
        lv_obj_set_height(image_2, 40);
        lv_image_set_src(image_2, image_icon_weather_39459);
        lv_obj_set_flag(image_2, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * label_2 = label_create(row_2);
        lv_obj_set_width(label_2, 0);
        lv_obj_set_flex_grow(label_2, 1);
        lv_label_set_long_mode(label_2, LV_LABEL_LONG_MODE_WRAP);
        lv_label_set_text(label_2, "Current Weather");
        lv_obj_set_style_text_color(label_2, lv_color_hex(0x564500), 0);
        lv_obj_add_style(label_2, &style_cardtitle_global, 0);

        lv_obj_t * row_3 = row_create(card_0, 0, 0, 0, 0, 0, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_END);
        lv_obj_set_width(row_3, LV_SIZE_CONTENT);
        lv_obj_set_height(row_3, LV_SIZE_CONTENT);
        lv_obj_t * label_3 = label_create(row_3);
        lv_obj_set_height(label_3, LV_SIZE_CONTENT);
        lv_label_set_text(label_3, "8°");
        lv_obj_set_style_text_font(label_3, font_outfit_medium_48, 0);
        lv_obj_set_style_text_color(label_3, lv_color_hex(0x564500), 0);

        lv_obj_t * label_4 = label_create(row_3);
        lv_obj_set_height(label_4, LV_SIZE_CONTENT);
        lv_label_set_text(label_4, "/ 4°");
        lv_obj_set_style_text_font(label_4, font_outfit_medium_32, 0);
        lv_obj_set_style_text_color(label_4, lv_color_hex(0x564500), 0);
        lv_obj_set_style_text_opa(label_4, 153, 0);

        lv_obj_t * label_5 = label_create(card_0);
        lv_obj_set_height(label_5, 28);
        lv_label_set_text(label_5, "Cloudy");
        lv_obj_set_style_text_font(label_5, font_outfit_medium_20, 0);
        lv_obj_set_style_text_color(label_5, lv_color_hex(0x564500), 0);

        lv_obj_t * container_0 = container_create(row_0);
        lv_obj_set_style_layout(container_0, LV_LAYOUT_GRID, 0);
        static const int32_t container_0_style_grid_column_dsc_array_0[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
        lv_obj_set_style_grid_column_dsc_array(container_0, container_0_style_grid_column_dsc_array_0, 0);
        lv_obj_set_style_pad_column(container_0, 12, 0);
        lv_obj_set_style_pad_row(container_0, 12, 0);
        static const int32_t container_0_style_grid_row_dsc_array_0[] = {148, 200, LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
        lv_obj_set_style_grid_row_dsc_array(container_0, container_0_style_grid_row_dsc_array_0, 0);
        lv_obj_set_style_pad_all(container_0, 0, 0);
        lv_obj_set_width(container_0, 0);
        lv_obj_set_height(container_0, lv_pct(100));
        lv_obj_set_flex_grow(container_0, 1);
        lv_obj_t * card_1 = card_create(container_0);
        lv_obj_set_flex_flow(card_1, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_all(card_1, 16, 0);
        lv_obj_set_style_pad_row(card_1, 6, 0);
        lv_obj_set_style_grid_cell_column_pos(card_1, 1, 0);
        lv_obj_set_style_grid_cell_row_pos(card_1, 1, 0);
        lv_obj_set_style_grid_cell_x_align(card_1, LV_GRID_ALIGN_STRETCH, 0);
        lv_obj_set_style_grid_cell_y_align(card_1, LV_GRID_ALIGN_STRETCH, 0);
        lv_obj_set_style_bg_color(card_1, lv_color_hex(0xAA895D), 0);
        lv_obj_set_style_radius(card_1, 24, 0);
        lv_obj_t * image_3 = image_create(card_1);
        lv_obj_set_flag(image_3, LV_OBJ_FLAG_IGNORE_LAYOUT, true);
        lv_obj_set_align(image_3, LV_ALIGN_BOTTOM_MID);
        lv_obj_set_x(image_3, 0);
        lv_obj_set_y(image_3, 0);
        lv_obj_set_width(image_3, lv_pct(100));
        lv_obj_set_height(image_3, 110);
        lv_image_set_src(image_3, image_7);
        lv_image_set_inner_align(image_3, LV_IMAGE_ALIGN_CONTAIN);

        lv_obj_t * column_3 = column_create(card_1, 0, 0, 0, 0, 2, 0, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);
        lv_obj_set_width(column_3, LV_SIZE_CONTENT);
        lv_obj_set_height(column_3, LV_SIZE_CONTENT);
        lv_obj_t * label_6 = label_create(column_3);
        lv_obj_set_height(label_6, 20);
        lv_label_set_text(label_6, "Vacuum Cleaner");
        lv_obj_set_style_text_color(label_6, CONST_WHITE_GLOBAL, 0);
        lv_obj_add_style(label_6, &style_cardtitlesmall_global, 0);

        lv_obj_t * label_7 = label_create(column_3);
        lv_obj_set_height(label_7, 16);
        lv_label_set_text(label_7, "MI Robot Vacuum S20");
        lv_obj_set_style_text_color(label_7, CONST_WHITE_GLOBAL, 0);
        lv_obj_set_style_text_opa(label_7, 153, 0);
        lv_obj_add_style(label_7, &style_cardsmallsubtitle_global, 0);

        lv_obj_t * column_4 = column_create(card_1, 0, 0, 0, 0, 0, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        lv_obj_set_width(column_4, LV_SIZE_CONTENT);
        lv_obj_set_height(column_4, LV_SIZE_CONTENT);
        lv_obj_t * row_4 = row_create(column_4, 0, 0, 0, 0, 0, 0, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_width(row_4, LV_SIZE_CONTENT);
        lv_obj_set_height(row_4, LV_SIZE_CONTENT);
        lv_obj_t * label_8 = label_create(row_4);
        lv_label_bind_text(label_8, &subject_vacuum_battery_pct, "%d");
        lv_obj_set_style_text_font(label_8, font_outfit_medium_48, 0);
        lv_obj_set_style_text_color(label_8, CONST_WHITE_GLOBAL, 0);

        lv_obj_t * label_9 = label_create(row_4);
        lv_label_set_text(label_9, "%");
        lv_obj_set_style_text_font(label_9, font_outfit_medium_32, 0);
        lv_obj_set_style_text_color(label_9, CONST_WHITE_GLOBAL, 0);

        lv_obj_t * label_10 = label_create(column_4);
        lv_obj_set_height(label_10, 20);
        lv_label_set_text(label_10, "Battery: Low");
        lv_obj_set_style_text_font(label_10, font_outfit_medium_16, 0);
        lv_obj_set_style_text_color(label_10, CONST_WHITE_GLOBAL, 0);

        lv_obj_t * switch_card_home_0 = switch_card_home_create(card_1);
        lv_obj_set_flag(switch_card_home_0, LV_OBJ_FLAG_IGNORE_LAYOUT, true);
        lv_obj_set_align(switch_card_home_0, LV_ALIGN_TOP_RIGHT);
        lv_obj_set_x(switch_card_home_0, -12);
        lv_obj_set_y(switch_card_home_0, 12);
        lv_obj_set_width(switch_card_home_0, 48);
        lv_obj_set_height(switch_card_home_0, 28);

        lv_obj_t * card_2 = card_create(container_0);
        lv_obj_set_flex_flow(card_2, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_all(card_2, 16, 0);
        lv_obj_set_style_pad_row(card_2, 6, 0);
        lv_obj_set_style_grid_cell_column_pos(card_2, 0, 0);
        lv_obj_set_style_grid_cell_row_pos(card_2, 1, 0);
        lv_obj_set_style_grid_cell_x_align(card_2, LV_GRID_ALIGN_STRETCH, 0);
        lv_obj_set_style_grid_cell_y_align(card_2, LV_GRID_ALIGN_STRETCH, 0);
        lv_obj_set_style_bg_color(card_2, lv_color_hex(0xFFB598), 0);
        lv_obj_set_style_radius(card_2, 24, 0);
        lv_obj_t * image_4 = image_create(card_2);
        lv_obj_set_flag(image_4, LV_OBJ_FLAG_IGNORE_LAYOUT, true);
        lv_obj_set_align(image_4, LV_ALIGN_BOTTOM_MID);
        lv_obj_set_x(image_4, 0);
        lv_obj_set_y(image_4, 0);
        lv_obj_set_width(image_4, lv_pct(100));
        lv_obj_set_height(image_4, 110);
        lv_image_set_src(image_4, image_8);
        lv_image_set_inner_align(image_4, LV_IMAGE_ALIGN_CONTAIN);

        lv_obj_t * column_5 = column_create(card_2, 0, 0, 0, 0, 2, 0, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);
        lv_obj_set_width(column_5, LV_SIZE_CONTENT);
        lv_obj_set_height(column_5, LV_SIZE_CONTENT);
        lv_obj_t * label_11 = label_create(column_5);
        lv_obj_set_height(label_11, 20);
        lv_label_set_text(label_11, "Smart Kettle");
        lv_obj_set_style_text_color(label_11, lv_color_hex(0x532715), 0);
        lv_obj_add_style(label_11, &style_cardtitlesmall_global, 0);

        lv_obj_t * label_12 = label_create(column_5);
        lv_obj_set_height(label_12, 16);
        lv_label_set_text(label_12, "Mi Smart Kettle Pro");
        lv_obj_set_style_text_color(label_12, lv_color_hex(0x532715), 0);
        lv_obj_set_style_text_opa(label_12, 153, 0);
        lv_obj_add_style(label_12, &style_cardsmallsubtitle_global, 0);

        lv_obj_t * column_6 = column_create(card_2, 0, 0, 0, 0, 0, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        lv_obj_set_width(column_6, LV_SIZE_CONTENT);
        lv_obj_set_height(column_6, LV_SIZE_CONTENT);
        lv_obj_t * label_13 = label_create(column_6);
        lv_obj_set_height(label_13, LV_SIZE_CONTENT);
        lv_label_set_text(label_13, "67°");
        lv_obj_set_style_text_font(label_13, font_outfit_medium_48, 0);
        lv_obj_set_style_text_color(label_13, lv_color_hex(0x532715), 0);

        lv_obj_t * label_14 = label_create(column_6);
        lv_obj_set_height(label_14, 20);
        lv_label_set_text(label_14, "Cooling down");
        lv_obj_set_style_text_font(label_14, font_outfit_medium_16, 0);
        lv_obj_set_style_text_color(label_14, lv_color_hex(0x532715), 0);

        lv_obj_t * card_3 = card_create(card_2);
        lv_obj_set_flex_flow(card_3, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_cross_place(card_3, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_track_place(card_3, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(card_3, 4, 0);
        lv_obj_set_style_pad_column(card_3, 10, 0);
        lv_obj_set_flag(card_3, LV_OBJ_FLAG_IGNORE_LAYOUT, true);
        lv_obj_set_align(card_3, LV_ALIGN_TOP_RIGHT);
        lv_obj_set_x(card_3, -12);
        lv_obj_set_y(card_3, 12);
        lv_obj_set_width(card_3, 48);
        lv_obj_set_height(card_3, LV_SIZE_CONTENT);
        lv_obj_set_style_bg_color(card_3, lv_color_hex(0x532715), 0);
        lv_obj_set_style_bg_opa(card_3, 10, 0);
        lv_obj_set_style_radius(card_3, 20, 0);
        lv_obj_t * card_4 = card_create(card_3);
        lv_obj_set_width(card_4, 20);
        lv_obj_set_height(card_4, 20);
        lv_obj_set_style_bg_color(card_4, lv_color_hex(0x532715), 0);
        lv_obj_set_style_radius(card_4, 32767, 0);

        lv_obj_t * tile_0 = tile_create(container_0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, false);
        lv_obj_set_style_pad_row(tile_0, 12, 0);
        lv_obj_set_style_grid_cell_column_pos(tile_0, 0, 0);
        lv_obj_set_style_grid_cell_row_pos(tile_0, 2, 0);
        lv_obj_set_style_grid_cell_x_align(tile_0, LV_GRID_ALIGN_STRETCH, 0);
        lv_obj_set_style_grid_cell_y_align(tile_0, LV_GRID_ALIGN_STRETCH, 0);
        lv_obj_t * card_5 = card_create(tile_0);
        lv_obj_set_flex_flow(card_5, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_main_place(card_5, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_cross_place(card_5, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_track_place(card_5, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(card_5, 12, 0);
        lv_obj_set_style_pad_column(card_5, 10, 0);
        lv_obj_set_flag(card_5, LV_OBJ_FLAG_IGNORE_LAYOUT, true);
        lv_obj_set_align(card_5, LV_ALIGN_CENTER);
        lv_obj_set_x(card_5, 0);
        lv_obj_set_y(card_5, 37);
        lv_obj_set_width(card_5, LV_SIZE_CONTENT);
        lv_obj_set_height(card_5, LV_SIZE_CONTENT);
        lv_obj_set_style_bg_color(card_5, lv_color_hex(0xE3F5DB), 0);
        lv_obj_set_style_radius(card_5, 100, 0);
        lv_obj_t * image_5 = image_create(card_5);
        lv_obj_set_width(image_5, 80);
        lv_obj_set_height(image_5, 80);
        lv_image_set_src(image_5, image_icon_wifi_6344);
        lv_obj_set_flag(image_5, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * switch_card_home_b_0 = switch_card_home_b_create(tile_0);
        lv_obj_set_flag(switch_card_home_b_0, LV_OBJ_FLAG_IGNORE_LAYOUT, true);
        lv_obj_set_align(switch_card_home_b_0, LV_ALIGN_TOP_RIGHT);
        lv_obj_set_x(switch_card_home_b_0, -8);
        lv_obj_set_y(switch_card_home_b_0, 8);
        lv_obj_set_width(switch_card_home_b_0, 48);
        lv_obj_set_height(switch_card_home_b_0, 28);

        lv_obj_t * column_7 = column_create(tile_0, 0, 0, 0, 0, 2, 0, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);
        lv_obj_set_width(column_7, LV_SIZE_CONTENT);
        lv_obj_set_height(column_7, LV_SIZE_CONTENT);
        lv_obj_t * label_15 = label_create(column_7);
        lv_obj_set_height(label_15, 20);
        lv_label_set_text(label_15, "On");
        lv_obj_set_style_text_color(label_15, lv_color_hex(0x484242), 0);
        lv_obj_add_style(label_15, &style_cardtitlesmall_global, 0);

        lv_obj_t * label_16 = label_create(column_7);
        lv_obj_set_height(label_16, 16);
        lv_label_set_text(label_16, "Living Room");
        lv_obj_set_style_text_color(label_16, lv_color_hex(0x484242), 0);
        lv_obj_set_style_text_opa(label_16, 153, 0);
        lv_obj_add_style(label_16, &style_cardsmallsubtitle_global, 0);

        lv_obj_t * container_1 = container_create(container_0);
        lv_obj_set_flex_flow(container_1, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_flex_main_place(container_1, LV_FLEX_ALIGN_SPACE_BETWEEN, 0);
        lv_obj_set_style_pad_all(container_1, 12, 0);
        lv_obj_set_style_pad_row(container_1, 12, 0);
        lv_obj_set_style_grid_cell_column_pos(container_1, 1, 0);
        lv_obj_set_style_grid_cell_row_pos(container_1, 2, 0);
        lv_obj_set_style_grid_cell_x_align(container_1, LV_GRID_ALIGN_STRETCH, 0);
        lv_obj_set_style_grid_cell_y_align(container_1, LV_GRID_ALIGN_STRETCH, 0);
        lv_obj_set_style_bg_image_src(container_1, image_sidebar_552343_240x120, 0);
        lv_obj_set_style_radius(container_1, 24, 0);
        lv_obj_set_style_clip_corner(container_1, true, 0);
        lv_obj_t * card_6 = card_create(container_1);
        lv_obj_set_flex_flow(card_6, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_main_place(card_6, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_cross_place(card_6, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_track_place(card_6, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_hor(card_6, 10, 0);
        lv_obj_set_style_pad_ver(card_6, 0, 0);
        lv_obj_set_style_pad_column(card_6, 10, 0);
        lv_obj_set_width(card_6, LV_SIZE_CONTENT);
        lv_obj_set_height(card_6, LV_SIZE_CONTENT);
        lv_obj_set_style_bg_color(card_6, lv_color_hex(0xEC4346), 0);
        lv_obj_set_style_radius(card_6, 34, 0);
        lv_obj_t * label_17 = label_create(card_6);
        lv_label_set_text(label_17, "LIVE");
        lv_obj_set_style_text_font(label_17, font_outfit_semibold_12, 0);
        lv_obj_set_style_text_color(label_17, CONST_WHITE_GLOBAL, 0);
        lv_obj_set_style_text_align(label_17, LV_TEXT_ALIGN_CENTER, 0);

        lv_obj_t * column_8 = column_create(container_1, 0, 0, 0, 0, 4, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        lv_obj_set_width(column_8, lv_pct(100));
        lv_obj_set_height(column_8, LV_SIZE_CONTENT);

        lv_obj_t * container_2 = container_create(container_0);
        lv_obj_set_style_grid_cell_column_pos(container_2, 0, 0);
        lv_obj_set_style_grid_cell_row_pos(container_2, 0, 0);
        lv_obj_set_style_grid_cell_column_span(container_2, 2, 0);
        lv_obj_set_style_grid_cell_x_align(container_2, LV_GRID_ALIGN_STRETCH, 0);
        lv_obj_set_style_grid_cell_y_align(container_2, LV_GRID_ALIGN_STRETCH, 0);
        lv_obj_set_flex_flow(container_2, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_cross_place(container_2, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(container_2, 8, 0);
        lv_obj_set_style_pad_column(container_2, 8, 0);
        lv_obj_set_width(container_2, lv_pct(100));
        lv_obj_set_height(container_2, lv_pct(100));
        lv_obj_set_style_radius(container_2, 24, 0);
        lv_obj_set_style_clip_corner(container_2, true, 0);
        lv_obj_t * column_9 = column_create(container_2, 8, 8, 0, 0, 8, 0, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);
        lv_obj_set_width(column_9, 0);
        lv_obj_set_flex_grow(column_9, 1);
        lv_obj_set_height(column_9, LV_SIZE_CONTENT);
        lv_obj_t * column_10 = column_create(column_9, 16, 0, 0, 0, 0, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        lv_obj_set_width(column_10, lv_pct(100));
        lv_obj_set_height(column_10, LV_SIZE_CONTENT);
        lv_obj_t * label_18 = label_create(column_10);
        lv_obj_set_width(label_18, lv_pct(100));
        lv_obj_set_height(label_18, LV_SIZE_CONTENT);
        lv_label_set_text(label_18, "Sentimental Value");
        lv_obj_set_style_text_font(label_18, font_outfit_medium_16, 0);
        lv_obj_set_style_text_color(label_18, lv_color_hex(0x484242), 0);
        lv_obj_set_style_text_opa(label_18, 153, 0);

        lv_obj_t * label_19 = label_create(column_10);
        lv_obj_set_width(label_19, lv_pct(100));
        lv_obj_set_height(label_19, LV_SIZE_CONTENT);
        lv_label_set_text(label_19, "Hana Rani - Lighter and Lighter");
        lv_obj_set_style_text_font(label_19, font_outfit_medium_20, 0);
        lv_obj_set_style_text_color(label_19, lv_color_hex(0x484242), 0);

        lv_obj_t * row_5 = row_create(column_9, 0, 0, 0, 0, 4, 0, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_width(row_5, lv_pct(100));
        lv_obj_set_height(row_5, LV_SIZE_CONTENT);
        lv_obj_t * row_6 = row_create(row_5, 12, 12, 12, 12, 10, 0, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_width(row_6, LV_SIZE_CONTENT);
        lv_obj_set_height(row_6, LV_SIZE_CONTENT);
        lv_obj_t * image_6 = image_create(row_6);
        lv_obj_set_width(image_6, 40);
        lv_obj_set_height(image_6, 40);
        lv_image_set_src(image_6, image_icon_button_40615);
        lv_obj_set_flag(image_6, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * row_7 = row_create(row_5, 12, 12, 12, 12, 10, 0, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_width(row_7, LV_SIZE_CONTENT);
        lv_obj_set_height(row_7, LV_SIZE_CONTENT);
        lv_obj_t * image_7 = image_create(row_7);
        lv_obj_set_width(image_7, 40);
        lv_obj_set_height(image_7, 40);
        lv_image_set_src(image_7, image_icon_button_40618);
        lv_obj_set_flag(image_7, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * card_7 = card_create(row_5);
        lv_obj_set_width(card_7, 64);
        lv_obj_set_height(card_7, 64);
        lv_obj_set_style_radius(card_7, 100, 0);
        lv_obj_t * container_3 = container_create(card_7);
        lv_obj_set_x(container_3, 12);
        lv_obj_set_y(container_3, 13);
        lv_obj_set_width(container_3, 40);
        lv_obj_set_height(container_3, 40);
        lv_obj_t * image_8 = image_create(container_3);
        lv_obj_set_x(image_8, 0);
        lv_obj_set_y(image_8, 0);
        lv_obj_set_width(image_8, 40);
        lv_obj_set_height(image_8, 40);
        lv_image_set_src(image_8, image_icon_pause_40622);
        lv_obj_set_flag(image_8, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * image_9 = image_create(container_3);
        lv_obj_set_x(image_9, 0);
        lv_obj_set_y(image_9, 1);
        lv_obj_set_width(image_9, 40);
        lv_obj_set_height(image_9, 40);
        lv_image_set_src(image_9, image_icon_play_8341);
        lv_obj_set_flag(image_9, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * row_8 = row_create(row_5, 12, 12, 12, 12, 10, 0, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_width(row_8, LV_SIZE_CONTENT);
        lv_obj_set_height(row_8, LV_SIZE_CONTENT);
        lv_obj_t * image_10 = image_create(row_8);
        lv_obj_set_width(image_10, 40);
        lv_obj_set_height(image_10, 40);
        lv_image_set_src(image_10, image_icon_button_40625);
        lv_obj_set_flag(image_10, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * row_9 = row_create(row_5, 12, 12, 12, 12, 10, 0, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_width(row_9, LV_SIZE_CONTENT);
        lv_obj_set_height(row_9, LV_SIZE_CONTENT);
        lv_obj_t * image_11 = image_create(row_9);
        lv_obj_set_width(image_11, 40);
        lv_obj_set_height(image_11, 40);
        lv_image_set_src(image_11, image_icon_button_40628);
        lv_obj_set_flag(image_11, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * container_4 = container_create(container_2);
        lv_obj_set_flex_flow(container_4, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_pad_left(container_4, 8, 0);
        lv_obj_set_style_pad_right(container_4, 8, 0);
        lv_obj_set_style_pad_top(container_4, 8, 0);
        lv_obj_set_style_pad_bottom(container_4, 8, 0);
        lv_obj_set_style_pad_column(container_4, 10, 0);
        lv_obj_set_x(container_4, 0);
        lv_obj_set_y(container_4, 0);
        lv_obj_set_width(container_4, 96);
        lv_obj_set_height(container_4, lv_pct(100));
        lv_obj_set_style_bg_image_src(container_4, image_img_610932fc, 0);
        lv_obj_set_style_radius(container_4, 24, 0);
        lv_obj_set_style_clip_corner(container_4, true, 0);
        lv_obj_move_to_index(container_4, 0);
        lv_obj_t * image_12 = image_create(container_4);
        lv_obj_set_width(image_12, 32);
        lv_obj_set_height(image_12, 32);
        lv_image_set_src(image_12, image_icon_spotify);

        the_root = lv_obj_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

