/*
 * SPDX-FileCopyrightText: 2026
 * SPDX-License-Identifier: Apache-2.0
 *
 * Network Settings — tappable scan list + system keyboard for passwords.
 */
#include "wifi_app.hpp"

#include <cstdio>
#include <sstream>

#include "boost/json.hpp"
#include "brookesia/service_helper/network/wifi.hpp"
#include "esp_log.h"

namespace brookesia_apps {

namespace {

constexpr const char *TAG = "network_app";
using WifiH = esp_brookesia::service::helper::Wifi;

constexpr const char *kHomeJson = R"json({
  "version": "0.1.0",
  "assets": [
    {
      "type": "viewScreen",
      "id": "home",
      "mountMode": "dynamic",
      "commonProps": { "scrollable": true },
      "layout": {
        "type": "flex",
        "flexFlow": "column",
        "mainAlign": "start",
        "crossAlign": "start",
        "gap": "8dp",
        "padding": "20dp"
      },
      "children": [
        {
          "type": "label",
          "id": "title",
          "labelProps": { "text": "Network" },
          "style": { "fontSize": "28sp" },
          "placement": { "width": "wrap", "height": "wrap" }
        },
        {
          "type": "label",
          "id": "status",
          "labelProps": { "text": "State: ..." },
          "placement": { "width": "wrap", "height": "wrap" }
        },
        {
          "type": "label",
          "id": "selected",
          "labelProps": { "text": "Selected: (tap a network)" },
          "placement": { "width": "wrap", "height": "wrap" }
        },
        {
          "type": "container",
          "id": "actions",
          "layout": {
            "type": "flex",
            "flexFlow": "row",
            "mainAlign": "start",
            "crossAlign": "center",
            "gap": "10dp"
          },
          "placement": { "width": "100%", "height": "wrap" },
          "children": [
            {
              "type": "button",
              "id": "scan",
              "style": { "bgColor": "#2563eb", "radius": "8dp" },
              "events": [{ "type": "clicked", "action": "wifi.scan" }],
              "placement": { "width": "120dp", "height": "44dp" },
              "children": [{
                "type": "label", "id": "l",
                "labelProps": { "text": "Scan" },
                "style": { "textColor": "#ffffff" },
                "placement": { "mode": "relative", "align": "center" }
              }]
            },
            {
              "type": "button",
              "id": "password",
              "style": { "bgColor": "#7c3aed", "radius": "8dp" },
              "events": [{ "type": "clicked", "action": "wifi.password" }],
              "placement": { "width": "140dp", "height": "44dp" },
              "children": [{
                "type": "label", "id": "l",
                "labelProps": { "text": "Password" },
                "style": { "textColor": "#ffffff" },
                "placement": { "mode": "relative", "align": "center" }
              }]
            },
            {
              "type": "button",
              "id": "connect",
              "style": { "bgColor": "#16a34a", "radius": "8dp" },
              "events": [{ "type": "clicked", "action": "wifi.connect" }],
              "placement": { "width": "120dp", "height": "44dp" },
              "children": [{
                "type": "label", "id": "l",
                "labelProps": { "text": "Connect" },
                "style": { "textColor": "#ffffff" },
                "placement": { "mode": "relative", "align": "center" }
              }]
            },
            {
              "type": "button",
              "id": "disconnect",
              "style": { "bgColor": "#b91c1c", "radius": "8dp" },
              "events": [{ "type": "clicked", "action": "wifi.disconnect" }],
              "placement": { "width": "140dp", "height": "44dp" },
              "children": [{
                "type": "label", "id": "l",
                "labelProps": { "text": "Disconnect" },
                "style": { "textColor": "#ffffff" },
                "placement": { "mode": "relative", "align": "center" }
              }]
            }
          ]
        },
        {
          "type": "label",
          "id": "hint",
          "labelProps": { "text": "Tap a network below. Locked ones need Password first." },
          "placement": { "width": "wrap", "height": "wrap" }
        },
        {
          "type": "container",
          "id": "list",
          "layout": {
            "type": "flex",
            "flexFlow": "column",
            "mainAlign": "start",
            "crossAlign": "start",
            "gap": "8dp"
          },
          "placement": { "width": "960dp", "height": "wrap" },
          "children": [
            {
              "type": "button",
              "id": "ap0",
              "commonProps": { "hidden": true },
              "bindings": { "commonProps.hidden": "hidden" },
              "style": { "bgColor": "#1e293b", "radius": "8dp" },
              "events": [{ "type": "clicked", "action": "wifi.select.0" }],
              "placement": { "width": "960dp", "height": "48dp" },
              "children": [{
                "type": "label", "id": "l",
                "bindings": { "labelProps.text": "title" },
                "labelProps": { "text": "" },
                "style": { "textColor": "#f8fafc" },
                "placement": { "mode": "relative", "align": "leftMid", "x": "16dp" }
              }]
            },
            {
              "type": "button",
              "id": "ap1",
              "commonProps": { "hidden": true },
              "bindings": { "commonProps.hidden": "hidden" },
              "style": { "bgColor": "#1e293b", "radius": "8dp" },
              "events": [{ "type": "clicked", "action": "wifi.select.1" }],
              "placement": { "width": "960dp", "height": "48dp" },
              "children": [{
                "type": "label", "id": "l",
                "bindings": { "labelProps.text": "title" },
                "labelProps": { "text": "" },
                "style": { "textColor": "#f8fafc" },
                "placement": { "mode": "relative", "align": "leftMid", "x": "16dp" }
              }]
            },
            {
              "type": "button",
              "id": "ap2",
              "commonProps": { "hidden": true },
              "bindings": { "commonProps.hidden": "hidden" },
              "style": { "bgColor": "#1e293b", "radius": "8dp" },
              "events": [{ "type": "clicked", "action": "wifi.select.2" }],
              "placement": { "width": "960dp", "height": "48dp" },
              "children": [{
                "type": "label", "id": "l",
                "bindings": { "labelProps.text": "title" },
                "labelProps": { "text": "" },
                "style": { "textColor": "#f8fafc" },
                "placement": { "mode": "relative", "align": "leftMid", "x": "16dp" }
              }]
            },
            {
              "type": "button",
              "id": "ap3",
              "commonProps": { "hidden": true },
              "bindings": { "commonProps.hidden": "hidden" },
              "style": { "bgColor": "#1e293b", "radius": "8dp" },
              "events": [{ "type": "clicked", "action": "wifi.select.3" }],
              "placement": { "width": "960dp", "height": "48dp" },
              "children": [{
                "type": "label", "id": "l",
                "bindings": { "labelProps.text": "title" },
                "labelProps": { "text": "" },
                "style": { "textColor": "#f8fafc" },
                "placement": { "mode": "relative", "align": "leftMid", "x": "16dp" }
              }]
            },
            {
              "type": "button",
              "id": "ap4",
              "commonProps": { "hidden": true },
              "bindings": { "commonProps.hidden": "hidden" },
              "style": { "bgColor": "#1e293b", "radius": "8dp" },
              "events": [{ "type": "clicked", "action": "wifi.select.4" }],
              "placement": { "width": "960dp", "height": "48dp" },
              "children": [{
                "type": "label", "id": "l",
                "bindings": { "labelProps.text": "title" },
                "labelProps": { "text": "" },
                "style": { "textColor": "#f8fafc" },
                "placement": { "mode": "relative", "align": "leftMid", "x": "16dp" }
              }]
            },
            {
              "type": "button",
              "id": "ap5",
              "commonProps": { "hidden": true },
              "bindings": { "commonProps.hidden": "hidden" },
              "style": { "bgColor": "#1e293b", "radius": "8dp" },
              "events": [{ "type": "clicked", "action": "wifi.select.5" }],
              "placement": { "width": "960dp", "height": "48dp" },
              "children": [{
                "type": "label", "id": "l",
                "bindings": { "labelProps.text": "title" },
                "labelProps": { "text": "" },
                "style": { "textColor": "#f8fafc" },
                "placement": { "mode": "relative", "align": "leftMid", "x": "16dp" }
              }]
            },
            {
              "type": "button",
              "id": "ap6",
              "commonProps": { "hidden": true },
              "bindings": { "commonProps.hidden": "hidden" },
              "style": { "bgColor": "#1e293b", "radius": "8dp" },
              "events": [{ "type": "clicked", "action": "wifi.select.6" }],
              "placement": { "width": "960dp", "height": "48dp" },
              "children": [{
                "type": "label", "id": "l",
                "bindings": { "labelProps.text": "title" },
                "labelProps": { "text": "" },
                "style": { "textColor": "#f8fafc" },
                "placement": { "mode": "relative", "align": "leftMid", "x": "16dp" }
              }]
            },
            {
              "type": "button",
              "id": "ap7",
              "commonProps": { "hidden": true },
              "bindings": { "commonProps.hidden": "hidden" },
              "style": { "bgColor": "#1e293b", "radius": "8dp" },
              "events": [{ "type": "clicked", "action": "wifi.select.7" }],
              "placement": { "width": "960dp", "height": "48dp" },
              "children": [{
                "type": "label", "id": "l",
                "bindings": { "labelProps.text": "title" },
                "labelProps": { "text": "" },
                "style": { "textColor": "#f8fafc" },
                "placement": { "mode": "relative", "align": "leftMid", "x": "16dp" }
              }]
            }
          ]
        }
      ]
    },
    {
      "type": "screenFlow",
      "id": "home_flow",
      "screens": ["home"],
      "initial": "home",
      "transitions": []
    }
  ]
})json";

