# 20_brookesia

[English](README.md)

在 UES31 1024×600 屏上启动乐鑫 ESP-Brookesia 0.8 的 System Super 壳：桌面、状态栏、应用列表。显示和触摸走本目录其它示例同一套 BSP（`bsp_display_start()`）。

**需要 LVGL**：System Super 的 GUI 后端是 `brookesia_gui_lvgl`，BSP 通过 `esp_lvgl_adapter` 初始化 LVGL 9；没有 LVGL 跑不了壳。

芯片是 ESP32-S31，只能用 ESP-IDF **master**（本机为 6.2）。命令需要 `--preview`。

```powershell
idf.py --preview set-target esp32s31
idf.py --preview -p COMx build flash monitor
```

第一次会从组件仓库下载 Brookesia。`Project name:` 应为 `20_brookesia`。串口出现 `System Super ready, 1024x600` 后，屏幕上是系统桌面；启动器里有「系统信息」「氛围灯」「输入检测」「网络设置」。Native App 的 JSON 根必须用 `assets`（内含 `viewScreen` + `screenFlow`），不要用顶层 `screens`/`flows`。

启动体验对齐乐鑫官方 System Super：`CONFIG_BROOKESIA_SYSTEM_SUPER_ENABLE_STARTUP_OVERLAY=y`，建壳期间保持 LVGL 运行，由 `system_core` 把 littlefs 里的 `system/super/startup` 挂到 `SystemTop`。

HAL：LittleFS 由 `main/board_storage.cpp` 提供；KV（NVS）和 Wi‑Fi/Connectivity 用 `brookesia_hal_adaptor`；屏/触摸/背光由 `main/board_display.cpp` 包装已启动的 BSP（不开 adaptor 的 DisplayDevice，避免和 BSP 双重初始化）。这样 Display 服务能拿到带触摸的 Output，Shell 底边手势才能绑上。

注意：每个用 `BROOKESIA_SYSTEM_CORE_APP_PROVIDER_REGISTER_WITH_SYMBOL` 注册的应用，都要在 `main/CMakeLists.txt` 里用 `-u <symbol>` 强制链接，否则链接器会丢掉该 `.cpp`，启动器会是空的。

## 加应用

在 `main/apps/` 里新增一个类，继承 `esp_brookesia::system::core::IApp`，用 `BROOKESIA_SYSTEM_CORE_APP_PROVIDER_REGISTER_WITH_SYMBOL` 注册，并把源文件写进 `main/CMakeLists.txt` 的 `SRCS`。`System::start()` 会安装所有已经链进固件的 provider。现成的例子是 `about_app.cpp`。

界面用 Brookesia 的 JSON UI（`GuiRootKind::JsonString` 或资源目录），不要在应用里直接画另一套 LVGL 屏幕。Wi-Fi、设置这类服务以后按需加到 `main/idf_component.yml`。`SystemCore` 依赖的 `Device` 服务已经放进依赖里；这块板没有电池和扩展口，对应查询会返回空。

壳的主题和字体在构建时收集到工程目录下的 `littlefs/`，再写入分区 `littlefs_data`，运行时挂到 `/littlefs`。这个目录是生成物，不要手改。
