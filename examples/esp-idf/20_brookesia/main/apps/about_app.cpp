/*
 * SPDX-FileCopyrightText: 2026
 * SPDX-License-Identifier: Apache-2.0
 *
 * System Info — board / firmware status for the launcher.
 */
#include "about_app.hpp"

#include <cstdio>

#include "bsp/display.h"
#include "esp_chip_info.h"
#include "esp_heap_caps.h"
#include "esp_system.h"

namespace brookesia_apps {

namespace {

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
          "labelProps": { "text": "System Info" },
          "style": { "fontSize": "28sp" },
          "placement": { "width": "wrap", "height": "wrap" }
        },
        {
          "type": "label",
          "id": "board",
          "labelProps": { "text": "Board: ..." },
          "placement": { "width": "wrap", "height": "wrap" }
        },
        {
          "type": "label",
          "id": "panel",
          "labelProps": { "text": "Panel: ..." },
          "placement": { "width": "wrap", "height": "wrap" }
        },
        {
          "type": "label",
          "id": "chip",
          "labelProps": { "text": "Chip: ..." },
          "placement": { "width": "wrap", "height": "wrap" }
        },
        {
          "type": "label",
          "id": "idf",
          "labelProps": { "text": "ESP-IDF: ..." },
          "placement": { "width": "wrap", "height": "wrap" }
        },
        {
          "type": "label",
          "id": "brookesia",
          "labelProps": { "text": "Brookesia: System Super 0.8" },
          "placement": { "width": "wrap", "height": "wrap" }
        },
        {
          "type": "label",
          "id": "heap",
          "labelProps": { "text": "Heap: ..." },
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

esp_brookesia::system::core::AppManifest AboutApp::get_manifest() const
{
    esp_brookesia::system::core::AppManifest manifest;
    manifest.id = "brookesia.app.system_info";
    manifest.name = "System Info";
    manifest.localized_names = {{"en", "System Info"}, {"zh_CN", "系统信息"}};
    manifest.version = "0.2.0";
    manifest.kind = esp_brookesia::system::core::AppKind::Native;
    manifest.visible = true;
    return manifest;
}

esp_brookesia::system::core::AppGuiDescriptor AboutApp::get_gui_descriptor() const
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

void AboutApp::refresh_info(esp_brookesia::system::core::AppContext &context)
{
    char line[160];

    (void)context.gui().set_text("/home/board", "Board: UES31 10.1\"");

    std::snprintf(line, sizeof(line), "Panel: %dx%d RGB565", BSP_LCD_H_RES, BSP_LCD_V_RES);
    (void)context.gui().set_text("/home/panel", line);

    esp_chip_info_t chip = {};
    esp_chip_info(&chip);
    std::snprintf(
        line, sizeof(line), "Chip: ESP32-S31 rev%d, %d core(s)", static_cast<int>(chip.revision),
        static_cast<int>(chip.cores)
    );
    (void)context.gui().set_text("/home/chip", line);

    std::snprintf(line, sizeof(line), "ESP-IDF: %s", esp_get_idf_version());
    (void)context.gui().set_text("/home/idf", line);

    (void)context.gui().set_text("/home/brookesia", "Brookesia: System Super 0.8 / gui_lvgl");

    const unsigned dram = static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    const unsigned psram = static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
    std::snprintf(line, sizeof(line), "Heap free: DRAM %u KB / PSRAM %u KB", dram / 1024, psram / 1024);
    (void)context.gui().set_text("/home/heap", line);
}

std::expected<void, std::string> AboutApp::on_start(esp_brookesia::system::core::AppContext &context)
{
    refresh_info(context);
    auto timer = context.timer().start_periodic("about.refresh", 2000);
    if (timer) {
        refresh_timer_ = *timer;
    }
    return {};
}

std::expected<void, std::string> AboutApp::on_stop(esp_brookesia::system::core::AppContext &context)
{
    if (refresh_timer_ != esp_brookesia::system::core::INVALID_TIMER_ID) {
        (void)context.timer().stop(refresh_timer_);
        refresh_timer_ = esp_brookesia::system::core::INVALID_TIMER_ID;
    }
    return {};
}

std::expected<void, std::string> AboutApp::on_timer(
    esp_brookesia::system::core::AppContext &context, esp_brookesia::system::core::TimerId timer_id,
    std::string_view name
)
{
    (void)timer_id;
    if (name == "about.refresh") {
        refresh_info(context);
    }
    return {};
}

esp_brookesia::system::core::AppManifest AboutAppProvider::get_manifest() const
{
    return AboutApp{}.get_manifest();
}

std::shared_ptr<esp_brookesia::system::core::IApp> AboutAppProvider::create_app()
{
    return std::make_shared<AboutApp>();
}

} // namespace brookesia_apps

BROOKESIA_SYSTEM_CORE_APP_PROVIDER_REGISTER_WITH_SYMBOL(
    brookesia_apps::AboutAppProvider, "brookesia.app.system_info", about_app_provider)
