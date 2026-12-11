/*
 * SPDX-FileCopyrightText: 2026
 * SPDX-License-Identifier: Apache-2.0
 */
#pragma once

#include <vector>

#include "brookesia/system_core/app.hpp"

namespace brookesia_apps {

class AboutApp : public esp_brookesia::system::core::IApp {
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
    void refresh_info(esp_brookesia::system::core::AppContext &context);
    esp_brookesia::system::core::TimerId refresh_timer_ = esp_brookesia::system::core::INVALID_TIMER_ID;
};

class AboutAppProvider : public esp_brookesia::system::core::IAppProvider {
public:
    esp_brookesia::system::core::AppManifest get_manifest() const override;
    std::shared_ptr<esp_brookesia::system::core::IApp> create_app() override;
};

} // namespace brookesia_apps
