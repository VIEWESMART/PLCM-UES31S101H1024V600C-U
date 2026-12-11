# 19_viewe_smarthome — VIEWE SmartHome Hub UI

把 VIEWE SmartHome Hub（10.1" 1024×600 智能中控）UI 移植到本板的验证工程。

与 `18_lvgl`（LVGL Pro 导出的 EV/消息/智能家居示例）并列，**互不干扰**。

## 目录说明

```
19_viewe_smarthome/
├── main/
│   ├── main.c                 BSP 启动 + 加载页 + 调 UI；注册背光回调（亮度滑条真实调 PWM）
│   ├── CMakeLists.txt         编译 ui_viewe/ 与字库，定义 UI_USE_REAL_FONTS=1
│   ├── idf_component.yml      依赖 lvgl 9.5 / 组件注册表 BSP viewesmart/bsp_ues31s101h1024v600c_u（^1.0.0，编译时自动下载）
│   └── ui_viewe/              移植主体
│       ├── ui_theme.h         设计令牌（颜色/圆角/投影/屏幕尺寸）
│       ├── ui_common.c/.h     卡片 / 标题行 / pill / 开关 / 滑条 / 圆角照片 / 筹码（全部 flex 流式）
│       ├── ui_state.c/.h      ★ 共享状态层：全屋设备状态 + 订阅分发 + 演示时钟
│       ├── ui_net.c/.h        Wi-Fi/时间状态快照 + 时区表（模拟器内置假数据）
│       ├── ui_rgb.c/.h        三盏灯 HSV 色彩模型 + 混色 + 光效/场景预设
│       ├── ui_wifi_panel.c    Wi-Fi 与时间全屏面板
│       ├── ui_color_sheet.c   单灯调色浮层（色相/饱和度/亮度/预设色）
│   ├── net_manager.c          Wi-Fi STA / 扫描 / NVS / SNTP / 时区（真机）
│   ├── rgb_led.c/.h           板载 WS2812 渐变输出（v10 起停用，不参与编译；文件保留）
│       ├── ui_statusbar.c/.h  顶部状态栏（副标题可动态更新）+ 左侧导航栏
│       ├── ui_app.c/.h        页面管理，5 个 screen（默认即时加载，见 UI_PAGE_ANIM_MS）
│       ├── page_home.c        首页：恒温器 / 音乐 / 灯光 / 温度曲线 / 场景格（全部可交互）
│       ├── page_light.c       灯光：3 张灯具实景卡 + 全屋情景光效（可切换）
│       ├── page_air.c         空气质量：AQI / 指标格 / PM2.5 曲线 / 新风（可调节）
│       ├── page_scene.c       场景：2×3 实景大卡（点击执行/停止）
│       ├── page_settings.c    设置：菜单可切换，亮度滑条真实调背光
│       ├── ui_images.c/.h     21 张照片资源，RGB565 直存，按显示尺寸预裁切
│       ├── ui_icons.c/.h      37 个线性图标（含 play/pause），ARGB8888
│       └── fonts/             等线字库 4 个（13/16/20/36px，覆盖界面全部字符）
├── tools/                     资源再生成脚本
├── partitions.csv             factory 8M
└── sdkconfig.defaults         esp32s31 / 16MB flash / Octal PSRAM / LVGL 9 软件渲染
```

## v3 交互（本版本重点）

所有控件从静态展示改为**可操作**，核心是新增的 `ui_state` 共享状态层：

```
控件点击 -> 改 ui_state() -> ui_state_notify() -> 所有已订阅页面统一刷新
```

因此跨页面天然同步：首页改灯，灯光页立即一致；场景页选的场景，
首页 2×2 场景格的高亮同步；首页开/关音乐，pill 文案与图标同步。

| 页面 | 可用交互 |
|------|----------|
| 首页 | 恒温器 ±0.5°C、制冷/制热/送风互斥切换；音乐播放/暂停（图标切换）、上一曲/下一曲（换歌）、进度条拖动；每盏灯行点击或开关切换；场景 2×2 点击选中（再点取消） |
| 灯光 | 每盏灯开关（照片压暗联动）、亮度滑条（拖到 0 关灯、从 0 拖起开灯、功率实时估算）；**全屋情景光效**三个筹码互斥切换，一键套用三盏灯的预设亮度与色温 |
| 空气 | 新风电源开关（照片压暗联动）、风速滑条（拖到 0 关机）、AQI 提示与滤芯剩余天数随风速/开关联动 |
| 场景 | 任意卡片点击执行（互斥，再点一次停止执行）；选中卡：橙描边 + 勾徽标 + 角标变橙 + 描述变橙 |
| 设置 | 左侧菜单点击切换（高亮 + 对应卡片描边提示）；**屏幕亮度滑条真实调节背光 PWM**（main.c 注册了 `bsp_display_brightness_set` 回调），右侧预览图同步变暗；熄屏/主题筹码互斥 |

另有演示时钟（1s）：播放中的音乐会自动走进度、播完自动切下一曲；
新风开启时滤芯剩余缓慢消耗。

注意事项：
- `main/CMakeLists.txt` 用 `file(GLOB)` 收源码。**新增 .c 文件后必须重新 configure**
  （touch CMakeLists.txt 或删 build 重新来），否则链接报 `undefined reference`。
- 这些状态都是 UI 演示数据；接真实设备时把 `ui_state.c` 里的字段换成设备状态、
  在 `ui_state_notify()` 后下发控制命令即可，页面代码不用动。
- 自动熄屏筹码目前只保存选择（未接熄屏定时器），避免演示时屏幕突然黑掉。

## v5 SD 卡音乐播放（本版本重点）

首页音乐卡从「假数据」升级为**真实播放 SD 卡里的 MP3**（移植自本仓库
`16_sd_music` 示例）：播放/暂停、上一首/下一首真正出声，曲名显示 SD 卡
文件名（去掉 .mp3），第二行显示「第 x / N 首」，进度条与时间随真实播放推进。

使用方法：

1. SD 卡格式化为 **FAT32**，把 `*.mp3` 平铺放在卡根目录，或 `music/` 子目录
   （两处都会扫描，按文件名排序，最多 128 首；支持中文文件名）。
2. 上电后 SD 卡在后台自动挂载（未插卡不会卡住界面，音乐卡显示
   「未检测到 SD 卡」）；有曲目即出现在音乐卡上，点播放键开始。

实现结构（`main/ui_viewe/`）：

- `ui_music.h/.c` — UI 适配层。页面只调 `ui_music_get()/toggle()/prev()/next()`；
  内部每 200ms 轮询一次后端，把状态镜像进 `ui_state`（playing/track/progress），
  页面订阅刷新即可。`UI_SIM` 编译时这一层切换为内置演示曲单，PC 渲染器可
  离线验证界面（行为同 v4 之前）。
- `sd_player.h/.c` — 真机后端（16_sd_music 同款解码链
  `esp_audio_simple_player` → `esp_codec_dev` → ES8389）：
  - 初始化放在独立后台任务：codec（I2S 48k/16bit/2ch）→ 挂载 SD → 扫描
    → 建解码器 → 命令循环；SD 未插卡每 1.5s 重试，不阻塞 app_main。
  - 播完自动下一首；解码器上报码率后按 `文件字节 × 8 / 码率` 估算总时长，
    进度 = 已播秒数 / 总时长（MP3 CBR 下基本准确）。
  - `esp_audio_simple_player` 没有 seek 接口，所以进度条只展示、不可拖动。

配置：`main/idf_component.yml` 增加 `espressif/esp_audio_simple_player ^0.9.6~1`；
`sdkconfig.defaults` 增加 FATFS 长文件名 + UTF-8 编码（中文文件名必须）、
解码输出统一 48k/立体声/16bit（与 BSP I2S 默认时钟、ES8389 对齐）。

## v6 SD 音乐可靠性修复 + 可诊断（本版本重点）

现场反馈「SD 卡已挂载，但点播放没声音、播放键像是没反应」。排查后确认触摸
没问题（用模拟器做了 LVGL 真实命中判定，播放/上一首/下一首都能被点到），
问题在播放后端「失败即静默」：任何一步失败界面都不更新，用户只看到按钮没反应。

本版改动：

1. **失败不再静默，界面显示确切原因**（音乐卡右上角胶囊 + 标题行）：
   | 显示 | 含义 |
   |------|------|
   | 未检测到 SD 卡 / 请插入 SD 卡 | 没有卡或挂载失败 |
   | SD 卡内没有 MP3 / 无音乐 | 卡挂上了但没扫到 mp3 |
   | 播放失败 / 播放器初始化失败 | codec 或解码器创建失败（多数是内存不足） |
   | 播放失败 / 文件无法播放 | 打开或解码该文件失败 |
   | 待播放 | 一切正常，还没点播放（以前会误显示「已暂停」） |
2. **UI 状态镜像改为按后端 `gen` 计数触发**：以前只比较
   playing/track/progress，像「扫描完发现没有 mp3」「挂载完成」这类变化不会
   刷新界面，卡片会一直停在初始的「未检测到 SD 卡」。
