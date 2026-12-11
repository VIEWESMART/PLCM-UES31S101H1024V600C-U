/**
 * @file messages_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "messages_gen.h"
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

lv_obj_t * messages_create(void)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if LVGL_UI_PROJECT_CHECK_COMPILE_TARGET(LVGL_UI_PROJECT_TARGET_ALL)
    if (lvgl_ui_project_check_target(LVGL_UI_PROJECT_TARGET_ALL)) {
        lv_obj_t * lv_obj_0 = lv_obj_create(NULL);
        lv_obj_set_name_static(lv_obj_0, "messages_#");
        lv_obj_set_flex_flow(lv_obj_0, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_pad_all(lv_obj_0, 0, 0);
        lv_obj_set_style_pad_column(lv_obj_0, 0, 0);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_add_style(lv_obj_0, &style_screen_base_global, 0);
        sidebar_create(lv_obj_0, false, false, true);

        lv_obj_t * column_0 = column_create(lv_obj_0, 16, 16, 8, 12, 12, 1, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        lv_obj_set_width(column_0, 0);
        lv_obj_set_height(column_0, lv_pct(100));
        titlebar_create(column_0);

        lv_obj_t * column_1 = column_create(column_0, 0, 0, 0, 0, 8, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        lv_obj_set_width(column_1, LV_SIZE_CONTENT);
        lv_obj_set_height(column_1, LV_SIZE_CONTENT);
        lv_obj_t * label_0 = label_create(column_1);
        lv_obj_set_height(label_0, LV_SIZE_CONTENT);
        lv_label_set_text(label_0, "Messages");
        lv_obj_set_style_text_color(label_0, CONST_DARKGREEN_GLOBAL, 0);
        lv_obj_add_style(label_0, &style_pagetitle_global, 0);

        lv_obj_t * row_0 = row_create(column_0, 0, 0, 0, 0, 16, 1, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_END);
        lv_obj_set_width(row_0, lv_pct(100));
        lv_obj_set_height(row_0, 0);
        lv_obj_t * tile_0 = tile_create(row_0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, false);
        lv_obj_set_style_pad_row(tile_0, 12, 0);
        lv_obj_set_width(tile_0, 0);
        lv_obj_set_height(tile_0, lv_pct(100));
        lv_obj_set_flex_grow(tile_0, 1);
        lv_obj_t * row_1 = row_create(tile_0, 0, 0, 0, 0, 8, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_width(row_1, LV_SIZE_CONTENT);
        lv_obj_set_height(row_1, LV_SIZE_CONTENT);
        lv_obj_t * image_0 = image_create(row_1);
        lv_obj_set_width(image_0, 40);
        lv_obj_set_height(image_0, 40);
        lv_image_set_src(image_0, image_icon_inbox_39447);
        lv_obj_set_flag(image_0, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * label_1 = label_create(row_1);
        lv_label_set_text(label_1, "Inbox");
        lv_obj_set_style_text_color(label_1, lv_color_hex(0x484242), 0);
        lv_obj_add_style(label_1, &style_cardtitle_global, 0);

        lv_obj_t * card_0 = card_create(row_0);
        lv_obj_set_flex_flow(card_0, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_left(card_0, 24, 0);
        lv_obj_set_style_pad_right(card_0, 0, 0);
        lv_obj_set_style_pad_top(card_0, 24, 0);
        lv_obj_set_style_pad_bottom(card_0, 32, 0);
        lv_obj_set_style_pad_row(card_0, 0, 0);
        lv_obj_set_width(card_0, 0);
        lv_obj_set_height(card_0, lv_pct(100));
        lv_obj_set_flex_grow(card_0, 1);
        lv_obj_set_style_bg_color(card_0, lv_color_hex(0xFFFEF9), 0);
        lv_obj_set_style_radius(card_0, 24, 0);
        lv_obj_t * row_2 = row_create(card_0, 0, 0, 0, 12, 8, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_width(row_2, LV_SIZE_CONTENT);
        lv_obj_set_height(row_2, LV_SIZE_CONTENT);
        lv_obj_t * image_1 = image_create(row_2);
        lv_obj_set_width(image_1, 40);
        lv_obj_set_height(image_1, 40);
        lv_image_set_src(image_1, image_icon_contacts_39456);
        lv_obj_set_flag(image_1, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * label_2 = label_create(row_2);
        lv_label_set_text(label_2, "Contacts");
        lv_obj_set_style_text_color(label_2, lv_color_hex(0x484242), 0);
        lv_obj_add_style(label_2, &style_cardtitle_global, 0);

        lv_obj_t * row_3 = row_create(card_0, 0, 0, 12, 12, 12, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_width(row_3, lv_pct(100));
        lv_obj_set_height(row_3, LV_SIZE_CONTENT);
        lv_obj_t * container_0 = container_create(row_3);
        lv_obj_set_flex_flow(container_0, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_flex_main_place(container_0, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_cross_place(container_0, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_track_place(container_0, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(container_0, 0, 0);
        lv_obj_set_style_pad_row(container_0, 0, 0);
        lv_obj_set_width(container_0, 40);
        lv_obj_set_height(container_0, 40);
        lv_obj_set_style_radius(container_0, 24, 0);
        lv_obj_set_style_clip_corner(container_0, true, 0);
        lv_obj_t * image_2 = image_create(container_0);
        lv_obj_set_flag(image_2, LV_OBJ_FLAG_IGNORE_LAYOUT, true);
        lv_obj_set_align(image_2, LV_ALIGN_CENTER);
        lv_obj_set_x(image_2, 0);
        lv_obj_set_y(image_2, 0);
        lv_obj_set_width(image_2, 40);
        lv_obj_set_height(image_2, 40);
        lv_image_set_src(image_2, image_img_b104a28a);

        lv_obj_t * column_2 = column_create(row_3, 0, 0, 0, 0, 0, 1, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        lv_obj_set_width(column_2, 0);
        lv_obj_set_height(column_2, LV_SIZE_CONTENT);
        lv_obj_t * label_3 = label_create(column_2);
        lv_obj_set_height(label_3, 20);
        lv_label_set_text(label_3, "Frank La Roux");
        lv_obj_set_style_text_font(label_3, font_outfit_medium_16, 0);
        lv_obj_set_style_text_color(label_3, lv_color_hex(0x484242), 0);

        lv_obj_t * label_4 = label_create(column_2);
        lv_obj_set_height(label_4, 20);
        lv_label_set_text(label_4, "frank@myway.com");
        lv_obj_set_style_text_font(label_4, font_outfit_medium_14, 0);
        lv_obj_set_style_text_color(label_4, lv_color_hex(0x484242), 0);
        lv_obj_set_style_text_opa(label_4, 153, 0);

        lv_obj_t * list_item_0 = list_item_create(card_0);
        lv_obj_set_width(list_item_0, lv_pct(100));

        lv_obj_t * list_item_1 = list_item_create(card_0);
        lv_obj_set_width(list_item_1, lv_pct(100));

        lv_obj_t * list_item_2 = list_item_create(card_0);
        lv_obj_set_width(list_item_2, lv_pct(100));

        lv_obj_t * list_item_3 = list_item_create(card_0);
        lv_obj_set_width(list_item_3, lv_pct(100));

        lv_obj_t * list_item_4 = list_item_create(card_0);
        lv_obj_set_width(list_item_4, lv_pct(100));

        lv_obj_t * card_1 = card_create(row_0);
        lv_obj_set_flex_flow(card_1, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_flex_main_place(card_1, LV_FLEX_ALIGN_SPACE_BETWEEN, 0);
        lv_obj_set_style_pad_all(card_1, 24, 0);
        lv_obj_set_style_pad_row(card_1, 12, 0);
        lv_obj_set_width(card_1, 0);
        lv_obj_set_height(card_1, lv_pct(100));
        lv_obj_set_flex_grow(card_1, 1);
        lv_obj_set_style_bg_color(card_1, CONST_MEDIUMGREEN_GLOBAL, 0);
        lv_obj_set_style_radius(card_1, 24, 0);
        lv_obj_t * row_4 = row_create(card_1, 0, 0, 0, 0, 8, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_width(row_4, LV_SIZE_CONTENT);
        lv_obj_set_height(row_4, LV_SIZE_CONTENT);
        lv_obj_t * image_3 = image_create(row_4);
        lv_obj_set_width(image_3, 40);
        lv_obj_set_height(image_3, 40);
        lv_image_set_src(image_3, image_icon_contact_39453);
        lv_obj_set_flag(image_3, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * label_5 = label_create(row_4);
        lv_label_set_text(label_5, "Contact details");
        lv_obj_set_style_text_color(label_5, CONST_DARKGREEN_GLOBAL, 0);
        lv_obj_add_style(label_5, &style_cardtitle_global, 0);

        lv_obj_t * column_3 = column_create(card_1, 0, 0, 0, 0, 20, 1, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_width(column_3, lv_pct(100));
        lv_obj_set_height(column_3, 0);
        lv_obj_t * container_1 = container_create(column_3);
        lv_obj_set_width(container_1, 120);
        lv_obj_set_height(container_1, 120);
        lv_obj_set_style_radius(container_1, 100, 0);
        lv_obj_set_style_clip_corner(container_1, true, 0);
        lv_obj_t * image_4 = image_create(container_1);
        lv_obj_set_x(image_4, 0);
        lv_obj_set_y(image_4, 0);
        lv_obj_set_width(image_4, 120);
        lv_obj_set_height(image_4, 120);
        lv_image_set_src(image_4, image_img_1490ed9d);
        lv_obj_set_style_radius(image_4, 100, 0);

        lv_obj_t * row_5 = row_create(column_3, 0, 0, 0, 0, 16, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_width(row_5, LV_SIZE_CONTENT);
        lv_obj_set_height(row_5, LV_SIZE_CONTENT);
        lv_obj_t * row_6 = row_create(row_5, 12, 12, 12, 12, 10, 0, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_width(row_6, LV_SIZE_CONTENT);
        lv_obj_set_height(row_6, LV_SIZE_CONTENT);
        lv_obj_t * image_5 = image_create(row_6);
        lv_obj_set_width(image_5, 40);
        lv_obj_set_height(image_5, 40);
        lv_image_set_src(image_5, image_icon_button_40509);
        lv_obj_set_flag(image_5, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * card_2 = card_create(row_5);
        lv_obj_set_width(card_2, 64);
        lv_obj_set_height(card_2, 64);
        lv_obj_set_style_radius(card_2, 100, 0);
        lv_obj_t * image_6 = image_create(card_2);
        lv_obj_set_x(image_6, 12);
        lv_obj_set_y(image_6, 12);
        lv_obj_set_width(image_6, 40);
        lv_obj_set_height(image_6, 40);
        lv_image_set_src(image_6, image_icon_button_filled_40512);
        lv_obj_set_flag(image_6, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * row_7 = row_create(row_5, 12, 12, 12, 12, 10, 0, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_width(row_7, LV_SIZE_CONTENT);
        lv_obj_set_height(row_7, LV_SIZE_CONTENT);
        lv_obj_t * image_7 = image_create(row_7);
        lv_obj_set_width(image_7, 40);
        lv_obj_set_height(image_7, 40);
        lv_image_set_src(image_7, image_icon_button_40515);
        lv_obj_set_flag(image_7, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * column_4 = column_create(column_3, 0, 0, 0, 0, 4, 0, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_width(column_4, LV_SIZE_CONTENT);
        lv_obj_set_height(column_4, LV_SIZE_CONTENT);
        lv_obj_t * label_6 = label_create(column_4);
        lv_obj_set_height(label_6, LV_SIZE_CONTENT);
        lv_label_set_text(label_6, "Noah Davis");
        lv_obj_set_style_text_font(label_6, font_outfit_medium_32, 0);
        lv_obj_set_style_text_color(label_6, CONST_DARKGREEN_GLOBAL, 0);
        lv_obj_set_style_text_align(label_6, LV_TEXT_ALIGN_CENTER, 0);

        lv_obj_t * label_7 = label_create(column_4);
        lv_label_set_text(label_7, "noah.davis@gmail.com\n+1 45 678 45 56");
        lv_obj_set_style_text_font(label_7, font_outfit_medium_16, 0);
        lv_obj_set_style_text_line_space(label_7, 4, 0);
        lv_obj_set_style_text_color(label_7, CONST_DARKGREEN_GLOBAL, 0);
        lv_obj_set_style_text_opa(label_7, 153, 0);
        lv_obj_set_style_text_align(label_7, LV_TEXT_ALIGN_CENTER, 0);

        the_root = lv_obj_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

