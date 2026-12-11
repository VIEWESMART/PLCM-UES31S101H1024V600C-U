/*
 * SPDX-FileCopyrightText: 2026
 * SPDX-License-Identifier: Apache-2.0
 */
#pragma once

#include <atomic>
#include <cstdint>

#include "bsp/esp-bsp.h"
#include "brookesia/system_core/app.hpp"
#include "iot_button.h"

namespace brookesia_apps {

class ButtonsApp : public esp_brookesia::system::core::IApp {
public:
    esp_brookesia::system::core::AppManifest get_manifest() const override;
    esp_brookesia::system::core::AppGuiDescriptor get_gui_descriptor() const override;
    std::expected<void, std::string> on_start(esp_brookesia::system::core::AppContext &context) override;
    std::expected<void, std::string> on_stop(esp_brookesia::system::core::AppContext &context) override;
    std::expected<void, std::string> on_timer(
        esp_brookesia::system::core::AppContext &context, esp_brookesia::system::core::TimerId timer_id,
        std::string_view name
    ) override;

private:
    static void on_button_event(void *handle, void *usr_data);
    void refresh(esp_brookesia::system::core::AppContext &context);

    button_handle_t buttons_[BSP_BUTTON_NUM] = {};
    int button_count_ = 0;
    std::atomic<int> last_index_{-1};
    std::atomic<int> last_event_{-1};
    std::atomic<uint32_t> click_count_{0};
    esp_brookesia::system::core::TimerId refresh_timer_ = esp_brookesia::system::core::INVALID_TIMER_ID;
};

class ButtonsAppProvider : public esp_brookesia::system::core::IAppProvider {
public:
    esp_brookesia::system::core::AppManifest get_manifest() const override;
    std::shared_ptr<esp_brookesia::system::core::IApp> create_app() override;
};

} // namespace brookesia_apps
