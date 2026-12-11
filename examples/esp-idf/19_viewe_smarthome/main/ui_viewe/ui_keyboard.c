/**
 * @file ui_keyboard.c
 * @brief 自定义键盘：数字 / 字母 / 常用符号 / 空格 / 退格 / 大小写
 */
#include "ui_keyboard.h"
#include "ui_common.h"
#include "ui_i18n.h"

#include <string.h>

#define KB_KEY_W   58
#define KB_KEY_H   34
#define KB_GAP      6

#define ROW2 "qwertyuiop"
#define ROW3 "asdfghjkl-"
#define ROW4 "zxcvbnm._@#"

struct ui_kb {
    lv_obj_t * root;
    ui_kb_cb_t on_key;
    void     * user;
    bool       upper;
    lv_obj_t * letters[26];      /* 字母键的 label，用于切换大小写 */
    lv_obj_t * shift_lb;
    /* 单字符键的文本必须长期有效：make_key 只存指针，
     * 用栈上的临时数组会变成野指针（点一次键就崩）。 */
    char       chbuf[48][2];
    int        chn;
};

static void key_pressed(lv_event_t * e)
{
    ui_kb_t * kb = (ui_kb_t *)lv_event_get_user_data(e);
    const char * txt = (const char *)lv_obj_get_user_data(lv_event_get_target_obj(e));

    if (!kb || !txt || !txt[0]) return;
    if (txt[0] == '\x02') {                  /* 大小写 */
        kb->upper = !kb->upper;
        for (int i = 0; i < 26; i++) {
            if (!kb->letters[i]) continue;
            char c = (char)('a' + i);
            char s[2] = { kb->upper ? (char)(c - 32) : c, 0 };
            lv_label_set_text(kb->letters[i], s);
        }
        if (kb->shift_lb) lv_label_set_text(kb->shift_lb, kb->upper ? "aA" : "Aa");
        return;
    }
    if (kb->on_key) kb->on_key(txt, kb->user);
}

/* 把单字符放进键盘自己的缓冲，返回稳定指针 */
static const char * keep_ch(ui_kb_t * kb, char c)
{
    if (kb->chn >= (int)(sizeof(kb->chbuf) / sizeof(kb->chbuf[0]))) return "";
    char * slot = kb->chbuf[kb->chn++];
    slot[0] = c;
    slot[1] = 0;
    return slot;
}

static lv_obj_t * make_key(lv_obj_t * row, ui_kb_t * kb, const char * label,
                           const char * value, lv_coord_t w, bool accent)
{
    lv_obj_t * b = lv_button_create(row);
    lv_obj_remove_style_all(b);
    lv_obj_set_size(b, w, KB_KEY_H);
    lv_obj_set_style_radius(b, 9, 0);
    lv_obj_set_style_bg_color(b, accent ? C_WARM_LIGHT : lv_color_white(), 0);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    lv_obj_set_style_shadow_width(b, 0, 0);
    lv_obj_set_style_margin_all(b, 0, 0);
    lv_obj_set_style_bg_color(b, C_SOFT2, LV_STATE_PRESSED);

    lv_obj_t * lb = lv_label_create(b);
    lv_label_set_text(lb, label);
    lv_obj_set_style_text_font(lb, UI_FONT_16, 0);
    lv_obj_set_style_text_color(lb, accent ? C_WARM : C_T1, 0);
    lv_obj_center(lb);

    /* value 指向静态字符串，生命周期与键盘一致 */
    lv_obj_set_user_data(b, (void *)value);
    /* 按下即输入，不等抬手。
     * CLICKED 要经历「按下 -> 抬起 -> 判定没拖动才派发」，在 10ms 触摸采样 +
     * 16ms 刷新周期下，每个字符都多等一整段抬手确认，连打密码时明显不跟手。
     * 键盘是模态弹窗内的静态按键、没有可滚动区域，PRESSED 不会误触；
     * 只在该状态跃变时派发一次，按住不会连发。视觉反馈仍由上面的
     * LV_STATE_PRESSED 背景色提供。 */
    lv_obj_add_event_cb(b, key_pressed, LV_EVENT_PRESSED, kb);
    return lb;
}

ui_kb_t * ui_kb_create(lv_obj_t * parent, lv_coord_t w, ui_kb_cb_t cb, void * user)
{
    static ui_kb_t s_kb;              /* 只有一个密码框，静态即可 */
    ui_kb_t * kb = &s_kb;
    memset(kb, 0, sizeof(*kb));
    kb->on_key = cb;
    kb->user = user;

    lv_obj_t * root = lv_obj_create(parent);
    lv_obj_remove_style_all(root);
    lv_obj_set_size(root, w, KB_KEY_H * 5 + KB_GAP * 4 + 16);
    lv_obj_set_style_bg_color(root, C_SOFT, 0);
    lv_obj_set_style_bg_opa(root, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(root, 16, 0);
    lv_obj_set_style_pad_all(root, 8, 0);
    lv_obj_set_style_pad_gap(root, KB_GAP, 0);
    lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(root, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_clear_flag(root, LV_OBJ_FLAG_SCROLLABLE);
    kb->root = root;

    /* 行 1：数字 */
    lv_obj_t * r1 = ui_row(root, LV_SIZE_CONTENT, KB_GAP);
    for (int i = 0; i < 10; i++) {
        char c = (char)('0' + i);
        const char * t = keep_ch(kb, c);
        make_key(r1, kb, t, t, KB_KEY_W, true);
    }

    /* 行 2/3/4：字母与符号 */
    static const char * ROWS[3] = { ROW2, ROW3, ROW4 };
    for (int r = 0; r < 3; r++) {
        lv_obj_t * row = ui_row(root, LV_SIZE_CONTENT, KB_GAP);
        const char * s = ROWS[r];
        for (int i = 0; s[i]; i++) {
            const char * t = keep_ch(kb, s[i]);
            lv_obj_t * lb = make_key(row, kb, t, t, KB_KEY_W, false);
            if (s[i] >= 'a' && s[i] <= 'z') kb->letters[s[i] - 'a'] = lb;
        }
    }

    /* 行 5：大小写 / 空格 / 退格 */
    lv_obj_t * r5 = ui_row(root, LV_SIZE_CONTENT, KB_GAP);
    kb->shift_lb = make_key(r5, kb, "Aa", "\x02", 58, false);
    make_key(r5, kb, "space", " ", KB_KEY_W * 6 + KB_GAP * 5, false);   /* 空格：宽条 */
    lv_obj_t * del = make_key(r5, kb, "<x", "\x01", KB_KEY_W * 2 + KB_GAP, false);
    lv_obj_set_style_text_color(del, C_T2, 0);

    return kb;
}
