/**
 * @file ui_color_sheet.h
 * @brief 单灯调色浮层：色相条 + 饱和度 + 亮度 + 预设色
 */
#pragma once
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/* room: 0 客厅 / 1 餐厅 / 2 卧室 */
void ui_color_sheet_open(int room);

#ifdef __cplusplus
}
#endif
