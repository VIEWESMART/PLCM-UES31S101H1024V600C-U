/**
 * @file rgb_led.c
 * @brief 板载 RGB 灯（WS2812）渐变输出
 *
 * UI 每次改灯色都会调 rgb_led_set_target()，这里不做任何 UI 依赖：
 * 任务每 25ms 把当前色向目标色靠拢 1/6，约 250ms 完成一次过渡，
 * 观感像真实灯带的调光，而不是生硬跳色。
 */
#include "rgb_led.h"

#include "bsp/esp-bsp.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "rgb_led";

static volatile uint8_t s_tr, s_tg, s_tb;   /* 目标色 */
static uint8_t  s_cr, s_cg, s_cb;           /* 当前色 */
static bool     s_dirty = true;

void rgb_led_set_target(uint8_t r, uint8_t g, uint8_t b)
{
    s_tr = r;
    s_tg = g;
    s_tb = b;
    s_dirty = true;
}

static uint8_t step(uint8_t cur, uint8_t tgt)
{
    int d = (int)tgt - (int)cur;
    if (d > -2 && d < 2) return tgt;
    return (uint8_t)((int)cur + d / 6 + (d > 0 ? 1 : -1));
}

static void rgb_led_task(void *arg)
{
    (void)arg;

    esp_err_t err = bsp_led_rgb_init();
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "init failed: %s", esp_err_to_name(err));
        vTaskDelete(NULL);
        return;
    }
    bsp_led_rgb_set(0, 0, 0);

    for (;;) {
        if (s_dirty) {
            uint8_t r = step(s_cr, s_tr);
            uint8_t g = step(s_cg, s_tg);
            uint8_t b = step(s_cb, s_tb);
            if (r != s_cr || g != s_cg || b != s_cb) {
                s_cr = r; s_cg = g; s_cb = b;
                bsp_led_rgb_set(r, g, b);
            } else {
                s_dirty = false;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(25));
    }
}

void rgb_led_start(void)
{
    static bool started;
    if (started) return;
    started = true;
    /* 同 net_task：RMT 刷 WS2812 的中断/等待不要落在 LVGL 所在的 CPU0 */
    xTaskCreatePinnedToCore(rgb_led_task, "rgb_led", 3072, NULL, 2, NULL, 1);
}
