/**
 * @file ui_theme.h
 * @brief VIEWE SmartHome Hub — 设计令牌（与效果图一一对应）
 *        10.1" 1024x600 · 暖调家庭风
 */
#pragma once
#include "lvgl.h"

/* ---------- 屏幕参数 ---------- */
#define UI_SCR_W        1024
#define UI_SCR_H        600
#define UI_NAV_W        88          /* 左侧导航栏宽 */
#define UI_TOPBAR_H     64          /* 顶部状态栏高 */
#define UI_PAD          26          /* 内容区左右边距 */
#define UI_GAP          14          /* 卡片间距 */

/* ---------- 颜色 ---------- */
#define C_BG            lv_color_hex(0xF4F0E9)   /* 页面背景 暖米色 */
#define C_NAV_BG        lv_color_hex(0xEDE7DC)   /* 导航栏底 */
#define C_CARD          lv_color_hex(0xFFFFFF)   /* 卡片白 */
#define C_SOFT          lv_color_hex(0xF7F3EC)   /* 浅暖底（图标底/输入底） */
#define C_SOFT2         lv_color_hex(0xF1EBE1)   /* 更深一档（滑槽/分隔） */
#define C_LINE          lv_color_hex(0xEFE8DC)   /* 分隔线 */
#define C_T1            lv_color_hex(0x35302A)   /* 主文字 深棕 */
#define C_T2            lv_color_hex(0x9A9184)   /* 次要文字 */
#define C_T3            lv_color_hex(0xBCB2A2)   /* 辅助文字 */
#define C_WARM          lv_color_hex(0xE0813C)   /* 品牌暖橙 */
#define C_WARM_LIGHT    lv_color_hex(0xFBEEDD)   /* 橙色浅底（pill/选中） */
#define C_CORAL         lv_color_hex(0xE8735A)   /* 珊瑚（进度条） */
#define C_GREEN         lv_color_hex(0x7FA45B)   /* 绿 */
#define C_GREEN_LIGHT   lv_color_hex(0xEDF3E3)   /* 绿浅底 */
#define C_SWITCH_OFF    lv_color_hex(0xE7DFD2)   /* 开关关态 */
#define C_SHADOW        lv_color_hex(0x604A34)   /* 卡片投影色 */

/* 卡片投影参数（对应 CSS var(--sh)） */
#define CARD_RADIUS     24
#define SHADOW_W        26
#define SHADOW_OPA      LV_OPA_30
#define SHADOW_OFS_Y    10

/* ---------- 字体（ui_fonts.h 生成后绑定；stub 模式映射到 Montserrat） ---------- */
#include "ui_fonts.h"

/* ---------- 常用文本样式助手 ---------- */
#define FONT_TITLE      UI_FONT_20          /* 页面标题 / 卡片大标题 */
#define FONT_BODY       UI_FONT_16          /* 正文 */
#define FONT_SUB        UI_FONT_13          /* 次要信息 */
#define FONT_NUM_L      UI_FONT_NUM_36      /* 恒温器大数字 */
