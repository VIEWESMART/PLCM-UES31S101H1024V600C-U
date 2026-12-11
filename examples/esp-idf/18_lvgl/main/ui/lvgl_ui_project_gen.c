/**
 * @file lvgl_ui_project_gen.c
 */

/*********************
 *      INCLUDES
 *********************/

#include "lvgl_ui_project_gen.h"

#if defined(LV_USE_XML) && LV_USE_XML
#endif /* LV_USE_XML */

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/

static void check_font(lv_font_t ** font, const char * name);

/**********************
 *  STATIC VARIABLES
 **********************/

static uint32_t lvgl_ui_project_target = LVGL_UI_PROJECT_TARGET_ALL;

/*----------------
 * Translations
 *----------------*/

#ifndef LV_EDITOR_PREVIEW
    static const char * translation_languages[] = {"en", "de", NULL};
    static const char * translation_tags[] = {"dog", "cat", "house", NULL};
    static const char * translation_texts[] = {
        "This is a dog", "Das ist ein Hund", /* dog */
        "A curious little cat", "Eine neugierige kleine Katze", /* cat */
        "The house is cozy and warm", "Das Haus ist gemütlich und warm", /* house */
    };
#endif

/**********************
 *  GLOBAL VARIABLES
 **********************/

/*--------------------
 *  Permanent screens
 *-------------------*/

/*----------------
 * Fonts
 *----------------*/

lv_font_t * font_outfit_medium_64;
lv_font_t * font_outfit_medium_20;
lv_font_t * font_outfit_medium_16;
lv_font_t * font_outfit_medium_14;
lv_font_t * font_outfit_regular_96;
lv_font_t * font_outfit_medium_32;
lv_font_t * font_outfit_regular_64;
lv_font_t * font_outfit_semibold_12;
lv_font_t * font_outfit_medium_48;

/*----------------
 * Images
 *----------------*/

/* Targets: any */
const void * image_img_1490ed9d = NULL;
extern const void * image_img_1490ed9d_data;
const void * image_sidebar_552343_240x120 = NULL;
extern const void * image_sidebar_552343_240x120_data;
const void * image_car_small = NULL;
extern const void * image_car_small_data;
const void * image_avatar_lisa = NULL;
extern const void * image_avatar_lisa_data;
const void * image_car_large = NULL;
extern const void * image_car_large_data;
const void * image_7 = NULL;
extern const void * image_7_data;
const void * image_8 = NULL;
extern const void * image_8_data;
const void * image_img_610932fc = NULL;
extern const void * image_img_610932fc_data;
const void * image_sidebar_19228 = NULL;
extern const void * image_sidebar_19228_data;
const void * image_gemini_generated_image_brfua5brfua5brfu_1_19100 = NULL;
extern const void * image_gemini_generated_image_brfua5brfua5brfu_1_19100_data;
const void * image_gemini_generated_image_brfua5brfua5brfu_1_39415 = NULL;
extern const void * image_gemini_generated_image_brfua5brfua5brfu_1_39415_data;
const void * image_img_b104a28a = NULL;
extern const void * image_img_b104a28a_data;
const void * image_icon_1560 = NULL;
extern const void * image_icon_1560_data;
const void * image_icon_1561 = NULL;
extern const void * image_icon_1561_data;
const void * image_icon_wifi_6344 = NULL;
extern const void * image_icon_wifi_6344_data;
const void * image_icon_inbox_39447 = NULL;
extern const void * image_icon_inbox_39447_data;
const void * image_icon_contacts_39456 = NULL;
extern const void * image_icon_contacts_39456_data;
const void * image_icon_contact_39453 = NULL;
extern const void * image_icon_contact_39453_data;
const void * image_icon_button_40509 = NULL;
extern const void * image_icon_button_40509_data;
const void * image_icon_button_40515 = NULL;
extern const void * image_icon_button_40515_data;
const void * image_icon_button_40615 = NULL;
extern const void * image_icon_button_40615_data;
const void * image_icon_button_40618 = NULL;
extern const void * image_icon_button_40618_data;
const void * image_icon_button_40625 = NULL;
extern const void * image_icon_button_40625_data;
const void * image_icon_button_40628 = NULL;
extern const void * image_icon_button_40628_data;
const void * image_icon_button_filled_40512 = NULL;
extern const void * image_icon_button_filled_40512_data;
const void * image_icon_smart_home_19110 = NULL;
extern const void * image_icon_smart_home_19110_data;
const void * image_icon_messages_19113 = NULL;
extern const void * image_icon_messages_19113_data;
const void * image_icon_range_38345 = NULL;
extern const void * image_icon_range_38345_data;
const void * image_icon_chart_38355 = NULL;
extern const void * image_icon_chart_38355_data;
const void * image_icon_temp_39463 = NULL;
extern const void * image_icon_temp_39463_data;
const void * image_icon_weather_39459 = NULL;
extern const void * image_icon_weather_39459_data;
const void * image_icon_pause_40622 = NULL;
extern const void * image_icon_pause_40622_data;
const void * image_icon_play_8341 = NULL;
extern const void * image_icon_play_8341_data;
const void * image_icon_spotify = NULL;
extern const void * image_icon_spotify_data;
const void * image_icon_wifi = NULL;
extern const void * image_icon_wifi_data;
const void * image_icon_back_078104 = NULL;
extern const void * image_icon_back_078104_data;
const void * image_icon_207890 = NULL;
extern const void * image_icon_207890_data;
const void * image_vec_2078_67 = NULL;
extern const void * image_vec_2078_67_data;
const void * image_vec_2078_80 = NULL;
extern const void * image_vec_2078_80_data;

