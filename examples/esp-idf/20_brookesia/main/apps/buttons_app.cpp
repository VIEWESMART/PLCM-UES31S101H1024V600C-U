/*
 * SPDX-FileCopyrightText: 2026
 * SPDX-License-Identifier: Apache-2.0
 *
 * Input Check — physical key / ADC diagnostics for the KEY array.
 */
#include "buttons_app.hpp"

#include <cstdio>

#include "esp_log.h"

namespace brookesia_apps {

namespace {

constexpr const char *TAG = "input_app";
constexpr const char *kNames[] = {"SW3", "SW4", "SW5", "SW6"};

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
        "gap": "10dp",
        "padding": "24dp"
      },
      "children": [
        {
          "type": "label",
          "id": "title",
          "labelProps": { "text": "Input Check" },
          "style": { "fontSize": "28sp" },
          "placement": { "width": "wrap", "height": "wrap" }
        },
        {
          "type": "label",
          "id": "last",
          "labelProps": { "text": "Last key: (press a key)" },
          "placement": { "width": "wrap", "height": "wrap" }
        },
        {
          "type": "label",
          "id": "event",
          "labelProps": { "text": "Event: -" },
          "placement": { "width": "wrap", "height": "wrap" }
        },
        {
          "type": "label",
          "id": "adc",
          "labelProps": { "text": "Signal: -" },
          "placement": { "width": "wrap", "height": "wrap" }
        },
        {
          "type": "label",
          "id": "count",
          "labelProps": { "text": "Clicks: 0" },
          "placement": { "width": "wrap", "height": "wrap" }
        },
        {
          "type": "label",
          "id": "hint",
          "labelProps": { "text": "Press the side KEY array (SW3-SW6) to verify input." },
          "placement": { "width": "wrap", "height": "wrap" }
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

} // namespace

esp_brookesia::system::core::AppManifest ButtonsApp::get_manifest() const
{
    esp_brookesia::system::core::AppManifest manifest;
    manifest.id = "brookesia.app.input_check";
    manifest.name = "Input Check";
    manifest.localized_names = {{"en", "Input Check"}, {"zh_CN", "输入检测"}};
    manifest.version = "0.2.0";
    manifest.kind = esp_brookesia::system::core::AppKind::Native;
    manifest.visible = true;
    return manifest;
}

esp_brookesia::system::core::AppGuiDescriptor ButtonsApp::get_gui_descriptor() const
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

void ButtonsApp::on_button_event(void *handle, void *usr_data)
{
    auto *self = static_cast<ButtonsApp *>(usr_data);
    if (self == nullptr || handle == nullptr) {
        return;
    }
    int idx = -1;
    for (int i = 0; i < self->button_count_; ++i) {
        if (self->buttons_[i] == handle) {
            idx = i;
            break;
        }
    }
    if (idx < 0) {
        return;
    }
    const button_event_t event = iot_button_get_event(static_cast<button_handle_t>(handle));
    self->last_index_.store(idx);
    self->last_event_.store(static_cast<int>(event));
    if (event == BUTTON_SINGLE_CLICK) {
        self->click_count_.fetch_add(1);
    }
}

void ButtonsApp::refresh(esp_brookesia::system::core::AppContext &context)
{
    char line[96];
    const int idx = last_index_.load();
    const int event = last_event_.load();
    if (idx >= 0 && idx < BSP_BUTTON_NUM) {
        std::snprintf(line, sizeof(line), "Last key: %s", kNames[idx]);
    } else {
        std::snprintf(line, sizeof(line), "Last key: (press a key)");
    }
    (void)context.gui().set_text("/home/last", line);

    const char *event_name = (event >= 0) ? iot_button_get_event_str(static_cast<button_event_t>(event)) : "-";
    std::snprintf(line, sizeof(line), "Event: %s", event_name != nullptr ? event_name : "-");
    (void)context.gui().set_text("/home/event", line);

    std::snprintf(line, sizeof(line), "Signal: raw=%d  %d mV", bsp_adc_read_raw(), bsp_adc_read_mv());
    (void)context.gui().set_text("/home/adc", line);

    std::snprintf(line, sizeof(line), "Clicks: %u", static_cast<unsigned>(click_count_.load()));
    (void)context.gui().set_text("/home/count", line);
}

std::expected<void, std::string> ButtonsApp::on_start(esp_brookesia::system::core::AppContext &context)
{
    button_count_ = 0;
    if (bsp_iot_button_create(buttons_, &button_count_, BSP_BUTTON_NUM) != ESP_OK || button_count_ <= 0) {
        ESP_LOGW(TAG, "bsp_iot_button_create failed");
        (void)context.gui().set_text("/home/last", "Last key: init failed");
        return {};
    }

    for (int i = 0; i < button_count_; ++i) {
        (void)iot_button_register_cb(buttons_[i], BUTTON_SINGLE_CLICK, nullptr, on_button_event, this);
        (void)iot_button_register_cb(buttons_[i], BUTTON_PRESS_DOWN, nullptr, on_button_event, this);
        (void)iot_button_register_cb(buttons_[i], BUTTON_PRESS_UP, nullptr, on_button_event, this);
        (void)iot_button_register_cb(buttons_[i], BUTTON_LONG_PRESS_START, nullptr, on_button_event, this);
    }

    refresh(context);
    auto timer = context.timer().start_periodic("buttons.refresh", 150);
    if (timer) {
        refresh_timer_ = *timer;
    }
    return {};
}

std::expected<void, std::string> ButtonsApp::on_stop(esp_brookesia::system::core::AppContext &context)
{
    if (refresh_timer_ != esp_brookesia::system::core::INVALID_TIMER_ID) {
        (void)context.timer().stop(refresh_timer_);
        refresh_timer_ = esp_brookesia::system::core::INVALID_TIMER_ID;
    }
    for (int i = 0; i < button_count_; ++i) {
        if (buttons_[i] != nullptr) {
            (void)iot_button_unregister_cb(buttons_[i], BUTTON_SINGLE_CLICK, nullptr);
            (void)iot_button_unregister_cb(buttons_[i], BUTTON_PRESS_DOWN, nullptr);
            (void)iot_button_unregister_cb(buttons_[i], BUTTON_PRESS_UP, nullptr);
            (void)iot_button_unregister_cb(buttons_[i], BUTTON_LONG_PRESS_START, nullptr);
            (void)iot_button_delete(buttons_[i]);
            buttons_[i] = nullptr;
        }
    }
    button_count_ = 0;
    return {};
}

std::expected<void, std::string> ButtonsApp::on_timer(
    esp_brookesia::system::core::AppContext &context, esp_brookesia::system::core::TimerId timer_id,
    std::string_view name
)
{
    (void)timer_id;
    if (name == "buttons.refresh") {
        refresh(context);
    }
    return {};
}

esp_brookesia::system::core::AppManifest ButtonsAppProvider::get_manifest() const
{
    return ButtonsApp{}.get_manifest();
}

std::shared_ptr<esp_brookesia::system::core::IApp> ButtonsAppProvider::create_app()
{
    return std::make_shared<ButtonsApp>();
}

} // namespace brookesia_apps

BROOKESIA_SYSTEM_CORE_APP_PROVIDER_REGISTER_WITH_SYMBOL(
    brookesia_apps::ButtonsAppProvider, "brookesia.app.input_check", buttons_app_provider)
