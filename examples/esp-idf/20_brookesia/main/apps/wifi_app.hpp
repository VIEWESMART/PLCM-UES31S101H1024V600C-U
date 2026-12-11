/*
 * SPDX-FileCopyrightText: 2026
 * SPDX-License-Identifier: Apache-2.0
 */
#pragma once

#include <mutex>
#include <string>
#include <vector>

#include "brookesia/gui_interface.hpp"
#include "brookesia/service_manager/event/registry.hpp"
#include "brookesia/system_core/app.hpp"

namespace brookesia_apps {

class WifiApp : public esp_brookesia::system::core::IApp {
public:
    static constexpr int kMaxApRows = 8;

    esp_brookesia::system::core::AppManifest get_manifest() const override;
    esp_brookesia::system::core::AppGuiDescriptor get_gui_descriptor() const override;
    std::expected<void, std::string> on_start(esp_brookesia::system::core::AppContext &context) override;
    std::expected<void, std::string> on_stop(esp_brookesia::system::core::AppContext &context) override;
    std::expected<void, std::string> on_timer(
        esp_brookesia::system::core::AppContext &context, esp_brookesia::system::core::TimerId timer_id,
        std::string_view name
    ) override;

private:
    struct ApEntry {
        std::string ssid;
        bool locked = false;
        int rssi = 0;
    };

    void refresh_status(esp_brookesia::system::core::AppContext &context);
    void apply_scan_list(esp_brookesia::system::core::AppContext &context);
    void clear_ap_rows(esp_brookesia::system::core::AppContext &context);
    void start_scan(esp_brookesia::system::core::AppContext &context);
    void stop_scan();
    void select_ap(esp_brookesia::system::core::AppContext &context, int index);
    void request_password_and_connect(esp_brookesia::system::core::AppContext &context);
    void connect_selected(esp_brookesia::system::core::AppContext &context, std::string password);
    void disconnect(esp_brookesia::system::core::AppContext &context);
    void update_selected_label(esp_brookesia::system::core::AppContext &context);
    bool keyboard_open() const;

    esp_brookesia::system::core::AppContext *context_ = nullptr;
    std::vector<esp_brookesia::gui::ScopedConnection> actions_;
    esp_brookesia::service::EventRegistry::SignalConnection scan_conn_;
    esp_brookesia::service::EventRegistry::SignalConnection event_conn_;
    esp_brookesia::system::core::TimerId status_timer_ = esp_brookesia::system::core::INVALID_TIMER_ID;
    esp_brookesia::system::core::KeyboardRequestId keyboard_id_ =
        esp_brookesia::system::core::INVALID_KEYBOARD_REQUEST_ID;

    std::mutex scan_mutex_;
    std::vector<ApEntry> pending_aps_;
    bool scan_dirty_ = false;
    bool status_dirty_ = true;
    std::string pending_status_;
    std::string last_status_;

    std::vector<ApEntry> aps_;
    std::string selected_ssid_;
    bool selected_locked_ = false;
    std::string password_;
};

class WifiAppProvider : public esp_brookesia::system::core::IAppProvider {
public:
    esp_brookesia::system::core::AppManifest get_manifest() const override;
    std::shared_ptr<esp_brookesia::system::core::IApp> create_app() override;
};

} // namespace brookesia_apps
