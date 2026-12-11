<h1 align="center">VIEWE 10.1" 1024×600 ESP32-S31 智能显示模组快速指南</h1>

* **[English](./README.md)** | 仓库版本：[1.0.0](./VERSION_CN.md) | [变更记录](./CHANGELOG_CN.md)

<p align="center">
    <img src="images/Product_pic0.png" alt="PLCM-UES31S101H1024V600C-U 正面">
</p>

---

## 1. 简介

PLCM-UES31S101H1024V600C-U 是 VIEWE 设计的高性能智能显示开发套件。主控为乐鑫 ESP32-S31-WROOM-3，屏幕为 10.1 英寸 RGB 电容触摸屏（1024 × 600，驱动 IC 为 ST7262，触摸 IC 为 GT911）。ESP32-S31 是 32 位 RISC-V 双核，主频最高 320 MHz，带 Wi-Fi 6、蓝牙 5.4（LE）与经典蓝牙、USB 2.0 High-Speed OTG、立体声音频、SDIO 3.0 存储，以及 UART / RS485 / CAN 接口。

本板按**以太网版本**出货，板载 10/100M 以太网口（IP101GRI PHY）。该版本上，以太网占用了原本给 RGB 灯和蜂鸣器的引脚；UART1、RS485、CAN 共用一组引脚（GPIO53/54），三者同时只能用一个。出厂默认接 CAN。

> [!NOTE]
> ESP32-S31 目前是预览芯片。ESP-IDF 编译必须带 `--preview`（例如 `idf.py --preview set-target esp32s31`）。本仓库示例说明写明：5.4、5.5 等稳定版不含这颗芯片，需要安装 ESP-IDF **master**。

### 1.1 产品特性

**CPU：**
- **处理器**
  - ESP32-S31 RISC-V 32 位双核，主频最高 320 MHz。
  - 2.4 GHz Wi-Fi 6、蓝牙 5.4 LE、经典蓝牙（BR/EDR）。
- **存储器**
  - 本仓库示例按 16 MB Flash 和 200 MHz Octal SPI PSRAM 配置。
- **外设接口**
  - USB Type-C：供电、固件下载、串口调试（CH340C 接到 UART0）。
  - USB Type-A：接到专用 USB 2.0 High-Speed PHY（USB_DP / USB_DM）。Host 5 V 由 LPW5202ADB5F 开关控制。
  - 板载 TF（MicroSD）卡槽，4-bit SDMMC / SDIO 3.0。
  - ES8389 立体声编解码器、两路 NS4150B 功放、两路模拟麦克风，以及左右喇叭接口。
  - 10/100M 以太网（ESP32-S31 内置 EMAC + IP101GRI PHY，RMII），RJ45 带网络变压器（以太网版本）。
  - RS485（SIT3088E，自动方向控制）、CAN（SIT1050T + 片内 TWAI）和 UART1，出在 6 针端子和 4 针 UART 接口上。
  - 2 × 10、2.54 mm 排针 H1，以及 4 针 I2C 接口 CN5。
  - 四路 ADC 按键（SW3–SW6）、RESET / BOOT、一颗 WS2812B RGB 灯、3 kHz 蜂鸣器（以太网版本上 RGB 灯和蜂鸣器不可用）。
  - 供电可用 USB Type-C（5 V）或外部 VCC_IN，由 2 选 1 跳线排针或 0 Ω 电阻选择。

**显示屏：**
- 尺寸：10.1 英寸
- 分辨率：1024 × 600
- 接口：50 pin FPC（FPC1），RGB888 数据线
- 屏数据：使用 RGB666；BSP 按 RGB565 驱动
- 驱动 IC：ST7262
- 触摸 IC：GT911（电容触摸）
- 背光：LP3310B6F 升压驱动，GPIO39（BL_EN）PWM 调光
- BSP 已验证时序：PCLK 40 MHz；HSYNC 脉宽 / 后肩 / 前肩 24 / 160 / 160；VSYNC 2 / 23 / 12；刷新约 42 Hz

