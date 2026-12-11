/**
 * @file frame_7_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "frame_7_gen.h"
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

lv_obj_t * frame_7_create(void)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if LVGL_UI_PROJECT_CHECK_COMPILE_TARGET(LVGL_UI_PROJECT_TARGET_ALL)
    if (lvgl_ui_project_check_target(LVGL_UI_PROJECT_TARGET_ALL)) {
        lv_obj_t * lv_obj_0 = lv_obj_create(NULL);
        lv_obj_set_name_static(lv_obj_0, "frame_7_#");
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_style_bg_opa(lv_obj_0, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_0, 0, 0);

        lv_obj_add_style(lv_obj_0, &style_screen_base_global, 0);
        lv_obj_t * panel_0 = panel_create(lv_obj_0);
        lv_obj_set_flex_flow(panel_0, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_pad_all(panel_0, 0, 0);
        lv_obj_set_style_pad_column(panel_0, 0, 0);
        lv_obj_set_x(panel_0, 0);
        lv_obj_set_y(panel_0, 0);
        lv_obj_set_width(panel_0, lv_pct(100));
        lv_obj_set_height(panel_0, lv_pct(100));
        lv_obj_set_style_bg_color(panel_0, lv_color_hex(0xFFFEF9), 0);
        lv_obj_t * container_0 = container_create(panel_0);
        lv_obj_set_style_shadow_width(container_0, 15, 0);
        lv_obj_set_style_shadow_offset_x(container_0, 5, 0);
        lv_obj_set_style_shadow_offset_y(container_0, 4, 0);
        lv_obj_set_style_shadow_color(container_0, lv_color_hex(0x000000), 0);
        lv_obj_set_style_shadow_opa(container_0, 89, 0);
        lv_obj_set_width(container_0, 240);
        lv_obj_set_height(container_0, lv_pct(100));
        lv_obj_set_style_clip_corner(container_0, true, 0);
        lv_obj_t * image_0 = image_create(container_0);
        lv_obj_set_x(image_0, 0);
        lv_obj_set_y(image_0, 0);
        lv_obj_set_width(image_0, 240);
        lv_obj_set_height(image_0, lv_pct(100));
        lv_image_set_src(image_0, image_sidebar_19228);
        lv_image_set_inner_align(image_0, LV_IMAGE_ALIGN_CONTAIN);

        lv_obj_t * column_0 = column_create(panel_0, 16, 16, 8, 12, 12, 1, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        lv_obj_set_width(column_0, 0);
        lv_obj_set_height(column_0, lv_pct(100));
        titlebar_create(column_0);

        lv_obj_t * column_1 = column_create(column_0, 0, 0, 0, 0, 16, 1, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_START);
        lv_obj_set_width(column_1, lv_pct(100));
        lv_obj_set_height(column_1, 0);
        lv_obj_t * column_2 = column_create(column_1, 0, 0, 0, 0, 8, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        lv_obj_set_width(column_2, LV_SIZE_CONTENT);
        lv_obj_set_height(column_2, LV_SIZE_CONTENT);
        lv_obj_t * row_0 = row_create(column_2, 0, 0, 0, 0, 16, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_END);
        lv_obj_set_width(row_0, LV_SIZE_CONTENT);
        lv_obj_set_height(row_0, LV_SIZE_CONTENT);
        lv_obj_t * label_0 = label_create(row_0);
        lv_obj_set_height(label_0, LV_SIZE_CONTENT);
        lv_label_set_text(label_0, "9:41");
        lv_obj_set_style_text_font(label_0, font_outfit_regular_64, 0);
        lv_obj_set_style_text_color(label_0, lv_color_hex(0x484242), 0);

        lv_obj_t * label_1 = label_create(row_0);
        lv_obj_set_height(label_1, 28);
        lv_label_set_text(label_1, "Mon Feb 6, 2026");
        lv_obj_set_style_text_font(label_1, font_outfit_medium_20, 0);
        lv_obj_set_style_text_color(label_1, CONST_ACTIVE_MENU_COLOR_GLOBAL, 0);

        lv_obj_t * label_2 = label_create(column_2);
        lv_obj_set_height(label_2, LV_SIZE_CONTENT);
        lv_label_set_text(label_2, "Morning, Gábor!");
        lv_obj_set_style_text_color(label_2, lv_color_hex(0x484242), 0);
        lv_obj_add_style(label_2, &style_pagetitle_global, 0);

        lv_obj_t * row_1 = row_create(column_1, 0, 0, 0, 0, 16, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_width(row_1, lv_pct(100));
        lv_obj_set_height(row_1, LV_SIZE_CONTENT);
        lv_obj_t * card_0 = card_create(row_1);
        lv_obj_set_flex_flow(card_0, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_all(card_0, 16, 0);
        lv_obj_set_style_pad_row(card_0, 8, 0);
        lv_obj_set_width(card_0, 0);
        lv_obj_set_height(card_0, 250);
        lv_obj_set_flex_grow(card_0, 1);
        lv_obj_set_style_bg_color(card_0, CONST_DARKYELLOW_GLOBAL, 0);
        lv_obj_set_style_radius(card_0, 24, 0);
        lv_obj_t * image_1 = image_create(card_0);
        lv_obj_set_flag(image_1, LV_OBJ_FLAG_IGNORE_LAYOUT, true);
        lv_obj_set_x(image_1, 16);
        lv_obj_set_y(image_1, 140);
        lv_obj_set_width(image_1, 200);
        lv_obj_set_height(image_1, 96);
        lv_image_set_src(image_1, image_gemini_generated_image_brfua5brfua5brfu_1_19100);
        lv_image_set_inner_align(image_1, LV_IMAGE_ALIGN_CONTAIN);

        lv_obj_t * row_2 = row_create(card_0, 0, 0, 0, 0, 8, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_width(row_2, LV_SIZE_CONTENT);
        lv_obj_set_height(row_2, LV_SIZE_CONTENT);
        lv_obj_set_flag(row_2, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_flag(row_2, LV_OBJ_FLAG_EVENT_BUBBLE, true);
        lv_obj_t * image_2 = image_create(row_2);
        lv_obj_set_width(image_2, 40);
        lv_obj_set_height(image_2, 40);
        lv_image_set_src(image_2, image_icon_smart_home_19110);
        lv_obj_set_flag(image_2, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * label_3 = label_create(row_2);
        lv_label_set_text(label_3, "Smart Home");
        lv_obj_set_style_text_color(label_3, lv_color_hex(0x564500), 0);
        lv_obj_add_style(label_3, &style_cardtitle_global, 0);

        lv_obj_t * row_3 = row_create(card_0, 0, 0, 0, 0, 0, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_END);
        lv_obj_set_width(row_3, LV_SIZE_CONTENT);
        lv_obj_set_height(row_3, LV_SIZE_CONTENT);
        lv_obj_set_flag(row_3, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_flag(row_3, LV_OBJ_FLAG_EVENT_BUBBLE, true);
        lv_obj_t * label_4 = label_create(row_3);
        lv_obj_set_height(label_4, LV_SIZE_CONTENT);
        lv_label_set_text(label_4, "8°");
        lv_obj_set_style_text_font(label_4, font_outfit_regular_64, 0);
        lv_obj_set_style_text_color(label_4, lv_color_hex(0x564500), 0);

        lv_obj_t * label_5 = label_create(row_3);
        lv_obj_set_height(label_5, 28);
        lv_label_set_text(label_5, "out");
        lv_obj_set_style_text_font(label_5, font_outfit_medium_20, 0);
        lv_obj_set_style_text_color(label_5, lv_color_hex(0x564500), 0);

        lv_obj_t * label_6 = label_create(card_0);
        lv_obj_set_width(label_6, LV_SIZE_CONTENT);
        lv_obj_set_height(label_6, LV_SIZE_CONTENT);
        lv_label_set_text(label_6, "21° in");
        lv_obj_set_style_text_font(label_6, font_outfit_medium_32, 0);
        lv_obj_set_style_text_line_space(label_6, 8, 0);
        lv_obj_set_style_text_color(label_6, lv_color_hex(0x564500), 0);
        lv_label_set_long_mode(label_6, LV_LABEL_LONG_MODE_CLIP);

        lv_obj_add_screen_create_event(card_0, LV_EVENT_CLICKED, smart_home_create, LV_SCREEN_LOAD_ANIM_NONE, 0, 0);

        lv_obj_t * card_1 = card_create(row_1);
        lv_obj_set_flex_flow(card_1, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_all(card_1, 16, 0);
        lv_obj_set_style_pad_row(card_1, 8, 0);
        lv_obj_set_width(card_1, 0);
        lv_obj_set_height(card_1, 250);
        lv_obj_set_flex_grow(card_1, 1);
        lv_obj_set_style_bg_color(card_1, CONST_LIGHTBLUE_GLOBAL, 0);
        lv_obj_set_style_radius(card_1, 24, 0);
        lv_obj_t * image_3 = image_create(card_1);
        lv_obj_set_flag(image_3, LV_OBJ_FLAG_IGNORE_LAYOUT, true);
        lv_obj_set_x(image_3, 8);
        lv_obj_set_y(image_3, 145);
        lv_obj_set_width(image_3, 210);
        lv_obj_set_height(image_3, 96);
        lv_image_set_src(image_3, image_car_small);
        lv_image_set_inner_align(image_3, LV_IMAGE_ALIGN_CONTAIN);

        lv_obj_t * row_4 = row_create(card_1, 0, 0, 0, 0, 8, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_width(row_4, LV_SIZE_CONTENT);
        lv_obj_set_height(row_4, LV_SIZE_CONTENT);
        lv_obj_set_flag(row_4, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_flag(row_4, LV_OBJ_FLAG_EVENT_BUBBLE, true);
        lv_obj_t * image_4 = image_create(row_4);
        lv_obj_set_width(image_4, 40);
        lv_obj_set_height(image_4, 40);
        lv_image_set_src(image_4, image_icon_1560);
        lv_obj_set_flag(image_4, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * label_7 = label_create(row_4);
        lv_label_set_text(label_7, "EV Charging");
        lv_obj_set_style_text_color(label_7, CONST_DARKBRIGHTBLUR_GLOBAL, 0);
        lv_obj_add_style(label_7, &style_cardtitle_global, 0);

        lv_obj_t * row_5 = row_create(card_1, 0, 0, 0, 0, 0, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_END);
        lv_obj_set_width(row_5, LV_SIZE_CONTENT);
        lv_obj_set_height(row_5, LV_SIZE_CONTENT);
        lv_obj_set_flag(row_5, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_flag(row_5, LV_OBJ_FLAG_EVENT_BUBBLE, true);
        lv_obj_t * label_8 = label_create(row_5);
        lv_obj_set_height(label_8, LV_SIZE_CONTENT);
        lv_label_bind_text(label_8, &subject_battery_pct, "%d");
        lv_obj_set_style_text_font(label_8, font_outfit_regular_64, 0);
        lv_obj_set_style_text_color(label_8, CONST_DARKBRIGHTBLUR_GLOBAL, 0);

        lv_obj_t * label_9 = label_create(row_5);
        lv_obj_set_height(label_9, 28);
        lv_label_set_text(label_9, "%");
        lv_obj_set_style_text_font(label_9, font_outfit_medium_20, 0);
        lv_obj_set_style_text_color(label_9, CONST_DARKBRIGHTBLUR_GLOBAL, 0);

        lv_obj_t * lv_bar_b_0 = lv_bar_b_create(card_1, &subject_battery_pct);
        lv_obj_set_width(lv_bar_b_0, lv_pct(100));
        lv_obj_set_height(lv_bar_b_0, 13);

        lv_obj_add_screen_create_event(card_1, LV_EVENT_CLICKED, ev_charging_create, LV_SCREEN_LOAD_ANIM_NONE, 0, 0);

        lv_obj_t * card_2 = card_create(row_1);
        lv_obj_set_flex_flow(card_2, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_hor(card_2, 16, 0);
        lv_obj_set_style_pad_ver(card_2, 16, 0);
        lv_obj_set_style_pad_row(card_2, 8, 0);
        lv_obj_set_width(card_2, 0);
        lv_obj_set_height(card_2, 250);
        lv_obj_set_flex_grow(card_2, 1);
        lv_obj_set_style_bg_color(card_2, CONST_LIGHTGREEN_GLOBAL, 0);
        lv_obj_set_style_radius(card_2, 24, 0);
        lv_obj_t * row_6 = row_create(card_2, 0, 0, 0, 0, 0, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_END);
        lv_obj_set_flag(row_6, LV_OBJ_FLAG_IGNORE_LAYOUT, true);
        lv_obj_set_x(row_6, 6);
        lv_obj_set_y(row_6, 40);
        lv_obj_set_width(row_6, LV_SIZE_CONTENT);
        lv_obj_set_height(row_6, LV_SIZE_CONTENT);
        lv_obj_set_flag(row_6, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_flag(row_6, LV_OBJ_FLAG_EVENT_BUBBLE, true);

        lv_obj_t * row_7 = row_create(card_2, 0, 0, 0, 0, 8, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_width(row_7, LV_SIZE_CONTENT);
        lv_obj_set_height(row_7, LV_SIZE_CONTENT);
        lv_obj_set_flag(row_7, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_flag(row_7, LV_OBJ_FLAG_EVENT_BUBBLE, true);
        lv_obj_t * image_5 = image_create(row_7);
        lv_obj_set_width(image_5, 40);
        lv_obj_set_height(image_5, 40);
        lv_image_set_src(image_5, image_icon_messages_19113);
        lv_obj_set_flag(image_5, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * label_10 = label_create(row_7);
        lv_label_set_text(label_10, "Messages");
        lv_obj_set_style_text_color(label_10, CONST_DARKGREEN_GLOBAL, 0);
        lv_obj_add_style(label_10, &style_cardtitle_global, 0);

        lv_obj_t * column_3 = column_create(card_2, 0, 0, 4, 4, 8, 1, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        lv_obj_set_width(column_3, lv_pct(100));
        lv_obj_set_height(column_3, 0);
        lv_obj_set_flag(column_3, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_flag(column_3, LV_OBJ_FLAG_EVENT_BUBBLE, true);
        lv_obj_t * image_6 = image_create(column_3);
        lv_obj_set_width(image_6, 56);
        lv_obj_set_height(image_6, 56);
        lv_image_set_src(image_6, image_avatar_lisa);

        lv_obj_t * label_11 = label_create(column_3);
        lv_obj_set_height(label_11, 24);
        lv_label_set_text(label_11, "8:32 - Liza");
        lv_obj_set_style_text_font(label_11, font_outfit_medium_16, 0);
        lv_obj_set_style_text_color(label_11, lv_color_hex(0x484242), 0);

        lv_obj_t * label_12 = label_create(column_3);
        lv_obj_set_width(label_12, lv_pct(100));
        lv_label_set_text(label_12, "Could you pick up milk on the way, babe?");
        lv_obj_set_style_text_font(label_12, font_outfit_medium_16, 0);
        lv_obj_set_style_text_line_space(label_12, 2, 0);
        lv_obj_set_style_text_color(label_12, lv_color_hex(0x484242), 0);
        lv_obj_set_style_text_opa(label_12, 64, 0);

        lv_obj_t * row_8 = row_create(card_2, 0, 0, 0, 0, 10, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_width(row_8, LV_SIZE_CONTENT);
        lv_obj_set_height(row_8, LV_SIZE_CONTENT);
        lv_obj_set_flag(row_8, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_flag(row_8, LV_OBJ_FLAG_EVENT_BUBBLE, true);
        lv_obj_t * card_3 = card_create(row_8);
        lv_obj_set_width(card_3, 12);
        lv_obj_set_height(card_3, 12);
        lv_obj_set_style_bg_color(card_3, lv_color_hex(0xEC4346), 0);
        lv_obj_set_style_shadow_width(card_3, 10, 0);
        lv_obj_set_style_shadow_color(card_3, lv_color_hex(0xEC4346), 0);
        lv_obj_set_style_shadow_opa(card_3, 163, 0);
        lv_obj_set_style_radius(card_3, 32767, 0);
        lv_obj_set_flag(card_3, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_flag(card_3, LV_OBJ_FLAG_EVENT_BUBBLE, true);

        lv_obj_t * label_13 = label_create(row_8);
        lv_label_set_text(label_13, "3 new");
        lv_obj_set_style_text_font(label_13, font_outfit_medium_20, 0);
        lv_obj_set_style_text_color(label_13, lv_color_hex(0x484242), 0);

        lv_obj_add_screen_create_event(card_2, LV_EVENT_CLICKED, messages_create, LV_SCREEN_LOAD_ANIM_NONE, 0, 0);

        the_root = lv_obj_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

