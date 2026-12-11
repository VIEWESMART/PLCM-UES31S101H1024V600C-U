# 20_brookesia

[中文](README_CN.md)

Starts the System Super shell of Espressif ESP-Brookesia 0.8 on the UES31 1024×600 screen: desktop, status bar, and app list. Display and touch use the same BSP as the other examples in this directory (`bsp_display_start()`).

**LVGL is required**: the GUI backend of System Super is `brookesia_gui_lvgl`, and the BSP initializes LVGL 9 through `esp_lvgl_adapter`. Without LVGL the shell cannot run.

The chip is the ESP32-S31, which can only use ESP-IDF **master** (6.2 on this machine). Commands need `--preview`.

```powershell
idf.py --preview set-target esp32s31
idf.py --preview -p COMx build flash monitor
```

The first build downloads Brookesia from the component registry. `Project name:` should be `20_brookesia`. After `System Super ready, 1024x600` appears on the serial port, the screen shows the system desktop; the launcher contains "系统信息" (system info), "氛围灯" (ambient light), "输入检测" (input test), and "网络设置" (network settings). The JSON root of a Native App must be `assets` (containing `viewScreen` + `screenFlow`); do not use top-level `screens`/`flows`.

The startup experience matches Espressif's official System Super: `CONFIG_BROOKESIA_SYSTEM_SUPER_ENABLE_STARTUP_OVERLAY=y`. LVGL keeps running while the shell is built, and `system_core` mounts `system/super/startup` from littlefs onto `SystemTop`.

HAL: LittleFS is provided by `main/board_storage.cpp`; KV (NVS) and Wi‑Fi/Connectivity use `brookesia_hal_adaptor`; the screen, touch, and backlight are wrapped by `main/board_display.cpp` around the already started BSP (the adaptor's DisplayDevice is not enabled, to avoid initializing it twice with the BSP). This way the Display service gets an Output with touch, and the Shell bottom-edge gesture can be bound.

Note: every app registered with `BROOKESIA_SYSTEM_CORE_APP_PROVIDER_REGISTER_WITH_SYMBOL` must be force-linked with `-u <symbol>` in `main/CMakeLists.txt`. Otherwise the linker drops that `.cpp` and the launcher is empty.

## Adding an app

Add a class in `main/apps/` that inherits from `esp_brookesia::system::core::IApp`, register it with `BROOKESIA_SYSTEM_CORE_APP_PROVIDER_REGISTER_WITH_SYMBOL`, and add the source file to `SRCS` in `main/CMakeLists.txt`. `System::start()` installs every provider that is linked into the firmware. `about_app.cpp` is a ready example.

Build the UI with Brookesia's JSON UI (`GuiRootKind::JsonString` or a resource directory); do not draw a separate set of LVGL screens inside the app. Services such as Wi-Fi and settings can be added to `main/idf_component.yml` later as needed. The `Device` service that `SystemCore` depends on is already in the dependencies; this board has no battery or expansion port, so the corresponding queries return empty.

The shell theme and fonts are collected into `littlefs/` under the project directory at build time, then written to the `littlefs_data` partition and mounted at `/littlefs` at runtime. This directory is generated; do not edit it by hand.