**供电：**
- USB Type-C 5 V，或外部 VCC_IN（从 CN3 第 4 脚、CN4 第 1 脚引入）。VCC_IN 经 LP6483SPF 降压得到 5 V。
- 5 V 电源轨通过 2 选 1 选择来自 Type-C 的 VBUS，或来自 VCC_IN 的供电（3 针排针中间脚为 5V，或 0 Ω 电阻 R42 / R45）。两路电源不能同时接入。

### 1.2 应用领域

典型应用：

- 智能家居控制面板
- 工业自动化人机界面
- 智能家电
- 消费电子
- 触摸屏界面
- 教学与实验平台

### 1.3 型号含义

| 字段 | 代码 | 含义 |
| --- | --- | --- |
| 形态 | PLCM | PCB + LCM（显示模组） |
| 品牌 / 系列 | UE | VIEWE 智能显示模组 |
| MCU | S31 | ESP32-S31-WROOM-3 |
| 尺寸 | S101 | 10.1 英寸 |
| 分辨率 | H1024V600 | 1024 × 600 |
| 触摸 | C | 电容触摸（GT911） |
| 总线 | U | UART / RS485 / CAN / USB 2.0 High-Speed / 以太网 |

---

## 2. 产品信息

### 2.1 接口说明

![接口布局](images/Interface_Layout_cn.jpg)

1. **主控模组：** ESP32-S31-WROOM-3。双核 RISC-V，最高 320 MHz。
2. **显示接口：** 50 pin FPC（FPC1）RGB 输出。FPC 上有 R0–R7、G0–G7、B0–B7；BSP 使用 R3–R7、G2–G7、B3–B7，按 RGB666 / RGB565 驱动。见显示接口表。
3. **TF 卡槽：** 4-bit SDMMC。CLK = GPIO24，CMD = GPIO25，D0–D3 = GPIO20–23，SD_CTRL = GPIO57（低电平有效，控制卡供电 SD_3V3）。
4. **触摸接口：** 6 pin FPC（FPC2），I2C（SDA = GPIO0，SCL = GPIO1）接 GT911，与 ES8389 共用。INT = GPIO38。TP_RST 和 LCD_RST 由 RC 电路（10 kΩ 上拉到 3V3 + 1 µF）释放复位，不由 GPIO 控制。
5. **USB Type-C：** 供电、下载、串口调试，经 CH340C（UART0）。按住 BOOT（GPIO61），再点一下 RESET。
6. **USB Type-A：** USB 2.0 High-Speed PHY（USB_DP / USB_DM）。Host 5 V 经 LPW5202ADB5F。同一接口作为 Device 接到电脑时，注意避免两端同时向 VBUS 供电。
7. **UART1 接口 CN4（4 针）：** VCC_IN / TX1 / RX1 / GND。
8. **I2C 接口 CN5（4 针）：** 3V3 / GND / I2C_SDA（GPIO0）/ I2C_SCL（GPIO1）。
9. **RGB 灯（WS2812B）：** DIN = GPIO46，经 R128。以太网版本上 GPIO46 用作 PHY-RSTN，RGB 灯不可用。
10. **Boot 按键：** BOOT（GPIO61，SW2），进入下载模式。也接到 H1 第 19 脚。
11. **Reset 按键：** RESET（CHIP_EN，SW1）。
12. **外部 GPIO 排针 H1：** 2 × 10 针，2.54 mm。见 H1 表。
13. **工业端子 CN3（RS485 / CAN）：** 485_A、485_B、GND、VCC_IN、CAN_L、CAN_H。
14. **以太网 RJ45：** 10/100M，IP101GRI（以太网版本）。
15. **音频：** 喇叭接口 CN1 / CN2，板载麦克风 MIC1 / MIC2，经 ES8389 和两路 NS4150B。
16. **ADC 按键：** SW3–SW6，接 GPIO42。
17. **蜂鸣器：** BEEP_EN = GPIO12，经 R129，由 S8050 驱动，3 kHz 蜂鸣器。以太网版本上 GPIO12 用作 RMII-TXEN，蜂鸣器不可用。
18. **供电选择：** USB Type-C 5 V（VBUS）与外部供电（VCC_IN 降压后的 5V_IN）2 选 1。

