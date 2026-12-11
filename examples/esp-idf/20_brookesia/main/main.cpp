/*
 * SPDX-FileCopyrightText: 2026
 * SPDX-License-Identifier: Apache-2.0
 *
 * System Super shell on the UES31 1024x600 panel.
 * Display/touch use the board BSP (same as 18_lvgl). Boot UX follows the
 * official System Super path: keep LVGL running and let system_core mount
 * resource/startup (CONFIG_BROOKESIA_SYSTEM_SUPER_ENABLE_STARTUP_OVERLAY).
 */
#include "bsp/display.h"
#include "bsp/esp-bsp.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/idf_additions.h"
#include "freertos/task.h"
#include "lvgl.h"
#include "nvs_flash.h"

#include "brookesia/gui_lvgl.hpp"
#include "brookesia/hal_adaptor/storage/device.hpp"
#include "brookesia/hal_adaptor/wifi/device.hpp"
#include "brookesia/system_super.hpp"

static const char *TAG = "brookesia";

static void log_heap(const char *where)
{
    ESP_LOGI(TAG, "%s dram free=%u largest=%u internal free=%u psram free=%u",
             where,
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
             (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
}

extern "C" esp_err_t board_storage_mount(void);

static void start_system(lv_display_t *disp)
{
    using namespace esp_brookesia;

    auto backend = std::make_unique<gui::lvgl::Backend>();
    if (!backend->register_display("main", disp, true)) {
        ESP_LOGE(TAG, "register LVGL display failed");
        return;
    }

    // Match the official super example: leave LVGL running so the built-in
    // startup overlay (super/startup/root.json) can paint while init/start
    // load fonts and the Shell.
    system::super::System::Config config;
    config.core_config.gui_backend = std::move(backend);
    config.core_config.environment.width_px = BSP_LCD_H_RES;
    config.core_config.environment.height_px = BSP_LCD_V_RES;
    config.core_config.environment.density = 1.0F;
    config.core_config.environment.font_scale = 1.0F;
    config.core_config.install_package_apps = false;

    static system::super::System system;

    log_heap("before init");
    ESP_LOGI(TAG, "system init begin");
    auto init_result = system.init(std::move(config));
    log_heap("after init");
    if (!init_result) {
        ESP_LOGE(TAG, "system init failed: %s", init_result.error().c_str());
        return;
    }

    ESP_LOGI(TAG, "system start begin");
    auto start_result = system.start();
    log_heap("after start");
    if (!start_result) {
        ESP_LOGE(TAG, "system start failed: %s", start_result.error().c_str());
        return;
    }

    ESP_LOGI(TAG, "System Super ready, %dx%d", BSP_LCD_H_RES, BSP_LCD_V_RES);
}

static void setup_task(void *arg)
{
    auto *disp = static_cast<lv_display_t *>(arg);
    start_system(disp);
    vTaskDelete(nullptr);
}

extern "C" void app_main(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    if (board_storage_mount() != ESP_OK) {
        return;
    }

    lv_display_t *disp = bsp_display_start();
    if (disp == nullptr) {
        ESP_LOGE(TAG, "bsp_display_start failed");
        return;
    }

    // Keep the setup stack in internal RAM. A PSRAM stack plus heavy C++/LVGL
    // work during System::init() has been observed to corrupt the TLSF heap on
    // this S31 board. CPU0 matches the RGB flush writeback.
    if (xTaskCreatePinnedToCore(setup_task, "brookesia_setup", 16 * 1024, disp, 5, nullptr, 0) != pdPASS) {
        ESP_LOGE(TAG, "setup task create failed");
    }
}