3. **扫描改为根目录 + 一级子目录**（`/music`、`/Music`、以歌手命名的目录都能认到），
   仍然按文件名排序，上限 128 首。
4. **上电后再插卡也能用**：点播放时曲单为空会自动重扫；codec / 解码器创建
   失败后会在下次播放时重试，不再是「一次失败永久失效」。
5. **播放监督**：显示在播但 3 秒内没有一帧 PCM 写进 codec，判定为解码失败并
   在界面显示「文件无法播放」，避免界面假装在播。
6. 播放前显式 `esp_codec_dev_set_out_mute(false)`，音量默认 70（原 60）。

### 串口日志对照（排查音乐问题看这些）

把串口打开（`idf.py -p COMx monitor` 或你的烧写工具），过滤 `sd_music`：

| 日志 | 含义 |
|------|------|
| `初始化 codec（ES8389）… 空闲内部堆 … / PSRAM …` | 开始初始化，顺手打印可用内存 |
| `esp_codec_dev_open -> ESP_OK` | codec 打开成功（非 OK 就是硬件/引脚/供电问题） |
| `codec 就绪：48000 Hz … 功放已使能` | 输出链路就绪 |
| `esp_audio_simple_player_new -> ESP_OK (handle=0x…)` | 解码器创建成功；失败会打印剩余内部堆 |
| `SD 卡已挂载于 /sdcard` | 挂载成功 |
| `扫描完成：N 首` + `[0] /sdcard/xxx.mp3` | 扫到哪些文件（N=0 就是路径/扩展名问题） |
| `收到命令 cmd=5 …` | 点播放键的命令确实到了后端（没有这行 = 触摸/事件问题） |
| `开始播放 [0] file:///sdcard/xxx.mp3 (NNNN B)` | 解码器已接受该文件 |
| `MP3 信息：44100 Hz / 2 ch / 16 bit / 320000 bps` | 解码器解析成功 |
| `首个 PCM 数据块已写入 codec（NNNN 字节）` | **真正出声的关键一行** |
| `播放 3 秒仍未输出任何 PCM` | 解码器没吐数据（文件损坏/格式不支持） |
| `esp_codec_dev_write 失败：…` | I2S 写入失败（时钟/DMA 问题） |

## v7 播放进度校准（音频时钟 + MP3 帧头）（本版本重点）

现场反馈「音乐能播了，但进度条和时间的同步不准确」。原因有两个，都在旧实现里：

1. **已播时间用墙钟**：原来按 `xTaskGetTickCount()` 从播放开始计时。SD 读取
   卡顿、解码抖动时，声音会停一下，时间却照走不误，越播偏得越多；换曲/恢复
   播放的分段累加还会互相叠加误差。
2. **总时长靠估算**：用 `文件字节 × 8 / 解码器上报码率`。CBR 勉强能对，
   **VBR 文件直接偏几成**；解码器码率上报为 0 时进度条永远是 `--:--`。

本版改为：

- **已播时间 = 音频时钟**：累加真正 `esp_codec_dev_write` 成功的 PCM 字节数，
  按固定输出格式换算（48 kHz × 2 ch × 16 bit = 192000 B/s，由 sdkconfig 的
  `RESAMPLE_DEST_RATE / CH_CVT_DEST / BIT_CVT_DEST_16BIT` 保证）。写进去多少
  就是播出去多少，暂停自然停住、卡顿也跟着停，不再靠墙钟猜。
- **总时长 = 解析 MP3 帧头**（新增 `mp3_probe.h/.c`，纯文件头解析，只读 16 KB）：
  - 优先用 Xing / Info / VBRI 头里的**总帧数**：`帧数 × 每帧采样数 / 采样率`，
    VBR 文件同样精确；
  - 没有上述头时，用第一帧的码率按 CBR 推算（误差 < 1 帧）；
  - 顺带正确跳过 ID3v2（任意大小）与文件尾的 ID3v1 标签，支持 MPEG1 / MPEG2 /
    MPEG2.5（每帧 1152 / 576 采样）。
- **进度条值域改 0-1000（千分比）**：原来 0-100，一首 4 分钟的歌一档就是 2.4 秒，
  进度条只能一格一格地跳；现在 200 ms 刷新一次，推得非常顺。
- 播放位置最多不会超过总时长（收尾时钳位），换曲时音频时钟在 `run()` **之前**
  清零，不会把上一首的尾巴算进新曲。