#### 以太网版本的引脚共用

本板按以太网版本出货。以下引脚被共用，通过 0 Ω 电阻选择：

| 功能 | 引脚 | 以太网版本 | 非以太网版本 |
| --- | --- | --- | --- |
| RGB 灯 | GPIO46 | PHY-RSTN（R149） | WS2812B DIN（R128） |
| 蜂鸣器 | GPIO12 | RMII-TXEN（R142） | BEEP_EN（R129） |
| UART1 / RS485 / CAN | GPIO53 / GPIO54 | 三选一，见下表 | 各接口有独立引脚 |

以太网版本上，GPIO53/54 接到哪个接口：

| GPIO53/54 接到 | 贴装的电阻 | BSP Kconfig `BSP_ETH_SHARED_PORT` |
| --- | --- | --- |
| CAN（出厂默认） | R130、R131 | CAN |
| RS485 | 把 R130、R131 改贴到 R133、R135 | RS485 |
| UART1 | 把 R130、R131 改贴到 R137、R139 | UART1 |

非以太网版本上，UART1 用 GPIO18/19，RS485 用 GPIO55/56，CAN 用 GPIO53/54，RGB 灯和蜂鸣器可用。

#### 显示接口

FPC1，50 pin（AFC07-S50ECA-00）：

| 引脚号 | 符号 | 说明 |
| --- | --- | --- |
| 1–2 | LEDA | 背光正极 |
| 3–4 | LEDK | 背光负极 |
| 5 | GND | 地 |
| 6 | VCOM | VCOM |
| 7 | 3V3 | 逻辑电源 3.3 V |
| 8 | MODE | 模式选择 |
| 9 | DE | 数据使能（GPIO43） |
| 10 | VS | 场同步（GPIO45） |
| 11 | HS | 行同步（GPIO44） |
| 12–19 | B7–B0 | 蓝色数据。BSP 使用 B3–B7（GPIO33–37） |
| 20–27 | G7–G0 | 绿色数据。BSP 使用 G2–G7（GPIO7、10、11、14、16、17） |
| 28–35 | R7–R0 | 红色数据。BSP 使用 R3–R7（GPIO2–6） |
| 36 | GND | 地 |
| 37 | DCLK | 像素时钟（GPIO40） |
| 38 | GND | 地 |
| 39 | L/R | 左右扫描方向 |
| 40 | U/D | 上下扫描方向 |
| 41 | VGH | 栅极高电压 |
| 42 | VGL | 栅极低电压 |
| 43 | AVDD | 模拟电源 |
| 44 | LCD_RST | 屏复位 |
| 45 | NC | 悬空 |
| 46 | VCOM | VCOM |
| 47 | DITHB | 抖动控制 |
| 48 | GND | 地 |
| 49–50 | NC | 悬空 |

BSP 已验证的 RGB 时序：

| 参数 | 值 |
| --- | --- |
| PCLK | 40 MHz |
| 水平分辨率 | 1024 |
| 垂直分辨率 | 600 |
| HSYNC 脉宽 / 后肩 / 前肩 | 24 / 160 / 160 |
| VSYNC 脉宽 / 后肩 / 前肩 | 2 / 23 / 12 |
| 像素格式 | RGB565（`data_width = 16`） |
| 帧缓冲 | PSRAM 中 2 个，VSYNC 时交换 |
| Bounce buffer | 10 行 |

#### 触摸接口

FPC2，6 pin（AFC07-S06ECA-00）：

| 引脚号 | 符号 | 说明 |
| --- | --- | --- |
| 1 | TP_RST | 触摸复位，由 RC 释放（R53 10 kΩ，C47 1 µF） |
| 2 | 3V3 | 逻辑电源 3.3 V |
| 3 | GND | 地 |
| 4 | TP_INT | 触摸中断，GPIO38 |
| 5 | I2C_SDA | GPIO0，与 ES8389 共用 |
| 6 | I2C_SCL | GPIO1，与 ES8389 共用 |

