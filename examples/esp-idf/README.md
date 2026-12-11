# BSP verification apps

[中文](README_CN.md)

These projects use `bsp_ues31s101h1024v600c_u`. Most folders have `README.md` (English) and `README_CN.md` (Chinese) with the install steps and the log lines that mean success.

**ESP32-S31 can only use ESP-IDF master.** Stable releases such as 5.4 or 5.5 do not include this chip. Install Espressif EIM first (<https://dl.espressif.com/dl/eim/index.html>; in mainland China use **Download**, not GitHub), then install the **master** branch. VS Code plus the Espressif IDF extension can come before or after EIM. The full beginner steps, including how to tell the install worked, are at the top of every example README.

Toolchain check:

```powershell
idf.py --version
idf.py --preview --list-targets
```

`idf.py --version` must show a path that contains `master`. The target list must include `esp32s31`.

Flash from the example folder (`COMx` is the CH340 port):

```powershell
idf.py --preview set-target esp32s31
idf.py --preview -p COMx flash monitor
```

Flash succeeded when the log shows **100%**, **Hash of data verified**, **Hard resetting via RTS pin...**, then `Project name:` plus that folder name. Press `Ctrl+]` to leave the monitor.

| Folder | What it checks | Guide |
|--------|----------------|-------|
| `01_display_touch` | LCD, GT911, backlight | [EN](01_display_touch/README.md) / [中文](01_display_touch/README_CN.md) |
| `02_audio_speaker` | ES8389 speaker | [EN](02_audio_speaker/README.md) / [中文](02_audio_speaker/README_CN.md) |
| `03_audio_mic` | Microphone recording to SD | [EN](03_audio_mic/README.md) / [中文](03_audio_mic/README_CN.md) |
| `04_sdcard` | TF / SDMMC | [EN](04_sdcard/README.md) / [中文](04_sdcard/README_CN.md) |
| `05_adc_buttons` | SW3–SW6 | [EN](05_adc_buttons/README.md) / [中文](05_adc_buttons/README_CN.md) |
| `06_uart1` | UART1 GPIO53/54 loopback (Ethernet variant: move R130/R131 to R137/R139) | [EN](06_uart1/README.md) / [中文](06_uart1/README_CN.md) |
| `07_rs485` | RS485 GPIO53/54 (Ethernet variant: move R130/R131 to R133/R135) | [EN](07_rs485/README.md) / [中文](07_rs485/README_CN.md) |
| `08_can` | CAN GPIO53/54 | [EN](08_can/README.md) / [中文](08_can/README_CN.md) |
| `09_ethernet_basic` | Ethernet link and IP address | [EN](09_ethernet_basic/README.md) / [中文](09_ethernet_basic/README_CN.md) |
| `10_wifi_sta` | Wi-Fi 6 station | [EN](10_wifi_sta/README.md) / [中文](10_wifi_sta/README_CN.md) |
| `11_bt_spp` | BLE UART echo | [EN](11_bt_spp/README.md) / [中文](11_bt_spp/README_CN.md) |
| `12_ble_gatt` | BLE HID remote | [EN](12_ble_gatt/README.md) / [中文](12_ble_gatt/README_CN.md) |
| `13_usb_hid` | USB HID mouse from touch | [EN](13_usb_hid/README.md) / [中文](13_usb_hid/README_CN.md) |
| `14_led_buzzer` | WS2812B + buzzer (non-Ethernet variant) | [EN](14_led_buzzer/README.md) / [中文](14_led_buzzer/README_CN.md) |
| `15_avi_player` | SD AVI (MJPEG) playback with speaker | [EN](15_avi_player/README.md) / [中文](15_avi_player/README_CN.md) |
| `16_sd_music` | SD MP3 + LVGL player | [EN](16_sd_music/README.md) / [中文](16_sd_music/README_CN.md) |
| `17_bt_audio` | Classic A2DP / HFP + LVGL | [EN](17_bt_audio/README.md) / [中文](17_bt_audio/README_CN.md) |
| `18_lvgl` | LVGL widgets + touch | [EN](18_lvgl/README.md) / [中文](18_lvgl/README_CN.md) |
| `19_viewe_smarthome` | VIEWE SmartHome Hub UI | [EN](19_viewe_smarthome/README.md) / [中文](19_viewe_smarthome/README_CN.md) |
| `20_brookesia` | ESP-Brookesia desktop | [EN](20_brookesia/README.md) / [中文](20_brookesia/README_CN.md) |

Before flashing `10_wifi_sta`, edit `EXAMPLE_WIFI_SSID` and `EXAMPLE_WIFI_PASSWORD` in `main/main.c` to your own 2.4 GHz access point.

`17_bt_audio` needs this set before `idf.py`, and must not use `idf.py bmgr`:

```powershell
$env:SDKCONFIG_DEFAULTS = "sdkconfig.defaults;sdkconfig.defaults.esp32s31.classic"
```

Clear that variable before building a BLE example. BLE (`11`, `12`) and Classic Bluetooth (`17`) must not be combined in one firmware. The phone name for `17` is `S31-BT-AUDIO`.