验证：`mp3_probe` 用合成样本做了 PC 单测（CBR/Info 头/VBR Xing/8 KB ID3v2/
MPEG2 单声道），解析时长与理论值误差 ≤ 1 ms（无 Xing 的 CBR 用例误差来自合成
文件本身的帧长取整）。测试程序在 `D:\WorkBuddyData\tools\mp3probe\`。

> 说明：`esp_audio_simple_player` 没有 seek 接口，进度条仍然只展示、不可拖动。
> 若以后换用带 seek 的解码器，`elapsed_ms` 这套音频时钟可以直接复用。

## v8 Wi-Fi 联网 + 网络时间 + RGB 灯效（本版本重点）

### 1) Wi-Fi 连接（真连，可扫描 / 输密码 / 断线重连）

- 设置页 →「网络」卡实时显示 SSID / IP / 时间 / 时区，点卡片或「管理 Wi-Fi 与时间」
  打开全屏面板；也可在任意页面进入（面板挂在 layer_top）。
- 面板左侧：自动扫描出的 AP 列表（信号条 + 已加密/开放 + 已保存标记），点击即连；
  加密网络弹密码框，键盘为自绘 ASCII 键盘（大写切换 / 空格 / 退格），
  不依赖 LVGL 符号字库（中文库里没有 LV_SYMBOL 码位，lv_keyboard 会显示方块）。
- 凭据存 NVS（namespace `hubnet`），上电自动重连。列表头在**已连接时**出现两个按钮：
  「断开」（只断连，保留密码）与「忘记此网络」（断开 + 清 NVS 凭据，之后不再自动抢连）。
  断线自动重连 3 次；密码错误（reason 15/202/204）不重试，UI 直接提示「密码错误」；
  连接 15s 拿不到 IP 判超时。
- 扫描/连接都在 `net_task`（8KB 栈）里执行，UI 线程只投递命令，绝不卡界面。

### 2) 网络时间 + 时区（中国 / 美国东西岸 / 德国 / 英国 / 日本 / 悉尼）

- 连上 Wi-Fi 后自动 SNTP 校时，服务器：`ntp.aliyun.com` / `pool.ntp.org` /
  `time.cloudflare.com`（`CONFIG_LWIP_SNTP_MAX_SERVERS=3`）。
- 时区用 POSIX TZ 串 + `setenv("TZ") + tzset()`，**夏令时自动处理**：
  美国 3 月第二个周日 ~ 11 月第一个周日、欧盟 3 月最后周日 ~ 10 月最后周日都会自动切换，
  面板里的 UTC 偏移显示也是按当天实时算的。
- 顶栏时钟（所有页面）每秒刷新；未校时时显示 `--:--`。
- 时区选择持久化到 NVS，重启后保持。

### 3) RGB 灯控制（板载 WS2812，GPIO46；默认网口版上 GPIO46 被以太网 PHY 复位占用，灯不可用）

- 三盏灯（客厅/餐厅/卧室）各自有 开关 + 亮度 + **色相/饱和度（HSV）**：
  - 灯光页：点任意灯卡打开调色浮层 —— 彩虹色相条（可点可拖）+ 饱和度 + 亮度 +
    10 个预设色（暖白/中性白/冷白/珊瑚/玫瑰/琥珀/森林/湖蓝/靛蓝/紫罗兰）；
    卡片左下角圆点显示当前灯色，亮灯时照片叠一层同色氛围光。
  - 全屋情景光效从 3 种扩到 **5 种**：暖光 / 自然 / 夜灯 / 影院（深蓝低亮）/ 派对（三灯异色）。
  - 场景联动：回家=暖光、离家=全灭、观影=影院、起床/会客=自然光、睡眠=夜灯。
- 板载只有一颗 RGB 灯，显示的是**三盏灯按亮度加权的混合色**（即"全屋氛围色"），
  亮度取最亮一盏收档；换色时以 25ms 步进渐变 ~250ms 过渡，不做生硬跳变。
- 数据链路：页面 → `ui_state`（含每灯 hue/sat）→ `ui_rgb_mixed()` → `rgb_led_set_target()`
  → RMT WS2812。PC 模拟器不编译驱动文件，逻辑层共用。

### 新增文件

```
main/net_manager.c        Wi-Fi STA / 扫描 / NVS / SNTP / 时区（真机专用）
main/rgb_led.c/.h         WS2812 渐变输出（真机专用）
ui_viewe/ui_net.c/.h      网络状态快照 + 时区表（真机/模拟器共用，模拟器内置假数据）
ui_viewe/ui_rgb.c/.h      HSV 色彩模型 + 混色 + 场景/光效预设
ui_viewe/ui_modal.c/.h    浮层工具（全屏面板 / 居中弹窗）
ui_viewe/ui_wifi_panel.c  Wi-Fi 与时间全屏面板（AP 列表 / 密码键盘 / 时区 / 校时）
ui_viewe/ui_keyboard.c/.h 自绘 ASCII 键盘
ui_viewe/ui_color_sheet.c 单灯调色浮层
```

### 排查

| 现象 | 处理 |
|------|------|
| 一直「连接中」 | `idf.py monitor` 看 `netmgr` 日志的 reason 码；15/202/204=密码错，201=找不到 AP |
| 时间一直 `--:--` | 未连上 Wi-Fi；或 UDP 53/123 被路由器拦截，可换手机热点验证 |
| 时区改了时间没变 | 面板里点一下其它时区再切回来（切时区会立即 `tzset()` 重算本地时间） |
| RGB 灯不亮 | 看启动日志 `rgb_led` 是否 init failed；确认 UI 里至少一盏灯是开的 |
| 想让 RGB 灯显示某一盏灯而非混色 | 改 `ui_rgb_sync_led()`：把 `ui_rgb_mixed()` 换成 `ui_rgb_room_color(0)` |

## v9 修复 Wi-Fi 开启后的撕裂 / 漂屏（本版本重点）

### 现象

加上 Wi-Fi 联网与板载 RGB 灯控制后，RGB 屏出现横向错位、整屏漂移、撕裂条纹。

### 根因

这块板子的显示链路对时序极其敏感：`fb_in_psram=1` + bounce buffer（30 行）
+ 2 帧 VSYNC 交换，靠 GDMA EOF 中断持续从 PSRAM 帧缓冲往内部 bounce buffer
搬像素。BSP `display.h` 里作者已注明「40MHz + bounce 30 给 Wi-Fi 留 PSRAM
余量；52MHz 一开射频就 underrun 成条纹/撕裂」。三个因素叠在一起触发了故障：

1. **flash 写打断像素流（主因）**。Wi-Fi 带来 NVS 写（凭据 / 时区 / PHY 校准），
   flash 写期间 cache 被禁用；而 `CONFIG_LCD_RGB_ISR_IRAM_SAFE` 原本是关的，
   GDMA EOF ISR 代码在 flash 里执行不了 → bounce buffer 断供 → 行数据错位累积 → 漂屏。
   IDF Kconfig 原文即：「Ensure the LCD interrupt is IRAM-Safe ... when the cache
   is disabled (e.g. SPI Flash write) ... keep flushing the screen」。
2. **CPU0 被射频任务抢占**。LVGL 刷新任务被 BSP 钉死在 CPU0（优先级 4，只有 CPU0
   的 L1 writeback 会发布帧缓冲脏行）。Wi-Fi 任务(23) / LWIP tcpip(18) /
   `net_task`(4) 默认都在 CPU0 或任意核，连上网后持续抢占 → 错过 VSYNC 交换窗口 → 撕裂。
3. **大量"值没变也写"的空刷新**放大了带宽压力：状态栏每秒无条件写 5 页 × 3 个
   label/style、设置页每秒无条件写几十处 style、Wi-Fi 面板每 500ms 全量重涂。
   整帧交换模式下哪怕只标脏一个 label 也要重刷 1.2MB 帧缓冲。

### 修复清单

| 位置 | 改动 |
|------|------|
| `sdkconfig.defaults` / `sdkconfig` | `CONFIG_LCD_RGB_ISR_IRAM_SAFE=y`；Wi-Fi 任务 `CONFIG_ESP_WIFI_TASK_PINNED_TO_CORE_1=y`；LWIP `CONFIG_LWIP_TCPIP_TASK_AFFINITY_CPU1=y` |
| `main/net_manager.c` | `net_task` 改 `xTaskCreatePinnedToCore(..., 1)`，优先级 4 → 3（低于 LVGL） |
| `main/rgb_led.c` | `rgb_led_task` 钉 CPU1，RMT 传输/等待不落 CPU0 |
| `main/main.c` | `net_start()` / `rgb_led_start()` 延后到首帧刷稳 +300ms 再启动 |
| `ui_statusbar.c` | 每个条目缓存 clk/day/online，值不变就完全不碰 LVGL；`reset()` 作废缓存 |
| `page_settings.c` | 定时器加「状态签名」，静止页面跳过整个 `refresh_settings()` |
| `ui_wifi_panel.c` | pill / 时钟 / 扫描按钮 / 时区 chip 全部按变化才写；tick 500ms → 1000ms |

> `CONFIG_LCD_RGB_ISR_IRAM_SAFE` 会连带 `select GDMA_ISR_HANDLER_IN_IRAM` 和
> `ESP_PERIPH_CTRL_FUNC_IN_IRAM`，会增加少量 IRAM 占用，属于必要代价。

### 烧写后验证

- 上电首帧、连上 Wi-Fi、输密码、切换时区（这四件事都会写 NVS）时屏不应抖动。
- 停在一个静止页面 1 分钟，画面应完全稳定，不再有周期性条纹。
- `idf.py monitor` 里 `bsp_display` 会打印 `RGB LCD 1024x600 RGB565 ready (2 FB,
  pclk 40 MHz, bounce 30)`，确认配置没被改回。

### 若仍有残留条纹（按顺序试）

1. 把 BSP `include/bsp/display.h` 里 `BSP_LCD_PIXEL_CLOCK_HZ` 从 40MHz 降到 32MHz
   （刷新率降到约 37Hz，但 DMA 供给余量更大）。注意 `BSP_LCD_BOUNCE_BUFFER_HEIGHT`
   只能是 600 的偶数商因子且 ≤48，30 已是最大合法值，不要再往上调。
2. 确认板上 flash 芯片支持后开 `CONFIG_SPI_FLASH_AUTO_SUSPEND=y`
   （该选项有硬件依赖，官方要求先查模块型号，不要盲开）。
3. 二分定位：`app_main()` 里先注释 `net_start()` 只留 RGB 灯，再反过来，
   看是哪一路触发；也可以临时把 `rgb_led_task` 的 25ms 步进改成 100ms。

## v16 密码输入手感 + 明文切换（本版本重点）

### 现象

连 Wi-Fi 输密码时「按下去要等一下才出字」，偶尔还会顿一下；整体交互也略显发滞。

### 根因（两处，都不是渲染算不动）

1. **键盘要等抬手**：`ui_keyboard.c` 的 48 个按键全部挂 `LV_EVENT_CLICKED`。
   CLICKED 的完整链路是「按下 → 抬起 → 判定没拖动才派发」，在 10ms 触摸采样 +
   16ms 刷新周期下，每个字符都白等一整段抬手确认，连打密码时最明显。
2. **弹窗背后在重建列表**：密码框挂在 `lv_layer_top()`，但 `panel_tick` 每秒照常
   `ui_net_poll()` + `panel_refresh()`。扫描结果回来时 `gen++` 会触发
   `rebuild_list()` 销毁重建整个 AP 列表，一次几十到上百毫秒，正好卡在两次按键之间。

> 注意：v13 的刷新周期(16ms)、触摸采样(10ms)、`ui_state_notify()` 按屏过滤、
> LVGL 任务优先级 5 在本版都已生效，配置层面没有回退。剩下「换页整屏重绘
> ≈200ms」是 1024×600×2B×60Hz ≈74MB/s 的 PSRAM 带宽下限，不是本版能靠调参解决的
> （见 v13 的 `lv_refr_now()` 实测数据）。

### 改动（只碰 `ui_keyboard.c` / `ui_wifi_panel.c`，功能语义零变化）

- 按键改挂 `LV_EVENT_PRESSED`：按下即输入，去掉抬手等待。弹窗内无可滚动区域，
  PRESSED 不会误触；该事件只在状态跃变时派发一次，按住不会连发。视觉反馈仍由
  `LV_STATE_PRESSED` 的背景色提供。
- 新增 `s_pwd_open`：`panel_tick` 在密码弹窗打开时只同步网络快照、不动 LVGL；
  弹窗的 `LV_EVENT_DELETE` 回调统一解冻并补刷一次，覆盖「取消 / 加入 / 点遮罩」
  三条关闭路径。弹窗期间积压的扫描结果不会丢，关掉后立即呈现。
- **密码显示 / 隐藏按钮**：输入框改放进一行容器（`flex_grow` 吃满剩余宽度），
  右侧 72×48 切换按钮。点击切换 `lv_textarea_set_password_mode()`；
  按钮文案用纯 ASCII `"abc"`（当前隐藏，点我显示）/ `"***"`（当前明文，点我隐藏），
  明文态切 `C_WARM_LIGHT` 暖色底 + `C_WARM` 文字做状态反馈。
  刻意不用 `LV_SYMBOL_EYE_*`（私有字形，本工程中文字库没有码位会出方块），
  也不新增中文词条（加字要重跑 `tools/gen_fonts_v2.py`，为一个开关不值得）。

### 工程迁移到 `E:\Sync\idf_debuging\10_1_s31` 后的构建坑

`build/` 是从旧路径同步过来的，`build.ninja` 里 **18384 处硬编码
`.../10_1_s31/...`**，`CMakeCache.txt` 的
`CMAKE_HOME_DIRECTORY` 也指向旧位置。直接 `ninja` 会**悄悄编译旧工程的源码**，
改了半天看不到效果。必须重新配置：

```powershell
# 1) 先备份/删掉旧 cache（CMake 会拒绝原地改 home directory）
Remove-Item build\CMakeCache.txt
# 2) 显式指定 Ninja：删掉 cache 后 CMake 会回退到 NMake 并报 'nmake -?' 失败
. C:\Espressif\tools\Microsoft.master.PowerShell_profile.ps1
cmake -G Ninja -S . -B build -DIDF_TARGET=esp32s31 -DCONFIGDEP_ENABLE=OFF
# 3) 路径变了，2291 个目标会全量重编；本机 gcc 偶发死锁，用看门狗串行跑
powershell -NoProfile -ExecutionPolicy Bypass -File D:\WorkBuddyData\scripts\idf_ninja_watchdog.ps1
```

配置成功的判据：`build.ninja` 里 `10_1_s31` 出现、`bsp_ues31s101h1024v600c_u` 为 0。
另外 `D:\WorkBuddyData\scripts\_sync_dist_v8.py` 的 `PROJ` 也已切到新路径。

## v14 修复 Wi-Fi 起来后反复重启：Cache error 崩溃循环（本版本重点）

### 现象（日志签名）

```
I (2843) phy_init: failed to load RF calibration data (0x1102), falling back to full calibration
Guru Meditation Error: Core  / panic'ed (Cache error).
--- 0x2f80d2e0: memcpy in ROM
--- 0x2f0056ce: lcd_rgb_panel_fill_bounce_buffer at .../esp_lcd_panel_rgb.c:1167
（Core1 Saved PC 在 nvs::Storage::writeMultiPageBlob）
```

### 根因（三层叠加，缺一不炸）

1. PHY 全量校准要把几 KB 的校准数据写成 NVS **多页 blob**（页擦除一次 30ms+）；
2. flash 擦写期间 **cache 被禁用**，此时 CPU 访问任何 cache 映射区（包括 PSRAM 帧缓冲）都会 Cache access error；
3. `CONFIG_LCD_RGB_ISR_IRAM_SAFE=y` 让 bounce ISR 在 IRAM 里**照常执行**，它每 ~0.3ms 就 `memcpy` 一次 PSRAM 帧缓冲 → 擦写窗口内必撞 → 崩溃 → 重启 → 校准数据又没写成 → 死循环。

> 注意：v9 开 IRAM_SAFE 时以为它只是「让 ISR 能跑」，但它同时让 ISR 能在 cache
> 禁用期间去**读 PSRAM**——这才是 v9 没料到的副作用。v9 时代 sdkconfig 里它
> 实际一直是关的（defaults 的 =y 不覆盖已生成的 sdkconfig），撕裂是被
> 「WiFi/LWIP 钉 CPU1 + 减少空刷新」修掉的；2026-11-05 重新生成 sdkconfig 后
> 它第一次真正打开，才暴露这条崩溃链。

### 修复

`CONFIG_SPI_FLASH_AUTO_SUSPEND=y`（sdkconfig + defaults 已加，S31 硬件支持
`SOC_SPI_MEM_SUPPORT_AUTO_SUSPEND`）：cache 访问到来时自动挂起 flash 擦写、
先服务读取、再恢复。IRAM-safe 继续保留，撕裂修复不受影响。

### 回退（若 flash 芯片不支持 suspend，表现为写 NVS 报错/掉数据/仍崩）

把 `CONFIG_LCD_RGB_ISR_IRAM_SAFE` 关掉：ISR 代码在 flash 里，cache 禁用期间
跑不了 → 只是画面瞬间抖动（GDMA 断供），不会 Cache error。这是 v9 之前
长期实际在跑的形态。

## v13 交互延迟优化：把「迟一下」的等待链拆掉（本版本重点）

v12 之后功能全通（Wi-Fi / SD / 播放 / 调色 / 五档光效 / 中英切换），
但操作手感仍然是「按下去要等一下才动」。本版不动任何功能逻辑，只压缩响应路径。

### 1) 先算清一次点按要等多久

按下 → 画面变化，中间串了四段固定等待：

| 环节 | 改前 | 改后 | 说明 |
|---|---|---|---|
| 等 LVGL 刷新定时器 | 33 ms | **16 ms** | `LV_DEF_REFR_PERIOD` 默认 33（约 30Hz 请求） |
| 等触摸采样 | 33 ms | **10 ms** | indev 读定时器周期 = `LV_DEF_REFR_PERIOD` |
| 软件渲染 | ~5–20 ms | 同 | 见下方实测 |
| 等 VSYNC 换帧 | 0–21 ms | 同 | 1024×600 @PCLK40MHz，一帧扫描约 21 ms，物理下限 |

改前最坏 33 + 33 + 渲染 + 21 ≈ **90 ms**，正好是「迟一下」的量级。
改后同样路径 ≈ **16 + 10 + 渲染 + 21 ≈ 50 ms**，且等待本身不再翻倍叠加。

### 2) 四处改动

**a. 刷新节奏 33 → 16 ms**（`sdkconfig.defaults`）

```ini
CONFIG_LV_DEF_REFR_PERIOD=16
```

没有脏区时 `lv_timer_handler()` 立刻返回、不画帧，所以空闲功耗不变。
（这就是为什么下面的 fps 日志在静止时几乎不输出。）

**b. 触摸采样 33 → 10 ms**（`bsp_lvgl.c`）

LVGL 9.5 **没有** `lv_indev_set_read_period()` 这个 API，采样周期是在
`lv_indev.c` 里用 `lv_timer_create(lv_indev_read_timer_cb, LV_DEF_REFR_PERIOD, …)`
建的，所以只能拿到那个 timer 改周期：

```c
lv_timer_t * rt = lv_indev_get_read_timer(s_indev);
lv_timer_set_period(rt, 10);
lv_timer_ready(rt);      /* 立刻按新周期重排，否则要等旧周期到点才生效 */
```

GT911 走 400k I2C，单次读点约 1 ms，10 ms 采样完全不占 CPU。

**c. 不再刷新看不见的页面**（`ui_state.c` / `page_*.c`）

`ui_state_notify()` 原来无差别调用全部订阅者。滑动一条滑条会让 5 个页面
都跑一遍 `lv_label_set_text` + flex 重排——标脏会被 LVGL 丢掉，但**布局计算是白烧的**。

新增 `ui_state_subscribe_scr(cb, scr)`，通知时按 `lv_screen_active()` 过滤：

```c
void * active = (void *)lv_screen_active();
for (int i = 0; i < S_ncb; i++) {
    if (!S_cbs[i]) continue;
    if (S_cb_scr[i] && active && S_cb_scr[i] != active) continue;
    S_cbs[i]();
}
```

配套两个必须补刷的点，否则切页后数据会停在旧值：
- `ui_app_goto()` 末尾：切换后立刻 `ui_state_notify()`
- `rebuild_task()`（切语言重建）+ 首屏构建后：先 `ui_state_reset_subscribers()`（旧页面对象即将释放，
  屏幕指针作废），再 `ui_state_notify()`

**d. 拖动类回调限流**（`page_light.c` / `ui_color_sheet.c`）

采样提到 10 ms 后 `LV_EVENT_VALUE_CHANGED` 每秒能来上百次。滑钮本身由
LVGL 原生跟手，界面文字晚 50 ms 更新看不出来：

```c
if (lv_event_get_code(e) == LV_EVENT_RELEASED || ui_state_notify_gate(50)) {
    ui_state_notify();      /* 状态每次都写，只是整页刷新限到 20 次/秒 */
}
```

松手补一次终值（`LV_EVENT_RELEASED` 短路 gate）。调色浮层的 `sheet_refresh()`
**不**限流（只动浮层几个对象，必须跟手），限的只是底下那张灯光页。
色相条的 `RELEASED` 直接早退：此时 indev 已释放，`lv_indev_active()` 可能为 NULL。

**e. 两处白给**：LVGL 任务优先级 4 → 5（99% 时间阻塞，只影响画帧那段，仍远低于
tcpip 18 / wifi 23）；卡片投影缓存（见下）。

### 3) 踩坑：`LV_DRAW_SW_SHADOW_CACHE_SIZE` 是「边长」，不是字节

卡片投影（`shadow_width` + 圆角）每次局部重绘都要现算一次圆角高斯模糊，是本工程
最大的纯计算开销之一。想开缓存，但**这个 Kconfig 的单位是像素边长，RAM 开销是平方**：

```c
/* lv_draw_sw_private.h */
uint8_t cache[LV_DRAW_SW_SHADOW_CACHE_SIZE * LV_DRAW_SW_SHADOW_CACHE_SIZE];
```

填 8192 就是 8192² = 64 MB，链接期直接：

```
ld: section `.dram0.bss' will not fit in region `sram_seg'
ld: region `sram_seg' overflowed by 66758976 bytes
```

