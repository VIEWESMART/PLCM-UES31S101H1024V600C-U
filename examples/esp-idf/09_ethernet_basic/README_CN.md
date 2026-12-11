# 09_ethernet_basic — 以太网连接和获取 IP

[English](README.md)

板子通过 RJ45 网口接入网络，用 DHCP 获取 IP 地址。本示例使用 BSP `bsp_ues31s101h1024v600c_u`：`bsp_ethernet_init()` 按本板的 RMII 引脚初始化 ESP32-S31 内置以太网 MAC 和板载 IP101GRI PHY，挂接网络接口并启动以太网。链路和 IP 日志由 BSP 自己打印（标签 `BSP_ETH`），应用程序每 5 秒打印一次 BSP 的统计计数（标签 `eth_example`）。

本示例需要**网口版**开发板，并用网线接到有 DHCP 服务器的路由器（或交换机）。

## 安装开发环境（第一次必读）

**目前 ESP32-S31 只能使用 ESP-IDF 的 master 版本。** 稳定版（5.4、5.5 等）里没有这颗芯片。选错版本后，目标列表里不会出现 `esp32s31`，后面所有示例都编译不了。请不要安装 release / v5.x 来做这块板。

安装顺序两种都可以，结果一样：

1. 先安装乐鑫的 **EIM**（ESP-IDF Installation Manager），用它安装 IDF **master**，再安装 VS Code 和 ESP-IDF 插件。
2. 先安装 VS Code 和 ESP-IDF 插件，再在插件里打开 EIM，安装 IDF **master**。

### 第一步：安装 EIM，并安装 IDF master

1. 打开乐鑫下载页：<https://dl.espressif.com/dl/eim/index.html>
2. 中国大陆请点页面上的 **Download**（乐鑫下载服务器）。不要从 GitHub 下安装包，国内经常下不完。
3. 运行安装包，按提示装完。结束时不应出现红色失败。
4. 在 EIM 里选择安装 **master**，不要选带版本号的稳定版。
5. 安装完成后，从开始菜单打开 **ESP-IDF PowerShell**（名字里应带 master）。

怎样算这一步成功：

- PowerShell 能打开，提示或路径里能看到 `master`。
- 依次输入下面两条命令，都能跑完：

```powershell
idf.py --version
idf.py --preview --list-targets
```

- `idf.py --version` 打出版本号，路径里包含 `master`（例如 `...\master\esp-idf`）。
- `idf.py --preview --list-targets` 的列表里有 **`esp32s31`**。

列表里没有 `esp32s31`，就是没装到 master。回到 EIM 改选 **master** 再装一次，不要继续用稳定版。

### 第二步：安装 VS Code 和 ESP-IDF 插件

1. 安装 VS Code：<https://code.visualstudio.com/>
2. 左侧扩展商店搜索 **Espressif IDF**（发布者是 Espressif Systems），点安装。
3. 按 `Ctrl+Shift+P`，运行 **ESP-IDF: Open ESP-IDF Installation Manager**。
4. 已经用 EIM 装过 master：把插件指向那个 master 目录。还没装：就在这里安装 **master**。

怎样算这一步成功：

- 窗口左下角状态栏出现 ESP-IDF，路径里带 `master`。
- 命令面板里能把芯片目标选成 **esp32s31**。
- 用 VS Code 打开本示例文件夹，点编译（Build），最后一行是 **Project build complete**。

也可以只用 PowerShell，不打开 VS Code。两种方式烧进去的程序一样。

### 第三步：烧录，并确认串口已经跑起来

1. USB 线插上板子。打开「设备管理器 → 端口（COM 和 LPT）」，找到 **USB-SERIAL CH340**，记下端口，例如 `COM72`。下面命令里的 `COMx` 改成你的端口。
2. 在 **本示例文件夹** 里打开 ESP-IDF PowerShell。不要在上一级 `esp-idf` 目录里编译。
3. 执行：

