<h1 align="center">VIEWE 10.1" 1024×600 ESP32-S31 Smart Display Quick Guide</h1>

* **[中文版](./README_CN.md)** | Repository version: [1.0.0](./VERSION.md) | [Changelog](./CHANGELOG.md)

<p align="center">
    <img src="images/Product_pic0.png" alt="PLCM-UES31S101H1024V600C-U front">
</p>

---

## 1. Introduction

PLCM-UES31S101H1024V600C-U is a high-performance smart display development kit designed by VIEWE. It is based on the Espressif ESP32-S31-WROOM-3 module and a 10.1-inch RGB capacitive touch panel (1024 × 600, ST7262 driver IC and GT911 touch controller). The ESP32-S31 is a dual-core 32-bit RISC-V MCU running at up to 320 MHz, with Wi-Fi 6, Bluetooth 5.4 (LE) plus Bluetooth Classic, USB 2.0 High-Speed OTG, stereo audio, SDIO 3.0 storage, and UART / RS485 / CAN interfaces.

The board ships as the **Ethernet variant**: it has an on-board 10/100M Ethernet port (IP101GRI PHY). On this variant Ethernet uses the pins that would otherwise drive the RGB LED and the buzzer, and UART1, RS485 and CAN share one pair of pins (GPIO53/54), so only one of those three can be used at a time. The factory default connects CAN.

> [!NOTE]
> ESP32-S31 is a preview device. ESP-IDF builds must use the `--preview` option (for example `idf.py --preview set-target esp32s31`). The example guides in this repository say stable releases such as 5.4 or 5.5 do not include this chip, and that ESP-IDF **master** is required.

### 1.1 Product Features

**CPU:**
- **Processor**
  - ESP32-S31 RISC-V 32-bit dual-core processor, main frequency up to 320 MHz.
  - 2.4 GHz Wi-Fi 6, Bluetooth 5.4 LE, and Bluetooth Classic (BR/EDR).
- **Memory**
  - The examples in this repository are configured for 16 MB Flash and Octal SPI PSRAM at 200 MHz.
- **Peripheral Interfaces**
  - USB Type-C port for power, firmware download, and serial debug (CH340C bridged to UART0).
  - USB Type-A port connected to the dedicated USB 2.0 High-Speed PHY (USB_DP / USB_DM). Host 5 V is switched by LPW5202ADB5F.
  - On-board TF (MicroSD) slot, 4-bit SDMMC / SDIO 3.0.
  - ES8389 stereo codec, two NS4150B speaker amplifiers, two analog microphones, and L/R speaker connectors.
  - 10/100M Ethernet (ESP32-S31 internal EMAC + IP101GRI PHY, RMII) with an RJ45 jack with magnetics (Ethernet variant).
  - RS485 (SIT3088E, automatic direction control) and CAN (SIT1050T + on-chip TWAI), plus UART1, on a 6-pin terminal and a 4-pin UART connector.
  - 2 × 10 pin 2.54 mm header (H1) and a 4-pin I2C connector (CN5).
  - Four ADC keys (SW3–SW6), RESET / BOOT, one WS2812B RGB LED, and a 3 kHz buzzer (LED and buzzer not available on the Ethernet variant).
  - Power from USB Type-C (5 V) or from the external VCC_IN input, selected by a 2-choose-1 jumper header or 0 Ω resistors.

**Display:**
- Size: 10.1 Inch
- Resolution: 1024 × 600
- Interface: 50-pin FPC (FPC1), RGB888 data lines
- Panel data: RGB666 used; the BSP drives it as RGB565
- Driver IC: ST7262
- Touch IC: GT911 (capacitive)
- Backlight: LP3310B6F boost driver, PWM dimming on GPIO39 (BL_EN)
- Verified timing used by the BSP: PCLK 40 MHz; HSYNC pulse / back porch / front porch 24 / 160 / 160; VSYNC 2 / 23 / 12; about 42 Hz refresh

**Power:**
- USB Type-C 5 V, or external VCC_IN (brought out on CN3 pin 4 and CN4 pin 1). VCC_IN is stepped down to 5 V by LP6483SPF.
- The 5 V rail is taken from the Type-C VBUS or from the VCC_IN supply through a 2-choose-1 selection (3-pin header with the 5 V pin in the middle, or R42 / R45 0 Ω). Do not connect both sources at the same time.

### 1.2 Applications

Typical applications:

