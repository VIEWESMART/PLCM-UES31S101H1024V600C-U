#include <string.h>
#include "esp_cache.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_attr.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "bsp/esp-bsp.h"

#define EXAMPLE_LCD_H_RES   BSP_LCD_H_RES
#define EXAMPLE_LCD_V_RES   BSP_LCD_V_RES
#define EXAMPLE_LCD_FB_SIZE BSP_LCD_FB_SIZE
#define EXAMPLE_LCD_RGB_BOUNCE_BUFFER_MODE  (1)
#define EXAMPLE_LCD_RGB_BUFFER_NUMS         BSP_LCD_FB_COUNT

static const char *LCD_TAG = "LCD";
static esp_lcd_panel_handle_t lcd_panel;
static void *lcd_fbs[BSP_LCD_FB_COUNT];
static SemaphoreHandle_t s_lcd_fb_ready;
static bool s_backlight_on;

IRAM_ATTR static bool lcd_on_fb_complete(esp_lcd_panel_handle_t panel,
                                         const esp_lcd_rgb_panel_event_data_t *edata,
                                         void *user_ctx)
{
    BaseType_t hp_task_awoken = pdFALSE;
    (void)panel;
    (void)edata;
    (void)user_ctx;
    if (s_lcd_fb_ready) {
        xSemaphoreGiveFromISR(s_lcd_fb_ready, &hp_task_awoken);
    }
    return hp_task_awoken == pdTRUE;
}

/* 等一次 bounce wrap（不先 drain，避免多等一整帧） */
static void lcd_wait_fb_ready(void)
{
    if (s_lcd_fb_ready == NULL) {
        return;
    }
    xSemaphoreTake(s_lcd_fb_ready, pdMS_TO_TICKS(40));
}

static void lcd_swap_framebuffer(const void *fb)
{
    if (!fb || !lcd_panel) {
        return;
    }
    esp_lcd_panel_draw_bitmap(lcd_panel, 0, 0, EXAMPLE_LCD_H_RES, EXAMPLE_LCD_V_RES, fb);
    /* 清掉 draw 之前积压的 Give；真正等 wrap 放到下一帧解码前，与取包/同步重叠 */
    if (s_lcd_fb_ready) {
        xSemaphoreTake(s_lcd_fb_ready, 0);
    }

    if (!s_backlight_on) {
        lcd_wait_fb_ready();
        bsp_display_backlight_on();
        s_backlight_on = true;
        ESP_LOGI(LCD_TAG, "backlight on after first frame");
    }
}

static esp_err_t app_lcd_init(void)
{
    const bsp_display_config_t disp_cfg = {
        .num_fbs = BSP_LCD_FB_COUNT,
        /* 30 行：600/30=20 为偶数。比 20 行更能扛 JPEG DMA 和 bounce 同时访问 PSRAM。 */
        .bounce_lines = 30,
    };
    ESP_ERROR_CHECK(bsp_display_new(&disp_cfg, &lcd_panel, NULL));
    ESP_ERROR_CHECK(bsp_display_backlight_off());
    ESP_ERROR_CHECK(bsp_display_get_framebuffers(&lcd_fbs[0], &lcd_fbs[1]));
    if (lcd_fbs[0]) {
        memset(lcd_fbs[0], 0, EXAMPLE_LCD_FB_SIZE);
    }
    if (lcd_fbs[1]) {
        memset(lcd_fbs[1], 0, EXAMPLE_LCD_FB_SIZE);
    }
    /* 清屏写过 CPU cache。先整帧写回并作废，后面 JPEG 直接 DMA 进帧缓冲就不用每帧再同步。 */
    if (lcd_fbs[0]) {
        esp_cache_msync(lcd_fbs[0], EXAMPLE_LCD_FB_SIZE,
                        ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_DIR_M2C |
                        ESP_CACHE_MSYNC_FLAG_UNALIGNED);
    }
    if (lcd_fbs[1]) {
        esp_cache_msync(lcd_fbs[1], EXAMPLE_LCD_FB_SIZE,
                        ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_DIR_M2C |
                        ESP_CACHE_MSYNC_FLAG_UNALIGNED);
    }
    s_lcd_fb_ready = xSemaphoreCreateBinary();
    if (!s_lcd_fb_ready) {
        ESP_LOGE(LCD_TAG, "fb ready sem failed");
        return ESP_ERR_NO_MEM;
    }
    esp_lcd_rgb_panel_event_callbacks_t cbs = {
        .on_frame_buf_complete = lcd_on_fb_complete,
    };
    ESP_ERROR_CHECK(esp_lcd_rgb_panel_register_event_callbacks(lcd_panel, &cbs, NULL));
    ESP_LOGI(LCD_TAG, "BSP RGB LCD ready (pclk=%uM bounce=%u VFP=%u)",
             (unsigned)(BSP_LCD_PIXEL_CLOCK_HZ / 1000000),
             (unsigned)BSP_LCD_BOUNCE_BUFFER_HEIGHT,
             (unsigned)BSP_LCD_VSYNC_FRONT_PORCH);
    return ESP_OK;
}