```powershell
idf.py --preview set-target esp32s31
idf.py --preview -p COMx flash monitor
```

第一次会从网络下载组件，需要能访问 `components.espressif.com`，时间会比较长。串口波特率是 115200，`idf.py monitor` 已经按这个速率打开，不用再改。

所有示例烧录成功时，日志都先出现这三样：

- 进度到 **100%**，然后出现 **Hash of data verified**。
- 接着出现 **Hard resetting via RTS pin...**（板子被复位，开始跑新程序）。
- 监视器里出现 `Project name:`，后面是本示例的文件夹名。

然后再看本示例自己的日志和板子上的现象，见下一节。按 `Ctrl+]` 退出监视器。

若下文已经写了本示例专用的烧录命令，以那个为准。

常见失败：

| 你看到的 | 原因 | 怎么处理 |
| --- | --- | --- |
| 目标列表没有 `esp32s31` | 装的不是 master，或命令忘了 `--preview` | 用 EIM 重装 master，命令加上 `--preview` |
| 端口打不开、烧录失败 | 端口号错了，或监视器还开着 | 关掉监视器，设备管理器里重新确认 COM 口 |
| 关掉监视器后端口消失 | CH340 的常见现象 | 拔插 USB，等端口重新出现 |
| 下载组件失败 | 网络访问不了组件仓库 | 检查网络后在同一目录再执行一次 |

## 接线

- 网线一端插板子的 RJ45 网口，另一端插路由器，或插在有 DHCP 服务器的网络里的交换机。
- 不需要其它接线。RMII 引脚、MDC/MDIO（GPIO55/GPIO56）和 PHY 复位（GPIO46）都在 BSP 里固定。

## 怎样算成功

`Project name:` 应是 `09_ethernet_basic`。之后 BSP 打印引脚配置并启动以太网：

```
I (...) BSP_ETH: RMII: TXEN=12 TXD0=8 TXD1=9 CLK=13(in) RXDV=15 RXD0=19 RXD1=18 MDC=55 MDIO=56 RST=46, PHY addr=-1
I (...) BSP_ETH: Started
I (...) BSP_ETH: Ethernet started, waiting for DHCP...
```

网线已接好、链路建立时：

```
I (...) BSP_ETH: Link up: 100 Mbps, full duplex, HW Addr xx:xx:xx:xx:xx:xx
```

DHCP 分配到地址时：

```
I (...) esp_netif_handlers: eth ip: 192.168.1.23, mask: 255.255.255.0, gw: 192.168.1.1
I (...) BSP_ETH: Got IP: 192.168.1.23, mask 255.255.255.0, gw 192.168.1.1
```

速率可能是 10 或 100 Mbps。应用程序每 5 秒打印一次启动以来的计数：

```
I (...) eth_example: link=up link_up=1 link_down=0 rx_frames=57 rx_bytes=6120
```

链路建立后 `rx_frames` 应持续增加，因为即使空闲的网络也会发送广播和 ARP 帧。在同一网络的电脑上执行 `ping 192.168.1.23`（换成板子打印的地址），应能收到回复。拔掉网线会打印 `BSP_ETH: Link down`；重新插上后链路和地址会恢复。

## 失败时长什么样

- `link=down`，一直没有 `Link up`：检查网线、路由器端口和 RJ45 网口的指示灯。
- 出现 `Link up` 但没有 `Got IP`：网络里没有 DHCP 服务器，或服务器没有响应。换一个路由器端口试试。
- `link=up` 但 `rx_frames` 一直是 `0`：链路已建立，但板子收不到任何数据。这指向接收通路（RMII 接收引脚或 PHY 模式），不是 DHCP 的问题。
- `bsp_ethernet_init failed`：看它上面的错误日志。`ESP_ERR_NOT_FOUND` 或 PHY 相关错误通常表示 PHY 没有在 MDIO 上应答。
- 下载组件失败：电脑访问不了组件仓库。检查网络后重新编译。
