#include "bsp/esp-bsp.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "lvgl_ui_project.h"

/* #include "lv_demos.h" */

static const char *TAG = "ui";

/* 字库以二进制形式嵌在固件里，符号名来自 bin 文件名。 */
extern const uint8_t font_outfit_medium_14_bin_start[] asm("_binary_font_outfit_medium_14_bin_start");
extern const uint8_t font_outfit_medium_14_bin_end[]   asm("_binary_font_outfit_medium_14_bin_end");
extern const uint8_t font_outfit_medium_16_bin_start[] asm("_binary_font_outfit_medium_16_bin_start");
extern const uint8_t font_outfit_medium_16_bin_end[]   asm("_binary_font_outfit_medium_16_bin_end");
extern const uint8_t font_outfit_medium_20_bin_start[] asm("_binary_font_outfit_medium_20_bin_start");
extern const uint8_t font_outfit_medium_20_bin_end[]   asm("_binary_font_outfit_medium_20_bin_end");
extern const uint8_t font_outfit_medium_32_bin_start[] asm("_binary_font_outfit_medium_32_bin_start");
extern const uint8_t font_outfit_medium_32_bin_end[]   asm("_binary_font_outfit_medium_32_bin_end");
extern const uint8_t font_outfit_medium_48_bin_start[] asm("_binary_font_outfit_medium_48_bin_start");
extern const uint8_t font_outfit_medium_48_bin_end[]   asm("_binary_font_outfit_medium_48_bin_end");
extern const uint8_t font_outfit_medium_64_bin_start[] asm("_binary_font_outfit_medium_64_bin_start");
extern const uint8_t font_outfit_medium_64_bin_end[]   asm("_binary_font_outfit_medium_64_bin_end");
extern const uint8_t font_outfit_regular_64_bin_start[] asm("_binary_font_outfit_regular_64_bin_start");
extern const uint8_t font_outfit_regular_64_bin_end[]   asm("_binary_font_outfit_regular_64_bin_end");
extern const uint8_t font_outfit_regular_96_bin_start[] asm("_binary_font_outfit_regular_96_bin_start");
extern const uint8_t font_outfit_regular_96_bin_end[]   asm("_binary_font_outfit_regular_96_bin_end");
extern const uint8_t font_outfit_semibold_12_bin_start[] asm("_binary_font_outfit_semibold_12_bin_start");
extern const uint8_t font_outfit_semibold_12_bin_end[]   asm("_binary_font_outfit_semibold_12_bin_end");

typedef struct {
    const uint8_t *start;
    const uint8_t *end;
    lv_font_t **out;
    const char *name;
} font_embed_item_t;

#if 0 /* 纯白亮度测试。把 app_main 里的界面创建换成这个函数即可改回。 */
static void show_white_screen(void)
{
    lv_obj_t *scr = lv_screen_active();
    lv_obj_clean(scr);
    lv_obj_set_scrollbar_mode(scr, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_style_bg_color(scr, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(scr, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(scr, 0, LV_PART_MAIN);
}
#endif

static void show_loading_splash(void)
{
    bsp_display_lock(0);

    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_remove_style_all(scr);
    lv_obj_set_size(scr, lv_pct(100), lv_pct(100));
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x101010), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);

    lv_obj_t *lab = lv_label_create(scr);
    lv_label_set_text(lab, "Loading...");
    lv_obj_set_style_text_color(lab, lv_color_white(), 0);
    lv_obj_center(lab);

    lv_screen_load(scr);
    bsp_display_unlock();
}

static void preload_ui_fonts(void)
{
    const font_embed_item_t items[] = {
        { font_outfit_medium_64_bin_start, font_outfit_medium_64_bin_end,
          &font_outfit_medium_64, "medium_64" },
        { font_outfit_medium_20_bin_start, font_outfit_medium_20_bin_end,
          &font_outfit_medium_20, "medium_20" },
        { font_outfit_medium_16_bin_start, font_outfit_medium_16_bin_end,
          &font_outfit_medium_16, "medium_16" },
        { font_outfit_medium_14_bin_start, font_outfit_medium_14_bin_end,
          &font_outfit_medium_14, "medium_14" },
        { font_outfit_regular_96_bin_start, font_outfit_regular_96_bin_end,
          &font_outfit_regular_96, "regular_96" },
        { font_outfit_medium_32_bin_start, font_outfit_medium_32_bin_end,
          &font_outfit_medium_32, "medium_32" },
        { font_outfit_regular_64_bin_start, font_outfit_regular_64_bin_end,
          &font_outfit_regular_64, "regular_64" },
        { font_outfit_semibold_12_bin_start, font_outfit_semibold_12_bin_end,
          &font_outfit_semibold_12, "semibold_12" },
        { font_outfit_medium_48_bin_start, font_outfit_medium_48_bin_end,
          &font_outfit_medium_48, "medium_48" },
    };

    const int64_t t0 = esp_timer_get_time();

    for (size_t i = 0; i < sizeof(items) / sizeof(items[0]); i++) {
        if (*(items[i].out) != NULL) {
            continue;
        }
        const uint32_t size = (uint32_t)(items[i].end - items[i].start);
        *(items[i].out) = lv_binfont_create_from_buffer((void *)items[i].start, size);
        if (*(items[i].out) == NULL) {
            ESP_LOGE(TAG, "font %s FAILED (%lu bytes)", items[i].name, (unsigned long)size);
        }
    }

    ESP_LOGI(TAG, "Fonts ready from flash in %lld ms",
             (long long)((esp_timer_get_time() - t0) / 1000));
}

void app_main(void)
{
    lv_display_t *disp = bsp_display_start();
    if (disp == NULL) {
        ESP_LOGE(TAG, "bsp_display_start failed");
        return;
    }

    ESP_ERROR_CHECK(bsp_display_brightness_set(100));

    /* 先刷出加载页，再在锁里解析字库和建界面。
     * LV_OS_NONE 没有内部锁，解析字库时不能和刷新任务同时改 LVGL。 */
    show_loading_splash();
    vTaskDelay(pdMS_TO_TICKS(50));

    if (!bsp_display_lock(0)) {
        ESP_LOGE(TAG, "display lock failed");
        return;
    }

    preload_ui_fonts();
    lvgl_ui_project_init("A:");

    lv_obj_t *scr = frame_7_create();
    if (scr == NULL) {
        ESP_LOGE(TAG, "frame_7_create() returned NULL");
    } else {
        lv_screen_load(scr);
        ESP_LOGI(TAG, "frame_7 loaded");
    }

    /* show_white_screen(); */
    /* lv_demo_widgets(); */

    bsp_display_unlock();
    ESP_LOGI(TAG, "UI running");
}
