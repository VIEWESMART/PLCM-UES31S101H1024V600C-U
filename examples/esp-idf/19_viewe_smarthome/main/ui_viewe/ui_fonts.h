/**
 * @file ui_fonts.h
 * @brief 中文字库声明。
 *
 * 正式字库由 tools/gen_font_cmd.py 生成的 lv_font_conv 命令产出（详见 README）：
 *   ui_font_cn_13.c / ui_font_cn_16.c / ui_font_cn_20.c / ui_font_num_36.c
 * 放入 ui/fonts/ 目录即可，CMakeLists 会自动编译。
 *
 * 字库未生成时 CMake 会退回编译 ui_fonts_stub.c（内置 Montserrat，
 * 中文显示为方块）——仅用于先把工程跑通。
 */
#pragma once
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

#if UI_USE_REAL_FONTS
extern const lv_font_t ui_font_cn_13;
extern const lv_font_t ui_font_cn_16;
extern const lv_font_t ui_font_cn_20;
extern const lv_font_t ui_font_num_36;

#define UI_FONT_13      (&ui_font_cn_13)
#define UI_FONT_16      (&ui_font_cn_16)
#define UI_FONT_20      (&ui_font_cn_20)
#define UI_FONT_NUM_36  (&ui_font_num_36)
#else
#define UI_FONT_13      &lv_font_montserrat_14
#define UI_FONT_16      &lv_font_montserrat_16
#define UI_FONT_20      &lv_font_montserrat_20
#define UI_FONT_NUM_36  &lv_font_montserrat_36
#endif

#ifdef __cplusplus
}
#endif
