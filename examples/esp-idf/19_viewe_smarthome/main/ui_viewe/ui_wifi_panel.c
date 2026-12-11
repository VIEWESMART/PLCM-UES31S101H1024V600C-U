/**
 * @file ui_wifi_panel.c
 * @brief 全屏「Wi-Fi 与时间」面板
 *
 * 左边：可用网络列表（信号条 / 加密标记 / 已保存标记），点一下就连，
 *       加密网络弹密码框（自定义 ASCII 键盘，支持大小写切换）。
 * 右边：本地时钟 + 7 个时区（中国/美国东西岸/德国/英国/日本/悉尼）+ 立即校时。
 * 面板挂在 lv_layer_top()，1 秒轮询 ui_net 快照刷新，不跨线程碰 LVGL。
 */
#include "ui_wifi_panel.h"
#include "ui_common.h"
#include "ui_modal.h"
#include "ui_keyboard.h"
#include "ui_net.h"
#include "ui_state.h"
#include "ui_i18n.h"
#include "ui_icons.h"

#include <stdio.h>
#include <string.h>

static lv_obj_t * s_panel;         /* 白色全屏容器，NULL = 未打开 */
static lv_obj_t * s_state_pill;
static lv_obj_t * s_list;
static lv_obj_t * s_clock;
static lv_obj_t * s_date;
static lv_obj_t * s_sync_pill;
static lv_obj_t * s_scan_lb;
static lv_obj_t * s_disc_chip;     /* 断开（仅已连接时可见） */
static lv_obj_t * s_forget_chip;   /* 忘记此网络（仅已连接时可见） */
static lv_obj_t * s_tz_chip[UI_TZ_COUNT];
static int        s_gen = -1;
static int        s_last_state = -1;

/* 面板里所有"值没变也写 label/style"的动作都会把对象标脏，
 * 在整帧 VSYNC 交换的 RGB 屏上等于每 tick 重刷 1.2MB。下面三个缓存
 * 用来保证静止时一次都不碰 LVGL（面板重开时由 ui_wifi_panel_open 清空）。 */
static char s_pill_txt[2][48];
static int  s_pill_kind[2];
static char s_last_clk[8];
static char s_last_date[32];
static char s_scan_txt[32];
static bool s_clock_inited;
static int  s_tz_drawn = -1;
static int  s_linked_drawn = -1;

/* 密码弹窗打开时，用户正在逐字输入。此时若扫描结果回来（gen++），
 * panel_refresh() 会 rebuild_list() —— 在弹窗背后销毁重建整个 AP 列表，
 * 一次几十到上百毫秒，正好卡在两次按键之间，手感就是「顿一下」。
 * 弹窗期间只轮询网络、不动 LVGL；关掉后由 DELETE 回调补刷一次。
 * 同时把 Wi-Fi 面板藏起来：它和弹窗都在 layer_top，半透明遮罩挡不住
 * 底下两张带投影的卡片。每次按键的脏区都会把卡片投影和中文列表重画一遍。 */
static bool s_pwd_open;
static void panel_refresh(void);   /* 前置声明，供弹窗关闭回调使用 */

/* ---------------- 小工具 ---------------- */
static void sig_bars(lv_obj_t * box, int rssi)
{
    int n = (rssi > -55) ? 4 : (rssi > -67) ? 3 : (rssi > -78) ? 2 : 1;
    static const lv_coord_t H[4] = { 7, 11, 15, 19 };
    for (int i = 0; i < 4; i++) {
        lv_obj_t * b = lv_obj_create(box);
        lv_obj_remove_style_all(b);
        lv_obj_set_size(b, 5, H[i]);
        lv_obj_set_pos(b, i * 7, 20 - H[i]);
        lv_obj_set_style_radius(b, 2, 0);
        lv_obj_set_style_bg_color(b, i < n ? C_WARM : C_SOFT2, 0);
        lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    }
}