#### H1 排针（2 × 10，2.54 mm，自上而下）

| 编号 | 左 | 编号 | 右 |
| --- | --- | --- | --- |
| 1 | 3V3 | 2 | 5V |
| 3 | 3V3 | 4 | 5V |
| 5 | GND | 6 | GND |
| 7 | GPIO0（I2C_SDA） | 8 | GPIO8 |
| 9 | GPIO1（I2C_SCL） | 10 | GPIO9 |
| 11 | GPIO12 | 12 | GPIO15 |
| 13 | GPIO55 | 14 | GPIO18 |
| 15 | GPIO56 | 16 | GPIO19 |
| 17 | GPIO60 | 18 | TX0 |
| 19 | GPIO61（BOOT） | 20 | RX0 |

以太网版本上，GPIO8、GPIO9、GPIO12、GPIO15、GPIO18、GPIO19 用于 RMII，GPIO55 / GPIO56 用于 MDC / MDIO。GPIO0/1 已有 I2C 上拉，并与 GT911、ES8389 共用。

#### UART / RS485 / CAN

| 接口 | 控制器 | MCU 引脚（以太网版本） | MCU 引脚（非以太网版本） | 对外 | 示例使用的配置 |
| --- | --- | --- | --- | --- | --- |
| UART0 | CH340C | TX0 / RX0 | TX0 / RX0 | Type-C / H1 第 18、20 脚 | 下载与监视，115200 |
| UART1 | GPIO 矩阵 | TX = GPIO53，RX = GPIO54（R137、R139） | TX = GPIO18，RX = GPIO19 | CN4 TX1 / RX1 | 115200 8N1 |
| RS485 | SIT3088E + UART2 | TX = GPIO53，RX = GPIO54（R133、R135） | TX = GPIO55，RX = GPIO56 | CN3 485_A / 485_B / GND | 115200 8N1，自动 DE |
| CAN | SIT1050T + TWAI | TX = GPIO53，RX = GPIO54（R130、R131） | TX = GPIO53，RX = GPIO54 | CN3 CAN_H / CAN_L / GND | 500 kbit/s，经典 CAN，内部回环自测 |

| CN3 引脚 | 信号 | 功能 |
| --- | --- | --- |
| 1 | 485_A | RS485 A |
| 2 | 485_B | RS485 B |
| 3 | GND | 公共地 |
| 4 | VCC_IN | 外部电源输入 |
| 5 | CAN_L | CAN 低 |
| 6 | CAN_H | CAN 高 |

| CN4 引脚 | 信号 |
| --- | --- |
| 1 | VCC_IN |
| 2 | TX1 |
| 3 | RX1 |
| 4 | GND |

RS485：方向（DE/~RE）由 485_TX 经 S8050 自动切换。软件里按普通 UART 使用，不要配置 RTS。板上有 120 Ω 终端，以及 A 上拉 / B 下拉。CAN：板上有 120 Ω 终端；CAN_GND 经 0 Ω（R38）接到地。不要把 USB-TTL 接到 A/B 或 CAN_H/L。

#### 以太网（以太网版本）

| 信号 | GPIO |
| --- | --- |
| RMII TXD0 | GPIO8 |
| RMII TXD1 | GPIO9 |
| RMII TXEN | GPIO12 |
| RMII CLK（PHY 输出的 50 MHz，输入到 S31） | GPIO13 |
| RMII RXDV | GPIO15 |
| RMII RXD1 | GPIO18 |
| RMII RXD0 | GPIO19 |
| MDC | GPIO55 |
| MDIO | GPIO56 |
| PHY-RSTN | GPIO46 |

IP101GRI 接 25 MHz 晶振，把 50 MHz RMII 参考时钟输出到 GPIO13，因此 ESP32-S31 的 RMII 时钟要配置为**输入**。BSP 和 `09_ethernet_basic` 都按输入配置。