std::string ap_button_path(int index)
{
    return "/home/list/ap" + std::to_string(index);
}

std::string ap_label_path(int index)
{
    return ap_button_path(index) + "/l";
}

} // namespace

esp_brookesia::system::core::AppManifest WifiApp::get_manifest() const
{
    esp_brookesia::system::core::AppManifest manifest;
    manifest.id = "brookesia.app.network";
    manifest.name = "Network";
    manifest.localized_names = {{"en", "Network"}, {"zh_CN", "网络设置"}};
    manifest.version = "0.3.0";
    manifest.kind = esp_brookesia::system::core::AppKind::Native;
    manifest.visible = true;
    return manifest;
}

esp_brookesia::system::core::AppGuiDescriptor WifiApp::get_gui_descriptor() const
{
    esp_brookesia::system::core::AppGuiDescriptor gui;
    gui.root_kind = esp_brookesia::system::core::GuiRootKind::JsonString;
    gui.root = kHomeJson;
    gui.screen_flows.push_back({
        .screen_flow = "home_flow",
        .layer = esp_brookesia::system::core::GuiAppLayer::AppDefault,
    });
    return gui;
}

void WifiApp::update_selected_label(esp_brookesia::system::core::AppContext &context)
{
    if (selected_ssid_.empty()) {
        (void)context.gui().set_text("/home/selected", "Selected: (tap a network)");
        return;
    }
    std::string line = "Selected: ";
    line += selected_ssid_;
    line += selected_locked_ ? "  [locked]" : "  [open]";
    if (selected_locked_) {
        line += password_.empty() ? "  pwd: (none)" : "  pwd: ****";
    }
    (void)context.gui().set_text("/home/selected", line);
}