`66758976 = 8192×8192 − 349888`（349888 正好是内部 RAM 段大小），数字能对上。

正确取值只要 ≥ 最大 `corner_size`（= shadow_width 34 + 圆角 20 = 54）：

```ini
CONFIG_LV_DRAW_SW_SHADOW_CACHE_SIZE=64    # 64×64 = 4 KB
```

超出只是不缓存（源码里有 `corner_size² < sizeof(cache)` 保护），不影响正确性。

### 4) 怎么验证「真的变快了」：`UI_PERF_LOG`

`main.c` 里挂在显示对象的 `RENDER_START` / `RENDER_READY` 上，每 5 秒打一行。
静默期 LVGL 不产生脏区、这两个事件根本不发，所以不刷屏。

```
I (6561) viewe_ui: UI 渲染 5.0s：1.0 fps，单帧均 125.1 ms，峰 283 ms
I (11561) viewe_ui: UI 渲染 5.0s：0.2 fps，单帧均 21.0 ms，峰 21 ms
```

- 第一行是**首屏上电**（欢迎页 + 5 个页面构建 + 首次全屏绘制），125 ms 只看一次，不是交互值
- 第二行是**静止态**：只有一次状态栏更新，**单帧 21.0 ms 正好等于面板一帧扫描时间**，
  说明渲染已经贴着 VSYNC 下限，再优化渲染没有意义，剩下能动的只有「等定时器」和「等触摸」，
  这两项本版已经砍掉一半以上

