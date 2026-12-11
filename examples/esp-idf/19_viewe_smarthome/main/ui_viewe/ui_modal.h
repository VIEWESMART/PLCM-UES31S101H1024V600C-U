/**
 * @file ui_modal.h
 * @brief 浮层工具：全屏面板 / 居中弹窗共用的遮罩 + 白底容器
 *
 * 浮层挂在 lv_layer_top() 上，切页时不会被销毁；
 * 关闭时整个遮罩一起删掉，不需要页面自己维护指针。
 */
#pragma once
#include "lvgl.h"
#include "ui_theme.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * 打开一个浮层。
 * @param w,h    白色容器尺寸（传 UI_SCR_W/UI_SCR_H 即全屏面板）
 * @param opaque true = 底噪直接铺满不透明背景（全屏面板），false = 半透明遮罩（弹窗）
 * @return       白色容器对象；关闭时把它传给 ui_modal_close()
 */
lv_obj_t * ui_modal_open(lv_coord_t w, lv_coord_t h, bool opaque);

/* 关闭浮层（删除整个遮罩） */
void ui_modal_close(lv_obj_t * sheet);

/* 当前是否有浮层打开（避免重复打开 / 页面误触） */
bool ui_modal_is_open(void);

#ifdef __cplusplus
}
#endif