/*----------------
 * Global styles
 *----------------*/

lv_style_t style_pagetitle_global;
lv_style_t style_cardtitle_global;
lv_style_t style_cardtitlesmall_global;
lv_style_t style_cardsmallsubtitle_global;
lv_style_t style_screen_base_global;

/*----------------
 * Subjects
 *----------------*/

lv_subject_t subject_battery_pct;
lv_subject_t subject_vacuum_battery_pct;

/**********************
 *      MACROS
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

void lvgl_ui_project_init_gen(const char * asset_path)
{
    char buf[256];

    /* When running from the editor the theme set from the XML should overwrite this */
#if !defined(LV_EDITOR_PREVIEW)
#if LV_USE_THEME_SIMPLE
    lv_display_t * disp = lv_display_get_default();
    lv_theme_t * th = lv_theme_simple_init(disp);
    lv_display_set_theme(disp, th);
#else
    LV_LOG_WARN("Simple theme is selected in project.xml but LV_USE_THEME_SIMPLE is disabled");
#endif
#endif /*LV_EDITOR_PREVIEW*/


    /*----------------
     * Fonts
     *----------------*/

    /* Targets: any */

    #if LVGL_UI_PROJECT_CHECK_COMPILE_TARGET(LVGL_UI_PROJECT_TARGET_ALL)
    if (lvgl_ui_project_check_target(LVGL_UI_PROJECT_TARGET_ALL)) {
        if (!font_outfit_medium_64) {
            /* font_outfit_medium_64 */
            /* create bin font 'font_outfit_medium_64' from file */
            lv_snprintf(buf, 256, "%s%s", asset_path, "fonts/font_outfit_medium_64.bin");
            font_outfit_medium_64 = lv_binfont_create(buf);

        }
        if (!font_outfit_medium_20) {
            /* font_outfit_medium_20 */
            /* create bin font 'font_outfit_medium_20' from file */
            lv_snprintf(buf, 256, "%s%s", asset_path, "fonts/font_outfit_medium_20.bin");
            font_outfit_medium_20 = lv_binfont_create(buf);

        }
        if (!font_outfit_medium_16) {
            /* font_outfit_medium_16 */
            /* create bin font 'font_outfit_medium_16' from file */
            lv_snprintf(buf, 256, "%s%s", asset_path, "fonts/font_outfit_medium_16.bin");
            font_outfit_medium_16 = lv_binfont_create(buf);

        }
        if (!font_outfit_medium_14) {
            /* font_outfit_medium_14 */
            /* create bin font 'font_outfit_medium_14' from file */
            lv_snprintf(buf, 256, "%s%s", asset_path, "fonts/font_outfit_medium_14.bin");
            font_outfit_medium_14 = lv_binfont_create(buf);

        }
        if (!font_outfit_regular_96) {
            /* font_outfit_regular_96 */
            /* create bin font 'font_outfit_regular_96' from file */
            lv_snprintf(buf, 256, "%s%s", asset_path, "fonts/font_outfit_regular_96.bin");
            font_outfit_regular_96 = lv_binfont_create(buf);

        }
        if (!font_outfit_medium_32) {
            /* font_outfit_medium_32 */
            /* create bin font 'font_outfit_medium_32' from file */
            lv_snprintf(buf, 256, "%s%s", asset_path, "fonts/font_outfit_medium_32.bin");
            font_outfit_medium_32 = lv_binfont_create(buf);

        }
        if (!font_outfit_regular_64) {
            /* font_outfit_regular_64 */
            /* create bin font 'font_outfit_regular_64' from file */
            lv_snprintf(buf, 256, "%s%s", asset_path, "fonts/font_outfit_regular_64.bin");
            font_outfit_regular_64 = lv_binfont_create(buf);

        }
        if (!font_outfit_semibold_12) {
            /* font_outfit_semibold_12 */
            /* create bin font 'font_outfit_semibold_12' from file */
            lv_snprintf(buf, 256, "%s%s", asset_path, "fonts/font_outfit_semibold_12.bin");
            font_outfit_semibold_12 = lv_binfont_create(buf);

        }
        if (!font_outfit_medium_48) {
            /* font_outfit_medium_48 */
            /* create bin font 'font_outfit_medium_48' from file */
            lv_snprintf(buf, 256, "%s%s", asset_path, "fonts/font_outfit_medium_48.bin");
            font_outfit_medium_48 = lv_binfont_create(buf);

        }
    }
    #endif

    /*----------------
     * Images
     *----------------*/

    /* Targets: any */
    #if LVGL_UI_PROJECT_CHECK_COMPILE_TARGET(LVGL_UI_PROJECT_TARGET_ALL)
    if (lvgl_ui_project_check_target(LVGL_UI_PROJECT_TARGET_ALL)) {
        /* image_img_1490ed9d */
        if (!image_img_1490ed9d) {
            image_img_1490ed9d = &image_img_1490ed9d_data;
        }
        /* image_sidebar_552343_240x120 */
        if (!image_sidebar_552343_240x120) {
            image_sidebar_552343_240x120 = &image_sidebar_552343_240x120_data;
        }
        /* image_car_small */
        if (!image_car_small) {
            image_car_small = &image_car_small_data;
        }
        /* image_avatar_lisa */
        if (!image_avatar_lisa) {
            image_avatar_lisa = &image_avatar_lisa_data;
        }
        /* image_car_large */
        if (!image_car_large) {
            image_car_large = &image_car_large_data;
        }
        /* image_7 */
        if (!image_7) {
            image_7 = &image_7_data;
        }
        /* image_8 */
        if (!image_8) {
            image_8 = &image_8_data;
        }
        /* image_img_610932fc */
        if (!image_img_610932fc) {
            image_img_610932fc = &image_img_610932fc_data;
        }
        /* image_sidebar_19228 */
        if (!image_sidebar_19228) {
            image_sidebar_19228 = &image_sidebar_19228_data;
        }
        /* image_gemini_generated_image_brfua5brfua5brfu_1_19100 */
        if (!image_gemini_generated_image_brfua5brfua5brfu_1_19100) {
            image_gemini_generated_image_brfua5brfua5brfu_1_19100 = &image_gemini_generated_image_brfua5brfua5brfu_1_19100_data;
        }
        /* image_gemini_generated_image_brfua5brfua5brfu_1_39415 */
        if (!image_gemini_generated_image_brfua5brfua5brfu_1_39415) {
            image_gemini_generated_image_brfua5brfua5brfu_1_39415 = &image_gemini_generated_image_brfua5brfua5brfu_1_39415_data;
        }
        /* image_img_b104a28a */
        if (!image_img_b104a28a) {
            image_img_b104a28a = &image_img_b104a28a_data;
        }
        /* image_icon_1560 */
        if (!image_icon_1560) {
            image_icon_1560 = &image_icon_1560_data;
        }
        /* image_icon_1561 */
        if (!image_icon_1561) {
            image_icon_1561 = &image_icon_1561_data;
        }
        /* image_icon_wifi_6344 */
        if (!image_icon_wifi_6344) {
            image_icon_wifi_6344 = &image_icon_wifi_6344_data;
        }
        /* image_icon_inbox_39447 */
        if (!image_icon_inbox_39447) {
            image_icon_inbox_39447 = &image_icon_inbox_39447_data;
        }
        /* image_icon_contacts_39456 */
        if (!image_icon_contacts_39456) {
            image_icon_contacts_39456 = &image_icon_contacts_39456_data;
        }
        /* image_icon_contact_39453 */
        if (!image_icon_contact_39453) {
            image_icon_contact_39453 = &image_icon_contact_39453_data;
        }
        /* image_icon_button_40509 */
        if (!image_icon_button_40509) {
            image_icon_button_40509 = &image_icon_button_40509_data;
        }
        /* image_icon_button_40515 */
        if (!image_icon_button_40515) {
            image_icon_button_40515 = &image_icon_button_40515_data;
        }
        /* image_icon_button_40615 */
        if (!image_icon_button_40615) {
            image_icon_button_40615 = &image_icon_button_40615_data;
        }
        /* image_icon_button_40618 */
        if (!image_icon_button_40618) {
            image_icon_button_40618 = &image_icon_button_40618_data;
        }
        /* image_icon_button_40625 */
        if (!image_icon_button_40625) {
            image_icon_button_40625 = &image_icon_button_40625_data;
        }
        /* image_icon_button_40628 */
        if (!image_icon_button_40628) {
            image_icon_button_40628 = &image_icon_button_40628_data;
        }
        /* image_icon_button_filled_40512 */
        if (!image_icon_button_filled_40512) {
            image_icon_button_filled_40512 = &image_icon_button_filled_40512_data;
        }
        /* image_icon_smart_home_19110 */
        if (!image_icon_smart_home_19110) {
            image_icon_smart_home_19110 = &image_icon_smart_home_19110_data;
        }
        /* image_icon_messages_19113 */
        if (!image_icon_messages_19113) {
            image_icon_messages_19113 = &image_icon_messages_19113_data;
        }
        /* image_icon_range_38345 */
        if (!image_icon_range_38345) {
            image_icon_range_38345 = &image_icon_range_38345_data;
        }
        /* image_icon_chart_38355 */
        if (!image_icon_chart_38355) {
            image_icon_chart_38355 = &image_icon_chart_38355_data;
        }
        /* image_icon_temp_39463 */
        if (!image_icon_temp_39463) {
            image_icon_temp_39463 = &image_icon_temp_39463_data;
        }
        /* image_icon_weather_39459 */
        if (!image_icon_weather_39459) {
            image_icon_weather_39459 = &image_icon_weather_39459_data;
        }
        /* image_icon_pause_40622 */
        if (!image_icon_pause_40622) {
            image_icon_pause_40622 = &image_icon_pause_40622_data;
        }
        /* image_icon_play_8341 */
        if (!image_icon_play_8341) {
            image_icon_play_8341 = &image_icon_play_8341_data;
        }
        /* image_icon_spotify */
        if (!image_icon_spotify) {
            image_icon_spotify = &image_icon_spotify_data;
        }
        /* image_icon_wifi */
        if (!image_icon_wifi) {
            image_icon_wifi = &image_icon_wifi_data;
        }
        /* image_icon_back_078104 */
        if (!image_icon_back_078104) {
            image_icon_back_078104 = &image_icon_back_078104_data;
        }
        /* image_icon_207890 */
        if (!image_icon_207890) {
            image_icon_207890 = &image_icon_207890_data;
        }
        /* image_vec_2078_67 */
        if (!image_vec_2078_67) {
            image_vec_2078_67 = &image_vec_2078_67_data;
        }
        /* image_vec_2078_80 */
        if (!image_vec_2078_80) {
            image_vec_2078_80 = &image_vec_2078_80_data;
        }
    }
    #endif

    /*----------------
     * Global styles
     *----------------*/

    static bool style_inited = false;

    if (!style_inited) {
        /*Init all styles*/
        lv_style_init(&style_pagetitle_global);
        lv_style_init(&style_cardtitle_global);
        lv_style_init(&style_cardtitlesmall_global);
        lv_style_init(&style_cardsmallsubtitle_global);
        lv_style_init(&style_screen_base_global);

        lv_style_set_text_font(&style_pagetitle_global, font_outfit_medium_32);
        lv_style_set_text_font(&style_cardtitle_global, font_outfit_medium_20);
        lv_style_set_text_font(&style_cardtitlesmall_global, font_outfit_medium_16);
        lv_style_set_text_font(&style_cardsmallsubtitle_global, font_outfit_medium_14);
        lv_style_set_border_width(&style_screen_base_global, 0);
        lv_style_set_radius(&style_screen_base_global, 0);
        lv_style_set_shadow_width(&style_screen_base_global, 0);
        lv_style_set_shadow_opa(&style_screen_base_global, 0);

        style_inited = true;
    }

    /*----------------
     * Subjects
     *----------------*/
    lv_subject_init_int(&subject_battery_pct, 78);
    lv_subject_init_int(&subject_vacuum_battery_pct, 16);

    /*----------------
     * Translations
     *----------------*/

    #ifndef LV_EDITOR_PREVIEW
        lv_translation_add_static(translation_languages, translation_tags, translation_texts);
        lv_translation_set_language(translation_languages[0]);
    #endif

