/**
 * @file ui_rgb.h
 * @brief 房间灯光的 RGB 色彩模型（纯逻辑，PC 模拟器同样可编译）
 *
 * 设计：
 *  - 三盏灯各自有 开关 / 亮度 / 色相 hue(0-359) / 饱和度 sat(0-100)，即 HSV；
 *  - UI 上每盏灯显示自己的颜色（小圆点 / 照片色光 / 图标底），互不干扰；
 *  - 真机只有一颗板载 WS2812（BSP_RGB_LED_IO），无法同时显示三种颜色，
 *    所以由 ui_rgb_mixed() 按亮度加权混成一个颜色送出去 —— 用户看到的是
 *    "全屋氛围色"，与屏幕上三盏灯的混色预览一致；
 *  - 换色/调亮度都会触发 ui_state_notify() -> ui_rgb_sync_led() -> 驱动渐变。
 */
#pragma once
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 驱动输出回调：main.c 里绑定到 rgb_led_set_target()，未绑定时空操作 */
typedef void (*ui_rgb_out_cb_t)(uint8_t r, uint8_t g, uint8_t b);
void ui_rgb_bind_out(ui_rgb_out_cb_t cb);

/* HSV -> 0x00RRGGBB（h 自动取模，s/v 0-100） */
uint32_t ui_rgb_hsv_to_rgb(int hue, int sat, int val);

/* 某盏灯的当前颜色（已按亮度缩放，关灯返回 0） */
uint32_t ui_rgb_room_color(int room);

/* 预设色 / 自定义色 */
void ui_rgb_room_set(int room, int hue, int sat);
void ui_rgb_room_set_preset(int room, int preset);
int  ui_rgb_room_preset(int room);          /* 匹配到的预设索引，-1 = 自定义 */
uint32_t ui_rgb_preset_color(int preset);   /* 预设色（满亮度），给色卡用 */

/* 全屋情景光效（0 暖光 / 1 自然 / 2 夜灯 / 3 影院 / 4 派对） */
void ui_rgb_apply_mood(int mood);

/* 场景联动：回家/离家/观影/起床/会客/睡眠 各自套一套灯效，-1 不做处理 */
void ui_rgb_apply_scene(int scene);

/* 三盏灯按亮度加权混色；全部关闭返回 0 */
uint32_t ui_rgb_mixed(void);

/* 重新计算混色并输出给驱动（ui_state_notify 里自动调用） */
void ui_rgb_sync_led(void);

#ifdef __cplusplus
}
#endif