static void set_pill(lv_obj_t * pill, const char * txt, int kind)
{
    if (!pill) return;
    const int idx = (pill == s_sync_pill) ? 1 : 0;
    if (s_pill_kind[idx] == kind && strcmp(s_pill_txt[idx], txt) == 0) return;
    s_pill_kind[idx] = kind;
    lv_snprintf(s_pill_txt[idx], sizeof(s_pill_txt[idx]), "%s", txt);

    ui_pill_set_text(pill, txt);
    lv_obj_t * lb = lv_obj_get_child(pill, 0);
    if (!lb) return;
    lv_color_t bg, fg;
    if (kind == 0)      { bg = C_WARM_LIGHT;  fg = C_WARM;  }
    else if (kind == 1) { bg = C_SOFT2;       fg = C_T2;    }
    else                { bg = C_GREEN_LIGHT; fg = C_GREEN; }
    lv_obj_set_style_bg_color(pill, bg, 0);
    lv_obj_set_style_text_color(lb, fg, 0);
}

/* ---------------- 密码弹窗 ---------------- */
static void pwd_deleted_cb(lv_event_t * e)
{
    (void)e;
    /* 取消 / 加入 / 点遮罩，三条关闭路径最终都会删掉 sheet（或它的遮罩父对象，
     * sheet 作为子对象一同删除），在这里统一解冻最稳妥，不会漏。 */
    s_pwd_open = false;
    if (s_panel) lv_obj_remove_flag(s_panel, LV_OBJ_FLAG_HIDDEN);
    panel_refresh();          /* 弹窗期间积压的扫描结果 / 状态变化在这里补上 */
}

static void pwd_cancel_cb(lv_event_t * e)
{
    lv_obj_t * sheet = (lv_obj_t *)lv_event_get_user_data(e);
    ui_modal_close(sheet);
}

/* 密码弹窗专用的 SSID 拷贝。open_password_dialog 收到的 ssid 指向
 * ui_net_info() 的静态快照，而 ui_net_poll() 每秒把快照整体覆盖一次 ——
 * 打开密码框到点「加入」之间若完成一次新扫描，原指针的内容可能已被
 * 新 AP 列表顶掉，导致连到错误的 SSID。弹窗同一时刻最多一个，
 * 所以一块静态缓冲就是安全的弹窗生命周期存储。 */
static char s_pwd_ssid[UI_NET_SSID_LEN];

/* 不用 lv_textarea：它每次插入都会整段重写掩码、重算光标并启动 1.5s
 * 的「最后一字明文」动画，脏区是整条输入框（约 700px），再叠上底下的
 * 卡片投影。这里自己存密码，屏幕上只放一个按内容收缩的 label。
 * 掩码最多画 PWD_VIS_MAX 个星号，更长的密码不再改 label，按键只重画键帽。 */
#define PWD_VIS_MAX 20
static char     s_pwd[64];
static int      s_pwd_len;
static bool     s_pwd_shown;
static char     s_pwd_vis[48];
static bool     s_pwd_placeholder;
static lv_obj_t * s_pwd_lb;
static lv_obj_t * s_eye_btn;
static lv_obj_t * s_eye_lb;

static void pwd_render(void)
{
    char buf[PWD_VIS_MAX + 1];
    const char * txt;
    bool placeholder = (s_pwd_len == 0);

    if (placeholder) {
        txt = tr(WIFI_PASSWORD);
    } else if (s_pwd_shown) {
        int n = s_pwd_len;
        const char * src = s_pwd;
        if (n > PWD_VIS_MAX) {
            src += n - PWD_VIS_MAX;
            n = PWD_VIS_MAX;
        }
        memcpy(buf, src, (size_t)n);
        buf[n] = '\0';
        txt = buf;
    } else {
        int n = s_pwd_len > PWD_VIS_MAX ? PWD_VIS_MAX : s_pwd_len;
        memset(buf, '*', (size_t)n);
        buf[n] = '\0';
        txt = buf;
    }

    if (strcmp(s_pwd_vis, txt) != 0) {
        lv_label_set_text(s_pwd_lb, txt);
        snprintf(s_pwd_vis, sizeof(s_pwd_vis), "%s", txt);
    }
    if (placeholder != s_pwd_placeholder) {
        s_pwd_placeholder = placeholder;
        lv_obj_set_style_text_color(s_pwd_lb, placeholder ? C_T3 : C_T1, 0);
    }
}