- Smart Home Control Panels
- Industrial Automation HMI
- Smart Appliances
- Consumer Electronics
- Touch Screen Interfaces
- Educational Learning Platforms

### 1.3 Product Naming

| Field | Code | Meaning |
| --- | --- | --- |
| Form | PLCM | PCB + LCM (Display) |
| Brand / series | UE | VIEWE smart display module |
| MCU | S31 | ESP32-S31-WROOM-3 |
| Size | S101 | 10.1 inch |
| Resolution | H1024V600 | 1024 × 600 |
| Touch | C | Capacitive (GT911) |
| Bus | U | UART / RS485 / CAN / USB 2.0 High-Speed / Ethernet |

---

## 2. Product information

### 2.1 Interface Description

![Interface layout](images/Interface_Layout_en.png)

1. **Main control module:** ESP32-S31-WROOM-3. Dual-core RISC-V, up to 320 MHz.
2. **Display interface:** 50-pin FPC (FPC1) RGB output. The FPC carries R0–R7, G0–G7 and B0–B7; the BSP drives the panel as RGB666 / RGB565 using R3–R7, G2–G7 and B3–B7. See the Display Interface table.
3. **TF card slot:** 4-bit SDMMC. CLK = GPIO24, CMD = GPIO25, D0–D3 = GPIO20–23, SD_CTRL = GPIO57 (active low, switches the card power SD_3V3).
4. **Touch interface:** 6-pin FPC (FPC2), I2C (SDA = GPIO0, SCL = GPIO1) to GT911, shared with ES8389. INT = GPIO38. TP_RST and LCD_RST are released by RC circuits (10 kΩ pull-up to 3V3 and 1 µF) and are not driven by a GPIO.
5. **USB Type-C:** power, programming, and serial debug through CH340C (UART0). Hold BOOT (GPIO61), then tap RESET.
6. **USB Type-A:** USB 2.0 High-Speed PHY (USB_DP / USB_DM). Host 5 V through LPW5202ADB5F. When the same port is used as a Device attached to a PC, avoid back-feeding VBUS from both ends.
7. **UART1 connector CN4 (4-pin):** VCC_IN / TX1 / RX1 / GND.
8. **I2C connector CN5 (4-pin):** 3V3 / GND / I2C_SDA (GPIO0) / I2C_SCL (GPIO1).
9. **RGB LED (WS2812B):** DIN = GPIO46 through R128. Not available on the Ethernet variant, where GPIO46 is PHY-RSTN.
10. **Boot button:** BOOT (GPIO61, SW2) for firmware download mode. Also on H1 pin 19.
11. **Reset button:** RESET (CHIP_EN, SW1).
12. **External GPIO header H1:** 2 × 10 pins, 2.54 mm. See the H1 table.
13. **Industrial terminal CN3 (RS485 / CAN):** 485_A, 485_B, GND, VCC_IN, CAN_L, CAN_H.
14. **Ethernet RJ45:** 10/100M, IP101GRI (Ethernet variant).
15. **Audio:** Speaker connectors CN1 / CN2 and on-board microphones MIC1 / MIC2, through ES8389 and two NS4150B.
16. **ADC buttons:** SW3–SW6 on GPIO42.
17. **Buzzer:** BEEP_EN = GPIO12 through R129, driven through an S8050 transistor, 3 kHz buzzer. Not available on the Ethernet variant, where GPIO12 is RMII-TXEN.
18. **Power selection:** 2-choose-1 between USB Type-C 5 V (VBUS) and the external supply (5V_IN from VCC_IN).

#### Ethernet variant: pin sharing

The board ships as the Ethernet variant. The following pins are shared, and the selection is made with 0 Ω resistors:

| Function | Pins | Ethernet variant | Non-Ethernet variant |
| --- | --- | --- | --- |
| RGB LED | GPIO46 | PHY-RSTN (R149) | WS2812B DIN (R128) |
| Buzzer | GPIO12 | RMII-TXEN (R142) | BEEP_EN (R129) |
| UART1 / RS485 / CAN | GPIO53 / GPIO54 | One of the three, see below | Each port has its own pins |

On the Ethernet variant, which peripheral is wired to GPIO53/54:

| GPIO53/54 connected to | Resistors fitted | BSP Kconfig `BSP_ETH_SHARED_PORT` |
| --- | --- | --- |
| CAN (factory default) | R130, R131 | CAN |
| RS485 | move R130, R131 to R133, R135 | RS485 |
| UART1 | move R130, R131 to R137, R139 | UART1 |