#### 音频

音频编解码器为 Everest ES8389，与 GT911 共用 I2C（GPIO0 / GPIO1）。I2S 全双工。原理图上 GPIO48 接到 CODEC_I2S_MCLK，BSP 不使用 MCLK。两路 NS4150B D 类功放驱动左右喇叭。PA_EN = GPIO47。MIC1、MIC2 为板载模拟麦克风。

| 信号 | GPIO / 器件 | 说明 |
| --- | --- | --- |
| I2C SDA / SCL | GPIO0 / GPIO1 | 与 GT911 共用 |
| I2S MCLK | GPIO48 | 原理图上已连接；BSP 不使用 |
| I2S SCLK | GPIO49 | 位时钟 |
| I2S LRCK | GPIO50 | 字选择 |
| I2S DO | GPIO51 | 播放，送到编解码器 |
| I2S DI | GPIO52 | 录音，来自编解码器 |
| PA_EN | GPIO47 | 功放使能 |
| 喇叭 | CN1 / CN2 | NS4150B 输出 |

#### ADC 按键

四个键共用一路 ADC（GPIO42）。没按键时电压接近 0 mV。按下去电压升高，程序根据电压窗口判断是哪一个键。

| 按键 | 软件窗口 | 实板测量 |
| --- | --- | --- |
| 空闲 | 接近 0 mV | 0 mV |
| SW3 | 100–600 mV | 约 270 mV |
| SW4 | 600–1080 mV | 约 760 mV |
| SW5 | 1080–1605 mV | 约 1240 mV |
| SW6 | 1605–2200 mV | 约 1650 mV |

不能同时识别两个按键。

### 2.2 GPIO 定义

![GPIO 定义](images/GPIO_Definition.png)

---

## 3. 功能框图

![功能框图](images/Functional_Block_Diagram.png)

> **注意：** ESP32-S31 的 2.4 GHz 射频用于 Wi-Fi 和蓝牙。Wi-Fi 与蓝牙共用同一射频前端，按需切换。USB 2.0 High-Speed 使用独立 PHY。

---

## 4. 尺寸图

![尺寸图](images/Dimension_drawing.jpg)

---

## 5. 软件

本仓库提供 **ESP-IDF** 示例。没有 Arduino 示例，也没有 PlatformIO 示例。

