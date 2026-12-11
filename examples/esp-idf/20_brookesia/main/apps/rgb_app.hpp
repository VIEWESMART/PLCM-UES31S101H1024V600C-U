/*
 * SPDX-FileCopyrightText: 2026
 * SPDX-License-Identifier: Apache-2.0
 */
#pragma once

#include <cstdint>
#include <vector>

#include "brookesia/gui_interface.hpp"
#include "brookesia/system_core/app.hpp"

namespace brookesia_apps {

class RgbApp : public esp_brookesia::system::core::IApp {
public:
    esp_brookesia::system::core::AppManifest get_manifest() const override;
    esp_brookesia::system::core::AppGuiDescriptor get_gui_descriptor() const override;
    std::expected<void, std::string> on_start(esp_brookesia::system::core::AppContext &context) override;
    std::expected<void, std::string> on_stop(esp_brookesia::system::core::AppContext &context) override;

private:
    void apply_color(esp_brookesia::system::core::AppContext &context, uint8_t r, uint8_t g, uint8_t b);
    std::vector<esp_brookesia::gui::ScopedConnection> actions_;
    bool led_ready_ = false;
};

class RgbAppProvider : public esp_brookesia::system::core::IAppProvider {
public:
    esp_brookesia::system::core::AppManifest get_manifest() const override;
    std::shared_ptr<esp_brookesia::system::core::IApp> create_app() override;
};

} // namespace brookesia_apps
