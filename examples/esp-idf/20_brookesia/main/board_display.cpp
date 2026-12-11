/*
 * SPDX-FileCopyrightText: 2026
 * SPDX-License-Identifier: Apache-2.0
 *
 * Wrap the already-started BSP RGB panel / GT911 / backlight as Brookesia
 * Display HAL interfaces. Display service then exposes a touch-capable
 * output for Shell bottom gestures. Do not use brookesia_hal_adaptor's
 * DisplayDevice here: that path re-inits LCD through esp_board_manager.
 */
#include <mutex>
#include <vector>

#include "bsp/display.h"
#include "bsp/esp-bsp.h"
#include "bsp/touch.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_touch.h"
#include "esp_log.h"

#include "brookesia/hal_interface/device.hpp"
#include "brookesia/hal_interface/interfaces/display/backlight.hpp"
#include "brookesia/hal_interface/interfaces/display/panel.hpp"
#include "brookesia/hal_interface/interfaces/display/touch.hpp"

static const char *TAG = "board_display";

namespace {

constexpr const char *kGroupId = "main";

class BoardPanelIface : public esp_brookesia::hal::display::PanelIface {
public:
    static constexpr const char *NAME = "BoardDisplay:Panel";

    BoardPanelIface()
        : PanelIface({
              .h_res = BSP_LCD_H_RES,
              .v_res = BSP_LCD_V_RES,
              .pixel_format = PixelFormat::RGB565,
              .group_id = kGroupId,
          })
    {
    }

    bool draw_bitmap(uint32_t x1, uint32_t y1, uint32_t x2, uint32_t y2, const uint8_t *data) override
    {
        auto *panel = bsp_display_get_panel();
        if (panel == nullptr || data == nullptr) {
            return false;
        }
        return esp_lcd_panel_draw_bitmap(panel, static_cast<int>(x1), static_cast<int>(y1),
                                         static_cast<int>(x2), static_cast<int>(y2), data) == ESP_OK;
    }

    bool get_driver_specific(DriverSpecific &specific) override
    {
        specific = {};
        specific.panel_handle = bsp_display_get_panel();
        specific.io_handle = nullptr;
        specific.bus_type = BusType::RGB;
        specific.frame_buffer_count = BSP_LCD_FB_COUNT;
        specific.draw_x_align_bytes = 1;
        specific.draw_y_align_bytes = 1;
        return specific.panel_handle != nullptr;
    }
};

class BoardTouchIface : public esp_brookesia::hal::display::TouchIface {
public:
    static constexpr const char *NAME = "BoardDisplay:Touch";

    BoardTouchIface()
        : TouchIface({
              .x_max = BSP_LCD_H_RES,
              .y_max = BSP_LCD_V_RES,
              .max_points = 5,
              .operation_mode = OperationMode::Polling,
              .group_id = kGroupId,
          })
    {
    }

    bool ensure_touch()
    {
        if (touch_ != nullptr) {
            return true;
        }
        return bsp_touch_new(nullptr, &touch_) == ESP_OK && touch_ != nullptr;
    }

    bool read_points(std::vector<Point> &points) override
    {
        points.clear();
        if (!ensure_touch()) {
            return false;
        }

        std::lock_guard lock(mutex_);
        if (esp_lcd_touch_read_data(touch_) != ESP_OK) {
            return false;
        }

        esp_lcd_touch_point_data_t raw[5] = {};
        uint8_t count = 0;
        if (esp_lcd_touch_get_data(touch_, raw, &count, 5) != ESP_OK) {
            return false;
        }
        for (uint8_t i = 0; i < count; ++i) {
            points.push_back(Point{
                .x = static_cast<int16_t>(raw[i].x),
                .y = static_cast<int16_t>(raw[i].y),
                .pressure = raw[i].strength,
                .track_id = raw[i].track_id,
            });
        }
        return true;
    }

    bool register_interrupt_handler(InterruptHandler handler, void *ctx) override
    {
        // Polling mode: Display service does not rely on this path.
        (void)handler;
        (void)ctx;
        return true;
    }

    bool get_driver_specific(DriverSpecific &specific) override
    {
        if (!ensure_touch()) {
            return false;
        }
        specific = {};
        specific.touch_handle = touch_;
        specific.io_handle = nullptr;
        return true;
    }

private:
    esp_lcd_touch_handle_t touch_ = nullptr;
    std::mutex mutex_;
};

class BoardBacklightIface : public esp_brookesia::hal::display::BacklightIface {
public:
    static constexpr const char *NAME = "BoardDisplay:Backlight";

    BoardBacklightIface()
        : BacklightIface({.group_id = kGroupId})
    {
    }

    bool set_brightness(uint8_t percent) override
    {
        if (bsp_display_brightness_set(percent) != ESP_OK) {
            return false;
        }
        brightness_ = percent;
        on_ = percent > 0;
        return true;
    }

    bool get_brightness(uint8_t &percent) override
    {
        percent = brightness_;
        return true;
    }

    bool is_light_on_off_supported() override
    {
        return true;
    }

    bool set_light_on_off(bool on) override
    {
        if (on) {
            const uint8_t percent = brightness_ == 0 ? 100 : brightness_;
            if (bsp_display_brightness_set(percent) != ESP_OK) {
                return false;
            }
            brightness_ = percent;
            on_ = true;
            return true;
        }
        if (bsp_display_backlight_off() != ESP_OK) {
            return false;
        }
        on_ = false;
        return true;
    }

    bool is_light_on() const override
    {
        return on_;
    }

private:
    uint8_t brightness_ = 100;
    bool on_ = true;
};

class BoardDisplayDevice : public esp_brookesia::hal::Device {
public:
    static constexpr const char *NAME = "BoardDisplay";

    BoardDisplayDevice()
        : Device(NAME)
    {
    }

    bool probe() override
    {
        return bsp_display_get_panel() != nullptr;
    }

    std::vector<esp_brookesia::hal::InterfaceSpec> get_interface_specs() const override
    {
        return {
            {esp_brookesia::hal::display::PanelIface::NAME, BoardPanelIface::NAME},
            {esp_brookesia::hal::display::TouchIface::NAME, BoardTouchIface::NAME},
            {esp_brookesia::hal::display::BacklightIface::NAME, BoardBacklightIface::NAME},
        };
    }

    bool on_init() override
    {
        if (bsp_display_get_panel() == nullptr) {
            ESP_LOGE(TAG, "panel not ready; call bsp_display_start() first");
            return false;
        }
        interfaces_.emplace(BoardPanelIface::NAME, std::make_shared<BoardPanelIface>());
        interfaces_.emplace(BoardTouchIface::NAME, std::make_shared<BoardTouchIface>());
        interfaces_.emplace(BoardBacklightIface::NAME, std::make_shared<BoardBacklightIface>());
        ESP_LOGI(TAG, "registered panel/touch/backlight HAL for group '%s'", kGroupId);
        return true;
    }

    void on_deinit() override
    {
        interfaces_.clear();
    }
};

BROOKESIA_PLUGIN_REGISTER_WITH_SYMBOL(
    esp_brookesia::hal::Device, BoardDisplayDevice, std::string(BoardDisplayDevice::NAME),
    board_display_device);

} // namespace