static void kb_input_cb(const char * value, void * user)
{
    (void)user;
    if (!value || !value[0]) return;
    if (value[0] == '\x01') {
        if (s_pwd_len > 0) s_pwd_len--;
    } else if (s_pwd_len < (int)sizeof(s_pwd) - 1) {
        s_pwd[s_pwd_len++] = value[0];
    }
    s_pwd[s_pwd_len] = '\0';
    pwd_render();
}

static void pwd_join_cb(lv_event_t * e)
{
    lv_obj_t * sheet = (lv_obj_t *)lv_event_get_user_data(e);
    const char * ssid = (const char *)lv_obj_get_user_data(sheet);

    if (s_pwd_len > 0) ui_net_connect(ssid, s_pwd);
    ui_modal_close(sheet);
}

/* 密码明文切换。弹窗同一时刻最多一个，静态保存即可。
 * 按钮文案刻意用纯 ASCII：LV_SYMBOL_EYE_* 是私有字形，本工程中文字库
 * 没有这些码位会渲染成方块；新增中文词条同样要先重跑 gen_fonts_v2.py
 * 补字，没必要为一个开关动字库。"abc"（点我显示明文）/ "***"（点我隐藏）
 * 与键盘的 ASCII 键位视觉语言一致。 */
static void eye_cb(lv_event_t * e)
{
    (void)e;
    s_pwd_shown = !s_pwd_shown;
    lv_label_set_text(s_eye_lb, s_pwd_shown ? "***" : "abc");
    /* 明文态用暖色强调，让「现在看得见密码」有明确的视觉反馈 */
    lv_obj_set_style_bg_color(s_eye_btn, s_pwd_shown ? C_WARM_LIGHT : C_SOFT, 0);
    lv_obj_set_style_text_color(s_eye_lb, s_pwd_shown ? C_WARM : C_T2, 0);
    pwd_render();
}

