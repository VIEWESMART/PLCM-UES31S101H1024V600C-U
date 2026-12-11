/*
 * SPDX-FileCopyrightText: 2026
 * SPDX-License-Identifier: Apache-2.0
 *
 * Ambient Light — mood lighting control for the board indicator LED.
 */
#include "rgb_app.hpp"

#include <cstdio>

#include "bsp/esp-bsp.h"
#include "esp_log.h"

namespace brookesia_apps {

namespace {

constexpr const char *TAG = "ambient_app";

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
        "gap": "12dp",
        "padding": "24dp"
      },
      "children": [
        {
          "type": "label",
          "id": "title",
          "labelProps": { "text": "Ambient Light" },
          "style": { "fontSize": "28sp" },
          "placement": { "width": "wrap", "height": "wrap" }
        },
        {
          "type": "label",
          "id": "status",
          "labelProps": { "text": "Mood: off" },
          "placement": { "width": "wrap", "height": "wrap" }
        },
        {
          "type": "container",
          "id": "row",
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
              "id": "warm",
              "style": { "bgColor": "#ea580c", "radius": "8dp" },
              "events": [{ "type": "clicked", "action": "ambient.warm" }],
              "placement": { "width": "110dp", "height": "48dp" },
              "children": [{
                "type": "label", "id": "l",
                "labelProps": { "text": "Warm" },
                "style": { "textColor": "#ffffff" },
                "placement": { "mode": "relative", "align": "center" }
              }]
            },
            {
              "type": "button",
              "id": "cool",
              "style": { "bgColor": "#0284c7", "radius": "8dp" },
              "events": [{ "type": "clicked", "action": "ambient.cool" }],
              "placement": { "width": "110dp", "height": "48dp" },
              "children": [{
                "type": "label", "id": "l",
                "labelProps": { "text": "Cool" },
                "style": { "textColor": "#ffffff" },
                "placement": { "mode": "relative", "align": "center" }
              }]
            },
            {
              "type": "button",
              "id": "party",
              "style": { "bgColor": "#7c3aed", "radius": "8dp" },
              "events": [{ "type": "clicked", "action": "ambient.party" }],
              "placement": { "width": "110dp", "height": "48dp" },
              "children": [{
                "type": "label", "id": "l",
                "labelProps": { "text": "Party" },
                "style": { "textColor": "#ffffff" },
                "placement": { "mode": "relative", "align": "center" }
              }]
            },
            {
              "type": "button",
              "id": "focus",
              "style": { "bgColor": "#16a34a", "radius": "8dp" },
              "events": [{ "type": "clicked", "action": "ambient.focus" }],
              "placement": { "width": "110dp", "height": "48dp" },
              "children": [{
                "type": "label", "id": "l",
                "labelProps": { "text": "Focus" },
                "style": { "textColor": "#ffffff" },
                "placement": { "mode": "relative", "align": "center" }
              }]
            },
            {
              "type": "button",
              "id": "off",
              "style": { "bgColor": "#334155", "radius": "8dp" },
              "events": [{ "type": "clicked", "action": "ambient.off" }],
              "placement": { "width": "110dp", "height": "48dp" },
              "children": [{
                "type": "label", "id": "l",
                "labelProps": { "text": "Off" },
                "style": { "textColor": "#ffffff" },
                "placement": { "mode": "relative", "align": "center" }
              }]
            }
          ]
        },
        {
          "type": "label",
          "id": "hint",
          "labelProps": { "text": "Pick a mood scene for the indicator light." },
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

esp_brookesia::system::core::AppManifest RgbApp::get_manifest() const
{
    esp_brookesia::system::core::AppManifest manifest;
    manifest.id = "brookesia.app.ambient";
    manifest.name = "Ambient Light";
    manifest.localized_names = {{"en", "Ambient Light"}, {"zh_CN", "氛围灯"}};
    manifest.version = "0.2.0";
    manifest.kind = esp_brookesia::system::core::AppKind::Native;
    manifest.visible = true;
    return manifest;
}

esp_brookesia::system::core::AppGuiDescriptor RgbApp::get_gui_descriptor() const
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

void RgbApp::apply_color(esp_brookesia::system::core::AppContext &context, uint8_t r, uint8_t g, uint8_t b)
{
    if (!led_ready_) {
        (void)context.gui().set_text("/home/status", "Mood: light unavailable");
        return;
    }
    if (bsp_led_rgb_set(r, g, b) != ESP_OK) {
        (void)context.gui().set_text("/home/status", "Mood: set failed");
        return;
    }
    char line[48];
    std::snprintf(line, sizeof(line), "Mood: R%u G%u B%u", r, g, b);
    (void)context.gui().set_text("/home/status", line);
}

std::expected<void, std::string> RgbApp::on_start(esp_brookesia::system::core::AppContext &context)
{
    led_ready_ = (bsp_led_rgb_init() == ESP_OK);
    if (!led_ready_) {
        ESP_LOGW(TAG, "bsp_led_rgb_init failed");
        (void)context.gui().set_text("/home/status", "Mood: light unavailable");
    } else {
        (void)bsp_led_rgb_set(0, 0, 0);
        (void)context.gui().set_text("/home/status", "Mood: off");
    }

    actions_ = context.gui().subscribe_actions({
        {"ambient.warm", [this, &context](const esp_brookesia::gui::Event &) {
             apply_color(context, 64, 24, 4);
             (void)context.gui().set_text("/home/status", "Mood: Warm");
         }},
        {"ambient.cool", [this, &context](const esp_brookesia::gui::Event &) {
             apply_color(context, 8, 28, 64);
             (void)context.gui().set_text("/home/status", "Mood: Cool");
         }},
        {"ambient.party", [this, &context](const esp_brookesia::gui::Event &) {
             apply_color(context, 48, 0, 64);
             (void)context.gui().set_text("/home/status", "Mood: Party");
         }},
        {"ambient.focus", [this, &context](const esp_brookesia::gui::Event &) {
             apply_color(context, 12, 48, 18);
             (void)context.gui().set_text("/home/status", "Mood: Focus");
         }},
        {"ambient.off", [this, &context](const esp_brookesia::gui::Event &) {
             apply_color(context, 0, 0, 0);
             (void)context.gui().set_text("/home/status", "Mood: off");
         }},
    });
    return {};
}

std::expected<void, std::string> RgbApp::on_stop(esp_brookesia::system::core::AppContext &context)
{
    (void)context;
    actions_.clear();
    if (led_ready_) {
        (void)bsp_led_rgb_set(0, 0, 0);
    }
    return {};
}

esp_brookesia::system::core::AppManifest RgbAppProvider::get_manifest() const
{
    return RgbApp{}.get_manifest();
}

std::shared_ptr<esp_brookesia::system::core::IApp> RgbAppProvider::create_app()
{
    return std::make_shared<RgbApp>();
}

} // namespace brookesia_apps

BROOKESIA_SYSTEM_CORE_APP_PROVIDER_REGISTER_WITH_SYMBOL(
    brookesia_apps::RgbAppProvider, "brookesia.app.ambient", rgb_app_provider)
