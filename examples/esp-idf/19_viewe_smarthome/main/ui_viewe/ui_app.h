/**
 * @file ui_app.h
 * @brief 应用入口与页面管理
 */
#pragma once
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    UI_PAGE_HOME = 0,
    UI_PAGE_LIGHT,
    UI_PAGE_AIR,
    UI_PAGE_SCENE,
    UI_PAGE_SETTINGS,
    UI_PAGE_COUNT
} ui_page_t;

/* 创建全部 5 个页面并显示首页。在 LVGL 初始化完成后调用一次。 */
void ui_app_create(void);

/* 切换页面（带滑动动画） */
void ui_app_goto(ui_page_t page);

/* 重建全部页面（切换语言后调用）。内部走 lv_async_call，
 * 因此可以安全地在控件事件回调里调用——不会删掉正在处理事件的对象。 */
void ui_app_rebuild(void);

#ifdef __cplusplus
}
#endif