static void open_password_dialog(const char * ssid)
{
    lv_obj_t * sheet = ui_modal_open(760, 452, false);
    s_pwd_open = true;
    /* 实心遮罩 + 去掉 40px 投影。半透明遮罩会让每个脏区先把底下的画面
     * 画出来再做混合；投影则把脏区向外扩一圈并重算高斯模糊。 */
    lv_obj_t * bd = lv_obj_get_parent(sheet);
    lv_obj_set_style_bg_color(bd, lv_color_hex(0xC9C2B6), 0);
    lv_obj_set_style_bg_opa(bd, LV_OPA_COVER, 0);
    lv_obj_set_style_shadow_width(sheet, 0, 0);
    if (s_panel) lv_obj_add_flag(s_panel, LV_OBJ_FLAG_HIDDEN);

    lv_obj_add_event_cb(sheet, pwd_deleted_cb, LV_EVENT_DELETE, NULL);
    snprintf(s_pwd_ssid, sizeof(s_pwd_ssid), "%s", ssid);
    lv_obj_set_user_data(sheet, s_pwd_ssid);
    s_pwd_len = 0;
    s_pwd[0] = '\0';
    s_pwd_shown = false;
    s_pwd_vis[0] = '\0';
    s_pwd_placeholder = true;
    /* 弹窗内容自上而下排：标题 / 输入框 / 键盘 / 按钮 */
    lv_obj_set_flex_flow(sheet, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_gap(sheet, 10, 0);

    /* 标题 + 副标题 */
    lv_obj_t * head = ui_col(sheet, lv_pct(100), 2);
    lv_obj_set_style_margin_bottom(head, 10, 0);
    ui_label(head, ssid, UI_FONT_20, C_T1, 0);
    ui_label(head, tr(WIFI_ENTER_PWD), UI_FONT_13, C_T2, 0);

    /* 输入框 + 明文切换同一行：输入框 flex_grow 吃掉剩余宽度，按钮固定 72 */
    lv_obj_t * ta_row = ui_row(sheet, lv_pct(100), 10);
    lv_obj_set_style_margin_bottom(ta_row, 10, 0);

    lv_obj_t * field = lv_obj_create(ta_row);
    lv_obj_remove_style_all(field);
    lv_obj_set_height(field, 48);
    lv_obj_set_flex_grow(field, 1);
    lv_obj_set_style_bg_color(field, C_SOFT, 0);
    lv_obj_set_style_bg_opa(field, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(field, 12, 0);
    lv_obj_clear_flag(field, LV_OBJ_FLAG_SCROLLABLE);

    s_pwd_lb = lv_label_create(field);
    lv_obj_set_style_text_font(s_pwd_lb, UI_FONT_16, 0);
    lv_obj_set_style_text_color(s_pwd_lb, C_T3, 0);
    lv_label_set_text(s_pwd_lb, tr(WIFI_PASSWORD));
    snprintf(s_pwd_vis, sizeof(s_pwd_vis), "%s", tr(WIFI_PASSWORD));
    lv_obj_add_flag(s_pwd_lb, LV_OBJ_FLAG_IGNORE_LAYOUT);
    lv_obj_align(s_pwd_lb, LV_ALIGN_LEFT_MID, 14, 0);

    /* 显示 / 隐藏密码 */
    lv_obj_t * eye = lv_button_create(ta_row);
    lv_obj_remove_style_all(eye);
    lv_obj_set_size(eye, 72, 48);
    lv_obj_set_style_radius(eye, 12, 0);
    lv_obj_set_style_bg_color(eye, C_SOFT, 0);
    lv_obj_set_style_bg_opa(eye, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(eye, C_SOFT2, LV_STATE_PRESSED);
    lv_obj_t * eye_lb = lv_label_create(eye);
    lv_label_set_text(eye_lb, "abc");
    lv_obj_set_style_text_font(eye_lb, UI_FONT_16, 0);
    lv_obj_set_style_text_color(eye_lb, C_T2, 0);
    lv_obj_center(eye_lb);

    s_eye_btn = eye;
    s_eye_lb = eye_lb;
    lv_obj_add_event_cb(eye, eye_cb, LV_EVENT_CLICKED, NULL);

    ui_kb_create(sheet, lv_pct(100), kb_input_cb, NULL);

    /* 底部按钮 */
    lv_obj_t * btns = ui_row(sheet, lv_pct(100), 12);
    ui_center_row(btns);
    lv_obj_set_style_margin_top(btns, 12, 0);

    lv_obj_t * cancel = lv_button_create(btns);
    lv_obj_remove_style_all(cancel);
    lv_obj_set_size(cancel, 132, 42);
    lv_obj_set_style_radius(cancel, 21, 0);
    lv_obj_set_style_bg_color(cancel, C_SOFT, 0);
    lv_obj_set_style_bg_opa(cancel, LV_OPA_COVER, 0);
    lv_obj_add_event_cb(cancel, pwd_cancel_cb, LV_EVENT_CLICKED, sheet);
    lv_obj_t * clb = lv_label_create(cancel);
    lv_label_set_text(clb, tr(WIFI_CANCEL));
    lv_obj_set_style_text_font(clb, UI_FONT_16, 0);
    lv_obj_set_style_text_color(clb, C_T2, 0);
    lv_obj_center(clb);

    lv_obj_t * join = lv_button_create(btns);
    lv_obj_remove_style_all(join);
    lv_obj_set_size(join, 132, 42);
    lv_obj_set_style_radius(join, 21, 0);
    lv_obj_set_style_bg_color(join, C_WARM, 0);
    lv_obj_set_style_bg_opa(join, LV_OPA_COVER, 0);
    lv_obj_add_event_cb(join, pwd_join_cb, LV_EVENT_CLICKED, sheet);
    lv_obj_t * jlb = lv_label_create(join);
    lv_label_set_text(jlb, tr(WIFI_JOIN));
    lv_obj_set_style_text_font(jlb, UI_FONT_16, 0);
    lv_obj_set_style_text_color(jlb, lv_color_white(), 0);
    lv_obj_center(jlb);
}

/* ---------------- AP 列表 ---------------- */
static void ap_clicked(lv_event_t * e)
{
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    const ui_net_info_t * n = ui_net_info();
    if (idx < 0 || idx >= n->ap_count) return;

    const char * ssid = n->ap[idx].ssid;
    if (n->state == UI_NET_CONNECTED && strcmp(n->ssid, ssid) == 0) return;

    if (!n->ap[idx].secure) {
        ui_net_connect(ssid, "");
        return;
    }
    open_password_dialog(ssid);
}

static void rebuild_list(void)
{
    const ui_net_info_t * n = ui_net_info();
    lv_obj_clean(s_list);

    if (n->scanning && n->ap_count == 0) {
        lv_obj_t * lb = ui_label(s_list, tr(WIFI_SCANNING), UI_FONT_13, C_T2, 0);
        lv_obj_set_style_margin_top(lb, 40, 0);
        return;
    }
    if (n->ap_count == 0) {
        lv_obj_t * lb = ui_label(s_list, tr(WIFI_NO_AP), UI_FONT_13, C_T2,
                                 lv_pct(100));
        lv_obj_set_style_text_align(lb, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_margin_top(lb, 40, 0);
        return;
    }

    for (int i = 0; i < n->ap_count; i++) {
        const ui_net_ap_t * a = &n->ap[i];
        bool active = (n->state == UI_NET_CONNECTED && strcmp(n->ssid, a->ssid) == 0);

        lv_obj_t * row = lv_button_create(s_list);
        lv_obj_remove_style_all(row);
        lv_obj_set_size(row, lv_pct(100), 58);
        lv_obj_set_style_radius(row, 14, 0);
        lv_obj_set_style_bg_color(row, active ? C_WARM_LIGHT : C_SOFT, 0);
        lv_obj_set_style_bg_opa(row, LV_OPA_COVER, 0);
        lv_obj_set_style_pad_hor(row, 14, 0);
        lv_obj_set_style_border_width(row, active ? 2 : 0, 0);
        lv_obj_set_style_border_color(row, C_WARM, 0);
        lv_obj_set_style_border_opa(row, LV_OPA_COVER, 0);
        lv_obj_add_event_cb(row, ap_clicked, LV_EVENT_CLICKED,
                            (void *)(intptr_t)i);

        lv_obj_t * txt = ui_col(row, 372, 3);
        lv_obj_align(txt, LV_ALIGN_LEFT_MID, 0, 0);
        ui_label_line(txt, a->ssid, UI_FONT_16, C_T1, 360);

        char sig[32], sub[72];
        lv_snprintf(sig, sizeof(sig), tr(WIFI_SIGNAL), a->rssi);
        if (a->secure) {
            lv_snprintf(sub, sizeof(sub), "%s · %s",
                        a->saved ? tr(WIFI_SAVED) : tr(WIFI_SECURE), sig);
        } else {
            lv_snprintf(sub, sizeof(sub), "%s · %s", tr(WIFI_OPEN), sig);
        }
        ui_label_line(txt, sub, UI_FONT_13, C_T2, 360);

        lv_obj_t * bars = lv_obj_create(row);
        lv_obj_remove_style_all(bars);
        lv_obj_set_size(bars, 28, 20);
        lv_obj_align(bars, LV_ALIGN_RIGHT_MID, -28, 0);
        sig_bars(bars, a->rssi);

        lv_obj_t * chev = lv_image_create(row);
        lv_image_set_src(chev, &chev_grey);
        lv_obj_align(chev, LV_ALIGN_RIGHT_MID, -2, 0);
    }
}

/* ---------------- 时区 ---------------- */
static void tz_clicked(lv_event_t * e)
{
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    ui_net_set_tz(idx);
    ui_state_notify();
}

/* ---------------- 刷新 ---------------- */
static void refresh_clock(void)
{
    char clk[8], day[32];
    struct tm tm;
    if (ui_net_local_time(&tm)) {
        lv_snprintf(clk, sizeof(clk), "%02d:%02d", tm.tm_hour, tm.tm_min);
        lv_snprintf(day, sizeof(day), "%s %d/%d", ui_weekday_name(tm.tm_wday),
                    tm.tm_mon + 1, tm.tm_mday);
    } else {
        lv_snprintf(clk, sizeof(clk), "--:--");
        lv_snprintf(day, sizeof(day), "%s", tr(TIME_UNSYNCED));
    }
    if (!s_clock_inited || strcmp(clk, s_last_clk) != 0) {
        lv_label_set_text(s_clock, clk);
        lv_snprintf(s_last_clk, sizeof(s_last_clk), "%s", clk);
    }
    if (!s_clock_inited || strcmp(day, s_last_date) != 0) {
        lv_label_set_text(s_date, day);
        lv_snprintf(s_last_date, sizeof(s_last_date), "%s", day);
    }
    s_clock_inited = true;
}

static void panel_refresh(void)
{
    if (!s_panel) return;
    const ui_net_info_t * n = ui_net_info();

    /* 状态胶囊 */
    if (n->state == UI_NET_CONNECTED) {
        set_pill(s_state_pill, tr(NET_CONNECTED), 2);
    } else if (n->state == UI_NET_CONNECTING) {
        set_pill(s_state_pill, tr(NET_CONNECTING), 0);
    } else if (n->state == UI_NET_FAILED) {
        const char * msg = (n->err == UI_NET_ERR_PWD)   ? tr(WIFI_ERR_PWD) :
                           (n->err == UI_NET_ERR_NOAP)  ? tr(WIFI_ERR_NOAP) :
                           (n->err == UI_NET_ERR_TIMEOUT) ? tr(WIFI_ERR_TIMEOUT) :
                                                           tr(WIFI_ERR_FAIL);
        set_pill(s_state_pill, msg, 0);
    } else {
        set_pill(s_state_pill, ui_net_status_text(), 1);
    }

    /* 「断开 / 忘记」只在已连接时出现，避免列表头上长期挂两个无效按钮 */
    int linked = (n->state == UI_NET_CONNECTED) ? 1 : 0;
    if (linked != s_linked_drawn) {
        if (s_disc_chip)   lv_obj_set_flag(s_disc_chip,   LV_OBJ_FLAG_HIDDEN, !linked);
        if (s_forget_chip) lv_obj_set_flag(s_forget_chip, LV_OBJ_FLAG_HIDDEN, !linked);
        s_linked_drawn = linked;
    }

    set_pill(s_sync_pill, n->time_synced ? tr(TIME_SYNCED) : tr(TIME_UNSYNCED),
             n->time_synced ? 2 : 1);

    const char * scan_txt = n->scanning ? tr(WIFI_SCANNING) : tr(WIFI_SCAN);
    if (strcmp(s_scan_txt, scan_txt) != 0) {
        lv_label_set_text(s_scan_lb, scan_txt);
        lv_snprintf(s_scan_txt, sizeof(s_scan_txt), "%s", scan_txt);
    }

    refresh_clock();

    if (s_tz_drawn != n->tz) {
        for (int i = 0; i < UI_TZ_COUNT; i++) {
            ui_chip_set_active(s_tz_chip[i], i == n->tz);
        }
        s_tz_drawn = n->tz;
    }

    /* 列表只在结果/状态变化时重建，避免每秒闪一次 */
    if (n->gen != s_gen || n->state != s_last_state) {
        s_gen = n->gen;
        s_last_state = n->state;
        rebuild_list();
    }
}

static void panel_tick(lv_timer_t * t)
{
    (void)t;
    if (!s_panel) return;
    ui_net_poll();            /* 只同步快照，不碰 LVGL */
    if (s_pwd_open) return;   /* 输入中：冻结面板重绘，关掉弹窗时补刷 */
    panel_refresh();
}

static void scan_cb(lv_event_t * e)
{
    (void)e;
    ui_net_scan();
    panel_refresh();
}

static void sync_cb(lv_event_t * e)
{
    (void)e;
    ui_net_sync_time();
}

static void disc_cb(lv_event_t * e)
{
    (void)e;
    ui_net_disconnect();       /* 主动断开，但保留已存密码 */
    panel_refresh();
}

static void forget_cb(lv_event_t * e)
{
    (void)e;
    ui_net_forget();           /* 断开 + 清 NVS 凭据，下次不再自动抢连 */
    panel_refresh();
}

static void panel_deleted_cb(lv_event_t * e)
{
    (void)e;
    s_panel = NULL;
    s_gen = -1;
    s_last_state = -1;
}

static void close_cb(lv_event_t * e)
{
    (void)e;
    if (s_panel) ui_modal_close(s_panel);
}

/* ---------------- 构建 ---------------- */
void ui_wifi_panel_open(void)
{
    if (s_panel) return;

    lv_obj_t * sheet = ui_modal_open(UI_SCR_W, UI_SCR_H, true);
    s_panel = sheet;
    lv_obj_add_event_cb(sheet, panel_deleted_cb, LV_EVENT_DELETE, NULL);

    /* ---------- 顶部标题栏 ---------- */
    lv_obj_t * hd = ui_row(sheet, UI_SCR_W - 48, 16);
    lv_obj_set_pos(hd, 24, 14);
    lv_obj_set_height(hd, 54);
    ui_between(hd);

    lv_obj_t * lg = ui_row(hd, LV_SIZE_CONTENT, 14);

    lv_obj_t * back = lv_button_create(lg);
    lv_obj_remove_style_all(back);
    lv_obj_set_size(back, 44, 44);
    lv_obj_set_style_radius(back, 15, 0);
    lv_obj_set_style_bg_color(back, C_CARD, 0);
    lv_obj_set_style_bg_opa(back, LV_OPA_COVER, 0);
    lv_obj_set_style_shadow_width(back, 18, 0);
    lv_obj_set_style_shadow_color(back, C_SHADOW, 0);
    lv_obj_set_style_shadow_opa(back, LV_OPA_20, 0);
    lv_obj_add_event_cb(back, close_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t * blb = lv_label_create(back);
    lv_label_set_text(blb, "<");
    lv_obj_set_style_text_font(blb, UI_FONT_20, 0);
    lv_obj_set_style_text_color(blb, C_T1, 0);
    lv_obj_center(blb);

    lv_obj_t * tcol = ui_col(lg, LV_SIZE_CONTENT, 2);
    ui_label(tcol, tr(WIFI_TITLE), UI_FONT_20, C_T1, 0);
    ui_label(tcol, tr(WIFI_PANEL_SUB), UI_FONT_13, C_T2, 0);

    s_state_pill = ui_pill(hd, tr(NET_NOT_CONN), 1);

    /* ---------- 左：可用网络 ---------- */
    lv_obj_t * card = ui_card(sheet, 24, 82, 600, 494);

    lv_obj_t * head = ui_row(card, lv_pct(100), 10);
    ui_between(head);
    lv_obj_set_style_margin_bottom(head, 10, 0);
    ui_label(head, tr(WIFI_AVAIL), UI_FONT_16, C_T1, 0);

    lv_obj_t * right = ui_row(head, LV_SIZE_CONTENT, 10);
    s_forget_chip = ui_chip(right, tr(WIFI_FORGET), 96, false);
    lv_obj_add_event_cb(s_forget_chip, forget_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_add_flag(s_forget_chip, LV_OBJ_FLAG_HIDDEN);
    s_disc_chip = ui_chip(right, tr(WIFI_DISCONNECT), 92, false);
    lv_obj_add_event_cb(s_disc_chip, disc_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_add_flag(s_disc_chip, LV_OBJ_FLAG_HIDDEN);
    lv_obj_t * scan = ui_chip(right, tr(WIFI_SCAN), 92, false);
    lv_obj_add_event_cb(scan, scan_cb, LV_EVENT_CLICKED, NULL);
    s_scan_lb = lv_obj_get_child(scan, 0);

    s_list = lv_obj_create(card);
    lv_obj_remove_style_all(s_list);
    lv_obj_set_width(s_list, lv_pct(100));
    lv_obj_set_flex_grow(s_list, 1);
    lv_obj_set_style_pad_all(s_list, 0, 0);
    lv_obj_set_style_pad_gap(s_list, 8, 0);
    lv_obj_set_flex_flow(s_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_add_flag(s_list, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(s_list, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(s_list, LV_SCROLLBAR_MODE_ACTIVE);

    /* ---------- 右：时区与时间 ---------- */
    lv_obj_t * time_card = ui_card(sheet, 640, 82, 360, 494);

    lv_obj_t * thead = ui_row(time_card, lv_pct(100), 10);
    ui_between(thead);
    lv_obj_set_style_margin_bottom(thead, 8, 0);
    ui_label(thead, tr(TIME_ZONE_TITLE), UI_FONT_16, C_T1, 0);
    s_sync_pill = ui_pill(thead, tr(TIME_UNSYNCED), 1);

    s_clock = ui_label(time_card, "18:06", UI_FONT_NUM_36, C_T1, lv_pct(100));
    lv_obj_set_style_text_align(s_clock, LV_TEXT_ALIGN_CENTER, 0);

    s_date = ui_label(time_card, "", UI_FONT_13, C_T2, lv_pct(100));
    lv_obj_set_style_text_align(s_date, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_margin_bottom(s_date, 4, 0);

    ui_divider(time_card);

    lv_obj_t * tzlb = ui_label(time_card, tr(TIME_TZ), UI_FONT_13, C_T2, 0);
    lv_obj_set_style_margin_top(tzlb, 6, 0);
    lv_obj_set_style_margin_bottom(tzlb, 4, 0);

    for (int r = 0; r < 4; r++) {
        lv_obj_t * line = ui_row(time_card, lv_pct(100), 8);
        if (r) lv_obj_set_style_margin_top(line, 4, 0);
        for (int c = 0; c < 2; c++) {
            int idx = r * 2 + c;
            if (idx >= UI_TZ_COUNT) {
                lv_obj_t * sp = lv_obj_create(line);
                lv_obj_remove_style_all(sp);
                lv_obj_set_size(sp, 158, 32);
                continue;
            }
            s_tz_chip[idx] = ui_chip(line, ui_tz_name(idx), 158, false);
            lv_obj_add_event_cb(s_tz_chip[idx], tz_clicked, LV_EVENT_CLICKED,
                                (void *)(intptr_t)idx);
        }
    }

    ui_spacer(time_card);

    lv_obj_t * foot = ui_row(time_card, lv_pct(100), 10);
    ui_between(foot);
    ui_label(foot, tr(TIME_DST), UI_FONT_13, C_T3, 0);
    lv_obj_t * syncb = ui_chip(foot, tr(TIME_SYNC_NOW), 108, false);
    lv_obj_add_event_cb(syncb, sync_cb, LV_EVENT_CLICKED, NULL);

    /* 首次进来自动扫一次，列表立即可用 */
    if (ui_net_info()->ap_count == 0) ui_net_scan();

    /* 面板重开，label 都是新对象，缓存必须作废 */
    s_pill_kind[0] = s_pill_kind[1] = -1;
    s_pill_txt[0][0] = s_pill_txt[1][0] = '\0';
    s_clock_inited = false;
    s_scan_txt[0] = '\0';
    s_tz_drawn = -1;
    s_linked_drawn = -1;

    static lv_timer_t * tick;
    if (!tick) tick = lv_timer_create(panel_tick, 1000, NULL);

    panel_refresh();
}
