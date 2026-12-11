/**
 * @file ui_wifi_panel.h
 * @brief 全屏「Wi-Fi 与时间」面板：连接网络 / 切换时区 / 校时
 */
#pragma once
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 打开面板（已在打开状态时不会重复创建） */
void ui_wifi_panel_open(void);

#ifdef __cplusplus
}
#endif
