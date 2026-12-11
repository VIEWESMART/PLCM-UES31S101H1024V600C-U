/**
 * @file ui_state.h
 * @brief 全屋设备共享状态（UI 与演示数据层）
 *
 * 所有页面都从这里读写状态：任何一个控件操作 -> 改状态 -> ui_state_notify()
 * -> 已订阅的页面统一刷新。这样首页改灯、灯光页立刻同步，场景页选中的场景
 * 也会反映到首页的 2x2 场景格。
 *
 * 真实硬件回调（背光）在 main 里注册，未注册时为空操作，
 * 因此 PC 端渲染器也能编译运行同一份源码。
 */
#pragma once
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UI_SCENE_COUNT 6
#define UI_LIGHT_COUNT 3
#define UI_GLOW_COUNT  5     /* 情景光效：暖光/自然/夜灯/影院/派对 */
#define UI_TRACK_COUNT 3

typedef struct {
    int  scene;                        /* 当前场景 0..5，-1 = 无 */
    int  glow;                         /* 全屋情景光效 0..4 */
    bool light_on[UI_LIGHT_COUNT];     /* 三盏主灯开关 */
    int  light_br[UI_LIGHT_COUNT];     /* 三盏主灯亮度 0-100 */
    /* RGB 灯：每盏灯一个 HSV 色（hue 0-359 / sat 0-100），
     * 真机上三盏灯混成一个颜色驱动板载 WS2812（见 ui_rgb.c） */
    int  light_hue[UI_LIGHT_COUNT];
    int  light_sat[UI_LIGHT_COUNT];
    int  hvac_mode;                    /* 0 制冷 / 1 制热 / 2 送风 */
    int  target_temp;                  /* 目标温度，实际值 x10 */
    /* 音乐三项是 ui_music（SD 播放器 / PC 演示）的镜像，
     * 由 ui_music 的 200ms 轮询写入，页面只读 */
    bool playing;                      /* 音乐播放中 */
    int  track;                        /* 当前曲目索引 */
    int  progress;                     /* 播放进度 0-100 */
    bool fan_on;                       /* 新风系统开关 */
    int  fan_speed;                    /* 新风风速 0-100 */
    int  filter_left;                  /* 滤芯剩余 % */
    int  scr_bright;                   /* 屏幕亮度 % */
    int  scr_off;                      /* 自动熄屏档位 */
    int  theme;                        /* 主题索引 */
    int  menu;                         /* 设置页左侧菜单选中项 */
    int  lang;                         /* 界面语言：UI_LANG_ZH / UI_LANG_EN */
    int  tz;                           /* 时区索引，见 ui_net.h */
} ui_state_t;

typedef void (*ui_state_cb_t)(void);
typedef void (*ui_backlight_cb_t)(int percent);

/* 取全局状态单例（首次使用已初始化，幂等） */
ui_state_t * ui_state(void);

/* 订阅状态变更：页面在创建时把自己的刷新函数交进来 */
void ui_state_subscribe(ui_state_cb_t cb);

/* 订阅并按「所属屏幕」过滤：只有 scr 是当前活动屏时才刷新。
 * 5 个页面常驻内存，若每次改灯都刷新全部 5 页，滑条一拖就是 5 份
 * 布局重算 + 标脏（其中 4 份在后台屏上白算）。切页时 ui_app_goto 会
 * 补一次 notify，所以后台页重新显示时状态一定是最新的。 */
void ui_state_subscribe_scr(ui_state_cb_t cb, void * scr);

/* 语言切换会删掉并重建全部页面：先清订阅表，避免悬空指针 */
void ui_state_reset_subscribers(void);

/* 连续拖动（滑条 / 色相条）时的刷新节流：距上次允许 >= min_ms 才返回 true。
 * 拖动过程中的视觉反馈由控件自身完成，标签文案晚 50ms 更新无感，
 * 但能把触摸 10ms 采样带来的 100 次/秒整页刷新降到 20 次/秒。 */
bool ui_state_notify_gate(unsigned min_ms);

/* 任何状态改动后调用：通知所有页面按最新状态重画 */
void ui_state_notify(void);

/* 注册真实背光控制（由 main 绑定 BSP），并对外提供设置入口 */
void ui_set_backlight_cb(ui_backlight_cb_t cb);
void ui_set_backlight(int percent);

/* 每秒推进一次的演示时钟：播放进度 / 滤芯消耗 */
void ui_state_start_ticker(void);

/* 页面共用文案与预设，避免各页各写一份导致不一致。
 * 这些名称随语言变化，所以改成函数（实现在 ui_i18n.c）。 */
const char * ui_scene_name(int i);
const char * ui_scene_desc(int i);
const char * ui_mood_name(int i);
const char * ui_mood_desc(int i);
const char * ui_glow_name(int i);
const char * ui_glow_desc(int i);
const char * ui_track_title(int i);
const char * ui_track_artist(int i);
extern const int          ui_glow_br[UI_GLOW_COUNT][UI_LIGHT_COUNT];
extern const int          ui_glow_hue[UI_GLOW_COUNT][UI_LIGHT_COUNT];
extern const int          ui_glow_sat[UI_GLOW_COUNT][UI_LIGHT_COUNT];

#ifdef __cplusplus
}
#endif