#if defined(LV_USE_XML) && LV_USE_XML
    /* Register widgets */

    /* Check all fonts / default if needed. This prevents fonts that are used in one target but
       defined in another from causing assertion failures during rendering of the Preview. */
    check_font(&font_outfit_medium_64, "font_outfit_medium_64");
    check_font(&font_outfit_medium_20, "font_outfit_medium_20");
    check_font(&font_outfit_medium_16, "font_outfit_medium_16");
    check_font(&font_outfit_medium_14, "font_outfit_medium_14");
    check_font(&font_outfit_regular_96, "font_outfit_regular_96");
    check_font(&font_outfit_medium_32, "font_outfit_medium_32");
    check_font(&font_outfit_regular_64, "font_outfit_regular_64");
    check_font(&font_outfit_semibold_12, "font_outfit_semibold_12");
    check_font(&font_outfit_medium_48, "font_outfit_medium_48");

    /* Register fonts */
    lv_xml_register_font(NULL, "font_outfit_medium_64", font_outfit_medium_64);
    lv_xml_register_font(NULL, "font_outfit_medium_20", font_outfit_medium_20);
    lv_xml_register_font(NULL, "font_outfit_medium_16", font_outfit_medium_16);
    lv_xml_register_font(NULL, "font_outfit_medium_14", font_outfit_medium_14);
    lv_xml_register_font(NULL, "font_outfit_regular_96", font_outfit_regular_96);
    lv_xml_register_font(NULL, "font_outfit_medium_32", font_outfit_medium_32);
    lv_xml_register_font(NULL, "font_outfit_regular_64", font_outfit_regular_64);
    lv_xml_register_font(NULL, "font_outfit_semibold_12", font_outfit_semibold_12);
    lv_xml_register_font(NULL, "font_outfit_medium_48", font_outfit_medium_48);

    /* Register subjects */
    lv_xml_register_subject(NULL, "subject_battery_pct", &subject_battery_pct);
    lv_xml_register_subject(NULL, "subject_vacuum_battery_pct", &subject_vacuum_battery_pct);

    /* Register callbacks */
