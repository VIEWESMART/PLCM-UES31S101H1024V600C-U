/**
 * @file lvgl_ui_project_gen.h
 */

#ifndef LVGL_PRO_LVGL_UI_PROJECT_GEN_H
#define LVGL_PRO_LVGL_UI_PROJECT_GEN_H

#ifndef UI_SUBJECT_STRING_LENGTH
#define UI_SUBJECT_STRING_LENGTH 256
#endif

#ifdef __cplusplus
extern "C" {
#endif

/*********************
 *      INCLUDES
 *********************/

#ifdef LV_LVGL_H_INCLUDE_SIMPLE
    #include "lvgl.h"
    #include "lvgl_private.h"
#else
    #include "lvgl/lvgl.h"
    #include "lvgl/lvgl_private.h"
#endif

#if defined(LV_USE_XML) && LV_USE_XML
    #include "lv_xml/lv_xml.h"
#endif



/* Prototypes for target functions, needed by responsive const definitions */

void lvgl_ui_project_set_target(uint32_t target);
uint32_t lvgl_ui_project_get_target(void);
bool lvgl_ui_project_check_target(uint32_t target);

/*********************
 *      DEFINES
 *********************/

#define LVGL_UI_PROJECT_TARGET_UNDEFINED  (0 << 1)
#define LVGL_UI_PROJECT_TARGET_TARGET1    (1 << 1)
#define LVGL_UI_PROJECT_TARGET_ALL        0x0FFFFFFF

/* By default compile for all targets, allowing to switch to any targets at runtime */
#ifndef LVGL_UI_PROJECT_COMPILE_TARGET
#define LVGL_UI_PROJECT_COMPILE_TARGET LVGL_UI_PROJECT_TARGET_ALL
#endif

#define LVGL_UI_PROJECT_CHECK_COMPILE_TARGET(target) (LVGL_UI_PROJECT_COMPILE_TARGET & (target) ? 1 : 0)

#define CONST_ACTIVE_MENU_COLOR_GLOBAL lv_color_hex(0xBD7C0C)
#define CONST_MENU_ITEM_COLOR_GLOBAL lv_color_hex(0x484242)
#define CONST_LIGHTGREEN_GLOBAL lv_color_hex(0xE3F5DB)
#define CONST_LIGHTBLUE_GLOBAL lv_color_hex(0xDDE5F2)
#define CONST_DARKYELLOW_GLOBAL lv_color_hex(0xF6EAB8)
#define CONST_MEDIUMGREEN_GLOBAL lv_color_hex(0x98D79A)
#define CONST_MEDIUMBLUE_GLOBAL lv_color_hex(0xC0D4F4)
#define CONST_DARKBRIGHTBLUR_GLOBAL lv_color_hex(0x003199)
#define CONST_DARKGREEN_GLOBAL lv_color_hex(0x0E3E02)
#define CONST_WHITE_GLOBAL lv_color_hex(0xFFFFFF)
#define CONST_BASELIB_ACCENT_GLOBAL lv_color_hex(0x70609C)
#define CONST_BASELIB_ACCENT_TEXT_GLOBAL lv_color_hex(0xFFFFFF)
#define CONST_BASELIB_RADIUS_GLOBAL 8
#define CONST_BASELIB_UNIT_SM_GLOBAL 4


#ifndef LV_XML_EVAL_STRING_BUF_SIZE
    #define LV_XML_EVAL_STRING_BUF_SIZE 256
#endif

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 * GLOBAL VARIABLES
 **********************/

/*-------------------
 * Permanent screens
 *------------------*/

/*----------------
 * Global styles
 *----------------*/

extern lv_style_t style_pagetitle_global;
extern lv_style_t style_cardtitle_global;
extern lv_style_t style_cardtitlesmall_global;
extern lv_style_t style_cardsmallsubtitle_global;
extern lv_style_t style_screen_base_global;

/*----------------
 * Fonts
 *----------------*/

/* Targets: any */
extern lv_font_t * font_outfit_medium_64;
extern lv_font_t * font_outfit_medium_20;
extern lv_font_t * font_outfit_medium_16;
extern lv_font_t * font_outfit_medium_14;
extern lv_font_t * font_outfit_regular_96;
extern lv_font_t * font_outfit_medium_32;
extern lv_font_t * font_outfit_regular_64;
extern lv_font_t * font_outfit_semibold_12;
extern lv_font_t * font_outfit_medium_48;


/*----------------
 * Images
 *----------------*/

/* Targets: any */
extern const void * image_img_1490ed9d;
extern const void * image_sidebar_552343_240x120;
extern const void * image_car_small;
extern const void * image_avatar_lisa;
extern const void * image_car_large;
extern const void * image_7;
extern const void * image_8;
extern const void * image_img_610932fc;
extern const void * image_sidebar_19228;
extern const void * image_gemini_generated_image_brfua5brfua5brfu_1_19100;
extern const void * image_gemini_generated_image_brfua5brfua5brfu_1_39415;
extern const void * image_img_b104a28a;
extern const void * image_icon_1560;
extern const void * image_icon_1561;
extern const void * image_icon_wifi_6344;
extern const void * image_icon_inbox_39447;
extern const void * image_icon_contacts_39456;
extern const void * image_icon_contact_39453;
extern const void * image_icon_button_40509;
extern const void * image_icon_button_40515;
extern const void * image_icon_button_40615;
extern const void * image_icon_button_40618;
extern const void * image_icon_button_40625;
extern const void * image_icon_button_40628;
extern const void * image_icon_button_filled_40512;
extern const void * image_icon_smart_home_19110;
extern const void * image_icon_messages_19113;
extern const void * image_icon_range_38345;
extern const void * image_icon_chart_38355;
extern const void * image_icon_temp_39463;
extern const void * image_icon_weather_39459;
extern const void * image_icon_pause_40622;
extern const void * image_icon_play_8341;
extern const void * image_icon_spotify;
extern const void * image_icon_wifi;
extern const void * image_icon_back_078104;
extern const void * image_icon_207890;
extern const void * image_vec_2078_67;
extern const void * image_vec_2078_80;

/*----------------
 * Subjects
 *----------------*/

extern lv_subject_t subject_battery_pct;
extern lv_subject_t subject_vacuum_battery_pct;

/**********************
 * GLOBAL PROTOTYPES
 **********************/

/*----------------
 * Event Callbacks
 *----------------*/

/**
 * Initialize the component library
 */

void lvgl_ui_project_init_gen(const char * asset_path);

/**********************
 *      MACROS
 **********************/

/**********************
 *   POST INCLUDES
 **********************/

/*Include all the widgets, components and screens of this library*/
#include "components/base/bar/bar_gen.h"
#include "components/base/card/card_gen.h"
#include "components/base/column/column_gen.h"
#include "components/base/container/container_gen.h"
#include "components/base/image/image_gen.h"
#include "components/base/label/label_gen.h"
#include "components/base/panel/panel_gen.h"
#include "components/base/row/row_gen.h"
#include "components/base/switch/switch_gen.h"
#include "components/derived/tile_2/tile_2_gen.h"
#include "components/derived/tile/tile_gen.h"
#include "components/evcharging/evcharging_gen.h"
#include "components/list_item/list_item_gen.h"
#include "components/lv_bar_b/lv_bar_b_gen.h"
#include "components/lv_bar_c/lv_bar_c_gen.h"
#include "components/messages_b/messages_b_gen.h"
#include "components/sidebar/sidebar_gen.h"
#include "components/smarthome/smarthome_gen.h"
#include "components/switch_card_home_b/switch_card_home_b_gen.h"
#include "components/switch_card_home/switch_card_home_gen.h"
#include "components/titlebar/titlebar_gen.h"
#include "screens/ev_charging_gen.h"
#include "screens/frame_7_gen.h"
#include "screens/messages_gen.h"
#include "screens/smart_home_gen.h"

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /*LVGL_PRO_LVGL_UI_PROJECT_GEN_H*/