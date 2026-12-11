/**
 * @file ui_common.h
 * @brief 通用 UI 构建函数（v2：全部基于 flex 流式布局，杜绝坐标写死导致的重叠）
 *
 * 约定：
 *  - ui_card() 创建卡片，内部已是竖向 flex，子元素按创建顺序自上而下排布；
 *  - 需要横向排列就用 ui_row()/ui_col() 嵌套，不再使用 set_pos/align_to 硬坐标；
 *  - 图片资源已按显示尺寸预生成，运行时不缩放，保证绘制开销可控。
 */
#pragma once
#include "lvgl.h"
#include "ui_theme.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 根屏幕：暖米色底，关闭滚动 */
lv_obj_t * ui_base_screen(void);

/* 白色圆角卡片（带柔和投影），内部竖向 flex 自动排布 */
lv_obj_t * ui_card(lv_obj_t * parent, lv_coord_t x, lv_coord_t y,
                   lv_coord_t w, lv_coord_t h);

/* flex 容器：row=true 横向，否则纵向；w/h 可填 LV_SIZE_CONTENT */
lv_obj_t * ui_flex(lv_obj_t * parent, bool row, lv_coord_t w, lv_coord_t h,
                   lv_coord_t gap);

static inline lv_obj_t * ui_row(lv_obj_t * parent, lv_coord_t w, lv_coord_t gap)
{
    return ui_flex(parent, true, w, LV_SIZE_CONTENT, gap);
}

static inline lv_obj_t * ui_col(lv_obj_t * parent, lv_coord_t w, lv_coord_t gap)
{
    return ui_flex(parent, false, w, LV_SIZE_CONTENT, gap);
}

/* 让容器主轴两端对齐（常用于「左标题 + 右开关」） */
static inline void ui_between(lv_obj_t * cont)
{
    lv_obj_set_flex_align(cont, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
}

/* 让容器主轴居中 */
static inline void ui_center_row(lv_obj_t * cont)
{
    lv_obj_set_flex_align(cont, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
}

/* 撑满剩余高度的弹性占位（把下面的内容顶到底部） */
static inline lv_obj_t * ui_spacer(lv_obj_t * parent)
{
    lv_obj_t * s = lv_obj_create(parent);
    lv_obj_remove_style_all(s);
    lv_obj_set_size(s, 0, 0);
    lv_obj_set_flex_grow(s, 1);
    return s;
}

/* 文本快捷创建：w=0 自动宽度不换行；w>0 固定宽度自动换行 */
lv_obj_t * ui_label(lv_obj_t * parent, const char * txt,
                    const lv_font_t * font, lv_color_t color, lv_coord_t w);

/* 单行文本，超宽自动省略号 */
lv_obj_t * ui_label_line(lv_obj_t * parent, const char * txt,
                         const lv_font_t * font, lv_color_t color, lv_coord_t w);

/* 卡片标题行：左边 title(13px)，右边 pill（pill 为空则只放标题） */
lv_obj_t * ui_card_head(lv_obj_t * card, const char * title,
                        const char * pill, int kind);

/* 右上角小胶囊标签：kind 0=橙 1=灰 2=绿 */
lv_obj_t * ui_pill(lv_obj_t * parent, const char * txt, int kind);

/* 改胶囊文案（内部 label 由 ui_pill 创建） */
void ui_pill_set_text(lv_obj_t * pill, const char * txt);

/* ui_card_head 返回的标题行里，第 1 个子对象就是 pill（始终存在） */
static inline lv_obj_t * ui_head_pill(lv_obj_t * head)
{
    return lv_obj_get_child(head, 1);
}

/* 点击来自自身而不是子控件冒泡时返回 true。
 * 用法：给整张卡片/整行挂 CLICKED 回调，但里面的开关、按钮各自处理。 */
static inline bool ui_click_self(lv_event_t * e)
{
    return lv_event_get_target_obj(e) == lv_event_get_current_target_obj(e);
}

/* 给 lv_image 重新着色（opa=0 即显示资源原色） */
static inline void ui_img_colorize(lv_obj_t * img, lv_color_t c, lv_opa_t opa)
{
    lv_obj_set_style_img_recolor(img, c, 0);
    lv_obj_set_style_img_recolor_opa(img, opa, 0);
}


/* 图标（ARGB8888 资源，原始 24x24，可按 size 缩放渲染） */
lv_obj_t * ui_icon(lv_obj_t * parent, const lv_image_dsc_t * src);
lv_obj_t * ui_icon_sz(lv_obj_t * parent, const lv_image_dsc_t * src, lv_coord_t size);

/* 圆形图标底（36x36 软底 + 居中图标） */
lv_obj_t * ui_icon_badge(lv_obj_t * parent, const lv_image_dsc_t * src, lv_coord_t size);

/* 状态开关（on = 初始开启），返回 switch；回调可选 */
lv_obj_t * ui_switch(lv_obj_t * parent, bool on,
                     lv_event_cb_t cb, void * user_data);

/* 细滑条：4px 槽 + 圆形白滑钮，val 0~100 */
lv_obj_t * ui_slider(lv_obj_t * parent, int val, lv_coord_t w,
                     lv_event_cb_t cb, void * user_data);

/* 圆形小按钮（46x46，soft 底，居中图标） */
lv_obj_t * ui_round_btn(lv_obj_t * parent, const lv_image_dsc_t * icon,
                        lv_event_cb_t cb, void * user_data);

/* 胶囊按钮（设置页筛选筹码） */
lv_obj_t * ui_chip(lv_obj_t * parent, const char * txt, lv_coord_t w, bool on);

/* 切换胶囊选中态（背景 + 文字配色） */
void ui_chip_set_active(lv_obj_t * chip, bool on);

/* 1px 分隔线，宽为容器百分百 */
lv_obj_t * ui_divider(lv_obj_t * parent);

/* 照片：圆角容器 + 预裁切图片（不缩放）。w/h 就是资源尺寸 */
lv_obj_t * ui_photo(lv_obj_t * parent, const lv_image_dsc_t * src,
                    lv_coord_t w, lv_coord_t h, lv_coord_t radius);

/* 照片 + 左下角白字（如恒温器横幅 / 场景「执行中」） */
lv_obj_t * ui_photo_text(lv_obj_t * parent, const lv_image_dsc_t * src,
                         lv_coord_t w, lv_coord_t h, lv_coord_t radius,
                         const char * txt, bool bottom_bar);

/* 半透明遮罩盖在 photo 上（灯光关闭态），返回遮罩对象以便手动显隐 */
lv_obj_t * ui_photo_dim(lv_obj_t * photo, lv_coord_t w, lv_coord_t h);

#ifdef __cplusplus
}
#endif