On a board without Ethernet, UART1 uses GPIO18/19, RS485 uses GPIO55/56, CAN uses GPIO53/54, and the RGB LED and buzzer are available.

#### Display Interface

FPC1, 50 pins (AFC07-S50ECA-00):

| Pin No. | Symbol | Description |
| --- | --- | --- |
| 1–2 | LEDA | Backlight anode |
| 3–4 | LEDK | Backlight cathode |
| 5 | GND | Ground |
| 6 | VCOM | VCOM |
| 7 | 3V3 | Logic supply, 3.3 V |
| 8 | MODE | Mode selection |
| 9 | DE | Data enable (GPIO43) |
| 10 | VS | Vertical sync (GPIO45) |
| 11 | HS | Horizontal sync (GPIO44) |
| 12–19 | B7–B0 | Blue data. The BSP uses B3–B7 (GPIO33–37) |
| 20–27 | G7–G0 | Green data. The BSP uses G2–G7 (GPIO7, 10, 11, 14, 16, 17) |
| 28–35 | R7–R0 | Red data. The BSP uses R3–R7 (GPIO2–6) |
| 36 | GND | Ground |
| 37 | DCLK | Pixel clock (GPIO40) |
| 38 | GND | Ground |
| 39 | L/R | Left / right scan direction |
| 40 | U/D | Up / down scan direction |
| 41 | VGH | Gate high voltage |
| 42 | VGL | Gate low voltage |
| 43 | AVDD | Analog supply |
| 44 | LCD_RST | Panel reset |
| 45 | NC | Not connected |
| 46 | VCOM | VCOM |
| 47 | DITHB | Dithering control |
| 48 | GND | Ground |
| 49–50 | NC | Not connected |

Verified RGB timing used by the BSP:

| Parameter | Value |
| --- | --- |
| PCLK | 40 MHz |
| Horizontal resolution | 1024 |
| Vertical resolution | 600 |
| HSYNC pulse / back porch / front porch | 24 / 160 / 160 |
| VSYNC pulse / back porch / front porch | 2 / 23 / 12 |
| Pixel format | RGB565 (`data_width = 16`) |
| Framebuffers | 2 in PSRAM, swap on VSYNC |
| Bounce buffer | 10 lines |

#### TP Interface

FPC2, 6 pins (AFC07-S06ECA-00):

| Pin No. | Symbol | Description |
| --- | --- | --- |
| 1 | TP_RST | Touch reset, released by RC (R53 10 kΩ, C47 1 µF) |
| 2 | 3V3 | 3.3 V logic supply |
| 3 | GND | Ground |
| 4 | TP_INT | Touch interrupt, GPIO38 |
| 5 | I2C_SDA | GPIO0, shared with ES8389 |
| 6 | I2C_SCL | GPIO1, shared with ES8389 |

#### H1 header (2 × 10, 2.54 mm), top to bottom

| Number | Left | Number | Right |
| --- | --- | --- | --- |
| 1 | 3V3 | 2 | 5V |
| 3 | 3V3 | 4 | 5V |
| 5 | GND | 6 | GND |
| 7 | GPIO0 (I2C_SDA) | 8 | GPIO8 |
| 9 | GPIO1 (I2C_SCL) | 10 | GPIO9 |
| 11 | GPIO12 | 12 | GPIO15 |
| 13 | GPIO55 | 14 | GPIO18 |
| 15 | GPIO56 | 16 | GPIO19 |
| 17 | GPIO60 | 18 | TX0 |
| 19 | GPIO61 (BOOT) | 20 | RX0 |

On the Ethernet variant, GPIO8, GPIO9, GPIO12, GPIO15, GPIO18 and GPIO19 are used by RMII, and GPIO55 / GPIO56 by MDC / MDIO. GPIO0/1 already have I2C pull-ups and are shared with GT911 and ES8389.

#### UART / RS485 / CAN

| Interface | Controller | MCU pins (Ethernet variant) | MCU pins (non-Ethernet variant) | External | Setting used by the examples |
| --- | --- | --- | --- | --- | --- |
| UART0 | CH340C | TX0 / RX0 | TX0 / RX0 | Type-C / H1 pins 18, 20 | Download and monitor, 115200 |
| UART1 | GPIO matrix | TX = GPIO53, RX = GPIO54 (R137, R139) | TX = GPIO18, RX = GPIO19 | CN4 TX1 / RX1 | 115200 8N1 |
| RS485 | SIT3088E + UART2 | TX = GPIO53, RX = GPIO54 (R133, R135) | TX = GPIO55, RX = GPIO56 | CN3 485_A / 485_B / GND | 115200 8N1, automatic DE |
| CAN | SIT1050T + TWAI | TX = GPIO53, RX = GPIO54 (R130, R131) | TX = GPIO53, RX = GPIO54 | CN3 CAN_H / CAN_L / GND | 500 kbit/s, Classic CAN, internal loopback self-test |

