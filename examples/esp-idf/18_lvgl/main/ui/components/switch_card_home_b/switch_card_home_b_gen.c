/**
 * @file switch_card_home_b_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "switch_card_home_b_gen.h"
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

lv_obj_t * switch_card_home_b_create(lv_obj_t * parent)
{
    LV_TRACE_OBJ_CREATE("begin");

    static lv_style_t style_base;
    static lv_style_t style_indicator;
    static lv_style_t style_indicator_checked;
    static lv_style_t style_knob;

    static bool style_inited = false;

    if (!style_inited) {
        /*Init all styles*/
        lv_style_init(&style_base);
        lv_style_init(&style_indicator);
        lv_style_init(&style_indicator_checked);
        lv_style_init(&style_knob);

        lv_style_set_bg_color(&style_base, lv_color_hex(0x484242));
        lv_style_set_bg_opa(&style_base, (255 * 100 / 100));
        lv_style_set_radius(&style_base, 32767);
        lv_style_set_radius(&style_indicator, 32767);
        lv_style_set_bg_color(&style_indicator_checked, lv_color_hex(0x484242));
        lv_style_set_bg_opa(&style_indicator_checked, (255 * 100 / 100));
        lv_style_set_bg_color(&style_knob, CONST_WHITE_GLOBAL);
        lv_style_set_radius(&style_knob, 32767);

        style_inited = true;
    }


    lv_obj_t * the_root = NULL;

    #if LVGL_UI_PROJECT_CHECK_COMPILE_TARGET(LVGL_UI_PROJECT_TARGET_ALL)
    if (lvgl_ui_project_check_target(LVGL_UI_PROJECT_TARGET_ALL)) {
        lv_obj_t * switch_0 = switch_create(parent);
        lv_obj_set_name_static(switch_0, "switch_card_home_b_#");
        lv_obj_set_width(switch_0, 48);
        lv_obj_set_height(switch_0, 28);

        lv_obj_add_style(switch_0, &style_base, 0);
        lv_obj_add_style(switch_0, &style_indicator, LV_PART_INDICATOR);
        lv_obj_add_style(switch_0, &style_indicator_checked, LV_PART_INDICATOR | LV_STATE_CHECKED);
        lv_obj_add_style(switch_0, &style_knob, LV_PART_KNOB);

        the_root = switch_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