判定标准：均值 ~20 ms 且峰 <35 ms = 跟手；均值 >50 ms = 渲染是瓶颈（阴影/大图/全屏重绘）；
帧耗时很低但 fps 也低 = 定时器周期太长。交付版可把 `UI_PERF_LOG` 置 0 关掉。

### 5) 实测结论：剩下的延迟在「整屏重绘」，不在输入轮询

用 `main.c` 里的 `UI_SELFTEST`（临时自检，交付版为 0；它用 `lv_refr_now()` 强制
同步重绘并计时，所以量到的是纯绘制开销、与刷新周期无关）量了三组数据。

**a. 逐页整屏重绘（每页 3 次）**

| 页面 | HOME | LIGHT | AIR | SCENE | SETTINGS |
|---|---|---|---|---|---|
| 整屏重绘 | 246/235/279 | 249/217/257 | 185/192/192 | 245/235/235 | 222/236/236 |

各页图片数量差很多，耗时却挤在 185–280 ms —— 说明与「页面画了什么」关系不大。

**b. 同一页面内做减法（首页）**

| 配置 | 整屏重绘 | 说明 |
|---|---|---|
| 基线（投影 + 图片） | 237/285/242 ms | — |
| 关掉全部投影 | 235/220/220 ms | 投影只占约 30 ms |
| 再藏掉全部图片 | 180/133/177 ms | 图片再占约 60 ms |
| **纯背景** | **≈160 ms** | 一张图、一个投影都没有，这就是地面 |

**c. 为什么纯背景也要 160 ms**

1024×600×2 B×60 Hz ≈ **74 MB/s** 的 PSRAM 带宽被 RGB 屏幕扫描（DMA 持续读帧缓冲）
占着，CPU 写帧缓冲只能抢剩下的带宽，614k 像素 ≈ 160 ms 是这块板子的物理下限。

（顺带确认过不是「整帧 memcpy」的锅：`esp_lcd_panel_rgb.c` 里当绘制缓冲本身就是面板
帧缓冲时会跳过 CPU 拷贝，本工程的 DOUBLE_DIRECT 正好命中这条捷径。）

**结论与含义**

- **点按开关、拖滑条、拖调色浮层**这类只脏一小块的操作，帧耗时已经贴在
  **21–26 ms（一个 VSYNC 帧）** 的下限，本版把等待从 ~90 ms 压到 ~50 ms 是真实收益
- **换页**必然整屏重绘，~200 ms 是当前架构的物理成本。想再快只能换渲染路径：
  改 `PARTIAL` 模式 + 只 blit 脏区（v9 治好的撕裂可能回来，需要评估）；
  或降低 PCLK / 分辨率；或把换页从"整屏滑入"改成"不整屏重绘的过渡"
- 所以「感觉有延迟」如果主要发生在换页，别再调定时器了，问题不在那儿

### 6) 验证要点（本版改动只碰响应路径，功能必须逐项回归）

- [x] 音乐：`esp_audio_simple_player_new -> ESP_OK`，内部堆 67471 B 余量，
      首个 PCM 块已写入 codec，216 秒的曲子正常播放（自检实测，无 OOM、无重启）
- [x] Wi-Fi 连接、扫描（20 个 AP）、SNTP 对时
- [x] SD 卡挂载 + 扫出 10 首
- [x] 启动无 `LV_ASSERT`、无看门狗复位，空闲帧 23 ms
- [ ] 灯光页交互：点卡片开关、拖亮度、调色浮层拖色相/饱和度/亮度，松手后数值不回跳
- [ ] 五档情景光效
- [ ] 音乐界面：暂停/上一首/下一首/音量等按钮
- [ ] 中英切换：**切完各页数据必须是最新的**（这是 c 项最容易漏的地方）
- [ ] 换页观感：如果觉得"滑过去卡卡的"，那是上面第 5 条说的整屏重绘，不是 bug

## v12 点播放就整机重启：I2S DMA 抢内部 RAM（本版本重点）

v11 之后 Wi-Fi 能连、SD 卡能识别，但**一按播放就黑屏重启**。

### 真实现场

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

两个问题叠在一起：

| 环节 | 事实 |
|---|---|
| **内存** | `bsp_audio_init()` 建的是**全双工**（TX + RX）。每通道 `8 描述符 × 1024 帧 × 4 B ≈ 32 KB`，`i2s_std` 把 1024 调成 1023 后是 4092 B/块 × 8 = **32 KB**。TX 成功，RX 再要 32 KB 时内部 RAM 已经不够（总量 86 KB，但碎片化后拿不到连续 32 KB） |
| **收尾方式** | `CONFIG_BSP_ERROR_CHECK=y` 时 `BSP_ERROR_CHECK_RETURN_ERR` 展开成 `ESP_ERROR_CHECK` —— 名字里写着 RETURN_ERR，实际是 **abort()**。所以「音频初始化失败」直接变成「整机重启」 |

### 修复

| 位置 | 改动 | 作用 |
|---|---|---|
| BSP `src/bsp_audio.c` | DMA 深度 `8 × 1024` → **`4 × 512`**（4092 B → 2048 B/块） | 每通道 32 KB → **8 KB**，全双工合计 64 KB → **16 KB**，省 48 KB 内部 RAM。48 kHz 下 512 帧 = 10.6 ms，4 段 ≈ 42 ms 缓冲，MP3 播放足够；512×4=2048 B 正好 32 条 cache line，驱动的对齐改写也不会触发 |
| 同上 | **只给 TX 分配 DMA**，RX 改为 `audio_rx_start()` 懒初始化 | 智能家居中控只放音，不再为用不到的麦克风付 8 KB；`bsp_audio_codec_microphone_init()` 仍可用（内部会先拉起 RX） |
| 同上 | 音频链路上所有 `BSP_ERROR_CHECK_RETURN_ERR` / `BSP_NULL_CHECK` 换成自定义 `AUDIO_TRY`：**打日志 + 返回错误**，绝不 abort | 内存不够、codec 没贴、喇叭没接 —— 都只让「音乐不可用」，界面和其它功能照常。音频是可选功能，不该有权把整机打死 |
| 同上 | 失败时 `i2s_del_channel()` 回收通道 | 否则下次 `i2s_new_channel` 报 `ESP_ERR_INVALID_STATE`（端口已被占用），重试永远失败 |

> 顺带纠正 v11 的一个说法：`esp_audio_simple_player_new` 那「88 KB」并不准确。
> 查 `esp_gmf_oal_mem.c` 可知 GMF 的 `esp_gmf_oal_malloc/calloc` 全部带
> `MALLOC_CAP_SPIRAM`，解码 pipeline 的 payload 本来就在 PSRAM 里。
> 真正吃内部 RAM 的是 **I2S DMA 描述符**（只能放内部 RAM）和 LVGL / Wi-Fi。

### 验证要点

```
I (3880) sd_music: 初始化 codec（ES8389）… 空闲内部堆 86243 B / PSRAM 14189712 B
I (3900) BSP-AUDIO: I2S 初始化：内部堆剩 86243 B，DMA 4×512 帧
I (3940) BSP-AUDIO: I2S0 就绪 BCK=.. WS=.. DO=.. DI=..，内部堆剩 74955 B   ← 只掉 11 KB
I (6469) sd_music: 首个 PCM 数据块已写入 codec（188 字节），扬声器应有声音
I (6486) sd_music: 开始播放 [0] file:///sdcard/music/bayonetta.mp3 (3472266 B, 216984 ms)
```

不再出现 `allocate DMA buffer failed` / `abort()` / `Rebooting`。