bool WifiApp::keyboard_open() const
{
    return keyboard_id_ != esp_brookesia::system::core::INVALID_KEYBOARD_REQUEST_ID;
}

void WifiApp::refresh_status(esp_brookesia::system::core::AppContext &context)
{
    std::string line;
    {
        std::lock_guard lock(scan_mutex_);
        if (status_dirty_ && !pending_status_.empty()) {
            line = std::move(pending_status_);
            pending_status_.clear();
        }
        status_dirty_ = false;
    }
    if (line.empty()) {
        auto state = WifiH::call_function_sync<std::string>(WifiH::FunctionId::GetGeneralState);
        line = "State: ";
        line += state ? *state : "unavailable";
    }
    if (line == last_status_) {
        return;
    }
    last_status_ = line;
    (void)context.gui().set_text("/home/status", line);
}

void WifiApp::clear_ap_rows(esp_brookesia::system::core::AppContext &context)
{
    std::vector<esp_brookesia::gui::BindingValueUpdate> updates;
    updates.reserve(static_cast<size_t>(kMaxApRows) * 2);
    for (int i = 0; i < kMaxApRows; ++i) {
        updates.push_back({ap_button_path(i), "hidden", "true"});
        updates.push_back({ap_label_path(i), "title", ""});
    }
    (void)context.gui().set_binding_values(updates);
}

void WifiApp::apply_scan_list(esp_brookesia::system::core::AppContext &context)
{
    std::vector<ApEntry> aps;
    {
        std::lock_guard lock(scan_mutex_);
        if (!scan_dirty_) {
            return;
        }
        aps = pending_aps_;
        scan_dirty_ = false;
    }

    aps_ = aps;
    clear_ap_rows(context);

    std::vector<esp_brookesia::gui::BindingValueUpdate> updates;
    for (int i = 0; i < static_cast<int>(aps_.size()) && i < kMaxApRows; ++i) {
        char title[96];
        std::snprintf(
            title, sizeof(title), "%s  %s  %d dBm", aps_[i].ssid.c_str(),
            aps_[i].locked ? "[L]" : "[ ]", aps_[i].rssi
        );
        updates.push_back({ap_button_path(i), "hidden", "false"});
        updates.push_back({ap_label_path(i), "title", title});
    }
    if (!updates.empty()) {
        (void)context.gui().set_binding_values(updates);
    }
    if (aps_.empty()) {
        (void)context.gui().set_text("/home/hint", "No networks found. Tap Scan again.");
    } else {
        (void)context.gui().set_text(
            "/home/hint", "Tap a network below. Locked ones need Password first."
        );
    }
}