工程使用乐鑫组件仓库中的板级支持包 **[viewesmart/bsp_ues31s101h1024v600c_u](https://components.espressif.com/components/viewesmart/bsp_ues31s101h1024v600c_u)**（`^1.0.0`）。各示例的组件清单还声明了 `idf >= 5.5.0`。请安装 ESP-IDF **master** 并加上 `--preview`，因为带版本号的稳定版不含 `esp32s31`。

BSP 默认值对应出厂的以太网版本：`CONFIG_BSP_ETHERNET=y`，共用的 GPIO53/54 默认选 CAN。

> [!Note]
> Arduino IDE相关示例程序还在适配中

### 5.1 软件示例

示例在 [`examples/esp-idf`](examples/esp-idf)。每个带编号的文件夹都是独立工程。目录说明：[examples/esp-idf/README_CN.md](examples/esp-idf/README_CN.md)。

| 框架 | 示例路径 | 说明 |
| --- | --- | --- |
| **ESP-IDF** | [`examples/esp-idf/01_display_touch`](examples/esp-idf/01_display_touch) | LCD、GT911、背光 |
| **ESP-IDF** | [`examples/esp-idf/02_audio_speaker`](examples/esp-idf/02_audio_speaker) | ES8389 扬声器 |
| **ESP-IDF** | [`examples/esp-idf/03_audio_mic`](examples/esp-idf/03_audio_mic) | 麦克风录音到 SD 卡 |
| **ESP-IDF** | [`examples/esp-idf/04_sdcard`](examples/esp-idf/04_sdcard) | TF / SDMMC |
| **ESP-IDF** | [`examples/esp-idf/05_adc_buttons`](examples/esp-idf/05_adc_buttons) | SW3–SW6 |
| **ESP-IDF** | [`examples/esp-idf/06_uart1`](examples/esp-idf/06_uart1) | UART1 GPIO53/54 回环（以太网版本需把 R130/R131 改贴到 R137/R139） |
| **ESP-IDF** | [`examples/esp-idf/07_rs485`](examples/esp-idf/07_rs485) | RS485 GPIO53/54（以太网版本需把 R130/R131 改贴到 R133/R135） |
| **ESP-IDF** | [`examples/esp-idf/08_can`](examples/esp-idf/08_can) | CAN GPIO53/54 |
| **ESP-IDF** | [`examples/esp-idf/09_ethernet_basic`](examples/esp-idf/09_ethernet_basic) | 以太网连接和获取 IP |
| **ESP-IDF** | [`examples/esp-idf/10_wifi_sta`](examples/esp-idf/10_wifi_sta) | Wi-Fi 6 站点联网 |
| **ESP-IDF** | [`examples/esp-idf/11_bt_spp`](examples/esp-idf/11_bt_spp) | BLE 串口回显 |
| **ESP-IDF** | [`examples/esp-idf/12_ble_gatt`](examples/esp-idf/12_ble_gatt) | BLE HID 遥控器 |
| **ESP-IDF** | [`examples/esp-idf/13_usb_hid`](examples/esp-idf/13_usb_hid) | 触摸当 USB 鼠标 |
| **ESP-IDF** | [`examples/esp-idf/14_led_buzzer`](examples/esp-idf/14_led_buzzer) | WS2812B + 蜂鸣器（非以太网版本） |
| **ESP-IDF** | [`examples/esp-idf/15_avi_player`](examples/esp-idf/15_avi_player) | SD 卡播放 AVI（MJPEG），带扬声器 |
| **ESP-IDF** | [`examples/esp-idf/16_sd_music`](examples/esp-idf/16_sd_music) | SD 卡 MP3 + LVGL 播放器 |
| **ESP-IDF** | [`examples/esp-idf/17_bt_audio`](examples/esp-idf/17_bt_audio) | 经典蓝牙 A2DP / HFP + LVGL（`S31-BT-AUDIO`） |
| **ESP-IDF** | [`examples/esp-idf/18_lvgl`](examples/esp-idf/18_lvgl) | LVGL 控件 + 触摸 |
| **ESP-IDF** | [`examples/esp-idf/19_viewe_smarthome`](examples/esp-idf/19_viewe_smarthome) | VIEWE SmartHome Hub 智能中控界面 |
| **ESP-IDF** | [`examples/esp-idf/20_brookesia`](examples/esp-idf/20_brookesia) | ESP-Brookesia 桌面 |

烧录 `10_wifi_sta` 前，把 `main/main.c` 里的 `EXAMPLE_WIFI_SSID` 和 `EXAMPLE_WIFI_PASSWORD` 改成你自己的 2.4 GHz 热点。

`17_bt_audio` 需要在执行 `idf.py` 前设置下面的变量，并且不要用 `idf.py bmgr`：

```powershell
$env:SDKCONFIG_DEFAULTS = "sdkconfig.defaults;sdkconfig.defaults.esp32s31.classic"
```

编译 BLE 示例前请清掉这个变量。BLE（`11`、`12`）和经典蓝牙（`17`）不能做进同一份固件。

### 5.2 入门

#### 5.2.1 准备

* **硬件：** PLCM-UES31S101H1024V600C-U，能传数据的 USB 线，接到 Type-C（CH340）。
* **软件：** 用 [EIM](https://dl.espressif.com/dl/eim/index.html) 安装 ESP-IDF **master**。中国大陆请点该页的 **Download**。VS Code 和乐鑫 ESP-IDF 插件可以选装。
* 每个示例 README 开头都有完整步骤，例如 [examples/esp-idf/01_display_touch/README_CN.md](examples/esp-idf/01_display_touch/README_CN.md)。

#### 5.2.2 ESP-IDF 环境

1. **安装 ESP-IDF master**
   * 安装 EIM，然后安装 **master**。不要选带版本号的稳定版。
   * 打开路径里带 `master` 的 ESP-IDF 终端。
   * 确认工具链：

```powershell
idf.py --version
idf.py --preview --list-targets
```

   * `idf.py --version` 的路径里要有 `master`。目标列表里要有 `esp32s31`。
2. **只打开一个示例文件夹**
   * 每个带编号的文件夹都是独立工程。不要在 `examples/` 或 `examples/esp-idf` 里直接编译。
   * 例如：`examples/esp-idf/01_display_touch`。
3. **编译、烧录、监视**
   * 接上 USB Type-C，选中 **USB-SERIAL CH340** 对应的端口（下面的 `COMx`）。
   * 在该示例目录中执行：

```powershell
idf.py --preview set-target esp32s31
idf.py --preview -p COMx flash monitor
```

   * 第一次编译会从 `components.espressif.com` 下载组件，其中包括 `viewesmart/bsp_ues31s101h1024v600c_u`。监视器波特率 115200。
   * 烧录成功时日志依次出现 **100%**、**Hash of data verified**、**Hard resetting via RTS pin...**，然后是 `Project name:` 加该文件夹名。按 `Ctrl+]` 退出监视器。

目标列表里没有 `esp32s31`，就是没装到 master，或者命令漏了 `--preview`。

---

## 6. 相关文档

- 板级支持包：[viewesmart/bsp_ues31s101h1024v600c_u](https://components.espressif.com/components/viewesmart/bsp_ues31s101h1024v600c_u)
- 示例目录：[examples/esp-idf/README_CN.md](examples/esp-idf/README_CN.md) / [examples/esp-idf/README.md](examples/esp-idf/README.md)
- 原理图：UES31S101H1024V600C-U_V1.1
- 版本声明：[VERSION_CN.md](./VERSION_CN.md)
- 变更记录：[CHANGELOG_CN.md](./CHANGELOG_CN.md)

---

## 7. 常见问题

* Q. 看完上面的步骤，还是不会搭开发环境，怎么办？
* A. 按 [examples/esp-idf/README_CN.md](examples/esp-idf/README_CN.md) 开头的安装步骤操作。也可以参考 [VIEWE-FAQ](https://github.com/VIEWESMART/VIEWE-FAQ)。

* Q. 目标列表里为什么没有 `esp32s31`？
* A. 这颗芯片只在 ESP-IDF **master** 里，而且命令必须带 `--preview`。5.4、5.5 这类带版本号的稳定版不会列出 `esp32s31`。用 EIM 重装 master，再执行 `idf.py --preview --list-targets`。

* Q. 为什么一直下载失败？
* A. 下载口是 Type-C（CH340，UART0）。按住 BOOT（GPIO61），再点一下 RESET，然后重新下载。同时关掉还开着的监视器，并核对 CH340 的 COM 口。USB Type-A 是 USB 2.0 High-Speed 接口，不是下载口。

* Q. RGB 灯和蜂鸣器为什么不工作？
* A. 本板按以太网版本出货。GPIO46 用作 PHY-RSTN，GPIO12 用作 RMII-TXEN，灯和蜂鸣器没有接到这两个脚。非以太网版本上可用。

* Q. 出厂板上 UART1 或 RS485 为什么不通？
* A. 以太网版本上 UART1、RS485、CAN 共用 GPIO53/54，出厂默认通过 R130/R131 接 CAN。用 RS485 时把 R130/R131 改贴到 R133/R135；用 UART1 时改贴到 R137/R139。然后在 BSP 的 Kconfig 选项 `BSP_ETH_SHARED_PORT` 里选同一个接口。

* Q. BLE 和经典蓝牙能放在同一份固件里吗？
* A. 不能。BLE（`11_bt_spp`、`12_ble_gatt`）和经典蓝牙（`17_bt_audio`）不能做进同一份固件。编译过 `17_bt_audio` 之后，再编译 BLE 示例前要清掉 `SDKCONFIG_DEFAULTS`。