| CN3 pin | Signal | Function |
| --- | --- | --- |
| 1 | 485_A | RS485 A |
| 2 | 485_B | RS485 B |
| 3 | GND | Common ground |
| 4 | VCC_IN | External power input |
| 5 | CAN_L | CAN low |
| 6 | CAN_H | CAN high |

| CN4 pin | Signal |
| --- | --- |
| 1 | VCC_IN |
| 2 | TX1 |
| 3 | RX1 |
| 4 | GND |

RS485: the direction (DE/~RE) is switched automatically from 485_TX through S8050. Use it as a normal UART in software; do not configure RTS. A 120 Ω termination resistor and A pull-up / B pull-down resistors are on the board. CAN: a 120 Ω termination resistor is on the board; CAN_GND is tied to ground through 0 Ω (R38). Do not connect a USB-TTL adapter to A/B or CAN_H/L.

#### Ethernet (Ethernet variant)

| Signal | GPIO |
| --- | --- |
| RMII TXD0 | GPIO8 |
| RMII TXD1 | GPIO9 |
| RMII TXEN | GPIO12 |
| RMII CLK (50 MHz input from PHY) | GPIO13 |
| RMII RXDV | GPIO15 |
| RMII RXD1 | GPIO18 |
| RMII RXD0 | GPIO19 |
| MDC | GPIO55 |
| MDIO | GPIO56 |
| PHY-RSTN | GPIO46 |

The IP101GRI has a 25 MHz crystal and outputs the 50 MHz RMII reference clock to GPIO13, so the ESP32-S31 uses the RMII clock as an **input**. The BSP and `09_ethernet_basic` configure the clock as an input.

#### Audio

The audio codec is Everest ES8389, on the same I2C bus as GT911 (GPIO0 / GPIO1). I2S is full duplex. The schematic connects GPIO48 to CODEC_I2S_MCLK; the BSP does not use MCLK. Two NS4150B Class-D amplifiers drive the left and right speakers. PA_EN = GPIO47. MIC1 and MIC2 are on-board analog microphones.

| Signal | GPIO / Device | Description |
| --- | --- | --- |
| I2C SDA / SCL | GPIO0 / GPIO1 | Shared with GT911 |
| I2S MCLK | GPIO48 | Connected on the schematic; not used by the BSP |
| I2S SCLK | GPIO49 | Bit clock |
| I2S LRCK | GPIO50 | Word select |
| I2S DO | GPIO51 | Playback to codec |
| I2S DI | GPIO52 | Record from codec |
| PA_EN | GPIO47 | Amplifier enable |
| Speaker | CN1 / CN2 | NS4150B outputs |

#### ADC keys

Four keys share one ADC input, GPIO42. No key pressed reads near 0 mV. Pressing a key raises the voltage, and the software identifies the key from the voltage window.

| Key | Software window | Measured on the board |
| --- | --- | --- |
| Idle | near 0 mV | 0 mV |
| SW3 | 100–600 mV | about 270 mV |
| SW4 | 600–1080 mV | about 760 mV |
| SW5 | 1080–1605 mV | about 1240 mV |
| SW6 | 1605–2200 mV | about 1650 mV |

Two keys cannot be detected at the same time.

### 2.2 GPIO Definition

![GPIO definition](images/GPIO_Definition.png)

---

## 3. Functional Block Diagram

![Functional block diagram](images/Functional_Block_Diagram.png)

> **Note:** ESP32-S31 has a 2.4 GHz radio for Wi-Fi and Bluetooth. Wi-Fi and Bluetooth share the RF front-end and take turns using it. USB 2.0 High-Speed uses an independent PHY.

---

## 4. Dimension drawing

![Size](images/Dimension_drawing.jpg)

---

## 5. Software

This repository provides **ESP-IDF** examples. There is no Arduino example and no PlatformIO example.