void WifiApp::stop_scan()
{
    (void)WifiH::call_function_sync<void>(WifiH::FunctionId::TriggerScanStop);
}

void WifiApp::start_scan(esp_brookesia::system::core::AppContext &context)
{
    if (keyboard_open()) {
        return;
    }
    (void)context.gui().set_text("/home/hint", "Scanning...");
    clear_ap_rows(context);
    auto result = WifiH::call_function_sync<void>(WifiH::FunctionId::TriggerScanStart);
    if (!result) {
        ESP_LOGW(TAG, "scan start failed: %s", result.error().c_str());
        (void)context.gui().set_text("/home/hint", result.error());
    }
}

void WifiApp::select_ap(esp_brookesia::system::core::AppContext &context, int index)
{
    if (index < 0 || index >= static_cast<int>(aps_.size())) {
        return;
    }
    selected_ssid_ = aps_[index].ssid;
    selected_locked_ = aps_[index].locked;
    password_.clear();
    update_selected_label(context);

    if (!selected_locked_) {
        connect_selected(context, "");
        return;
    }
    request_password_and_connect(context);
}

void WifiApp::request_password_and_connect(esp_brookesia::system::core::AppContext &context)
{
    if (selected_ssid_.empty()) {
        (void)context.gui().set_text("/home/hint", "Select a network first.");
        return;
    }
    if (keyboard_open()) {
        return;
    }

    // Scanning while the system keyboard is up starves LVGL/touch on this RGB panel.
    stop_scan();

    esp_brookesia::system::core::KeyboardRequestOptions options;
    options.title = "Wi-Fi password";
    options.placeholder = selected_ssid_;
    options.initial_text = password_;
    options.max_length = 64;
    options.password = true;
    options.mode = "text";

    auto request = context.system_service().show_keyboard(
        options,
        [this](const esp_brookesia::system::core::KeyboardResult &result) {
            keyboard_id_ = esp_brookesia::system::core::INVALID_KEYBOARD_REQUEST_ID;
            if (!result.confirmed || context_ == nullptr) {
                return;
            }
            password_ = result.text;
            update_selected_label(*context_);
            connect_selected(*context_, password_);
        }
    );
    if (!request) {
        ESP_LOGW(TAG, "show_keyboard failed: %s", request.error().c_str());
        (void)context.gui().set_text("/home/hint", request.error());
        return;
    }
    keyboard_id_ = *request;
}

void WifiApp::connect_selected(esp_brookesia::system::core::AppContext &context, std::string password)
{
    if (selected_ssid_.empty()) {
        (void)context.gui().set_text("/home/hint", "Select a network first.");
        return;
    }
    if (selected_locked_ && password.empty()) {
        request_password_and_connect(context);
        return;
    }

    stop_scan();
    auto set_ap = WifiH::call_function_sync<void>(
        WifiH::FunctionId::SetConnectAp, selected_ssid_, password
    );
    if (!set_ap) {
        last_status_.clear();
        (void)context.gui().set_text("/home/status", set_ap.error());
        return;
    }
    auto connect = WifiH::call_function_sync<void>(WifiH::FunctionId::TriggerGeneralAction, "Connect");
    if (!connect) {
        last_status_.clear();
        (void)context.gui().set_text("/home/status", connect.error());
        return;
    }
    last_status_ = "State: Connecting to " + selected_ssid_;
    (void)context.gui().set_text("/home/status", last_status_);
}

void WifiApp::disconnect(esp_brookesia::system::core::AppContext &context)
{
    auto result = WifiH::call_function_sync<void>(WifiH::FunctionId::TriggerGeneralAction, "Disconnect");
    if (!result) {
        (void)context.gui().set_text("/home/status", result.error());
        return;
    }
    (void)context.gui().set_text("/home/status", "State: Disconnecting");
}