## v11 内部 RAM 耗尽：Wi-Fi 扫不出 / SD 卡不识别 / 界面卡（本版本重点）

v10 之后三个现象仍在：Wi-Fi 停在「正在扫描」、界面提示没插 SD 卡、UI 交互发涩。
这次抓到串口日志，**三者是同一个根因：内部 RAM 不够分**。

### 真实现场（16MB PSRAM / 341 KiB 内部 RAM）

```
I (1561) sd_music: 初始化 codec（ES8389）… 空闲内部堆 170215 B / PSRAM 14313416 B
I (1714) sd_music: esp_audio_simple_player_new -> ESP_OK (内部堆剩 82403 B)   ← 一口气吃掉 88 KB
E (1923) SD_HOST: sd_host_create_sdmmc_controller(97): no mem for dma descriptors
E (1926) vfs_fat_sdmmc: host init failed (0x101)                              ← ESP_ERR_NO_MEM
W (1937) BSP: SD mount try 1 failed: ESP_ERR_NO_MEM
E (2142) SD_HOST: sd_host_create_sdmmc_controller(91): no available sd host controller
W (2156) BSP: SD mount try 2 failed: ESP_ERR_NOT_FOUND                         ← 之后永久失败
E (4280) SD_HOST: sd_host_create_sdmmc_controller(85): no mem for sd host controller context
...
I (6140) viewe_ui: VIEWE SmartHome UI up, 5 pages built in 1438 ms
（之后完全没有 netmgr 的任何一行日志）
```

三条因果链：

| 现象 | 直接原因 | 根因 |
|---|---|---|
| SD 卡「未插卡」 | `sd_host_create_sdmmc_controller` 拿不到 DMA 描述符 → `ESP_ERR_NO_MEM` | 内部 RAM 被音频播放器吃掉 88 KB |
| SD 卡之后**再也**挂不上 | `esp_vfs_fat_sdmmc_mount` 在 host 初始化中途失败时**不回收** SD host controller 槽位，第二次重试就变成 `no available sd host controller`(0x105) | BSP 的 3 次重试形同虚设（每轮泄漏一个槽位） |
| Wi-Fi 永远「正在扫描」 | `xTaskCreatePinnedToCore(net_task, ..., 8192, ...)` 在内部 RAM 碎片化时**静默失败**（返回值没人检查）→ 队列里投进去的扫描命令永远没人消费，`scanning` 就一直挂着 | 同样是内部 RAM 不够 + 返回值未检查 |
| UI 卡 | 每 1.5 s 一次 SD 重试会连打 12 行错误日志（115200 波特率下是纯阻塞的串口输出），叠加内存紧张时 LVGL 反复在内部 RAM / PSRAM 之间找块 | 内存 + 日志刷屏 |

### 修复

| 位置 | 改动 | 作用 |
|---|---|---|
| `sdkconfig` / `sdkconfig.defaults` | `CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP=y` | 允许 Wi-Fi / lwip 的收发缓冲落在 PSRAM，省 40 KB 量级内部 RAM（官方就是为「PSRAM 大、内部 RAM 小」的屏板准备的） |
| 同上 | `CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL` 8192 → **2048** | GMF 解码 pipeline 的 payload 是若干 4–8 KB 的块，阈值 8 KB 时全部落在内部 RAM；降到 2 KB 后这些大块优先走 PSRAM。LVGL 对象是小分配（几百字节）仍在内部 RAM，渲染性能不受影响；驱动里真正要 DMA 的缓冲用 `heap_caps_malloc(MALLOC_CAP_DMA)` 显式申请，不经过这个阈值 |
| 同上 | `STATIC_RX_BUFFER_NUM` 10→6、`DYNAMIC_RX_BUFFER_NUM` 32→16、`TCPIP_RECVMBOX_SIZE` 32→16 | 本工程只做 STA 扫描 + 一路 SNTP，不需要默认缓冲深度，再省约 15 KB |
| `main/main.c` | 启动顺序改为：建 UI → `net_start()` → 等射频初始化（state 离开 `UI_NET_OFF`，最多 2 s）→ `ui_music_start()` | 让 Wi-Fi 先拿内存；SD 挂卡时播放器还没创建，只需要几 KB |
| `main/ui_viewe/sd_player.c` | `audio_task` 启动时**只挂卡 + 扫曲目**，`ensure_audio()`（那 88 KB）推迟到用户第一次按播放 | 上电阶段内部 RAM 峰值直接降 88 KB |
| 同上 | 挂卡失败改为每 5 s 重试（原来 1.5 s），且只在第一次打警告 | 消除刷屏日志对串口和 CPU 的拖累；「重扫」按钮可立即催一次 |
| `main/net_manager.c` | `net_start()` 检查 `xTaskCreatePinnedToCore` 返回值，失败打 `ESP_LOGE` 并把 `err` 置位；栈 8192 → 6144 | 任务建不起来必须可见，不能再静默卡在「正在扫描」 |
| BSP `bsp_board.c` | `bsp_sdcard_mount()` 每轮重试前 `sdmmc_host_deinit()`；`bsp_sdcard_unmount()` 加 `s_sd_card` 判空 | 让 3 次重试真正有意义；同时避免 NULL 传给 `esp_vfs_fat_sdcard_unmount` |
| BSP `include/bsp/display.h` | `BSP_LCD_BOUNCE_BUFFER_HEIGHT` **30 → 10** | bounce 缓冲是 DMA 里唯一的内部 RAM 开销：1024px × 2B × 行数。30 行 = 60 KB、10 行 = 20 KB，**直接省出 41 KB**。这是决定性的一刀：改完后内部堆从 43 KB 回到 84 KB，`esp_wifi_init` 才通过 |
| `main/net_manager.c` | `net_task` 里所有 `ESP_ERROR_CHECK` 换成可失败的 `NET_STEP` 宏，任一失败就 `goto fail` 标记不可用并退出任务 | 内存再紧也**不能 abort 重启**：以前 `esp_wifi_init` OOM 会 `abort()`，用户看到的是界面不停重启；现在只是网络不可用，其余 UI 照常 |

### 验证要点

烧写后看串口（115200）：

```bash
idf.py --preview -p COM3 monitor
```

1. 出现 `netmgr: net_task started, 内部堆剩 xxxxx B` —— Wi-Fi 任务真的起来了；
2. 出现 `netmgr: scan done: N ap`（N > 0）—— 扫描有结果；
3. 出现 `sd_music: SD 卡已挂载于 /sdcard（内部堆剩 xxxxx B）` —— 卡被识别；
4. 全过程不应再有 `no mem for dma descriptors` / `no available sd host controller`。

若内部堆仍然偏低（启动日志里 `VM` 一项持续 < 40 KB），按顺序再收：

1. `CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL` 再降到 `1024`（更激进地把大块赶去 PSRAM）；
2. 关掉用不到的解码器（`CONFIG_AUDIO_DECODER_FLAC/OPUS/VORBIS/AAC_...`），省的是代码段与静态表；
3. `CONFIG_ESP_WIFI_STATIC_TX_BUFFER_NUM` 16 → 8。

## v10 Wi-Fi 扫描修复 + 停用板载 RGB 灯 + SD 卡扫描修复（本版本重点）

三处都是真机运行问题，**UI 界面一行未改**：灯光页、单灯调色浮层、五档光效、
Wi-Fi 与时间面板全部照旧。

### 1) Wi-Fi「扫描不出来」

两个叠加原因：

| 原因 | 说明 | 修复 |
|---|---|---|
| 扫描结果版本号被吃掉 | `ui_net_poll()` 把底层 `do_scan()` 递增的 `gen` 强行覆盖成上层旧值，而 Wi-Fi 面板靠 `gen` 变化才 `rebuild_list()`。AP 其实已扫到并写进 `ap[]`，界面却永远停在「无可用网络」 | 真机路径改为原样透传 `gen`（`s_info = tmp`） |
| 启动竞态 | v9 把 `net_start()` 延后到首帧 +300ms；这期间点「扫描」时命令队列还没建好，请求被丢弃，快照里的 `scanning` 还会一直挂着 | `net_scan()` 投递前先在锁内置 `scanning=true`；`net_task` 启动后无条件扫一次（无凭据时上电即扫，有凭据时拿到 IP 后补扫）；面板里 `ap_count==0` 也会再扫一次 |

另外把 `nvs_flash_init()` 从 `net_task` 提前到 `app_main()` 最开头（IDF 标准顺序），
避免网络任务起来时的 NVS 擦/写撞上 SD 卡挂载。

### 2) 板载 RGB 灯停用，UI 保留

按需求不再控制 WS2812：

- `main/CMakeLists.txt` 的 `SRCS` 移除 `rgb_led.c` —— RMT 外设连初始化都不做，
  彻底排除它对 RGB 屏 GDMA / 中断的干扰；