The projects use the board support package **[viewesmart/bsp_ues31s101h1024v600c_u](https://components.espressif.com/components/viewesmart/bsp_ues31s101h1024v600c_u)** (`^1.0.0`) from the Espressif Component Registry. Each example manifest also declares `idf >= 5.5.0`. Install ESP-IDF **master** and pass `--preview`, because numbered stable releases do not include `esp32s31`.

The BSP defaults match the factory Ethernet variant: `CONFIG_BSP_ETHERNET=y`, and the shared GPIO53/54 port defaults to CAN.

> [!Note]
> The sample programs related to Arduino IDE are still being adapted.

### 5.1 Software Examples

Examples are in [`examples/esp-idf`](examples/esp-idf). Each numbered folder is its own project. Index: [examples/esp-idf/README.md](examples/esp-idf/README.md).

| Framework | Example path | Description |
| --- | --- | --- |
| **ESP-IDF** | [`examples/esp-idf/01_display_touch`](examples/esp-idf/01_display_touch) | LCD, GT911, backlight |
| **ESP-IDF** | [`examples/esp-idf/02_audio_speaker`](examples/esp-idf/02_audio_speaker) | ES8389 speaker |
| **ESP-IDF** | [`examples/esp-idf/03_audio_mic`](examples/esp-idf/03_audio_mic) | Microphone recording to SD |
| **ESP-IDF** | [`examples/esp-idf/04_sdcard`](examples/esp-idf/04_sdcard) | TF / SDMMC |
| **ESP-IDF** | [`examples/esp-idf/05_adc_buttons`](examples/esp-idf/05_adc_buttons) | SW3–SW6 |
| **ESP-IDF** | [`examples/esp-idf/06_uart1`](examples/esp-idf/06_uart1) | UART1 GPIO53/54 loopback (Ethernet variant: move R130/R131 to R137/R139) |
| **ESP-IDF** | [`examples/esp-idf/07_rs485`](examples/esp-idf/07_rs485) | RS485 GPIO53/54 (Ethernet variant: move R130/R131 to R133/R135) |
| **ESP-IDF** | [`examples/esp-idf/08_can`](examples/esp-idf/08_can) | CAN GPIO53/54 |
| **ESP-IDF** | [`examples/esp-idf/09_ethernet_basic`](examples/esp-idf/09_ethernet_basic) | Ethernet link and IP address |
| **ESP-IDF** | [`examples/esp-idf/10_wifi_sta`](examples/esp-idf/10_wifi_sta) | Wi-Fi 6 station |
| **ESP-IDF** | [`examples/esp-idf/11_bt_spp`](examples/esp-idf/11_bt_spp) | BLE UART echo |
| **ESP-IDF** | [`examples/esp-idf/12_ble_gatt`](examples/esp-idf/12_ble_gatt) | BLE HID remote |
| **ESP-IDF** | [`examples/esp-idf/13_usb_hid`](examples/esp-idf/13_usb_hid) | USB HID mouse from touch |
| **ESP-IDF** | [`examples/esp-idf/14_led_buzzer`](examples/esp-idf/14_led_buzzer) | WS2812B + buzzer (non-Ethernet variant) |
| **ESP-IDF** | [`examples/esp-idf/15_avi_player`](examples/esp-idf/15_avi_player) | SD AVI (MJPEG) playback with speaker |
| **ESP-IDF** | [`examples/esp-idf/16_sd_music`](examples/esp-idf/16_sd_music) | SD MP3 + LVGL player |
| **ESP-IDF** | [`examples/esp-idf/17_bt_audio`](examples/esp-idf/17_bt_audio) | Classic A2DP / HFP + LVGL (`S31-BT-AUDIO`) |
| **ESP-IDF** | [`examples/esp-idf/18_lvgl`](examples/esp-idf/18_lvgl) | LVGL widgets + touch |
| **ESP-IDF** | [`examples/esp-idf/19_viewe_smarthome`](examples/esp-idf/19_viewe_smarthome) | VIEWE SmartHome Hub UI |
| **ESP-IDF** | [`examples/esp-idf/20_brookesia`](examples/esp-idf/20_brookesia) | ESP-Brookesia desktop |

Before flashing `10_wifi_sta`, edit `EXAMPLE_WIFI_SSID` and `EXAMPLE_WIFI_PASSWORD` in `main/main.c` to your own 2.4 GHz access point.

`17_bt_audio` needs this set before `idf.py`, and must not use `idf.py bmgr`:

```powershell
$env:SDKCONFIG_DEFAULTS = "sdkconfig.defaults;sdkconfig.defaults.esp32s31.classic"
```

Clear that variable before building a BLE example. BLE (`11`, `12`) and Classic Bluetooth (`17`) must not be combined in one firmware.

### 5.2 Getting Started

#### 5.2.1 Preparation

* **Hardware:** PLCM-UES31S101H1024V600C-U, a data-capable USB cable to the Type-C port (CH340).
* **Software:** ESP-IDF **master**, installed with [EIM](https://dl.espressif.com/dl/eim/index.html). In mainland China use the **Download** button on that page. VS Code with the Espressif ESP-IDF extension is optional.
* Full beginner steps are at the top of each example README, for example [examples/esp-idf/01_display_touch/README.md](examples/esp-idf/01_display_touch/README.md).

#### 5.2.2 ESP-IDF Setup

1. **Install ESP-IDF master**
   * Install EIM, then install the **master** branch. Do not pick a numbered stable release.
   * Open an ESP-IDF shell whose path contains `master`.
   * Confirm the toolchain:

```powershell
idf.py --version
idf.py --preview --list-targets
```

   * `idf.py --version` must show a path that contains `master`. The target list must include `esp32s31`.
2. **Open one example folder**
   * Each numbered folder is its own project. Do not build from `examples/` or `examples/esp-idf`.
   * Example: `examples/esp-idf/01_display_touch`.
3. **Build, flash, and monitor**
   * Connect USB Type-C and select the **USB-SERIAL CH340** port (`COMx` below).
   * From that example folder:

```powershell
idf.py --preview set-target esp32s31
idf.py --preview -p COMx flash monitor
```

   * The first build downloads components from `components.espressif.com`, including `viewesmart/bsp_ues31s101h1024v600c_u`. The monitor baud rate is 115200.
   * Flash succeeded when the log shows **100%**, **Hash of data verified**, **Hard resetting via RTS pin...**, then `Project name:` plus that folder name. Leave the monitor with `Ctrl+]`.

If `esp32s31` is missing from the target list, the install is not master, or `--preview` was omitted.

---

## 6. Related Documents

- Board support package: [viewesmart/bsp_ues31s101h1024v600c_u](https://components.espressif.com/components/viewesmart/bsp_ues31s101h1024v600c_u)
- Example index: [examples/esp-idf/README.md](examples/esp-idf/README.md) / [examples/esp-idf/README_CN.md](examples/esp-idf/README_CN.md)
- Schematic: UES31S101H1024V600C-U_V1.1
- Version declaration: [VERSION.md](./VERSION.md)
- Changelog: [CHANGELOG.md](./CHANGELOG.md)

---

## 7. FAQ

* Q. After reading the above steps, I still don't know how to build a programming environment. What should I do?
* A. Follow the install section at the top of [examples/esp-idf/README.md](examples/esp-idf/README.md). You can also refer to the [VIEWE-FAQ](https://github.com/VIEWESMART/VIEWE-FAQ) document.

* Q. Why is `esp32s31` missing from the target list?
* A. This chip is only in ESP-IDF **master**, and the command must include `--preview`. A numbered stable release such as 5.4 or 5.5 will not list `esp32s31`. Reinstall master with EIM and run `idf.py --preview --list-targets`.

* Q. Why does the board keep failing to download?
* A. Use the Type-C port (CH340, UART0). Hold BOOT (GPIO61), then tap RESET, and download again. Also close any open monitor and recheck the CH340 COM port. The USB Type-A port is the USB 2.0 High-Speed connector, not the download port.

* Q. Why do the RGB LED and buzzer not work?
* A. The board ships as the Ethernet variant. GPIO46 is used as PHY-RSTN and GPIO12 as RMII-TXEN, so the LED and buzzer are not connected. They are available on the non-Ethernet variant.

* Q. Why does UART1 or RS485 not work on the factory board?
* A. On the Ethernet variant, UART1, RS485 and CAN share GPIO53/54, and the factory default connects CAN through R130/R131. For RS485, move R130/R131 to R133/R135. For UART1, move them to R137/R139. Then select the same port in the BSP Kconfig option `BSP_ETH_SHARED_PORT`.

* Q. Can BLE and Classic Bluetooth run in the same firmware?
* A. No. BLE (`11_bt_spp`, `12_ble_gatt`) and Classic Bluetooth (`17_bt_audio`) must not be combined in one firmware. Clear `SDKCONFIG_DEFAULTS` before building a BLE example after building `17_bt_audio`.
