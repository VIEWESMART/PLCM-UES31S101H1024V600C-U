/**
 * @file ui_i18n.h
 * @brief 中 / 英文案表（i18n）
 *
 * 用法：所有界面文案写成 tr(STR_XXX)，不直接写中文。
 * 切换语言时改 ui_state()->lang，然后由 ui_app_rebuild() 重建全部页面，
 * 于是所有静态文案与动态文案一次性换成新语言，无需逐个 label 维护指针。
 *
 * 文案表用 X-macro 一处定义：同时生成枚举、中文表、英文表，
 * 两表天然对齐，不会出现串行错位。
 */
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

/* 语言编号 */
#define UI_LANG_ZH 0
#define UI_LANG_EN 1
#define UI_LANG_COUNT 2

/* ---------------- 文案总表：ID, 中文, English ---------------- */
#define UI_STR_TABLE(_)                                                            \
    /* 状态栏 */                                                                    \
    _(S_WEATHER,        "26°C 晴",        "26°C Sunny")                          \
    _(S_WEEKDAY,        "周五 10/30",      "Fri 10/30")                           \
    _(S_CLOCK,          "18:06",           "18:06")                               \
    /* 页面标题 / 副标题 */                                                         \
    _(T_HOME,           "晚上好",          "Good Evening")                         \
    _(T_LIGHT,          "灯光",            "Lighting")                            \
    _(T_AIR,            "空气质量",        "Air Quality")                          \
    _(T_SCENE,          "场景",            "Scenes")                              \
    _(T_SETTINGS,       "设置",            "Settings")                            \
    _(SUB_HOME,         "我的家 · 客厅 · 12 台设备在线",                          \
                        "My Home · Living Room · 12 devices online")         \
    _(SUB_AIR,          "客厅 · 卧室 · 书房",                                     \
                        "Living Room · Bedroom · Study")                    \
    /* 首页 */                                                                     \
    _(HOME_THERMO,      "恒温器",          "Thermostat")                           \
    _(HOME_BANNER,      "客厅 · 舒适模式", "Living Room · Comfort")               \
    _(HOME_NOW_TEMP,    "当前室温",        "Room Temp")                            \
    _(HOME_TARGET,      "目标 %d.%d°C",    "Target %d.%d°C")                     \
    _(HOME_TARGET_LB,   "目标温度",        "Target")                               \
    _(HOME_HUMIDITY,    "湿度 %d%%",       "Humidity %d%%")                        \
    _(HOME_MUSIC,       "音乐",            "Music")                                \
    _(HOME_SPEAKER,     "客厅音响",        "Speaker")                              \
    /* 音乐：SD 卡播放状态 */                                                      \
    _(MUSIC_NO_SD,      "未检测到 SD 卡",  "No SD card")                           \
    _(MUSIC_INSERT,     "请插入 SD 卡",    "Insert SD card")                       \
    _(MUSIC_NO_MP3,     "SD 卡内没有 MP3", "No MP3 on SD")                         \
    _(MUSIC_POS,        "第 %d / %d 首",   "Track %d / %d")                        \
    _(MUSIC_SRC_SD,     "SD 卡音乐",       "SD Music")                             \
    _(MUSIC_READY,      "待播放",          "Ready")                                \
    _(MUSIC_FAIL,       "播放失败",        "Failed")                               \
    _(MUSIC_NO_MUSIC,   "无音乐",          "No music")                             \
    _(MUSIC_PLAY_FAIL,  "文件无法播放",    "Cannot play file")                     \
    _(MUSIC_INIT_FAIL,  "播放器初始化失败", "Player init failed")                  \
    _(HOME_CHART,       "今天温度",        "Today's Temp")                          \
    _(HOME_CHART_MAX,   "最高 28°C",       "Max 28°C")                            \
    _(HOME_NOW,         "现在",            "Now")                                  \
    _(HOME_SCENE_TAP,   "一键切换",        "One Tap")                              \
    /* 通用状态词 */                                                               \
    _(ST_OFF,           "已关闭",          "Off")                                  \
    _(ST_ON,            "已开启",          "On")                                   \
    _(ST_IDLE,          "未执行",          "Idle")                                 \
    _(ST_PLAYING,       "正在播放",        "Playing")                              \
    _(ST_PAUSED,        "已暂停",          "Paused")                               \
    _(ST_AUTO,          "自动模式",        "Auto")                                 \
    _(ST_COOLING,       "制冷中",          "Cooling")                              \
    _(ST_HEATING,       "制热中",          "Heating")                              \
    _(ST_FANNING,       "送风中",          "Fan")                                  \
    _(ST_ON_N,          "%d / %d 开启",    "%d / %d On")                           \
    /* 空调模式 */                                                                 \
    _(MODE_COOL,        "制冷",            "Cool")                                 \
    _(MODE_HEAT,        "制热",            "Heat")                                 \
    _(MODE_FAN,         "送风",            "Fan")                                  \
    /* 灯光 */                                                                     \
    _(LIGHT_MAIN,       "客厅主灯",        "Living Room")                          \
    _(LIGHT_DINING,     "餐厅吊灯",        "Dining Room")                          \
    _(LIGHT_BED,        "卧室氛围灯",      "Bedroom")                              \
    _(LIGHT_BRIGHT,     "亮度 %d%%",       "Brightness %d%%")                      \
    _(LIGHT_ON_PCT,     "已开启 · %d%%",   "On · %d%%")                           \
    _(LIGHT_WATT,       "功率 %dW",        "%d W")                                 \
    _(LIGHT_WATT0,      "功率 0W",         "0 W")                                  \
    _(LIGHT_GLOW_BAR,   "全屋情景光效",    "Whole-home Mood")                      \
    _(LIGHT_GLOW_SUB,   "一键统一全屋氛围 · 点卡片单独调色",                        \
                        "One-tap mood · tap a card to adjust")                  \
    _(LIGHT_SUB_ALL,    "全屋 12 盏 · 已开启 %d 盏 · %s模式",                     \
                        "%d / 12 on · %s mode")                              \
    /* 空气 */                                                                     \
    _(AIR_TITLE,        "空气质量",        "Air Quality")                          \
    _(AIR_LIVE,         "实时 · 优",       "Live · Good")                         \
    _(AIR_INDEX,        "空气指数",        "Air Index")                            \
    _(AIR_TIPS_ON,      "PM2.5 12 ug/m3\n适宜开窗通风，\n新风运行中 %d%%",        \
                        "PM2.5 12 ug/m3\nGood time to open windows\n"          \
                        "Fresh air running %d%%")                            \
    _(AIR_TIPS_OFF,     "PM2.5 12 ug/m3\n适宜开窗通风，\n新风系统已关闭",         \
                        "PM2.5 12 ug/m3\nGood time to open windows\n"          \
                        "Fresh air system off")                              \
    _(AIR_M_PM25,       "PM2.5",           "PM2.5")                                \
    _(AIR_M_CO2,        "二氧化碳",        "CO2")                                  \
    _(AIR_M_HUM,        "相对湿度",        "Humidity")                             \
    _(AIR_M_NOISE,      "环境噪音",        "Noise")                                \
    _(AIR_TREND,        "24h PM2.5 趋势",  "24h PM2.5 Trend")                      \
    _(AIR_TREND_AVG,    "均值 14",         "Avg 14")                               \
    _(AIR_FAN,          "新风系统",        "Fresh Air")                            \
    _(AIR_SPEED,        "风速 %d%%",       "Speed %d%%")                           \
    _(AIR_FILTER,       "滤芯剩余 %d%% · 预计可用 %d 天",                          \
                        "Filter %d%% · about %d days left")                  \
    /* 场景页 */                                                                   \
    _(SCENE_SUB_RUN,    "6 个场景 · %s执行中", "6 scenes · %s running")           \
    _(SCENE_SUB_IDLE,   "6 个场景 · 未执行",   "6 scenes · idle")               \
    /* 设置页 */                                                                   \
    _(SET_BRAND,        "VIEWE Hub 10.1",  "VIEWE Hub 10.1")                       \
    _(MENU_DISPLAY,     "显示",            "Display")                              \
    _(MENU_NETWORK,     "网络",            "Network")                              \
    _(MENU_SOUND,       "声音",            "Sound")                                \
    _(MENU_ROOMS,       "房间管理",        "Rooms")                                \
    _(MENU_DEVICE,      "设备",            "Device")                               \
    _(MENU_LANG,        "语言",            "Language")                             \
    _(SET_SCREEN_SUB,   "10.1\" 1024x600", "10.1\" 1024x600")                      \
    _(SET_BRIGHT,       "屏幕亮度 %d%%",   "Brightness %d%%")                      \
    _(SET_AUTOSLEEP,    "自动熄屏",        "Auto Sleep")                           \
    _(SET_THEME,        "当前主题",        "Theme")                                \
    _(CHIP_ALWAYS,      "常亮",            "Always")                               \
    _(CHIP_THEME0,      "暖阳（默认）",    "Warm")                                 \
    _(CHIP_THEME1,      "亚麻",            "Linen")                                \
    _(CHIP_THEME2,      "夜色",            "Night")                                \
    _(SET_NET_CONN,     "已连接",          "Connected")                            \
    _(NET_IP_KEY,       "IP 地址",         "IP Address")                           \
    _(NET_SIG_KEY,      "信号强度",        "Signal")                               \
    _(NET_SIG_VAL,      "良好 -52dBm",     "Good -52dBm")                          \
    _(SET_ABOUT,        "关于设备",        "About")                                 \
    _(SET_ABOUT_ONLINE, "在线",            "Online")                                \
    _(ABOUT_MODEL,      "设备型号",        "Model")                                 \
    _(ABOUT_FW,         "固件版本",        "Firmware")                              \
    _(LANG_TITLE,       "语言",            "Language")                             \
    _(LANG_ZH,          "中文",            "Chinese")                              \
    _(LANG_EN,          "English",         "English")                              \
    /* ---------- Wi-Fi ---------- */                                              \
    _(NET_TITLE,        "网络与时间",      "Network & Time")                        \
    _(NET_MANAGE,       "管理 Wi-Fi 与时间","Manage Wi-Fi & Time")                   \
    _(NET_TAP,          "点击管理",        "Tap to manage")                         \
    _(NET_NOT_CONN,     "未连接",          "Not connected")                         \
    _(NET_CONNECTED,    "已连接",          "Connected")                             \
    _(NET_CONNECTING,   "连接中",          "Connecting")                            \
    _(NET_FAILED,       "连接失败",        "Failed")                                \
    _(NET_OFF,          "未启用",          "Off")                                   \
    _(NET_WIFI_OFF,     "Wi-Fi 未启动",    "Wi-Fi is off")                          \
    _(WIFI_TITLE,       "Wi-Fi 与时间",    "Wi-Fi & Time")                          \
    _(WIFI_PANEL_SUB,   "点击网络连接 · 时区与时间实时同步",                        \
                        "Tap a network · time zone synced live")                \
    _(WIFI_AVAIL,       "可用网络",        "Available Networks")                    \
    _(WIFI_SCAN,        "扫描",            "Scan")                                  \
    _(WIFI_SCANNING,    "正在扫描…",       "Scanning…")                             \
    _(WIFI_NO_AP,       "未发现网络\n点击「扫描」重试",                             \
                        "No networks found\nTap Scan to retry")                 \
    _(WIFI_CURRENT,     "当前网络",        "Current Network")                       \
    _(WIFI_DISCONNECT,  "断开",            "Disconnect")                            \
    _(WIFI_FORGET,      "忘记此网络",      "Forget")                                \
    _(WIFI_JOIN,        "连接",            "Join")                                  \
    _(WIFI_CANCEL,      "取消",            "Cancel")                                \
    _(WIFI_DONE,        "完成",            "Done")                                  \
    _(WIFI_PASSWORD,    "密码",            "Password")                              \
    _(WIFI_ENTER_PWD,   "请输入 Wi-Fi 密码","Enter the Wi-Fi password")              \
    _(WIFI_CONNECT_TO,  "正在连接 %s",     "Connecting to %s")                      \
    _(WIFI_OPEN,        "开放网络",        "Open network")                          \
    _(WIFI_SECURE,      "已加密",          "Secured")                               \
    _(WIFI_SAVED,       "已保存",          "Saved")                                 \
    _(WIFI_RETRY,       "重试",            "Retry")                                 \
    _(WIFI_ERR_PWD,     "密码错误，请重新输入",                                     \
                        "Wrong password, try again")                            \
    _(WIFI_ERR_NOAP,    "找不到该网络",    "Network not found")                     \
    _(WIFI_ERR_TIMEOUT, "连接超时，请重试","Connection timed out")                  \
    _(WIFI_ERR_FAIL,    "连接失败，请重试","Connection failed")                     \
    _(WIFI_NEED_PWD,    "请输入密码",      "Password required")                     \
    _(WIFI_SIGNAL,      "信号 %d dBm",     "Signal %d dBm")                         \
    _(WIFI_NO_SAVED,    "尚未连接过网络",  "No network configured yet")             \
    _(WIFI_IDLE_HINT,   "点击右侧网络开始连接",                                     \
                        "Tap a network to connect")                             \
    /* ---------- 时间 / 时区 ---------- */                                          \
    _(TIME_TZ,          "时区",            "Time Zone")                             \
    _(TIME_SYNC,        "网络时间",        "Network Time")                          \
    _(TIME_SYNCED,      "已同步",          "Synced")                                \
    _(TIME_UNSYNCED,    "未同步",          "Not synced")                            \
    _(TIME_SYNC_NOW,    "立即同步",        "Sync Now")                              \
    _(TIME_DST,         "自动适应夏令时",  "DST handled automatically")             \
    _(TIME_ZONE_TITLE,  "时区与时间",      "Time Zone & Time")                      \
    _(W_MON,            "周一",            "Mon")                                   \
    _(W_TUE,            "周二",            "Tue")                                   \
    _(W_WED,            "周三",            "Wed")                                   \
    _(W_THU,            "周四",            "Thu")                                   \
    _(W_FRI,            "周五",            "Fri")                                   \
    _(W_SAT,            "周六",            "Sat")                                   \
    _(W_SUN,            "周日",            "Sun")                                   \
    /* ---------- 灯光调色 ---------- */                                             \
    _(COLOR_TITLE,      "调色",            "Color")                                 \
    _(COLOR_HUE,        "色相",            "Hue")                                   \
    _(COLOR_SAT,        "饱和度",          "Saturation")                            \
    _(COLOR_BR,         "亮度",            "Brightness")                            \
    _(COLOR_PRESET,     "预设色彩",        "Preset Colors")                         \
    _(COLOR_CUSTOM,     "自定义",          "Custom")                                \
    _(COLOR_HINT,       "拖动色相条或点预设色，改动实时生效",                        \
                        "Drag the hue bar or tap a preset")                     \
    _(LIGHT_TAP_COLOR,  "点击卡片调色 · 左下角为当前灯色",                          \
                        "Tap card to change color")                             \
    _(LIGHT_COLOR_SUB,  "全屋 RGB 灯带 · %d 盏开启",                                \
                        "Whole-home RGB strip · %d on")                         \
    _(LIGHT_MIX,        "灯带显示混合色",  "Strip shows mixed color")               \
    /* ---------- 场景 / 光效名称（数据表见 ui_i18n.c） ---------- */                  \
    _(MOOD_CINEMA,      "影院",            "Cinema")                                \
    _(MOOD_PARTY,       "派对",            "Party")

typedef enum {
#define UI_STR_ENUM(id, zh, en) id,
    UI_STR_TABLE(UI_STR_ENUM)
#undef UI_STR_ENUM
    STR_COUNT
} ui_str_t;

/* 取当前语言的文案（语言由 ui_state()->lang 决定） */
const char * tr(ui_str_t id);

/* 显示用的语言名（"中文" / "English"，两种语言下都显示本名） */
const char * ui_lang_name(int lang);

/* ---------------- 双语业务数据 ---------------- */
#define UI_MOOD_COUNT          5     /* 全屋情景光效：暖光/自然/夜灯/影院/派对 */
#define UI_COLOR_PRESET_COUNT 10     /* 单灯预设色 */
#define UI_TZ_COUNT            7     /* 可选时区 */

const char * ui_mood_name(int i);
const char * ui_mood_desc(int i);      /* "2700K 暖白" / "Deep Blue" */
const char * ui_color_preset_name(int i);
const char * ui_tz_name(int i);        /* "中国 · 北京" */
const char * ui_weekday_name(int tm_wday);   /* 0=周日 */

#ifdef __cplusplus
}
#endif