- `main/main.c` 去掉 `ui_rgb_bind_out(rgb_led_set_target)` 与 `rgb_led_start()`；
- **UI 全部保留**：`ui_rgb.c`（HSV 色彩模型 / 混色 / 光效预设）、灯光页三张卡、
  单灯调色浮层、五档光效 chip、首页灯光行图标染色都照常工作。
  `ui_rgb_sync_led()` 在输出回调为空时直接返回，界面状态照常同步，只是没有物理灯。

需要恢复硬件灯时：把 `"rgb_led.c"` 加回 `main/CMakeLists.txt` 的 `SRCS`，
在 `main.c` 恢复 `ui_rgb_bind_out(rgb_led_set_target)` 与 `rgb_led_start()` 两行即可。

### 3) SD 卡「扫不出来」

和 v9 的撕裂同源：Wi-Fi 初始化/连接会写 NVS 与 PHY 校准数据，flash 写期间
cache 被禁用。v9 给 LCD 的 GDMA EOF ISR 开了 IRAM-safe，但本版 IDF 里
SD Host 的 ISR 始终留在 `.flash.text` —— `sd_host_isr` 没有 `IRAM_ATTR`，
`esp_intr_alloc()` 也没带 `ESP_INTR_FLAG_IRAM`（`nm` 实测 `0x4007e166`，
而 `.iram0.text` 在 `0x2f000000`）。所以只要 SD 卡的 mount / 读目录撞上
Wi-Fi 的 flash 写，中断就会丢失，表现为挂载失败或「扫描完成：0 首」。
再叠加 `audio_task` 与 Wi-Fi/LWIP 任务同在 CPU1，启动时正好撞在一起。

**因此修复以时序避让为主，配置只做辅助**：

| 改动 | 作用 |
|---|---|
| `app_main()` 先等 SD 卡挂载完成（最长 2s）再 `net_start()` | **主力**：让 SD mount / 曲目扫描先跑完，完全避开 Wi-Fi 射频初始化与 PHY 校准写 flash 的窗口 |
| NVS 初始化提前到 `app_main()` 开头 | 消除 `net_task` 启动时的 NVS 擦写撞车；也是 IDF 标准启动顺序 |
| `CONFIG_SD_HOST_SDMMC_ISR_CACHE_SAFE=y` | 辅助：把 SD Host 的控制结构 / 事件队列改从内部 RAM 分配，cache 禁用期间不会因访问 PSRAM 而失效。**该选项不会把 ISR 代码搬进 IRAM**（见上），别误以为开了就万事大吉 |

### 烧写后验证

接 `idf.py monitor`（115200），按时间顺序看这几行：

```
sd_music: SD 卡已挂载于 /sdcard
sd_music: 扫描完成：N 首            <- N>0 即 SD 卡链路正常
netmgr: net task up, idle + scan
netmgr: scan done: M ap               <- M>0 即 Wi-Fi 扫描正常
VIEWE SmartHome UI up, 5 pages built in ...
```

- Wi-Fi 面板点「扫描」后列表应在 1~2s 内出现 AP（第一次进面板也会自动扫）。
- 灯光页调色、五档光效切换时界面照常变色，但板载灯不亮（预期行为）。
- 屏幕仍应无撕裂 / 漂屏（v9 的 `CONFIG_LCD_RGB_ISR_IRAM_SAFE` 保持开启）。

若 SD 卡仍报 `未检测到 SD 卡（需 FAT32）`，先确认卡是 FAT32、已插紧；
看 `SD mount try N failed: <错误名>` 区分硬件/文件系统问题还是时序问题。
若 Wi-Fi 仍无结果，看 `netmgr: scan: <错误名>`：
`ESP_ERR_WIFI_NOT_STARTED` 说明 STA 没起来，`ESP_ERR_WIFI_TIMEOUT` 说明射频忙。

**二分定位**：把 `main.c` 末尾的 `net_start()` 临时注释掉再烧一次。
若 SD 卡立刻能扫出曲目、Wi-Fi 面板也正常，说明问题确在网络初始化时序/flash 写；
若 SD 卡依旧扫不出，则回到卡本身（FAT32 格式、金手指接触、`BSP_SD_POWER` 供电）
与硬件链路，和网络无关。定位完记得把 `net_start()` 加回来。

## v4 中英文切换（本版本重点）

设置页左侧菜单新增第 6 项 **「语言 / Language」**（地球图标），菜单正下方是语言卡，
「中文 / English」互斥选择，点击即**全界面立即切换语言**（含顶栏、导航提示、
所有卡片的动态文案），并停留在当前页面。

实现要点：

- 所有界面文案集中在 `ui_i18n.h/.c` 的 X-macro 总表：一处定义同时生成枚举、
  中文表、英文表，两表天然对齐。页面一律写 `tr(STR_XXX)`，不再直接写中文。
- 场景名/描述、情景光效、曲目名等「数据型文案」改为双语函数
  `ui_scene_name(i)` / `ui_glow_name(i)` / `ui_track_title(i)`…（实现在 `ui_i18n.c`）。
- 语言存放在 `ui_state()->lang`。切换时调用 `ui_app_rebuild()`
  （`ui_app.c`）：内部用 `lv_async_call` 延后一拍执行，避免在控件事件回调里
  删除正在处理事件的对象；重建流程 = 先挂空白过渡屏 → 删旧页 → 重建 5 页 →
  回到当前页 → 删过渡屏，任何时刻显示系统都有一个有效屏幕。
- `ui_state_subscribe` 按函数指针去重，页面重建后不会重复占用订阅槽。
- 语言名始终显示本名（中文界面显示「中文 / English」，英文界面也是），便于用户辨认。
- 英文文案刻意偏短（场景描述、主题筹码等），保证在固定宽度卡片内不溢出；
  已用 PC 模拟器逐页截图核验中/英两版布局（`效果图_v5_中英文`）。

改文案 / 新增语言：在 `UI_STR_TABLE` 宏里加一行即可；**新中文文案的字需要重跑
`tools/gen_fonts_v2.py`**（脚本自动扫描源码字符串出字库），否则新字会显示方块。
设置页菜单图标若需新增，用 `tools/add_globe_icon.py` 的同款 PIL 追加法。

## v2 修订（布局 / 字体 / 性能）

| 问题 | 根因 | 修法 |
|------|------|------|
| 顶栏日期/温度/WiFi 挤在一起；滤芯寿命与开关重叠 | 全部控件用 `set_pos/align_to` 写死坐标 | 改为 **flex 流式布局**：`ui_card()` 内部竖向 flex，`ui_row()/ui_col()` 嵌套；"左标题+右开关"用 `ui_between()` 两端对齐 |
| 顶栏消失、卡片内容整体下移 | `ui_flex()` 传 `LV_SIZE_CONTENT` 时只是"不设置尺寸"，而 lv_obj 类默认尺寸是 LV_DPI_DEF(130×130)，flex 行被撑高 | 显式 `lv_obj_set_width/height(c, LV_SIZE_CONTENT)` |
| 中文字显示方块 | 旧字符集把空格 U+0020 strip 掉了，含空格文案全部缺字 | `tools/gen_fonts_v2.py` 强制 `--range 0x20-0x7E` + 全量源码字符，0 缺字 |
| 切页卡顿 | `LV_SCR_LOAD_ANIM_MOVE_*` 在 DOUBLE_DIRECT 全帧直写下每帧重绘整屏 | 默认 `lv_screen_load()` 即时加载；`UI_PAGE_ANIM_MS=120` 可启用淡入 |
| 绘制慢 | 照片运行时 `lv_image_set_scale()` 软件缩放 | 图片按最终显示尺寸预裁切生成，运行时零缩放 |

## 资源再生成

```powershell
# 图片（源图在 D:\WorkBuddyData\dist\smarthome_hub\assets\web）
D:\WorkBuddyData\python\envs\default\Scripts\python.exe tools\convert_images_v2.py

# 字库（node 22 + lv_font_conv，脚本内路径已写死本机位置；改文案后重跑）
D:\WorkBuddyData\python\envs\default\Scripts\python.exe tools\gen_fonts_v2.py

# 缺字自检
D:\WorkBuddyData\python\envs\default\Scripts\python.exe tools\check_fonts.py

# 追加图标（PIL 直接绘制，写 main\ui_viewe\ui_icons.c/.h）
D:\WorkBuddyData\python\envs\default\Scripts\python.exe tools\add_icons.py
```

## 编译烧录（esp32s31，IDF master/v6.2.0）

```powershell
. D:\WorkBuddyData\scripts\idf_master_env.ps1        # IDF_PATH / 工具链 / ESP_IDF_VERSION=6.2.0
cd E:\idf-debuging\bsp_ues31s101h1024v600c_u\examples\esp-idf\19_viewe_smarthome
idf.py --preview set-target esp32s31                 # --preview 必须在子命令前
idf.py build                                         # v13 实测 bin 3.74MB（0x3bd330），factory 8MB 余 53%
idf.py -p COMx flash monitor
```

若 gcc/ld 冻死（本机偶发），杀掉进程直接重跑 `idf.py build` 会续编。

### 本机编译的两个环境坑（都不是工程代码问题）

**a. 偶发的 gcc 死锁，`-j` 开多少都躲不掉**

