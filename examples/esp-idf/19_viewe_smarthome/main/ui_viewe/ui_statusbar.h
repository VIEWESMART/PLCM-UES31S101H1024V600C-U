/**
 * @file ui_statusbar.h
 */
#pragma once
#include "lvgl.h"
#include "ui_app.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 在给定 screen 上构建左侧导航（active 为当前高亮页） */
void ui_nav_build(lv_obj_t * scr, ui_page_t active);

/* 在给定 screen 上构建顶部状态栏，返回 bar（用于动态改副标题） */
lv_obj_t * ui_topbar_build(lv_obj_t * scr, const char * title, const char * sub);

/* 动态更新副标题（设备状态变化时同步右下 tel 信息） */
void ui_topbar_set_sub(lv_obj_t * bar, const char * sub);

/* 实时时钟 / WiFi 指示：所有页面顶栏共用一份 1s 刷新 */
void ui_statusbar_start_clock(void);
void ui_statusbar_refresh(void);
/* 整界面重建前调用：清空已销毁的顶栏指针 */
void ui_statusbar_reset(void);

#ifdef __cplusplus
}
#endif