std::expected<void, std::string> WifiApp::on_start(esp_brookesia::system::core::AppContext &context)
{
    context_ = &context;
    clear_ap_rows(context);
    update_selected_label(context);

    scan_conn_ = WifiH::subscribe_event(
        WifiH::EventId::ScanApInfosUpdated,
        [this](const std::string & /*event_name*/, const boost::json::array &ap_infos) {
            // Wi-Fi callbacks are off the LVGL thread — only queue data here.
            std::vector<ApEntry> aps;
            for (const auto &item : ap_infos) {
                if (!item.is_object()) {
                    continue;
                }
                const auto &obj = item.as_object();
                auto *ssid = obj.if_contains("ssid");
                if (ssid == nullptr || !ssid->is_string() || ssid->as_string().empty()) {
                    continue;
                }
                ApEntry entry;
                entry.ssid = std::string(ssid->as_string().c_str());
                entry.locked = obj.if_contains("is_locked") && obj.at("is_locked").is_bool() &&
                               obj.at("is_locked").as_bool();
                if (obj.if_contains("rssi") && obj.at("rssi").is_int64()) {
                    entry.rssi = static_cast<int>(obj.at("rssi").as_int64());
                }
                aps.push_back(std::move(entry));
                if (static_cast<int>(aps.size()) >= kMaxApRows) {
                    break;
                }
            }
            std::lock_guard lock(scan_mutex_);
            pending_aps_ = std::move(aps);
            scan_dirty_ = true;
        }
    );

    event_conn_ = WifiH::subscribe_event(
        WifiH::EventId::GeneralEventHappened,
        [this](const std::string & /*event_name*/, const std::string &event, bool /*unexpected*/) {
            std::lock_guard lock(scan_mutex_);
            pending_status_ = std::string("Event: ") + event;
            status_dirty_ = true;
        }
    );

    std::vector<esp_brookesia::system::core::GuiActionHandlerSubscription> subs = {
        {"wifi.scan", [this, &context](const esp_brookesia::gui::Event &) { start_scan(context); }},
        {"wifi.password",
         [this, &context](const esp_brookesia::gui::Event &) { request_password_and_connect(context); }},
        {"wifi.connect",
         [this, &context](const esp_brookesia::gui::Event &) { connect_selected(context, password_); }},
        {"wifi.disconnect", [this, &context](const esp_brookesia::gui::Event &) { disconnect(context); }},
    };
    for (int i = 0; i < kMaxApRows; ++i) {
        const std::string action = "wifi.select." + std::to_string(i);
        subs.push_back({
            action,
            [this, &context, i](const esp_brookesia::gui::Event &) { select_ap(context, i); },
        });
    }
    actions_ = context.gui().subscribe_actions(subs);

    refresh_status(context);
    // Keep UI updates sparse: RGB + Wi-Fi already contend for PSRAM.
    auto timer = context.timer().start_periodic("wifi.status", 1500);
    if (timer) {
        status_timer_ = *timer;
    }
    return {};
}

std::expected<void, std::string> WifiApp::on_stop(esp_brookesia::system::core::AppContext &context)
{
    stop_scan();
    if (keyboard_id_ != esp_brookesia::system::core::INVALID_KEYBOARD_REQUEST_ID) {
        (void)context.system_service().hide_keyboard(keyboard_id_);
        keyboard_id_ = esp_brookesia::system::core::INVALID_KEYBOARD_REQUEST_ID;
    }
    if (status_timer_ != esp_brookesia::system::core::INVALID_TIMER_ID) {
        (void)context.timer().stop(status_timer_);
        status_timer_ = esp_brookesia::system::core::INVALID_TIMER_ID;
    }
    actions_.clear();
    scan_conn_.disconnect();
    event_conn_.disconnect();
    context_ = nullptr;
    return {};
}

std::expected<void, std::string> WifiApp::on_timer(
    esp_brookesia::system::core::AppContext &context, esp_brookesia::system::core::TimerId timer_id,
    std::string_view name
)
{
    (void)timer_id;
    if (name == "wifi.status") {
        if (keyboard_open()) {
            return {};
        }
        bool need_status = false;
        bool need_scan = false;
        {
            std::lock_guard lock(scan_mutex_);
            need_status = status_dirty_;
            need_scan = scan_dirty_;
        }
        if (need_status || last_status_.empty()) {
            refresh_status(context);
        }
        if (need_scan) {
            apply_scan_list(context);
        }
    }
    return {};
}

esp_brookesia::system::core::AppManifest WifiAppProvider::get_manifest() const
{
    return WifiApp{}.get_manifest();
}

std::shared_ptr<esp_brookesia::system::core::IApp> WifiAppProvider::create_app()
{
    return std::make_shared<WifiApp>();
}

} // namespace brookesia_apps

BROOKESIA_SYSTEM_CORE_APP_PROVIDER_REGISTER_WITH_SYMBOL(
    brookesia_apps::WifiAppProvider, "brookesia.app.network", wifi_app_provider)