#endif

    /* Register all the global assets so that they won't be created again when globals.xml is parsed.
     * While running in the editor skip this step to update the preview when the XML changes */
#if defined(LV_USE_XML) && LV_USE_XML && !defined(LV_EDITOR_PREVIEW)
    /* Register images */
    lv_xml_register_image(NULL, "image_img_1490ed9d", image_img_1490ed9d);
    lv_xml_register_image(NULL, "image_sidebar_552343_240x120", image_sidebar_552343_240x120);
    lv_xml_register_image(NULL, "image_car_small", image_car_small);
    lv_xml_register_image(NULL, "image_avatar_lisa", image_avatar_lisa);
    lv_xml_register_image(NULL, "image_car_large", image_car_large);
    lv_xml_register_image(NULL, "image_7", image_7);
    lv_xml_register_image(NULL, "image_8", image_8);
    lv_xml_register_image(NULL, "image_img_610932fc", image_img_610932fc);
    lv_xml_register_image(NULL, "image_sidebar_19228", image_sidebar_19228);
    lv_xml_register_image(NULL, "image_gemini_generated_image_brfua5brfua5brfu_1_19100", image_gemini_generated_image_brfua5brfua5brfu_1_19100);
    lv_xml_register_image(NULL, "image_gemini_generated_image_brfua5brfua5brfu_1_39415", image_gemini_generated_image_brfua5brfua5brfu_1_39415);
    lv_xml_register_image(NULL, "image_img_b104a28a", image_img_b104a28a);
    lv_xml_register_image(NULL, "image_icon_1560", image_icon_1560);
    lv_xml_register_image(NULL, "image_icon_1561", image_icon_1561);
    lv_xml_register_image(NULL, "image_icon_wifi_6344", image_icon_wifi_6344);
    lv_xml_register_image(NULL, "image_icon_inbox_39447", image_icon_inbox_39447);
    lv_xml_register_image(NULL, "image_icon_contacts_39456", image_icon_contacts_39456);
    lv_xml_register_image(NULL, "image_icon_contact_39453", image_icon_contact_39453);
    lv_xml_register_image(NULL, "image_icon_button_40509", image_icon_button_40509);
    lv_xml_register_image(NULL, "image_icon_button_40515", image_icon_button_40515);
    lv_xml_register_image(NULL, "image_icon_button_40615", image_icon_button_40615);
    lv_xml_register_image(NULL, "image_icon_button_40618", image_icon_button_40618);
    lv_xml_register_image(NULL, "image_icon_button_40625", image_icon_button_40625);
    lv_xml_register_image(NULL, "image_icon_button_40628", image_icon_button_40628);
    lv_xml_register_image(NULL, "image_icon_button_filled_40512", image_icon_button_filled_40512);
    lv_xml_register_image(NULL, "image_icon_smart_home_19110", image_icon_smart_home_19110);
    lv_xml_register_image(NULL, "image_icon_messages_19113", image_icon_messages_19113);
    lv_xml_register_image(NULL, "image_icon_range_38345", image_icon_range_38345);
    lv_xml_register_image(NULL, "image_icon_chart_38355", image_icon_chart_38355);
    lv_xml_register_image(NULL, "image_icon_temp_39463", image_icon_temp_39463);
    lv_xml_register_image(NULL, "image_icon_weather_39459", image_icon_weather_39459);
    lv_xml_register_image(NULL, "image_icon_pause_40622", image_icon_pause_40622);
    lv_xml_register_image(NULL, "image_icon_play_8341", image_icon_play_8341);
    lv_xml_register_image(NULL, "image_icon_spotify", image_icon_spotify);
    lv_xml_register_image(NULL, "image_icon_wifi", image_icon_wifi);
    lv_xml_register_image(NULL, "image_icon_back_078104", image_icon_back_078104);
    lv_xml_register_image(NULL, "image_icon_207890", image_icon_207890);
    lv_xml_register_image(NULL, "image_vec_2078_67", image_vec_2078_67);
    lv_xml_register_image(NULL, "image_vec_2078_80", image_vec_2078_80);
#endif

#if !defined(LV_USE_XML) || LV_USE_XML == 0
    /*--------------------
     *  Permanent screens
     *-------------------*/
    /* If XML is enabled it's assumed that the permanent screens are created
     * manually from XML using lv_xml_create() */
#endif
}

void lvgl_ui_project_set_target(uint32_t target)
{
    lvgl_ui_project_target = target;
}

uint32_t lvgl_ui_project_get_target(void)
{
    return lvgl_ui_project_target;
}

bool lvgl_ui_project_check_target(uint32_t target)
{
    return (lvgl_ui_project_target & target) ? true : false;
}

/* Callbacks */

/**********************
 *   STATIC FUNCTIONS
 **********************/

static void check_font(lv_font_t ** font, const char * name)
{
    if (!(*font)) {
        *font = (lv_font_t *)LV_FONT_DEFAULT;
        LV_LOG_WARN("font `%s` was not set. Using `LV_FONT_DEFAULT` instead", name);
    }
}