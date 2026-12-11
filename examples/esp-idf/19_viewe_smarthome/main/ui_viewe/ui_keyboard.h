/**
 * @file ui_keyboard.h
 * @brief 轻量自定义键盘（只含 Wi-Fi 密码需要的键，全部 ASCII，不依赖 LVGL 符号字库）
 *
 * 为什么不用 lv_keyboard：
 *   lv_keyboard 的换行/退格键用 LV_SYMBOL_* 私有字形，本工程的中文字库没有这些码位，
 *   会渲染成方块。这里用纯 ASCII 键位自己拼，视觉与整机暖色风格一致。
 */
#pragma once
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ui_kb ui_kb_t;

/* value 为单字符、空格，或 "\x01"（退格）。大小写在键盘内部消化，不会回调。 */
typedef void (*ui_kb_cb_t)(const char * value, void * user);

/* 在 parent 里创建一个宽 w 的键盘。输入通过 cb 交出去，不经过 lv_textarea。 */
ui_kb_t * ui_kb_create(lv_obj_t * parent, lv_coord_t w, ui_kb_cb_t cb, void * user);

#ifdef __cplusplus
}
#endif
