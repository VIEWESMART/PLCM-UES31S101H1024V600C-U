# 19_viewe_smarthome — VIEWE SmartHome Hub UI

[中文](README_CN.md)

A validation project that ports the VIEWE SmartHome Hub UI (a 10.1" 1024×600 smart-home control panel) to this board.

It sits next to `18_lvgl` (the EV / messaging / smart-home example exported by LVGL Pro). The two are independent and **do not interfere with each other**.

## Directory layout

```
19_viewe_smarthome/
├── main/
│   ├── main.c                 BSP startup + loading screen + UI; registers the backlight callback (the brightness slider really drives the PWM)
│   ├── CMakeLists.txt         builds ui_viewe/ and the fonts, defines UI_USE_REAL_FONTS=1
│   ├── idf_component.yml      depends on lvgl 9.5 / registry BSP viewesmart/bsp_ues31s101h1024v600c_u (^1.0.0, downloaded automatically at build time)
│   └── ui_viewe/              the port itself
│       ├── ui_theme.h         design tokens (colors / corner radius / shadows / screen size)
│       ├── ui_common.c/.h     cards / title rows / pills / switches / sliders / rounded photos / chips (all flex flow)
│       ├── ui_state.c/.h      ★ shared state layer: whole-home device state + subscription dispatch + demo clock
│       ├── ui_net.c/.h        Wi-Fi/time state snapshot + time zone table (the simulator has built-in fake data)
│       ├── ui_rgb.c/.h        HSV color model for the three lights + color mixing + light-effect/scene presets
│       ├── ui_wifi_panel.c    full-screen Wi-Fi and time panel
│       ├── ui_color_sheet.c   single-light color sheet (hue/saturation/brightness/preset colors)
│   ├── net_manager.c          Wi-Fi STA / scan / NVS / SNTP / time zone (real hardware)
│   ├── rgb_led.c/.h           on-board WS2812 gradient output (disabled since v10, not compiled; the file is kept)
│       ├── ui_statusbar.c/.h  top status bar (subtitle can update dynamically) + left navigation bar
│       ├── ui_app.c/.h        page manager, 5 screens (instant load by default, see UI_PAGE_ANIM_MS)
│       ├── page_home.c        Home: thermostat / music / lights / temperature curve / scene grid (all interactive)
│       ├── page_light.c       Lights: 3 photo cards of lamps + whole-home scene light effects (switchable)
│       ├── page_air.c         Air quality: AQI / metric grid / PM2.5 curve / fresh air (adjustable)
│       ├── page_scene.c       Scenes: 2×3 large photo cards (tap to run/stop)
│       ├── page_settings.c    Settings: switchable menu, the brightness slider really changes the backlight
│       ├── ui_images.c/.h     21 photo resources, stored directly as RGB565, pre-cropped to the display size
│       ├── ui_icons.c/.h      37 line icons (including play/pause), ARGB8888
│       └── fonts/             4 DengXian fonts (13/16/20/36px, covering every character in the UI)
├── tools/                     scripts that regenerate the resources
├── partitions.csv             factory 8M
└── sdkconfig.defaults         esp32s31 / 16MB flash / Octal PSRAM / LVGL 9 software rendering
```

## v3 interaction (focus of this version)

Every control changed from a static display to an **operable** one. The core is the new `ui_state` shared state layer:

```
control tapped -> change ui_state() -> ui_state_notify() -> every subscribed page refreshes together
```

So pages stay in sync across the UI: change a light on the Home page and the Lights page matches immediately; the scene selected on the Scenes page is highlighted in the 2×2 scene grid on Home; play/pause music on Home and the pill text and icon follow.

| Page | Available interactions |
|------|----------|
| Home | Thermostat ±0.5°C, mutually exclusive cool/heat/fan switch; music play/pause (icon switches), previous/next track (changes the song), progress bar drag; tap a light row or its switch to toggle; tap a cell in the 2×2 scene grid to select it (tap again to cancel) |
| Lights | On/off for each light (the photo dims with it), brightness slider (drag to 0 turns the light off, drag up from 0 turns it on, power estimate updates live); the three **whole-home scene light effect** chips switch exclusively and apply preset brightness and color temperature to all three lights at once |
| Air | Fresh-air power switch (the photo dims with it), fan-speed slider (drag to 0 turns it off), the AQI hint and remaining filter days follow the fan speed and the switch |
| Scenes | Tap any card to run it (mutually exclusive, tap again to stop); selected card: orange outline + check badge + corner mark turns orange + description turns orange |
| Settings | Tap the left menu to switch (highlight + outline on the matching card); **the screen brightness slider really adjusts the backlight PWM** (`main.c` registers a `bsp_display_brightness_set` callback), and the preview image on the right dims with it; screen-off / theme chips are mutually exclusive |

There is also a demo clock (1 s): music that is playing advances its progress automatically and moves to the next track when it finishes; while fresh air is on, the remaining filter life slowly decreases.

Notes:
- `main/CMakeLists.txt` collects sources with `file(GLOB)`. **After adding a .c file you must reconfigure**
  (touch CMakeLists.txt or delete build and start again), otherwise linking fails with `undefined reference`.
- These states are UI demo data. When connecting real devices, replace the fields in `ui_state.c` with device state and
  send control commands after `ui_state_notify()`; the page code does not need to change.
- The auto screen-off chip currently only stores the choice (no screen-off timer is connected), so the screen does not suddenly go black during a demo.

## v5 SD card music playback (focus of this version)

The music card on the Home page went from "fake data" to **really playing MP3 files from the SD card** (ported from this repository's
`16_sd_music` example): play/pause and previous/next really produce sound, the track name shows the SD card
file name (without .mp3), the second line shows "track x / N", and the progress bar and time follow real playback.

How to use it:

1. Format the SD card as **FAT32** and put the `*.mp3` files directly in the card root, or in a `music/` subfolder
   (both places are scanned, sorted by file name, up to 128 tracks; Chinese file names are supported).
2. After power-on the SD card is mounted automatically in the background (no card does not freeze the UI; the music card shows
   "未检测到 SD 卡" / no SD card detected). Tracks that are found appear on the music card; tap play to start.

Implementation structure (`main/ui_viewe/`):

- `ui_music.h/.c` — UI adapter layer. Pages only call `ui_music_get()/toggle()/prev()/next()`.
  Internally it polls the backend every 200 ms and mirrors the state into `ui_state` (playing/track/progress);
  the pages just subscribe and refresh. When compiled with `UI_SIM`, this layer switches to a built-in demo playlist so the PC renderer can
  verify the UI offline (same behavior as before v4).
- `sd_player.h/.c` — real-hardware backend (same decode chain as 16_sd_music:
  `esp_audio_simple_player` → `esp_codec_dev` → ES8389):
  - Initialization runs in its own background task: codec (I2S 48k/16bit/2ch) → mount SD → scan
    → create decoder → command loop. With no SD card it retries every 1.5 s and does not block app_main.
  - When a track ends it moves to the next one automatically. After the decoder reports the bit rate, the total duration is estimated as `file bytes × 8 / bit rate`,
    and progress = seconds played / total duration (basically accurate for CBR MP3).
  - `esp_audio_simple_player` has no seek API, so the progress bar is display-only and cannot be dragged.

Configuration: `main/idf_component.yml` adds `espressif/esp_audio_simple_player ^0.9.6~1`;
`sdkconfig.defaults` adds FATFS long file names + UTF-8 encoding (required for Chinese file names),
and decoder output fixed to 48k/stereo/16bit (matching the BSP I2S default clock and the ES8389).

## v6 SD music reliability fixes + diagnostics (focus of this version)

Field report: "the SD card is mounted, but tapping play makes no sound, and the play button seems not to respond". Investigation confirmed that touch
was fine (real LVGL hit testing in the simulator showed play/previous/next could all be tapped).
The problem was the playback backend "failing silently": when any step failed, the UI was not updated, so the user only saw a button that did not respond.

Changes in this version:

1. **Failures are no longer silent; the UI shows the exact reason** (the pill in the top-right corner of the music card + the title row):
   | Display | Meaning |
   |------|------|
   | 未检测到 SD 卡 / 请插入 SD 卡 (no SD card detected / insert an SD card) | No card, or mounting failed |
   | SD 卡内没有 MP3 / 无音乐 (no MP3 on the SD card / no music) | The card is mounted but no mp3 was found |
   | 播放失败 / 播放器初始化失败 (playback failed / player init failed) | Codec or decoder creation failed (usually out of memory) |
   | 播放失败 / 文件无法播放 (playback failed / file cannot be played) | Opening or decoding this file failed |
   | 待播放 (ready to play) | Everything is fine, play has not been tapped yet (it used to wrongly show "paused") |
2. **The UI state mirror is now triggered by the backend `gen` counter**: it used to compare only
   playing/track/progress, so changes such as "scan finished and found no mp3" or "mount completed" did not
   refresh the UI, and the card stayed on the initial "未检测到 SD 卡".
3. **Scanning now covers the root directory + one level of subdirectories** (`/music`, `/Music`, folders named after artists are all recognized),
   still sorted by file name, limit 128 tracks.
4. **A card inserted after power-on also works**: tapping play when the playlist is empty rescans automatically; if codec / decoder creation
   failed, the next play retries, so one failure no longer disables playback permanently.
5. **Playback supervision**: if the UI shows "playing" but no PCM frame is written to the codec within 3 seconds, decoding is judged to have failed and
   the UI shows "文件无法播放" (file cannot be played), so the UI does not pretend to play.
6. Playback explicitly calls `esp_codec_dev_set_out_mute(false)` first; default volume 70 (was 60).

### Serial log reference (check these when debugging music problems)

Open the serial port (`idf.py -p COMx monitor` or your flashing tool) and filter for `sd_music`:

| Log | Meaning |
|------|------|
| `初始化 codec（ES8389）… 空闲内部堆 … / PSRAM …` | Initialization starts; also prints free memory |
| `esp_codec_dev_open -> ESP_OK` | Codec opened (anything other than OK is a hardware/pin/power problem) |
| `codec 就绪：48000 Hz … 功放已使能` | Output path ready |
| `esp_audio_simple_player_new -> ESP_OK (handle=0x…)` | Decoder created; on failure it prints the remaining internal heap |
| `SD 卡已挂载于 /sdcard` | Mount succeeded |
| `扫描完成：N 首` + `[0] /sdcard/xxx.mp3` | Which files were found (N=0 means a path/extension problem) |
| `收到命令 cmd=5 …` | The play-button command really reached the backend (missing line = touch/event problem) |
| `开始播放 [0] file:///sdcard/xxx.mp3 (NNNN B)` | The decoder accepted the file |
| `MP3 信息：44100 Hz / 2 ch / 16 bit / 320000 bps` | The decoder parsed the file |
| `首个 PCM 数据块已写入 codec（NNNN 字节）` | **The key line for real sound output** |
| `播放 3 秒仍未输出任何 PCM` | The decoder produced no data (corrupt file / unsupported format) |
| `esp_codec_dev_write 失败：…` | I2S write failed (clock/DMA problem) |

## v7 Playback progress calibration (audio clock + MP3 frame header) (focus of this version)

Field report: "music plays now, but the progress bar and time are not in sync". There were two causes, both in the old implementation:

1. **Elapsed time used the wall clock**: it timed from the start of playback with `xTaskGetTickCount()`. When an SD read
   stalled or decoding jittered, the sound paused but the time kept running, so the drift grew the longer it played; accumulating segments across track changes / resume
   also stacked the errors.
2. **Total duration was estimated**: `file bytes × 8 / bit rate reported by the decoder`. CBR was roughly right,
   but **VBR files were off by tens of percent**; when the decoder reported a bit rate of 0, the progress bar stayed at `--:--` forever.

This version changes to:

- **Elapsed time = audio clock**: accumulates the PCM bytes that were really written by `esp_codec_dev_write` successfully,
  converted with the fixed output format (48 kHz × 2 ch × 16 bit = 192000 B/s, guaranteed by
  `RESAMPLE_DEST_RATE / CH_CVT_DEST / BIT_CVT_DEST_16BIT` in sdkconfig). What is written
  is what is played, so pausing stops it naturally and stalls stop it too; it no longer guesses from the wall clock.
- **Total duration = parsing the MP3 frame header** (new `mp3_probe.h/.c`, pure header parsing, reads only 16 KB):
  - Prefers the **total frame count** in the Xing / Info / VBRI header: `frames × samples per frame / sample rate`,
    which is also exact for VBR files;
  - Without such a header, uses the bit rate of the first frame as CBR (error < 1 frame);
  - Also skips ID3v2 (any size) and a trailing ID3v1 tag correctly, and supports MPEG1 / MPEG2 /
    MPEG2.5 (1152 / 576 samples per frame).
- **Progress bar range changed to 0-1000 (per mille)**: it used to be 0-100, so for a 4-minute song one step was 2.4 seconds
  and the bar moved in visible jumps; now it refreshes every 200 ms and moves very smoothly.
- The playback position never exceeds the total duration (clamped at the end), and on a track change the audio clock is reset **before** `run()`,
  so the tail of the previous track is not counted into the new one.

Verification: `mp3_probe` was unit-tested on a PC with synthetic samples (CBR / Info header / VBR Xing / 8 KB ID3v2 /
MPEG2 mono). The parsed duration was within ≤ 1 ms of the theoretical value (for the CBR case without Xing, the error comes from frame-length rounding in the synthetic
file itself). The test program is in `D:\WorkBuddyData\tools\mp3probe\`.

> Note: `esp_audio_simple_player` has no seek API, so the progress bar is still display-only and cannot be dragged.
> If a decoder with seek is used later, the `elapsed_ms` audio clock can be reused as is.

## v8 Wi-Fi connection + network time + RGB light effects (focus of this version)

### 1) Wi-Fi connection (real connection: scan / enter password / reconnect after disconnect)

- Settings page → the "Network" card shows SSID / IP / time / time zone live. Tap the card or "管理 Wi-Fi 与时间" (manage Wi-Fi and time)
  to open the full-screen panel; it can also be opened from any page (the panel is on layer_top).
- Left side of the panel: the automatically scanned AP list (signal bars + secured/open + saved marker); tap to connect.
  Secured networks open a password box. The keyboard is a custom-drawn ASCII keyboard (caps toggle / space / backspace)
  that does not depend on the LVGL symbol font (the Chinese font has no LV_SYMBOL code points, so lv_keyboard would show boxes).
- Credentials are stored in NVS (namespace `hubnet`) and the board reconnects automatically at power-on. **When connected**, the list header shows two buttons:
  "断开" (disconnect only, keeps the password) and "忘记此网络" (forget this network: disconnect + clear the NVS credentials, so it no longer reconnects automatically).
  After a disconnect it retries automatically 3 times. A wrong password (reason 15/202/204) is not retried; the UI shows "密码错误" (wrong password) directly.
  A connection that gets no IP within 15 s is treated as a timeout.
- Scanning and connecting both run in `net_task` (8 KB stack); the UI thread only posts commands and never blocks the UI.

### 2) Network time + time zones (China / US East and West Coast / Germany / UK / Japan / Sydney)

- After connecting to Wi-Fi, SNTP syncs the time automatically. Servers: `ntp.aliyun.com` / `pool.ntp.org` /
  `time.cloudflare.com` (`CONFIG_LWIP_SNTP_MAX_SERVERS=3`).
- Time zones use POSIX TZ strings + `setenv("TZ") + tzset()`, and **daylight saving time is handled automatically**:
  US from the second Sunday in March to the first Sunday in November, EU from the last Sunday in March to the last Sunday in October switch automatically,
  and the UTC offset shown in the panel is also computed for the current day.
- The top-bar clock (all pages) refreshes every second; before sync it shows `--:--`.
- The time zone choice is saved to NVS and kept after reboot.

### 3) RGB light control (on-board WS2812, GPIO46; on the default Ethernet variant GPIO46 is used by the Ethernet PHY reset, so the light is unavailable)

- Each of the three lights (living room / dining room / bedroom) has on/off + brightness + **hue/saturation (HSV)**:
  - Lights page: tap any light card to open the color sheet — a rainbow hue bar (tap or drag) + saturation + brightness +
    10 preset colors (warm white / neutral white / cool white / coral / rose / amber / forest / lake blue / indigo / violet).
    The dot at the bottom-left of the card shows the current light color; when the light is on, the photo gets a matching color tint.
  - Whole-home scene light effects grew from 3 to **5**: warm / natural / night light / cinema (dim deep blue) / party (three lights in different colors).
  - Scene linkage: arrive home = warm, leave home = all off, movie = cinema, wake up / guests = natural, sleep = night light.
- The board has only one RGB LED, which shows the **brightness-weighted mixed color of the three lights** (the "whole-home ambient color"),
  with brightness taken from the brightest light and scaled down. Color changes fade over ~250 ms in 25 ms steps instead of jumping.
- Data path: page → `ui_state` (including per-light hue/sat) → `ui_rgb_mixed()` → `rgb_led_set_target()`
  → RMT WS2812. The PC simulator does not compile the driver file; the logic layer is shared.

### New files

```
main/net_manager.c        Wi-Fi STA / scan / NVS / SNTP / time zone (real hardware only)
main/rgb_led.c/.h         WS2812 gradient output (real hardware only)
ui_viewe/ui_net.c/.h      network state snapshot + time zone table (shared by hardware/simulator; simulator has built-in fake data)
ui_viewe/ui_rgb.c/.h      HSV color model + color mixing + scene/light-effect presets
ui_viewe/ui_modal.c/.h    overlay helpers (full-screen panel / centered dialog)
ui_viewe/ui_wifi_panel.c  full-screen Wi-Fi and time panel (AP list / password keyboard / time zone / time sync)
ui_viewe/ui_keyboard.c/.h custom-drawn ASCII keyboard
ui_viewe/ui_color_sheet.c single-light color sheet
```

### Troubleshooting

| Symptom | What to do |
|------|------|
| Stuck on "connecting" | Check the reason code in the `netmgr` log with `idf.py monitor`; 15/202/204 = wrong password, 201 = AP not found |
| Time stays `--:--` | Not connected to Wi-Fi; or UDP 53/123 is blocked by the router; try a phone hotspot |
| Time did not change after changing the time zone | Tap another time zone in the panel and switch back (switching the time zone runs `tzset()` immediately and recomputes local time) |
| RGB LED does not light | Check whether the boot log shows `rgb_led` init failed; make sure at least one light is on in the UI |
| Want the RGB LED to show one light instead of the mix | Change `ui_rgb_sync_led()`: replace `ui_rgb_mixed()` with `ui_rgb_room_color(0)` |
## v9 Fix tearing / drifting screen after Wi-Fi is enabled (focus of this version)

### Symptom

After Wi-Fi networking and on-board RGB LED control were added, the RGB screen showed horizontal misalignment, whole-screen drift, and tearing stripes.

### Root cause

The display path on this board is extremely timing-sensitive: `fb_in_psram=1` + bounce buffer (30 lines)
+ 2-frame VSYNC swap, relying on the GDMA EOF interrupt to keep copying pixels from the PSRAM frame buffer into the internal bounce buffer.
The BSP `display.h` already notes: "40MHz + bounce 30 leaves PSRAM headroom for Wi-Fi; at 52MHz the display underruns into stripes/tearing as soon as the radio is on". Three factors combined to trigger the fault:

1. **Flash writes interrupt the pixel stream (main cause)**. Wi-Fi brings NVS writes (credentials / time zone / PHY calibration),
   and the cache is disabled during flash writes. `CONFIG_LCD_RGB_ISR_IRAM_SAFE` was originally off, so
   the GDMA EOF ISR code in flash could not execute → the bounce buffer starved → line offsets accumulated → drifting screen.
   The IDF Kconfig text says: "Ensure the LCD interrupt is IRAM-Safe ... when the cache
   is disabled (e.g. SPI Flash write) ... keep flushing the screen".
2. **CPU0 was preempted by radio tasks**. The LVGL refresh task is pinned to CPU0 by the BSP (priority 4; only CPU0's
   L1 writeback publishes dirty frame-buffer lines). The Wi-Fi task (23) / LWIP tcpip (18) /
   `net_task` (4) were on CPU0 or any core by default and kept preempting after connecting → the VSYNC swap window was missed → tearing.
3. **Many no-op refreshes that wrote unchanged values** added bandwidth pressure: the status bar unconditionally wrote 5 pages × 3
   labels/styles every second, the Settings page unconditionally wrote dozens of styles every second, and the Wi-Fi panel repainted everything every 500 ms.
   In full-frame swap mode, marking even one label dirty redraws the 1.2 MB frame buffer.

### Fixes

| Where | Change |
|------|------|
| `sdkconfig.defaults` / `sdkconfig` | `CONFIG_LCD_RGB_ISR_IRAM_SAFE=y`; Wi-Fi task `CONFIG_ESP_WIFI_TASK_PINNED_TO_CORE_1=y`; LWIP `CONFIG_LWIP_TCPIP_TASK_AFFINITY_CPU1=y` |
| `main/net_manager.c` | `net_task` changed to `xTaskCreatePinnedToCore(..., 1)`, priority 4 → 3 (below LVGL) |
| `main/rgb_led.c` | `rgb_led_task` pinned to CPU1, so RMT transfers/waits do not run on CPU0 |
| `main/main.c` | `net_start()` / `rgb_led_start()` delayed until 300 ms after the first frame is stable |
| `ui_statusbar.c` | Each item caches clk/day/online and does not touch LVGL at all if the value is unchanged; `reset()` invalidates the cache |
| `page_settings.c` | The timer gets a "state signature" and skips all of `refresh_settings()` when the page is static |
| `ui_wifi_panel.c` | pill / clock / scan button / time zone chips all write only on change; tick 500 ms → 1000 ms |

> `CONFIG_LCD_RGB_ISR_IRAM_SAFE` also `select`s `GDMA_ISR_HANDLER_IN_IRAM` and
> `ESP_PERIPH_CTRL_FUNC_IN_IRAM`, which costs a little IRAM. This is a necessary cost.

### Verification after flashing

- The screen should not jitter on the first frame after power-on, when connecting Wi-Fi, when entering a password, or when switching the time zone (all four write NVS).
- Leave a static page for 1 minute; the image should be completely stable, with no periodic stripes.
- In `idf.py monitor`, `bsp_display` prints `RGB LCD 1024x600 RGB565 ready (2 FB,
  pclk 40 MHz, bounce 30)`, which confirms the configuration was not reverted.

### If stripes remain (try in order)

1. Lower `BSP_LCD_PIXEL_CLOCK_HZ` in the BSP `include/bsp/display.h` from 40 MHz to 32 MHz
   (refresh rate drops to about 37 Hz, but the DMA supply margin is larger). Note that `BSP_LCD_BOUNCE_BUFFER_HEIGHT`
   must be an even divisor of 600 and ≤ 48; 30 is already the largest valid value, so do not raise it.
2. After confirming the flash chip on the board supports it, enable `CONFIG_SPI_FLASH_AUTO_SUSPEND=y`
   (this option depends on the hardware; Espressif asks you to check the module part number first, so do not enable it blindly).
3. Bisect: in `app_main()`, first comment out `net_start()` and keep only the RGB LED, then the reverse,
   to see which one triggers it. You can also temporarily change the 25 ms step of `rgb_led_task` to 100 ms.

## v16 Password input feel + show/hide toggle (focus of this version)

### Symptom

When entering the Wi-Fi password, "the character appears a moment after pressing", with an occasional stutter; overall interaction also felt slightly sluggish.

### Root cause (two places, neither is rendering being too slow)

1. **The keyboard waited for release**: all 48 keys in `ui_keyboard.c` used `LV_EVENT_CLICKED`.
   The full CLICKED chain is "press → release → dispatch only if there was no drag". With 10 ms touch sampling +
   a 16 ms refresh period, every character waited a whole release confirmation, which is most obvious when typing a password quickly.
2. **The list behind the dialog was being rebuilt**: the password box is on `lv_layer_top()`, but `panel_tick` still ran
   `ui_net_poll()` + `panel_refresh()` every second. When scan results came back, `gen++` triggered
   `rebuild_list()`, which destroyed and rebuilt the whole AP list, taking tens to over a hundred milliseconds, right between two key presses.

> Note: the v13 refresh period (16 ms), touch sampling (10 ms), per-screen filtering in `ui_state_notify()`,
> and LVGL task priority 5 are all in effect in this version; no configuration was reverted. The remaining "full-screen redraw on page change
> ≈200 ms" is the PSRAM bandwidth floor of 1024×600×2B×60Hz ≈74 MB/s, which this version cannot fix by tuning
> (see the `lv_refr_now()` measurements in v13).

### Changes (only `ui_keyboard.c` / `ui_wifi_panel.c`; no change in functional behavior)

- Keys now use `LV_EVENT_PRESSED`: input happens on press, removing the wait for release. There is no scrollable area inside the dialog, so
  PRESSED cannot misfire; the event is dispatched once per state transition, so holding a key does not repeat. Visual feedback still comes from the
  `LV_STATE_PRESSED` background color.
- New `s_pwd_open`: while the password dialog is open, `panel_tick` only syncs the network snapshot and does not touch LVGL.
  The dialog's `LV_EVENT_DELETE` callback unfreezes and refreshes once, covering all three close paths: "cancel / join / tap the backdrop".
  Scan results that arrive while the dialog is open are not lost; they appear immediately after it closes.
- **Password show / hide button**: the input box is placed in a row container (`flex_grow` fills the remaining width),
  with a 72×48 toggle button on the right. Tapping it toggles `lv_textarea_set_password_mode()`.
  The button text is plain ASCII: `"abc"` (currently hidden, tap to show) / `"***"` (currently plain, tap to hide).
  In plain-text mode the button switches to a `C_WARM_LIGHT` warm background + `C_WARM` text as state feedback.
  It deliberately does not use `LV_SYMBOL_EYE_*` (private glyphs that have no code points in this project's Chinese fonts and would show as boxes),
  and does not add new Chinese strings (adding glyphs requires rerunning `tools/gen_fonts_v2.py`, which is not worth it for one toggle).

### Build pitfall after moving the project to `E:\Sync\idf_debuging\10_1_s31`

`build/` was synced from the old path, and `build.ninja` had **18384 hard-coded occurrences of
`.../10_1_s31/...`**; `CMAKE_HOME_DIRECTORY` in `CMakeCache.txt`
also pointed to the old location. Running `ninja` directly **silently compiled the sources of the old project**,
so changes had no visible effect. It had to be reconfigured:

```powershell
# 1) Back up/delete the old cache first (CMake refuses to change the home directory in place)
Remove-Item build\CMakeCache.txt
# 2) Specify Ninja explicitly: after deleting the cache, CMake falls back to NMake and fails with 'nmake -?'
. C:\Espressif\tools\Microsoft.master.PowerShell_profile.ps1
cmake -G Ninja -S . -B build -DIDF_TARGET=esp32s31 -DCONFIGDEP_ENABLE=OFF
# 3) The path changed, so 2291 targets are rebuilt; gcc on this machine occasionally deadlocks, run serially with the watchdog
powershell -NoProfile -ExecutionPolicy Bypass -File D:\WorkBuddyData\scripts\idf_ninja_watchdog.ps1
```

Sign that configuration succeeded: `10_1_s31` appears in `build.ninja`, and `bsp_ues31s101h1024v600c_u` appears 0 times.
Also, `PROJ` in `D:\WorkBuddyData\scripts\_sync_dist_v8.py` was switched to the new path.

## v14 Fix repeated reboots after Wi-Fi starts: Cache error crash loop (focus of this version)

### Symptom (log signature)

```
I (2843) phy_init: failed to load RF calibration data (0x1102), falling back to full calibration
Guru Meditation Error: Core  / panic'ed (Cache error).
--- 0x2f80d2e0: memcpy in ROM
--- 0x2f0056ce: lcd_rgb_panel_fill_bounce_buffer at .../esp_lcd_panel_rgb.c:1167
(Core1 Saved PC in nvs::Storage::writeMultiPageBlob)
```

### Root cause (three layers stacked; any one missing would not crash)

1. Full PHY calibration writes several KB of calibration data as an NVS **multi-page blob** (one page erase takes 30 ms+);
2. During flash erase/write **the cache is disabled**, and any CPU access to a cache-mapped area (including the PSRAM frame buffer) causes a Cache access error;
3. `CONFIG_LCD_RGB_ISR_IRAM_SAFE=y` lets the bounce ISR **keep running** in IRAM, and it `memcpy`s from the PSRAM frame buffer every ~0.3 ms → it always hits the erase/write window → crash → reboot → calibration data still not written → endless loop.

> Note: when v9 enabled IRAM_SAFE, it was assumed to only "let the ISR run", but it also lets the ISR
> **read PSRAM** while the cache is disabled — the side effect v9 did not anticipate. In the v9 era it was
> actually always off in sdkconfig (the =y in defaults does not override an already generated sdkconfig), and the tearing was fixed by
> "pinning WiFi/LWIP to CPU1 + fewer no-op refreshes". After sdkconfig was regenerated on 2026-11-05,
> it was enabled for the first time, which exposed this crash chain.

### Fix

`CONFIG_SPI_FLASH_AUTO_SUSPEND=y` (added to sdkconfig + defaults; S31 hardware supports
`SOC_SPI_MEM_SUPPORT_AUTO_SUSPEND`): when a cache access arrives, flash erase/write is suspended automatically,
the read is served first, then the operation resumes. IRAM-safe stays enabled, so the tearing fix is unaffected.

### Fallback (if the flash chip does not support suspend: NVS write errors / lost data / still crashing)

Turn off `CONFIG_LCD_RGB_ISR_IRAM_SAFE`: the ISR code is in flash and cannot run while the cache is disabled
→ the image only jitters briefly (GDMA starvation), with no Cache error. This is the form that actually ran for a long time before v9.

## v13 Interaction latency optimization: removing the "wait a moment" chain (focus of this version)

After v12 every feature worked (Wi-Fi / SD / playback / color / five light effects / Chinese-English switch),
but the feel was still "it moves a moment after pressing". This version does not change any feature logic; it only shortens the response path.

### 1) First, work out how long one tap waits

Between press and screen change, four fixed waits were chained:

| Stage | Before | After | Note |
|---|---|---|---|
| Wait for the LVGL refresh timer | 33 ms | **16 ms** | `LV_DEF_REFR_PERIOD` default 33 (about 30 Hz requested) |
| Wait for touch sampling | 33 ms | **10 ms** | indev read timer period = `LV_DEF_REFR_PERIOD` |
| Software rendering | ~5–20 ms | same | see measurements below |
| Wait for the VSYNC frame swap | 0–21 ms | same | 1024×600 @PCLK 40 MHz, one frame scan is about 21 ms, the physical floor |

Before, worst case 33 + 33 + rendering + 21 ≈ **90 ms**, which is exactly the scale of "a moment later".
After, the same path ≈ **16 + 10 + rendering + 21 ≈ 50 ms**, and the waits no longer double up.

### 2) Four changes

**a. Refresh period 33 → 16 ms** (`sdkconfig.defaults`)

```ini
CONFIG_LV_DEF_REFR_PERIOD=16
```

With no dirty area, `lv_timer_handler()` returns immediately and draws no frame, so idle power is unchanged.
(That is why the fps log below is almost never printed when the screen is static.)

**b. Touch sampling 33 → 10 ms** (`bsp_lvgl.c`)

LVGL 9.5 has **no** `lv_indev_set_read_period()` API. The sampling period is created in
`lv_indev.c` with `lv_timer_create(lv_indev_read_timer_cb, LV_DEF_REFR_PERIOD, …)`,
so the only way is to get that timer and change its period:

```c
lv_timer_t * rt = lv_indev_get_read_timer(s_indev);
lv_timer_set_period(rt, 10);
lv_timer_ready(rt);      /* reschedule with the new period immediately, otherwise it takes effect only after the old period expires */
```

The GT911 uses 400k I2C, and one point read takes about 1 ms, so 10 ms sampling uses almost no CPU.

**c. Stop refreshing invisible pages** (`ui_state.c` / `page_*.c`)

`ui_state_notify()` used to call every subscriber indiscriminately. Dragging one slider made all 5 pages
run `lv_label_set_text` + flex relayout — LVGL discards the dirty marks, but **the layout computation was wasted**.

New `ui_state_subscribe_scr(cb, scr)` filters by `lv_screen_active()` when notifying:

```c
void * active = (void *)lv_screen_active();
for (int i = 0; i < S_ncb; i++) {
    if (!S_cbs[i]) continue;
    if (S_cb_scr[i] && active && S_cb_scr[i] != active) continue;
    S_cbs[i]();
}
```

Two places must refresh afterwards, otherwise data stays stale after a page change:
- End of `ui_app_goto()`: call `ui_state_notify()` right after switching
- `rebuild_task()` (rebuild on language switch) + after building the first screen: first `ui_state_reset_subscribers()` (the old page objects are about to be freed,
  so the screen pointers become invalid), then `ui_state_notify()`

**d. Throttle drag callbacks** (`page_light.c` / `ui_color_sheet.c`)

After sampling went to 10 ms, `LV_EVENT_VALUE_CHANGED` can arrive over a hundred times per second. The knob itself follows the finger
natively in LVGL, and text updating 50 ms late is not noticeable:

```c
if (lv_event_get_code(e) == LV_EVENT_RELEASED || ui_state_notify_gate(50)) {
    ui_state_notify();      /* state is written every time; only the full-page refresh is limited to 20 times/second */
}
```

Release sends the final value (`LV_EVENT_RELEASED` bypasses the gate). `sheet_refresh()` in the color sheet is
**not** throttled (it only touches a few objects in the sheet and must follow the finger); only the Lights page underneath is throttled.
The hue bar's `RELEASED` returns early: the indev is already released at that point, so `lv_indev_active()` may be NULL.

**e. Two free gains**: LVGL task priority 4 → 5 (blocked 99% of the time, only affects the drawing part, still far below
tcpip 18 / wifi 23); card shadow cache (see below).

### 3) Pitfall: `LV_DRAW_SW_SHADOW_CACHE_SIZE` is a "side length", not bytes

Card shadows (`shadow_width` + rounded corners) recompute a rounded Gaussian blur on every partial redraw, one of the
largest pure-compute costs in this project. We wanted to enable the cache, but **this Kconfig is in pixels of side length, and RAM cost is the square**:

```c
/* lv_draw_sw_private.h */
uint8_t cache[LV_DRAW_SW_SHADOW_CACHE_SIZE * LV_DRAW_SW_SHADOW_CACHE_SIZE];
```

Entering 8192 means 8192² = 64 MB, and the link fails directly:

```
ld: section `.dram0.bss' will not fit in region `sram_seg'
ld: region `sram_seg' overflowed by 66758976 bytes
```

`66758976 = 8192×8192 − 349888` (349888 is exactly the size of the internal RAM segment), so the numbers match.

The correct value only needs to be ≥ the largest `corner_size` (= shadow_width 34 + corner radius 20 = 54):

```ini
CONFIG_LV_DRAW_SW_SHADOW_CACHE_SIZE=64    # 64×64 = 4 KB
```

Anything larger simply is not cached (the source has a `corner_size² < sizeof(cache)` guard) and correctness is unaffected.

### 4) How to verify it "really got faster": `UI_PERF_LOG`

In `main.c` it hooks `RENDER_START` / `RENDER_READY` of the display object and prints one line every 5 seconds.
When idle, LVGL produces no dirty areas and these two events are not sent at all, so it does not spam the log.

```
I (6561) viewe_ui: UI 渲染 5.0s：1.0 fps，单帧均 125.1 ms，峰 283 ms
I (11561) viewe_ui: UI 渲染 5.0s：0.2 fps，单帧均 21.0 ms，峰 21 ms
```

- The first line is **first screen at power-on** (welcome page + building 5 pages + first full-screen draw); 125 ms is seen only once and is not an interaction value
- The second line is the **static state**: only one status bar update; **21.0 ms per frame is exactly the panel's frame scan time**,
  which means rendering is already at the VSYNC floor, so optimizing rendering further is pointless. What remains are "waiting for the timer" and "waiting for touch",
  and this version already cut both by more than half

Criteria: average ~20 ms and peak <35 ms = responsive; average >50 ms = rendering is the bottleneck (shadows / large images / full-screen redraw);
very low frame time but also low fps = the timer period is too long. A release build can set `UI_PERF_LOG` to 0 to turn it off.

### 5) Measurement conclusion: the remaining latency is in the "full-screen redraw", not input polling

Using `UI_SELFTEST` in `main.c` (a temporary self-test, 0 in the release build; it forces a
synchronous redraw with `lv_refr_now()` and times it, so it measures pure drawing cost, independent of the refresh period), three sets of data were measured.

**a. Full-screen redraw per page (3 runs each)**

| Page | HOME | LIGHT | AIR | SCENE | SETTINGS |
|---|---|---|---|---|---|
| Full-screen redraw | 246/235/279 | 249/217/257 | 185/192/192 | 245/235/235 | 222/236/236 |

The pages have very different numbers of images, yet the times cluster between 185 and 280 ms — so it has little to do with "what the page draws".

**b. Subtracting within the same page (Home)**

| Configuration | Full-screen redraw | Note |
|---|---|---|
| Baseline (shadows + images) | 237/285/242 ms | — |
| All shadows off | 235/220/220 ms | Shadows account for about 30 ms |
| All images hidden as well | 180/133/177 ms | Images account for about another 60 ms |
| **Plain background** | **≈160 ms** | No image and no shadow; this is the floor |

**c. Why even a plain background takes 160 ms**

The PSRAM bandwidth of 1024×600×2 B×60 Hz ≈ **74 MB/s** is occupied by the RGB panel scan (DMA continuously reads the frame buffer),
so CPU writes to the frame buffer only get the remaining bandwidth; 614k pixels ≈ 160 ms is the physical floor of this board.

(It was also confirmed that this is not caused by a "full-frame memcpy": in `esp_lcd_panel_rgb.c`, when the draw buffer itself is the panel
frame buffer, the CPU copy is skipped, and this project's DOUBLE_DIRECT hits exactly that shortcut.)

**Conclusion and implications**

- Operations that dirty only a small area, such as **tapping a switch, dragging a slider, dragging in the color sheet**, already have frame times at the
  floor of **21–26 ms (one VSYNC frame)**, so cutting the wait from ~90 ms to ~50 ms in this version is a real gain
- **Changing pages** always redraws the whole screen, and ~200 ms is the physical cost of the current architecture. Going faster requires changing the rendering path:
  switch to `PARTIAL` mode + blit only dirty areas (the tearing fixed in v9 may come back, needs evaluation);
  or lower PCLK / resolution; or change page transitions from "full-screen slide" to a transition that does not redraw the whole screen
- So if the "felt latency" happens mainly when changing pages, do not keep tuning timers; that is not where the problem is

### 6) Verification checklist (this version only touches the response path; features must be rechecked one by one)

- [x] Music: `esp_audio_simple_player_new -> ESP_OK`, 67471 B internal heap left,
      first PCM block written to the codec, a 216-second track plays normally (self-test measurement, no OOM, no reboot)
- [x] Wi-Fi connect, scan (20 APs), SNTP time sync
- [x] SD card mounted + 10 tracks found
- [x] No `LV_ASSERT` at startup, no watchdog reset, idle frame 23 ms
- [ ] Lights page interaction: tap a card to toggle, drag brightness, drag hue/saturation/brightness in the color sheet; values do not jump back after release
- [ ] Five scene light effects
- [ ] Music UI: pause / previous / next / volume buttons
- [ ] Chinese-English switch: **after switching, every page must show the latest data** (the easiest thing to miss in item c)
- [ ] Page change feel: if it looks "choppy while sliding", that is the full-screen redraw described in item 5, not a bug

## v12 Tapping play reboots the whole device: I2S DMA competes for internal RAM (focus of this version)

After v11, Wi-Fi could connect and the SD card was recognized, but **pressing play caused a black screen and reboot**.

### What actually happened

```
I (3880) sd_music: 初始化 codec（ES8389）… 空闲内部堆 86243 B / PSRAM 14189712 B
W (3883) i2s_common: dma frame num is adjusted to 1023 to align the dma buffer with 1, bufsize = 4092
W (3893) i2s_common: the rx channel on I2S0 is switched from master to slave for full-duplex mode
E (3910) i2s_common: allocate DMA buffer failed
E (3921) i2s_std: i2s_std_set_slot(197): allocate dma resources failed
ESP_ERROR_CHECK failed: esp_err_t 0x101 (ESP_ERR_NO_MEM) at 0x40021572
file: ".../bsp_espressif__bsp_ues31s101h1024v600c_u/src/bsp_audio.c" line 59
func: bsp_audio_init
expression: i2s_channel_init_std_mode(s_i2s_rx, &std_cfg)
abort() was called at PC 0x2f00ed2b on core 1
```

Two problems stacked:

| Stage | Fact |
|---|---|
| **Memory** | `bsp_audio_init()` creates **full duplex** (TX + RX). Per channel `8 descriptors × 1024 frames × 4 B ≈ 32 KB`; after `i2s_std` adjusts 1024 to 1023 it is 4092 B/block × 8 = **32 KB**. TX succeeded, and when RX asked for another 32 KB, internal RAM was no longer enough (86 KB total, but fragmented so no contiguous 32 KB was available) |
| **Failure handling** | With `CONFIG_BSP_ERROR_CHECK=y`, `BSP_ERROR_CHECK_RETURN_ERR` expands to `ESP_ERROR_CHECK` — the name says RETURN_ERR, but it actually **abort()s**. So "audio init failed" became "whole device reboots" |

### Fix

| Where | Change | Effect |
|---|---|---|
| BSP `src/bsp_audio.c` | DMA depth `8 × 1024` → **`4 × 512`** (4092 B → 2048 B/block) | Per channel 32 KB → **8 KB**, full duplex total 64 KB → **16 KB**, saving 48 KB of internal RAM. At 48 kHz, 512 frames = 10.6 ms, 4 segments ≈ 42 ms of buffering, enough for MP3 playback; 512×4=2048 B is exactly 32 cache lines, so the driver's alignment adjustment is not triggered either |
| same | **Allocate DMA for TX only**; RX is lazily initialized by `audio_rx_start()` | A smart-home panel only plays audio, so it no longer pays 8 KB for an unused microphone; `bsp_audio_codec_microphone_init()` still works (it brings up RX internally first) |
| same | All `BSP_ERROR_CHECK_RETURN_ERR` / `BSP_NULL_CHECK` in the audio path replaced by a custom `AUDIO_TRY`: **log + return the error**, never abort | Not enough memory, codec not fitted, speaker not connected — all only make "music unavailable"; the UI and other features keep working. Audio is optional and should not be able to kill the whole device |
| same | On failure, `i2s_del_channel()` releases the channel | Otherwise the next `i2s_new_channel` reports `ESP_ERR_INVALID_STATE` (port already in use), and retries fail forever |

> Also a correction to a v11 statement: the "88 KB" for `esp_audio_simple_player_new` was not accurate.
> Looking at `esp_gmf_oal_mem.c`, GMF's `esp_gmf_oal_malloc/calloc` all use
> `MALLOC_CAP_SPIRAM`, so the decode pipeline payloads were already in PSRAM.
> What really consumes internal RAM is the **I2S DMA descriptors** (internal RAM only) and LVGL / Wi-Fi.

### Verification checklist

```
I (3880) sd_music: 初始化 codec（ES8389）… 空闲内部堆 86243 B / PSRAM 14189712 B
I (3900) BSP-AUDIO: I2S 初始化：内部堆剩 86243 B，DMA 4×512 帧
I (3940) BSP-AUDIO: I2S0 就绪 BCK=.. WS=.. DO=.. DI=..，内部堆剩 74955 B   ← drops only 11 KB
I (6469) sd_music: 首个 PCM 数据块已写入 codec（188 字节），扬声器应有声音
I (6486) sd_music: 开始播放 [0] file:///sdcard/music/bayonetta.mp3 (3472266 B, 216984 ms)
```

`allocate DMA buffer failed` / `abort()` / `Rebooting` no longer appear.

## v11 Internal RAM exhaustion: Wi-Fi finds no networks / SD card not recognized / UI laggy (focus of this version)

After v10, three symptoms remained: Wi-Fi stuck on "正在扫描" (scanning), the UI said no SD card was inserted, and UI interaction felt sluggish.
This time the serial log was captured, and **all three had the same root cause: not enough internal RAM to go around**.

### What actually happened (16 MB PSRAM / 341 KiB internal RAM)

```
I (1561) sd_music: 初始化 codec（ES8389）… 空闲内部堆 170215 B / PSRAM 14313416 B
I (1714) sd_music: esp_audio_simple_player_new -> ESP_OK (内部堆剩 82403 B)   ← consumed 88 KB at once
E (1923) SD_HOST: sd_host_create_sdmmc_controller(97): no mem for dma descriptors
E (1926) vfs_fat_sdmmc: host init failed (0x101)                              ← ESP_ERR_NO_MEM
W (1937) BSP: SD mount try 1 failed: ESP_ERR_NO_MEM
E (2142) SD_HOST: sd_host_create_sdmmc_controller(91): no available sd host controller
W (2156) BSP: SD mount try 2 failed: ESP_ERR_NOT_FOUND                         ← permanently failed from here
E (4280) SD_HOST: sd_host_create_sdmmc_controller(85): no mem for sd host controller context
...
I (6140) viewe_ui: VIEWE SmartHome UI up, 5 pages built in 1438 ms
(no netmgr log line at all afterwards)
```

Three causal chains:

| Symptom | Direct cause | Root cause |
|---|---|---|
| SD card "not inserted" | `sd_host_create_sdmmc_controller` could not get DMA descriptors → `ESP_ERR_NO_MEM` | The audio player consumed 88 KB of internal RAM |
| SD card **never** mounts afterwards | When `esp_vfs_fat_sdmmc_mount` fails midway through host init it **does not release** the SD host controller slot, so the second retry becomes `no available sd host controller` (0x105) | The BSP's 3 retries were useless (each round leaked a slot) |
| Wi-Fi stuck on "scanning" forever | `xTaskCreatePinnedToCore(net_task, ..., 8192, ...)` **failed silently** when internal RAM was fragmented (nobody checked the return value) → scan commands posted to the queue were never consumed, so `scanning` stayed set | Same internal RAM shortage + unchecked return value |
| UI lag | Each SD retry every 1.5 s printed 12 lines of error logs (purely blocking serial output at 115200 baud), plus LVGL repeatedly searching for blocks between internal RAM / PSRAM under memory pressure | Memory + log flooding |

### Fix

| Where | Change | Effect |
|---|---|---|
| `sdkconfig` / `sdkconfig.defaults` | `CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP=y` | Allows Wi-Fi / lwip RX/TX buffers in PSRAM, saving on the order of 40 KB of internal RAM (designed for display boards with "large PSRAM, small internal RAM") |
| same | `CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL` 8192 → **2048** | The GMF decode pipeline payloads are several 4–8 KB blocks, which all landed in internal RAM at an 8 KB threshold; at 2 KB these large blocks prefer PSRAM. LVGL objects are small allocations (a few hundred bytes) and stay in internal RAM, so rendering performance is unaffected; buffers in drivers that really need DMA are allocated explicitly with `heap_caps_malloc(MALLOC_CAP_DMA)` and do not go through this threshold |
| same | `STATIC_RX_BUFFER_NUM` 10→6, `DYNAMIC_RX_BUFFER_NUM` 32→16, `TCPIP_RECVMBOX_SIZE` 32→16 | This project only does STA scans + one SNTP client and does not need the default buffer depths; saves about another 15 KB |
| `main/main.c` | Startup order changed to: build UI → `net_start()` → wait for radio init (state leaves `UI_NET_OFF`, at most 2 s) → `ui_music_start()` | Lets Wi-Fi take memory first; when the SD card is mounted the player has not been created yet and only needs a few KB |
| `main/ui_viewe/sd_player.c` | `audio_task` **only mounts the card + scans tracks** at start; `ensure_audio()` (those 88 KB) is deferred until the user first presses play | Peak internal RAM at power-on drops by 88 KB directly |
| same | Failed mounts retry every 5 s (was 1.5 s), and the warning is printed only the first time | Removes the log flood that slowed the serial port and CPU; the "rescan" button can trigger one immediately |
| `main/net_manager.c` | `net_start()` checks the return value of `xTaskCreatePinnedToCore`, logs `ESP_LOGE` and sets `err` on failure; stack 8192 → 6144 | A task that cannot be created must be visible, not silently stuck on "scanning" |
| BSP `bsp_board.c` | `bsp_sdcard_mount()` calls `sdmmc_host_deinit()` before each retry; `bsp_sdcard_unmount()` adds a NULL check for `s_sd_card` | Makes the 3 retries meaningful; also avoids passing NULL to `esp_vfs_fat_sdcard_unmount` |
| BSP `include/bsp/display.h` | `BSP_LCD_BOUNCE_BUFFER_HEIGHT` **30 → 10** | The bounce buffer is the only internal RAM cost in DMA: 1024 px × 2 B × lines. 30 lines = 60 KB, 10 lines = 20 KB, **freeing 41 KB directly**. This was the decisive cut: afterwards the internal heap went from 43 KB back to 84 KB, and only then did `esp_wifi_init` succeed |
| `main/net_manager.c` | All `ESP_ERROR_CHECK` in `net_task` replaced by a failable `NET_STEP` macro; any failure does `goto fail`, marks networking unavailable and exits the task | Even when memory is tight it **must not abort and reboot**: previously an OOM in `esp_wifi_init` called `abort()`, and the user saw the UI rebooting endlessly; now only networking is unavailable and the rest of the UI keeps working |

### Verification checklist

After flashing, watch the serial port (115200):

```bash
idf.py --preview -p COM3 monitor
```

1. `netmgr: net_task started, 内部堆剩 xxxxx B` appears — the Wi-Fi task really started;
2. `netmgr: scan done: N ap` appears (N > 0) — the scan found networks;
3. `sd_music: SD 卡已挂载于 /sdcard（内部堆剩 xxxxx B）` appears — the card was recognized;
4. Throughout, `no mem for dma descriptors` / `no available sd host controller` should no longer appear.

If the internal heap is still low (the `VM` item in the boot log stays < 40 KB), reduce further in this order:

1. Lower `CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL` to `1024` (pushes large blocks to PSRAM more aggressively);
2. Disable unused decoders (`CONFIG_AUDIO_DECODER_FLAC/OPUS/VORBIS/AAC_...`), which saves code and static tables;
3. `CONFIG_ESP_WIFI_STATIC_TX_BUFFER_NUM` 16 → 8.

## v10 Wi-Fi scan fix + on-board RGB LED disabled + SD card scan fix (focus of this version)

All three were real-hardware runtime problems; **not a single line of the UI changed**: the Lights page, single-light color sheet, five light effects,
and the Wi-Fi and time panel all stay the same.

### 1) Wi-Fi "finds no networks"

Two overlapping causes:

| Cause | Explanation | Fix |
|---|---|---|
| Scan result version number was swallowed | `ui_net_poll()` overwrote the `gen` incremented by the lower-level `do_scan()` with the old upper-level value, and the Wi-Fi panel only calls `rebuild_list()` when `gen` changes. The APs had actually been found and written into `ap[]`, but the UI stayed on "no available networks" forever | The hardware path now passes `gen` through unchanged (`s_info = tmp`) |
| Startup race | v9 delayed `net_start()` until 300 ms after the first frame; tapping "scan" during that time found the command queue not yet created, the request was dropped, and `scanning` in the snapshot stayed set | `net_scan()` sets `scanning=true` under the lock before posting; `net_task` always scans once after starting (scans at power-on when there are no credentials, and scans again after getting an IP when there are credentials); the panel also scans again when `ap_count==0` |

Also, `nvs_flash_init()` was moved from `net_task` to the very beginning of `app_main()` (the standard IDF order),
to avoid NVS erase/write in the network task colliding with SD card mounting.

### 2) On-board RGB LED disabled, UI kept

As requested, the WS2812 is no longer controlled:

- `rgb_led.c` was removed from `SRCS` in `main/CMakeLists.txt` — the RMT peripheral is not even initialized,
  which completely rules out interference with the RGB screen's GDMA / interrupts;
- `main/main.c` removed `ui_rgb_bind_out(rgb_led_set_target)` and `rgb_led_start()`;
- **The whole UI is kept**: `ui_rgb.c` (HSV color model / mixing / light-effect presets), the three cards on the Lights page,
  the single-light color sheet, the five light-effect chips, and the tinted light-row icons on the Home page all keep working.
  `ui_rgb_sync_led()` returns directly when the output callback is empty; the UI state still syncs, there is just no physical light.

To restore the hardware light: add `"rgb_led.c"` back to `SRCS` in `main/CMakeLists.txt`,
and restore the two lines `ui_rgb_bind_out(rgb_led_set_target)` and `rgb_led_start()` in `main.c`.

### 3) SD card "finds no tracks"

Same origin as the v9 tearing: Wi-Fi init/connection writes NVS and PHY calibration data, and the cache is disabled during flash writes.
v9 enabled IRAM-safe for the LCD GDMA EOF ISR, but in this IDF version the
SD Host ISR always stays in `.flash.text` — `sd_host_isr` has no `IRAM_ATTR`,
and `esp_intr_alloc()` does not pass `ESP_INTR_FLAG_IRAM` (`nm` showed `0x4007e166`,
while `.iram0.text` is at `0x2f000000`). So whenever an SD card mount / directory read collides with
a Wi-Fi flash write, the interrupt is lost, which shows up as a mount failure or "扫描完成：0 首" (scan finished: 0 tracks).
On top of that, `audio_task` and the Wi-Fi/LWIP tasks are all on CPU1 and collide right at startup.

**So the fix is mainly timing avoidance, with configuration only as support**:

| Change | Effect |
|---|---|
| `app_main()` waits for the SD card mount to finish (up to 2 s) before `net_start()` | **Main fix**: lets the SD mount / track scan finish first, completely avoiding the window of Wi-Fi radio init and PHY calibration flash writes |
| NVS init moved to the start of `app_main()` | Removes the NVS erase/write collision when `net_task` starts; also the standard IDF startup order |
| `CONFIG_SD_HOST_SDMMC_ISR_CACHE_SAFE=y` | Support: allocates the SD Host control structure / event queue from internal RAM, so they do not fail by accessing PSRAM while the cache is disabled. **This option does not move the ISR code into IRAM** (see above); do not assume it solves everything |

### Verification after flashing

Connect `idf.py monitor` (115200) and look for these lines in time order:

```
sd_music: SD 卡已挂载于 /sdcard
sd_music: 扫描完成：N 首            <- N>0 means the SD card path is OK
netmgr: net task up, idle + scan
netmgr: scan done: M ap               <- M>0 means the Wi-Fi scan is OK
VIEWE SmartHome UI up, 5 pages built in ...
```

- After tapping "scan" in the Wi-Fi panel, APs should appear in the list within 1–2 s (the first visit to the panel also scans automatically).
- When adjusting colors or switching the five light effects on the Lights page, the UI still changes color, but the on-board LED stays off (expected behavior).
- The screen should still have no tearing / drifting (v9's `CONFIG_LCD_RGB_ISR_IRAM_SAFE` stays enabled).

If the SD card still reports `未检测到 SD 卡（需 FAT32）` (no SD card detected, FAT32 required), first confirm the card is FAT32 and fully inserted;
check `SD mount try N failed: <error name>` to tell a hardware/filesystem problem from a timing problem.
If Wi-Fi still finds nothing, check `netmgr: scan: <error name>`:
`ESP_ERR_WIFI_NOT_STARTED` means the STA did not start, `ESP_ERR_WIFI_TIMEOUT` means the radio is busy.

**Bisect**: temporarily comment out `net_start()` at the end of `main.c` and flash again.
If the SD card immediately finds tracks and the Wi-Fi panel is also fine, the problem is indeed network init timing / flash writes.
If the SD card still finds nothing, go back to the card itself (FAT32 format, contact of the gold fingers, `BSP_SD_POWER` supply)
and the hardware path, which is unrelated to networking. Remember to restore `net_start()` afterwards.

## v4 Chinese-English switch (focus of this version)

The left menu on the Settings page gained a 6th item, **「语言 / Language」** (globe icon). The language card is right below the menu,
with mutually exclusive "中文 / English" choices; tapping one **switches the language of the whole UI immediately** (including the top bar, navigation hints,
and the dynamic text of all cards) and stays on the current page.

Implementation notes:

- All UI strings are collected in the X-macro table in `ui_i18n.h/.c`: one definition generates the enum,
  the Chinese table, and the English table, so the two tables always line up. Pages always write `tr(STR_XXX)` instead of Chinese text directly.
- "Data strings" such as scene names/descriptions, scene light effects, and track names became bilingual functions
  `ui_scene_name(i)` / `ui_glow_name(i)` / `ui_track_title(i)`… (implemented in `ui_i18n.c`).
- The language is stored in `ui_state()->lang`. Switching calls `ui_app_rebuild()`
  (`ui_app.c`), which defers the work one step with `lv_async_call` to avoid deleting the object that is handling the event inside a control event callback;
  the rebuild flow = load a blank transition screen → delete old pages → rebuild 5 pages →
  return to the current page → delete the transition screen, so the display always has a valid screen.
- `ui_state_subscribe` deduplicates by function pointer, so rebuilding pages does not take subscription slots repeatedly.
- Language names always show their native names ("中文 / English" in both the Chinese and English UI) so users can recognize them.
- English strings are deliberately short (scene descriptions, theme chips, etc.) so they do not overflow fixed-width cards;
  the Chinese and English layouts were checked page by page with screenshots in the PC simulator (`效果图_v5_中英文`).

Changing strings / adding a language: add a line to the `UI_STR_TABLE` macro; **glyphs for new Chinese strings require rerunning
`tools/gen_fonts_v2.py`** (the script scans source strings automatically to build the font), otherwise new characters show as boxes.
To add a Settings menu icon, use the same PIL append method as `tools/add_globe_icon.py`.

## v2 revisions (layout / fonts / performance)

| Problem | Root cause | Fix |
|------|------|------|
| Top-bar date/temperature/WiFi crowded together; filter life overlapped the switch | All controls used fixed coordinates with `set_pos/align_to` | Switched to **flex flow layout**: vertical flex inside `ui_card()`, nested `ui_row()/ui_col()`; "title left + switch right" uses `ui_between()` to align both ends |
| Top bar disappeared, card contents shifted down | Passing `LV_SIZE_CONTENT` to `ui_flex()` only "does not set the size", but the default size of the lv_obj class is LV_DPI_DEF (130×130), which stretched the flex row | Explicitly `lv_obj_set_width/height(c, LV_SIZE_CONTENT)` |
| Chinese characters shown as boxes | The old character set stripped the space U+0020, so every string containing a space was missing glyphs | `tools/gen_fonts_v2.py` forces `--range 0x20-0x7E` + all source characters, 0 missing glyphs |
| Page change stutter | `LV_SCR_LOAD_ANIM_MOVE_*` redraws the whole screen every frame with DOUBLE_DIRECT full-frame direct rendering | Default `lv_screen_load()` instant load; `UI_PAGE_ANIM_MS=120` enables a fade-in |
| Slow drawing | Photos software-scaled at runtime with `lv_image_set_scale()` | Images are generated pre-cropped to the final display size, zero runtime scaling |

## Regenerating resources

```powershell
# Images (source images are in D:\WorkBuddyData\dist\smarthome_hub\assets\web)
D:\WorkBuddyData\python\envs\default\Scripts\python.exe tools\convert_images_v2.py

# Fonts (node 22 + lv_font_conv; the script hard-codes local paths; rerun after changing strings)
D:\WorkBuddyData\python\envs\default\Scripts\python.exe tools\gen_fonts_v2.py

# Missing-glyph check
D:\WorkBuddyData\python\envs\default\Scripts\python.exe tools\check_fonts.py

# Append icons (drawn directly with PIL, writes main\ui_viewe\ui_icons.c/.h)
D:\WorkBuddyData\python\envs\default\Scripts\python.exe tools\add_icons.py
```
## Build and flash (esp32s31, IDF master/v6.2.0)

```powershell
. D:\WorkBuddyData\scripts\idf_master_env.ps1        # IDF_PATH / toolchain / ESP_IDF_VERSION=6.2.0
cd <repo directory>\examples\esp-idf\19_viewe_smarthome
idf.py --preview set-target esp32s31                 # --preview must come before the subcommand
idf.py build                                         # v13 measured bin 3.74MB (0x3bd330), 53% of the 8MB factory partition free
idf.py -p COMx flash monitor
```

If gcc/ld freezes (happens occasionally on this machine), kill the process and rerun `idf.py build`; it continues the build.

### Two environment pitfalls when building on this machine (neither is a project code problem)

**a. Occasional gcc deadlock, which no `-j` value avoids**

Symptom: `riscv32-esp-elf-gcc.exe` stops, CPU time grows only 0.06 s in 8 minutes,
and **no `cc1.exe` child appears** in the process tree (stuck while creating the child process).
It always happens with `-j 4`, and even `-j 1` hits it once every few hundred files. It is unrelated to the project code
(suspected occasional hang while Defender real-time protection scans the `cc1.exe` image; exclusions need admin rights and have not been added).

Workaround: run a serial build with a watchdog that kills the process tree when it gets stuck and continues until it succeeds:

```powershell
powershell -NoProfile -File D:\WorkBuddyData\scripts\idf_ninja_watchdog.ps1
```

The script's criterion is "how long since this attempt started without a new `.obj`" (threshold 200 s).
It **cannot** use "how old the newest obj is" — after killing the process the newest obj is already old, so it would kill itself again immediately.
When `sdkconfig` changed, ninja first does `Re-running CMake...` (about 1–2 minutes without producing objs);
run this step separately first, then hand over to the watchdog:

```powershell
cmake -S . -B build -DCONFIGDEP_ENABLE=OFF
```

**b. `esp-idf-configdep` reports `Permission denied (13)`**

`touch_file: cannot create build/config/.../xxx.cdep`, but Python can write files at the same path,
so it is not an ACL issue but a concurrent-write conflict in configdep. Reconfigure with `-DCONFIGDEP_ENABLE=OFF`.
The cost is losing the fine-grained dependency that "changing a Kconfig option automatically triggers a rebuild" (changing `sdkconfig` still rebuilds everything).

### ⚠️ Two critical pitfalls when flashing manually with esptool

**Prefer `idf.py flash`**, which reads addresses and parameters from `build/flasher_args.json`.
If you must flash manually (for example to update only the app, or for scripted batch flashing), copy the command below exactly:

```bash
python -m esptool --chip esp32s31 -p COM3 -b 460800 --no-stub \
  --before default-reset --after hard-reset \
  write-flash --flash-mode dio --flash-freq 80m --flash-size 16MB \
  0x2000 build/bootloader/bootloader.bin \
  0x8000 build/partition_table/partition-table.bin \
  0x10000 build/19_viewe_smarthome.bin
```

| Pitfall | Consequence | Note |
|---|---|---|
| **The bootloader offset is `0x2000`, not `0x0`** | Flashed to 0x0, the ROM finds no image at 0x2000; the serial port repeats `invalid header: 0x4f030067` ×3 + `assertion "result == ETS_OK" failed ... ets_flash_boot`, and the device reboots endlessly (WDT reset) | This chip differs from the ESP32-S3. Use the `flash_files` addresses in `build/flasher_args.json` |
| **`--flash-size 16MB` must not be omitted** | esptool rewrites the size field of the image header to the default 2 MB; when the header does not match the real flash, booting fails the same way | Likewise `--flash-mode dio --flash-freq 80m` must match `sdkconfig` |
| Use `--no-stub` for this chip | This chip's stub flasher matches the IDF default (`"stub": false` in `flasher_args.json`) | Flashing with the stub also works, but differences from IDF behavior make debugging harder |

**Recovery after flashing to 0x0 by mistake**: first `erase_region 0x0 0x2000` to clear the wrongly written data, then flash again as above;
a full-chip erase is not needed.

### Watch DTR/RTS when capturing serial logs

The CH340's DTR/RTS are usually connected to the auto-download circuit (GPIO0 / EN). Opening the port directly with pyserial `open()`
pulls both high, and the chip may stay in download mode or reset; the log then repeatedly shows
`ESP-ROM: ...  rst:0x7 (HP_SYS_HP_WDT0_RESET)`. Before capturing logs, set `ser.dtr = False; ser.rts = False`,
or reset with `esptool --after hard-reset` before opening.

## Known issues and troubleshooting

| Symptom | What to do |
|------|------|
| undefined reference after adding a source file | GLOB is cached at configure time: touch `main/CMakeLists.txt` to reconfigure |
| Text shows boxes (missing glyphs) | Run `tools/check_fonts.py` to find the missing characters, then rerun `gen_fonts_v2.py` |
| Photos have red and blue swapped | Set `SWAP_16=True` in `tools/convert_images_v2.py` and regenerate, or change the panel driver to `LCD_RGB_ELEMENT_ORDER_BGR` |
| Brightness slider does not change the backlight | Confirm `ui_set_backlight_cb(backlight_cb)` in `main.c` was not removed; in the PC simulator this is normal |
| Tapping play gives no sound | First check what the music card shows: "播放失败/播放器初始化失败" (playback failed / player init failed) is a codec or decoder problem (usually out of memory); "SD 卡内没有 MP3" (no MP3 on the SD card) is a scan path problem; "正在播放" (playing) with no sound points to I2S / amplifier / speaker, compare with the `sd_music` logs above |
| `esp_audio_simple_player_new` fails | Internal RAM is insufficient: lower `CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL` from 8192 to 512/0 so small GMF allocations go to PSRAM (the 16_sd_music example uses 0) |
| Chinese file names become question marks | `CONFIG_FATFS_API_ENCODING_UTF_8=y` and `FATFS_LFN_HEAP`; rebuild after changing sdkconfig |
| GT911 register reads all NACK (probe still passes), repeated init failed | Two causes together: ① the esp_lcd panel io does not expose `scl_wait_us` when creating the I2C device (IDF default 2500 µs; the S31 timeout register uses power-of-two steps, effectively about 3–6 ms); ② this board's RGB panel copies 20 KB from PSRAM in the bounce ISR every 256 µs, and with `AUTO_SUSPEND` enabled this copy stretches to milliseconds during flash erase/write, which pushes the I2C interrupt latency past the timeout. Workaround: **touch init was moved before the panel starts streaming** (`bsp_lvgl.c`); failure no longer aborts, it unsticks automatically and retries 5 times (the last two at 100 kHz), and if it still fails it falls back to running without touch. If `ACKs but product-id read failed` keeps appearing in the log, power the board off for 10 s and on again; if it is always `not found`, check the FPC / 3.3 V / the 4.7k pull-ups on GPIO0·1 |
| Touch registers, but **it takes a moment / needs a second tap to respond**, position is correct, all pages equally slow | The release event was lost: the IRQ mode of `esp_lv_adapter` reuses the last state when it cannot take the semaphore, and the GT911 INT is "released after reading, pulled low again only on new data"; a binary semaphore holds only 1 count. Once it gets out of step with the 10 ms sampling, `last_state` stays PRESSED forever, while the whole UI is bound to `LV_EVENT_CLICKED` (fired on release). The BSP defaults to INT and added an internal pull-up; if the symptom remains, set `BSP_TOUCH_USE_IRQ` to 0 to go back to polling (a real read every 10 ms, only 0.6% CPU). The `touch read: N/s, avg/max us` probe in the log: polling stays ~100/s; far below 100/s = the LVGL task is starved by the RGB bounce ISR; avg≈3/6/10 ms = I2C is waiting for the hardware timeout |
| **The whole device reboots when connecting Wi-Fi** | First look at the first line of `app_main`: `boot: reset=XXX(n) int_free=... int_largest=...`. `TASK_WDT/INT_WDT` → touch INT jitter causing an ISR storm (the BSP added an internal pull-up; if it still happens set `BSP_TOUCH_USE_IRQ` to 0); `PANIC` → look at the adjacent backtrace; `BROWNOUT` → the RF power amplifier current surge caused a supply dip, unrelated to software, check 3.3 V / the power path; `int_free` down to a dozen KB → not enough memory for Wi-Fi init (`net_manager.c` degrades gracefully and does not reboot; the log prints `esp_wifi_init -> ESP_ERR_NO_MEM`) |
| Repeated reboots during Wi-Fi init after startup: `Cache error`, `lcd_rgb_panel_fill_bounce_buffer`, Core1 in `nvs writeMultiPageBlob` | See v14: `CONFIG_SPI_FLASH_AUTO_SUSPEND=y` is enabled; if the flash chip does not support it (NVS write errors), fall back by turning off `CONFIG_LCD_RGB_ISR_IRAM_SAFE` |
| Boot immediately reports `lcd.rgb: ... user context not in internal RAM` → `bsp_lvgl: register RGB display failed` → black screen | `CONFIG_LCD_RGB_ISR_IRAM_SAFE=y` requires the `user_ctx` registered with the RGB panel to be in internal RAM, but esp_lvgl_adapter 0.7.3 allocates the bridge context with plain `calloc` (2576 bytes > `CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL=2048`) → it lands in PSRAM and is rejected (258). `patches/esp_lvgl_adapter-internal-ctx.patch` changes it to `heap_caps_calloc(...MALLOC_CAP_INTERNAL...)`; **after `managed_components/` is downloaded again, the patch must be reapplied** |