现象：`riscv32-esp-elf-gcc.exe` 停住，CPU 时间 8 分钟只涨 0.06 s，
进程树里**看不到它派生的 `cc1.exe`**（卡在创建子进程这一步）。
`-j 4` 必现、`-j 1` 也会每几百个文件撞一次，与工程代码无关
（疑似 Defender 实时防护扫 `cc1.exe` 镜像时的偶发挂死；排除项要管理员权限，暂时没加）。

对策：跑带看门狗的串行编译，卡住就杀进程树续编，直到成功：

```powershell
powershell -NoProfile -File D:\WorkBuddyData\scripts\idf_ninja_watchdog.ps1
```

脚本判据是「本次尝试开始后多久没有新的 `.obj`」（阈值 200 s），
**不能**用「最新 obj 有多旧」——杀进程后最新 obj 本来就很旧，会立刻再次自杀。
改过 `sdkconfig` 时 ninja 会先 `Re-running CMake...`（约 1–2 分钟不产 obj），
这一步要先单独跑完再交给看门狗：

```powershell
cmake -S . -B build -DCONFIGDEP_ENABLE=OFF
```

**b. `esp-idf-configdep` 报 `Permission denied (13)`**

`touch_file: cannot create build/config/.../xxx.cdep`，但同路径 Python 写文件正常，
说明不是 ACL，是 configdep 并发写冲突。用 `-DCONFIGDEP_ENABLE=OFF` 重配即可，
代价是失去「改了 Kconfig 选项就自动触发重编」的精细依赖（改 `sdkconfig` 仍会全量重编）。

### ⚠️ 手动用 esptool 烧写时的两个致命坑

**优先用 `idf.py flash`**，它从 `build/flasher_args.json` 读地址与参数。
若必须手动烧（例如只更新 app、脚本化批量烧录），照抄下面这条，一个字都别省：

```bash
python -m esptool --chip esp32s31 -p COM3 -b 460800 --no-stub \
  --before default-reset --after hard-reset \
  write-flash --flash-mode dio --flash-freq 80m --flash-size 16MB \
  0x2000 build/bootloader/bootloader.bin \
  0x8000 build/partition_table/partition-table.bin \
  0x10000 build/19_viewe_smarthome.bin
```

| 坑 | 后果 | 说明 |
|---|---|---|
| **bootloader 偏移是 `0x2000`，不是 `0x0`** | 烧到 0x0 后 ROM 在 0x2000 找不到 image，串口刷 `invalid header: 0x4f030067` ×3 + `assertion "result == ETS_OK" failed ... ets_flash_boot`，设备无限重启（WDT 复位） | 本芯片与 ESP32-S3 不同。地址以 `build/flasher_args.json` 的 `flash_files` 为准 |
| **`--flash-size 16MB` 不能省** | esptool 按默认 2 MB 改写 image header 的 size 字段；header 与实物不符时同样启动失败 | 同理 `--flash-mode dio --flash-freq 80m` 要跟 `sdkconfig` 一致 |
| 芯片要用 `--no-stub` | 本芯片的 stub flasher 与 IDF 默认配置一致（`flasher_args.json` 里 `"stub": false`） | 用 stub 也能烧，但与 IDF 行为不一致时难排查 |

**误烧到 0x0 后的恢复**：先 `erase_region 0x0 0x2000` 清掉误写的数据，再按上表重烧即可，
不需要整片擦除。

### 抓串口日志时注意 DTR/RTS

CH340 的 DTR/RTS 通常接在自动下载电路上（GPIO0 / EN）。用 pyserial 直接 `open()`
会把两者拉高，芯片可能停在下载模式或复位状态，日志表现为反复
`ESP-ROM: ...  rst:0x7 (HP_SYS_HP_WDT0_RESET)`。抓日志前先 `ser.dtr = False; ser.rts = False`，
或用 `esptool --after hard-reset` 复位后再打开。

## 已知问题与排查

| 现象 | 处理 |
|------|------|
| 新增源文件后 undefined reference | GLOB 是配置期缓存：touch `main/CMakeLists.txt` 重新 configure |
| 文案出现方块（缺字） | 跑 `tools/check_fonts.py` 定位缺的字符，重跑 `gen_fonts_v2.py` |
| 照片红蓝反色 | `tools/convert_images_v2.py` 设 `SWAP_16=True` 重生成，或面板驱动改 `LCD_RGB_ELEMENT_ORDER_BGR` |
| 亮度滑条不动背光 | 确认 `main.c` 里 `ui_set_backlight_cb(backlight_cb)` 未删；PC 模拟器下属正常现象 |
| 点播放没声音 | 先看音乐卡显示什么：显示「播放失败/播放器初始化失败」是 codec 或解码器问题（多半内存不足）；显示「SD 卡内没有 MP3」是扫描路径问题；显示「正在播放」但无声则是 I2S/功放/喇叭，对照上面的 `sd_music` 日志 |
| `esp_audio_simple_player_new` 失败 | 内部 RAM 不足：可把 `CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL` 从 8192 降到 512/0，让小的 GMF 分配走 PSRAM（16_sd_music 示例用的是 0） |
| 中文文件名变问号 | `CONFIG_FATFS_API_ENCODING_UTF_8=y` 且 `FATFS_LFN_HEAP`；改 sdkconfig 后要重新编译 |
| GT911 读寄存器全 NACK（probe 却能过）、反复 init failed | 两个原因叠在一起：① esp_lcd 的 panel io 建 I2C 设备时不暴露 `scl_wait_us`（IDF 默认 2500 µs，S31 的超时寄存器是 2 的幂档位，实效约 3~6 ms）；② 本板 RGB 面板每 256 µs 在 bounce ISR 里从 PSRAM 拷 20 KB，开了 `AUTO_SUSPEND` 后 flash 擦写期间这段拷贝会被拉到毫秒级，正好把 I2C 的中断延迟压过超时线。对策：**触摸初始化已前置到面板出流之前**（`bsp_lvgl.c`），失败不再 abort、自动解卡并重试 5 次（后两次降到 100 kHz），仍失败则降级为无触摸运行。若日志里 `ACKs but product-id read failed` 一直出现，整板断电 10 s 再上电；若一直是 `not found`，查 FPC / 3.3 V / GPIO0·1 的 4.7k 上拉 |
| 触摸能点，但**点了要等一会儿 / 要再点一次才响应**，位置对、所有页面一样慢 | 抬手事件被丢了：`esp_lv_adapter` 的 IRQ 模式在取不到信号量时直接沿用上次状态，而 GT911 的 INT 是「读取后释放、新数据才再拉低」，binary semaphore 只记 1 个计数；一旦与 10 ms 采样错位，`last_state` 永远停在 PRESSED，而 UI 全绑 `LV_EVENT_CLICKED`（抬手触发）。BSP 默认走 INT 并补了内部上拉；若该现象仍在，把 `BSP_TOUCH_USE_IRQ` 改成 0 回到轮询（每 10 ms 真读一次，仅 0.6% CPU）。日志里 `touch read: N/s, avg/max us` 探针：轮询恒 ~100/s；远低于 100/s = LVGL 任务被 RGB bounce ISR 饿死；avg≈3/6/10 ms = I2C 在等硬件超时 |
| **连 Wi-Fi 时整机重启** | 先看 `app_main` 第一行：`boot: reset=XXX(n) int_free=... int_largest=...`。`TASK_WDT/INT_WDT` → 触摸 INT 抖动导致 ISR 风暴（BSP 已补内部上拉；仍出现就把 `BSP_TOUCH_USE_IRQ` 改 0）；`PANIC` → 看紧邻的 backtrace；`BROWNOUT` → 射频功放电流冲击造成电源跌落，与软件无关，查 3.3 V/供电路径；`int_free` 只剩十几 KB → Wi-Fi 初始化内存不够（`net_manager.c` 已优雅降级，不会重启，日志会打印 `esp_wifi_init -> ESP_ERR_NO_MEM`） |
| 起机后 WiFi init 阶段反复重启：`Cache error`、`lcd_rgb_panel_fill_bounce_buffer`、Core1 在 `nvs writeMultiPageBlob` | 见 v14：`CONFIG_SPI_FLASH_AUTO_SUSPEND=y` 已开；若 flash 芯片不支持（写 NVS 报错）回退关 `CONFIG_LCD_RGB_ISR_IRAM_SAFE` |
| 启动即报 `lcd.rgb: ... user context not in internal RAM` → `bsp_lvgl: register RGB display failed` → 界面全黑 | `CONFIG_LCD_RGB_ISR_IRAM_SAFE=y` 要求注册给 RGB 面板的 `user_ctx` 在内部 RAM，而 esp_lvgl_adapter 0.7.3 用普通 `calloc` 分配 bridge 上下文（2576 字节 > `CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL=2048`）→ 落到 PSRAM 被拒（258）。已用 `patches/esp_lvgl_adapter-internal-ctx.patch` 改成 `heap_caps_calloc(...MALLOC_CAP_INTERNAL...)`；**`managed_components/` 被重新下载后需重新打补丁** |
