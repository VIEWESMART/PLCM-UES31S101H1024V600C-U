/**
 * @file page_home.c
 * @brief 01 首页 — 恒温器 / 音乐 / 灯光 / 今天温度 / 场景
 *
 * 所有控件都接到了共享状态 ui_state，任意操作都会在页面内即时呈现，
 * 并且与灯光页 / 场景页双向同步。
 */
#include "page_home.h"
#include "ui_app.h"
#include "ui_statusbar.h"
#include "ui_common.h"
#include "ui_state.h"
#include "ui_i18n.h"
#include "ui_music.h"
#include "ui_images.h"
#include "ui_icons.h"
#include "ui_rgb.h"

/* 容器统一下间距 */
static void ui_margin_bottom(lv_obj_t * obj, lv_coord_t v)
{
    lv_obj_set_style_margin_bottom(obj, v, 0);
}

/* ==================== 恒温器 ==================== */
static const char * mode_txt(int i)
{
    return tr(i == 0 ? MODE_COOL : i == 1 ? MODE_HEAT : MODE_FAN);
}

static const char * mode_pill(int i)
{
    return tr(i == 0 ? ST_COOLING : i == 1 ? ST_HEATING : ST_FANNING);
}

static lv_obj_t * s_arc;
static lv_obj_t * s_target_label;
static lv_obj_t * s_mid_label;
static lv_obj_t * s_mode_pill;
static lv_obj_t * s_mode_btn[3];
static lv_obj_t * s_mode_lb[3];
static lv_obj_t * s_mode_ic[3];

static void refresh_thermostat(void)
{
    ui_state_t * st = ui_state();

    if (lv_arc_get_value(s_arc) != st->target_temp) {
        lv_arc_set_value(s_arc, st->target_temp);
    }
    lv_label_set_text_fmt(s_target_label, "%d.%d°C",
                          st->target_temp / 10, (st->target_temp % 10) / 5 * 5);
    lv_label_set_text_fmt(s_mid_label, tr(HOME_TARGET),
                          st->target_temp / 10, (st->target_temp % 10) / 5 * 5);
    ui_pill_set_text(s_mode_pill, mode_pill(st->hvac_mode));

    for (int i = 0; i < 3; i++) {
        bool sel = (i == st->hvac_mode);
        lv_obj_set_style_bg_color(s_mode_btn[i], sel ? C_WARM : C_SOFT, 0);
        lv_obj_set_style_bg_opa(s_mode_btn[i], LV_OPA_COVER, 0);
        lv_obj_set_style_text_color(s_mode_lb[i], sel ? lv_color_white() : C_T1, 0);
        /* 图标统一重新着色：选中白色、未选中深棕（资源自带色不再参与） */
        ui_img_colorize(s_mode_ic[i], sel ? lv_color_white() : C_T1, LV_OPA_COVER);
    }
}

static void temp_step(int delta)
{
    ui_state_t * st = ui_state();
    st->target_temp += delta * 5;                       /* ±0.5°C */
    if (st->target_temp < 160) st->target_temp = 160;
    if (st->target_temp > 320) st->target_temp = 320;
    ui_state_notify();
}

static void minus_cb(lv_event_t * e) { (void)e; temp_step(-1); }
static void plus_cb (lv_event_t * e) { (void)e; temp_step(+1); }

static void mode_click_cb(lv_event_t * e)
{
    ui_state()->hvac_mode = (int)(intptr_t)lv_event_get_user_data(e);
    ui_state_notify();
}

static void build_thermostat(lv_obj_t * scr)
{
    lv_obj_t * card = ui_card(scr, 114, 72, 316, 504);   /* 内容区 280x468 */

    s_mode_pill = ui_head_pill(ui_card_head(card, tr(HOME_THERMO),
                                            tr(ST_COOLING), 0));

    /* 顶部照片条 */
    lv_obj_t * banner = ui_photo_text(card, &img_banner_home, 280, 60, 16,
                                      tr(HOME_BANNER), true);
    ui_margin_bottom(banner, 12);

    /* ---------- 环形温控 ---------- */
    lv_obj_t * dial = lv_obj_create(card);
    lv_obj_remove_style_all(dial);
    lv_obj_set_size(dial, 280, 196);
    lv_obj_set_style_pad_all(dial, 0, 0);
    lv_obj_clear_flag(dial, LV_OBJ_FLAG_SCROLLABLE);
    ui_margin_bottom(dial, 4);

    s_arc = lv_arc_create(dial);
    lv_obj_remove_style(s_arc, NULL, LV_PART_KNOB);
    lv_obj_set_size(s_arc, 196, 196);
    lv_obj_align(s_arc, LV_ALIGN_TOP_MID, 0, 0);
    lv_arc_set_rotation(s_arc, 135);
    lv_arc_set_bg_angles(s_arc, 0, 270);
    lv_arc_set_mode(s_arc, LV_ARC_MODE_NORMAL);
    lv_arc_set_range(s_arc, 160, 320);
    lv_arc_set_value(s_arc, ui_state()->target_temp);
    lv_obj_set_style_arc_color(s_arc, C_SOFT2, LV_PART_MAIN);
    lv_obj_set_style_arc_width(s_arc, 14, LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(s_arc, true, LV_PART_MAIN);
    lv_obj_set_style_arc_color(s_arc, C_WARM, LV_PART_INDICATOR);
    lv_obj_set_style_arc_width(s_arc, 14, LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(s_arc, true, LV_PART_INDICATOR);
    lv_obj_clear_flag(s_arc, LV_OBJ_FLAG_CLICKABLE);

    /* 大数字 + 单位 */
    lv_obj_t * num = ui_row(dial, LV_SIZE_CONTENT, 2);
    lv_obj_align(num, LV_ALIGN_TOP_MID, -12, 54);
    ui_label(num, "24.5", FONT_NUM_L, C_T1, 0);
    ui_label(num, "°C", UI_FONT_13, C_T2, 0);

    /* 弧心说明文字 */
    lv_obj_t * mid = ui_col(dial, 200, 6);
    lv_obj_set_flex_align(mid, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_align(mid, LV_ALIGN_TOP_MID, 0, 112);
    ui_label(mid, tr(HOME_NOW_TEMP), UI_FONT_13, C_T2, 0);
    s_mid_label = ui_label(mid, "", UI_FONT_13, C_WARM, 0);

    /* 量程标签贴在弧两端 */
    lv_obj_t * lo = ui_label(dial, "16°C", UI_FONT_13, C_T3, 0);
    lv_obj_align(lo, LV_ALIGN_BOTTOM_LEFT, 6, 0);
    lv_obj_t * hi = ui_label(dial, "32°C", UI_FONT_13, C_T3, 0);
    lv_obj_align(hi, LV_ALIGN_BOTTOM_RIGHT, -6, 0);

    /* ---------- 目标温度 +/- ---------- */
    lv_obj_t * ctrl = ui_row(card, lv_pct(100), 12);
    ui_between(ctrl);
    ui_margin_bottom(ctrl, 12);
    ui_round_btn(ctrl, &minus_d, minus_cb, NULL);

    lv_obj_t * tcol = ui_col(ctrl, LV_SIZE_CONTENT, 2);
    lv_obj_set_flex_align(tcol, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    s_target_label = ui_label(tcol, "", UI_FONT_20, C_T1, 0);
    ui_label(tcol, tr(HOME_TARGET_LB), UI_FONT_13, C_T2, 0);

    ui_round_btn(ctrl, &plus_d, plus_cb, NULL);

    /* ---------- 模式按钮（3x84 + 2x8 = 268 <= 内容区 280，避免溢出） ---------- */
    lv_obj_t * mods = ui_row(card, lv_pct(100), 8);
    ui_between(mods);
    ui_margin_bottom(mods, 12);
    for (int i = 0; i < 3; i++) {
        lv_obj_t * b = lv_button_create(mods);
        lv_obj_remove_style_all(b);
        lv_obj_set_size(b, 84, 42);
        lv_obj_set_style_radius(b, 21, 0);
        lv_obj_set_style_pad_all(b, 0, 0);

        const lv_image_dsc_t * ic = (i == 0) ? &snow_w : (i == 1) ? &fire_d : &fan_d;
        s_mode_ic[i] = lv_image_create(b);
        lv_image_set_src(s_mode_ic[i], ic);
        lv_obj_align(s_mode_ic[i], LV_ALIGN_LEFT_MID, 12, 0);

        s_mode_lb[i] = lv_label_create(b);
        lv_label_set_text(s_mode_lb[i], mode_txt(i));
        lv_obj_set_style_text_font(s_mode_lb[i], UI_FONT_13, 0);
        lv_obj_align(s_mode_lb[i], LV_ALIGN_CENTER, 8, 0);

        lv_obj_add_event_cb(b, mode_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        s_mode_btn[i] = b;
    }

    /* ---------- 底部环境指标 ---------- */
    lv_obj_t * met = ui_row(card, lv_pct(100), 0);
    ui_between(met);
    lv_label_set_text_fmt(ui_label(met, "", UI_FONT_13, C_T2, 0),
                          tr(HOME_HUMIDITY), 52);
    ui_label(met, "CO2 620", UI_FONT_13, C_T2, 0);
    ui_label(met, "PM2.5 12", UI_FONT_13, C_T2, 0);
}

/* ==================== 音乐（SD 卡 MP3） ==================== */
/* 真机上播放的是 SD 卡里的 mp3：播放/暂停、上一首/下一首都直接下发给
 * sd_player 后台任务；界面每 200ms 从 ui_music 取一次快照刷新。
 * 进度条只做展示——esp_audio_simple_player 没有 seek 接口。 */

static lv_obj_t * s_music_pill;
static lv_obj_t * s_title_lb;
static lv_obj_t * s_artist_lb;
static lv_obj_t * s_src_lb;
static lv_obj_t * s_progress_sl;
static lv_obj_t * s_elapsed_lb;
static lv_obj_t * s_total_lb;
static lv_obj_t * s_play_icon;

static void fmt_time(char * buf, int sec)
{
    if (sec < 0) sec = 0;
    lv_snprintf(buf, 8, "%d:%02d", sec / 60, sec % 60);
}

static void refresh_music(void)
{
    ui_music_info_t m;
    char buf[24];

    ui_music_get(&m);

    /* 先按「为什么不能播」给出确切原因，再按可播时的播放状态显示。
     * 之前所有失败都显示「未检测到 SD 卡」，卡插着也看不出来问题在哪。 */
    if (m.reason == UI_MUSIC_NO_SD) {
        ui_pill_set_text(s_music_pill, tr(MUSIC_NO_SD));
        lv_label_set_text(s_title_lb,  tr(MUSIC_INSERT));
        lv_label_set_text(s_artist_lb, "-");
    }
    else if (m.reason == UI_MUSIC_NO_FILE) {
        ui_pill_set_text(s_music_pill, tr(MUSIC_NO_MP3));
        lv_label_set_text(s_title_lb,  tr(MUSIC_NO_MUSIC));
        lv_label_set_text(s_artist_lb, "-");
    }
    else if (m.reason == UI_MUSIC_INIT_FAIL || m.reason == UI_MUSIC_PLAY_FAIL) {
        ui_pill_set_text(s_music_pill, tr(MUSIC_FAIL));
        lv_label_set_text(s_title_lb,  tr(m.reason == UI_MUSIC_INIT_FAIL
                                          ? MUSIC_INIT_FAIL : MUSIC_PLAY_FAIL));
        lv_label_set_text(s_artist_lb, "-");
    }
    else {
        if (m.playing)      ui_pill_set_text(s_music_pill, tr(ST_PLAYING));
        else if (m.paused)  ui_pill_set_text(s_music_pill, tr(ST_PAUSED));
        else                ui_pill_set_text(s_music_pill, tr(MUSIC_READY));

        lv_label_set_text(s_title_lb, m.title[0] ? m.title : "-");
        lv_snprintf(buf, sizeof(buf), tr(MUSIC_POS), m.index + 1, m.count);
        lv_label_set_text(s_artist_lb, buf);
    }
    lv_label_set_text(s_src_lb, (m.mounted && m.count > 0) ? tr(MUSIC_SRC_SD)
                                                          : tr(HOME_SPEAKER));

    /* 进度用毫秒算（elapsed_ms 是音频时钟，duration_ms 来自 MP3 帧头），
     * 滑块值域 0-1000 千分比，200ms 刷新一次即可平滑推进。 */
    int prog_permil = 0;
    if (m.duration_ms > 0) {
        prog_permil = (int)((uint64_t)m.elapsed_ms * 1000ull / m.duration_ms);
        if (prog_permil > 1000) prog_permil = 1000;
    }
    if (lv_slider_get_value(s_progress_sl) != prog_permil) {
        lv_slider_set_value(s_progress_sl, prog_permil, LV_ANIM_OFF);
    }

    fmt_time(buf, m.elapsed_ms / 1000);
    lv_label_set_text(s_elapsed_lb, buf);
    if (m.duration_ms > 0) {
        fmt_time(buf, m.duration_ms / 1000);
        lv_label_set_text(s_total_lb, buf);
    } else {
        lv_label_set_text(s_total_lb, "--:--");
    }

    lv_image_set_src(s_play_icon, m.playing ? &pause_white : &play_white);
}

static void play_cb(lv_event_t * e)
{
    (void)e;
    ui_music_toggle();
    ui_state_notify();      /* 立刻刷新一次，不必等 200ms 轮询 */
}

static void prev_cb(lv_event_t * e)
{
    (void)e;
    ui_music_prev();
    ui_state_notify();
}

static void next_cb(lv_event_t * e)
{
    (void)e;
    ui_music_next();
    ui_state_notify();
}

static void build_music(lv_obj_t * scr)
{
    lv_obj_t * card = ui_card(scr, 444, 72, 280, 272);    /* 内容区 244x236 */

    s_music_pill = ui_head_pill(ui_card_head(card, tr(HOME_MUSIC),
                                             tr(ST_PLAYING), 0));

    lv_obj_t * now = ui_row(card, lv_pct(100), 12);
    ui_margin_bottom(now, 10);
    ui_photo(now, &img_cover_music, 88, 88, 20);

    lv_obj_t * meta = ui_col(now, 144, 6);
    /* 曲名来自 SD 卡文件名，可能很长 -> 单行省略号 */
    s_title_lb  = ui_label_line(meta, "", UI_FONT_16, C_T1, 144);
    s_artist_lb = ui_label_line(meta, "", UI_FONT_13, C_T2, 144);

    /* 音源 pill（橙底 + cast 图标）：SD 卡音乐 / 客厅音响 */
    lv_obj_t * srctype = ui_row(meta, LV_SIZE_CONTENT, 6);
    lv_obj_set_style_pad_hor(srctype, 8, 0);
    lv_obj_set_height(srctype, 22);
    lv_obj_set_style_radius(srctype, 8, 0);
    lv_obj_set_style_bg_color(srctype, C_WARM_LIGHT, 0);
    lv_obj_set_style_bg_opa(srctype, LV_OPA_COVER, 0);
    ui_icon_sz(srctype, &cast_orange, 14);
    s_src_lb = ui_label(srctype, tr(HOME_SPEAKER), UI_FONT_13, C_WARM, 0);

    ui_spacer(card);

    /* 进度条：只展示（解码器不支持 seek，所以不接收拖动）
     * 值域拉到 0-1000（千分比）：否则 4 分钟的曲子只有 100 档，
     * 每档 2.4 秒，进度条会一格一格地跳。 */
    s_progress_sl = ui_slider(card, 0, lv_pct(100), NULL, NULL);
    lv_slider_set_range(s_progress_sl, 0, 1000);
    lv_obj_remove_flag(s_progress_sl, LV_OBJ_FLAG_CLICKABLE);
    ui_margin_bottom(s_progress_sl, 4);

    lv_obj_t * times = ui_row(card, lv_pct(100), 0);
    ui_between(times);
    ui_margin_bottom(times, 8);
    s_elapsed_lb = ui_label(times, "0:00", UI_FONT_13, C_T3, 0);
    s_total_lb   = ui_label(times, "--:--", UI_FONT_13, C_T3, 0);

    /* 播放控制 */
    lv_obj_t * ops = ui_row(card, lv_pct(100), 24);
    ui_center_row(ops);

    lv_obj_t * prev = lv_image_create(ops);
    lv_image_set_src(prev, &prev_white);
    ui_img_colorize(prev, C_T2, LV_OPA_COVER);   /* 白图标在浅底上看不清 */
    lv_obj_add_flag(prev, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(prev, prev_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t * play = lv_button_create(ops);
    lv_obj_remove_style_all(play);
    lv_obj_set_size(play, 52, 52);
    lv_obj_set_style_radius(play, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(play, C_WARM, 0);
    lv_obj_set_style_bg_opa(play, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(play, 0, 0);
    lv_obj_set_style_shadow_width(play, 20, 0);
    lv_obj_set_style_shadow_color(play, C_WARM, 0);
    lv_obj_set_style_shadow_opa(play, LV_OPA_50, 0);
    lv_obj_set_style_shadow_offset_y(play, 6, 0);
    s_play_icon = lv_image_create(play);
    lv_image_set_src(s_play_icon, &play_white);
    lv_obj_center(s_play_icon);
    lv_obj_add_event_cb(play, play_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t * next = lv_image_create(ops);
    lv_image_set_src(next, &next_white);
    ui_img_colorize(next, C_T2, LV_OPA_COVER);
    lv_obj_add_flag(next, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(next, next_cb, LV_EVENT_CLICKED, NULL);
}

/* ==================== 灯光 ==================== */
typedef struct {
    lv_obj_t * row;
    lv_obj_t * sub;
    lv_obj_t * sw;
    lv_obj_t * badge;      /* 图标底：用该灯当前颜色做浅色底 */
} light_row_t;

static light_row_t s_rows[UI_LIGHT_COUNT];
static lv_obj_t  * s_light_pill;

static const lv_image_dsc_t * LIGHT_ICON[UI_LIGHT_COUNT] = {&bulb_d, &bulb_d, &bulb_d};

static void light_sw_cb(lv_event_t * e)
{
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    ui_state()->light_on[idx] = lv_obj_has_state(lv_event_get_target_obj(e),
                                                 LV_STATE_CHECKED);
    ui_state_notify();
}

static void light_row_cb(lv_event_t * e)
{
    if (!ui_click_self(e)) return;         /* 点到里面的开关时由开关自己处理 */
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    ui_state()->light_on[idx] = !ui_state()->light_on[idx];
    ui_state_notify();
}

static void refresh_lights(void)
{
    ui_state_t * st = ui_state();
    int on_cnt = 0;

    for (int i = 0; i < UI_LIGHT_COUNT; i++) {
        char buf[24];
        if (st->light_on[i]) {
            lv_snprintf(buf, sizeof(buf), tr(LIGHT_BRIGHT), st->light_br[i]);
            on_cnt++;
        }
        else {
            lv_snprintf(buf, sizeof(buf), "%s", tr(ST_OFF));
        }
        lv_label_set_text(s_rows[i].sub, buf);
        if (st->light_on[i]) lv_obj_add_state(s_rows[i].sw, LV_STATE_CHECKED);
        else                 lv_obj_clear_state(s_rows[i].sw, LV_STATE_CHECKED);

        /* 图标底染成该灯的颜色，一眼看出每盏灯的色温 */
        if (s_rows[i].badge) {
            lv_obj_set_style_bg_color(s_rows[i].badge,
                st->light_on[i] ? lv_color_hex(ui_rgb_room_color(i)) : C_SOFT, 0);
            lv_obj_set_style_bg_opa(s_rows[i].badge,
                st->light_on[i] ? LV_OPA_30 : LV_OPA_COVER, 0);
        }
    }
    char cnt[16];
    lv_snprintf(cnt, sizeof(cnt), tr(ST_ON_N), on_cnt, UI_LIGHT_COUNT);
    ui_pill_set_text(s_light_pill, cnt);
}

static void build_lights(lv_obj_t * scr)
{
    static const ui_str_t NAMES[UI_LIGHT_COUNT] = {LIGHT_MAIN, LIGHT_DINING, LIGHT_BED};

    lv_obj_t * card = ui_card(scr, 738, 72, 260, 272);    /* 内容区 224x236 */
    char cnt0[16];    /* pill 初值不能为空，否则会被 ui_card_head 隐藏 */
    lv_snprintf(cnt0, sizeof(cnt0), tr(ST_ON_N), 2, UI_LIGHT_COUNT);
    s_light_pill = ui_head_pill(ui_card_head(card, tr(T_LIGHT), cnt0, 0));

    for (int i = 0; i < UI_LIGHT_COUNT; i++) {
        lv_obj_t * row = ui_row(card, lv_pct(100), 12);
        lv_obj_set_height(row, 52);
        lv_obj_add_event_cb(row, light_row_cb, LV_EVENT_CLICKED,
                            (void *)(intptr_t)i);

        s_rows[i].badge = ui_icon_badge(row, LIGHT_ICON[i], 36);

        lv_obj_t * meta = ui_col(row, LV_SIZE_CONTENT, 2);
        lv_obj_set_width(meta, 120);
        ui_label(meta, tr(NAMES[i]), UI_FONT_13, C_T1, 0);
        s_rows[i].sub = ui_label(meta, "", UI_FONT_13, C_T2, 0);

        s_rows[i].sw = ui_switch(row, false, light_sw_cb, (void *)(intptr_t)i);
        s_rows[i].row = row;

        if (i < UI_LIGHT_COUNT - 1) ui_divider(card);
    }
}

/* ==================== 今天温度图表 ==================== */
static void build_chart(lv_obj_t * scr)
{
    lv_obj_t * card = ui_card(scr, 444, 358, 280, 218);   /* 内容区 244x182 */

    ui_card_head(card, tr(HOME_CHART), tr(HOME_CHART_MAX), 1);

    static const lv_coord_t TEMPS[24] = {
        19, 19, 18, 18, 18, 18, 19, 20, 22, 24, 26, 27,
        28, 28, 27, 26, 25, 24, 23, 22, 22, 21, 20, 20 };

    lv_obj_t * chart = lv_chart_create(card);
    lv_obj_set_width(chart, lv_pct(100));
    lv_obj_set_height(chart, 128);
    lv_obj_set_style_margin_all(chart, 0, 0);
    lv_chart_set_type(chart, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(chart, 24);
    lv_chart_set_range(chart, LV_CHART_AXIS_PRIMARY_Y, 14, 32);
    lv_obj_set_style_pad_all(chart, 4, 0);
    lv_obj_set_style_border_width(chart, 0, 0);
    lv_obj_set_style_bg_opa(chart, LV_OPA_TRANSP, 0);
    lv_obj_set_style_line_color(chart, C_SOFT2, LV_PART_MAIN);
    lv_chart_set_div_line_count(chart, 3, 0);

    lv_chart_series_t * ser = lv_chart_add_series(chart, C_CORAL, LV_CHART_AXIS_PRIMARY_Y);
    lv_obj_set_style_line_width(chart, 3, LV_PART_ITEMS);
    for (int i = 0; i < 24; i++) lv_chart_set_next_value(chart, ser, TEMPS[i]);
    lv_chart_refresh(chart);

    /* x 轴标签 */
    lv_obj_t * ax = ui_row(card, lv_pct(100), 0);
    ui_between(ax);
    lv_obj_set_style_margin_top(ax, 6, 0);
    ui_label(ax, "00", UI_FONT_13, C_T3, 0);
    ui_label(ax, "06", UI_FONT_13, C_T3, 0);
    ui_label(ax, "12", UI_FONT_13, C_T3, 0);
    ui_label(ax, "18", UI_FONT_13, C_T3, 0);
    ui_label(ax, tr(HOME_NOW), UI_FONT_13, C_T3, 0);
}

/* ==================== 场景 2x2 ==================== */
typedef struct {
    lv_obj_t * cell;
    lv_obj_t * mask;
    lv_obj_t * icon;
    lv_obj_t * name;
    int        scene;
} grid_cell_t;

static const int GRID_SCENE[4] = {0, 1, 2, 5};   /* 回家 / 离家 / 观影 / 睡眠 */

static grid_cell_t s_grid[4];
static lv_obj_t  * s_scene_pill;

static void grid_click_cb(lv_event_t * e)
{
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    int sc  = GRID_SCENE[idx];
    ui_state()->scene = (ui_state()->scene == sc) ? -1 : sc;   /* 再点一次取消 */
    ui_rgb_apply_scene(ui_state()->scene);                     /* 场景联动灯效 */
    ui_state_notify();
}

static void refresh_grid(void)
{
    for (int i = 0; i < 4; i++) {
        bool on = ui_state()->scene == GRID_SCENE[i];
        lv_obj_set_style_border_width(s_grid[i].cell, on ? 2 : 0, 0);
        lv_obj_set_style_border_color(s_grid[i].cell, C_WARM, 0);
        lv_obj_set_style_border_opa(s_grid[i].cell, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(s_grid[i].mask, on ? C_WARM : lv_color_white(), 0);
        lv_obj_set_style_bg_opa(s_grid[i].mask, on ? LV_OPA_70 : LV_OPA_60, 0);
        ui_img_colorize(s_grid[i].icon, on ? lv_color_white() : C_T1, LV_OPA_COVER);
        lv_obj_set_style_text_color(s_grid[i].name, on ? lv_color_white() : C_T1, 0);
    }
    int sc = ui_state()->scene;
    ui_pill_set_text(s_scene_pill, sc >= 0 ? ui_scene_name(sc) : tr(ST_IDLE));
}

static lv_obj_t * scene_cell(lv_obj_t * parent, const lv_image_dsc_t * photo,
                             const lv_image_dsc_t * icon, const char * name,
                             int idx)
{
    lv_obj_t * cell = lv_obj_create(parent);
    lv_obj_remove_style_all(cell);
    lv_obj_set_size(cell, 104, 66);
    lv_obj_set_style_radius(cell, 14, 0);
    lv_obj_set_style_clip_corner(cell, true, 0);
    lv_obj_set_style_margin_all(cell, 0, 0);
    lv_obj_clear_flag(cell, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(cell, grid_click_cb, LV_EVENT_CLICKED,
                        (void *)(intptr_t)idx);

    lv_obj_t * img = lv_image_create(cell);
    lv_image_set_src(img, photo);
    lv_obj_center(img);

    /* 柔和遮罩，保证白/深色的字都看清 */
    lv_obj_t * mask = lv_obj_create(cell);
    lv_obj_remove_style_all(mask);
    lv_obj_set_size(mask, 104, 66);
    lv_obj_set_style_pad_all(mask, 0, 0);

    lv_obj_t * ic = lv_image_create(cell);
    lv_image_set_src(ic, icon);
    lv_obj_align(ic, LV_ALIGN_TOP_MID, 0, 8);

    lv_obj_t * nm = lv_label_create(cell);
    lv_label_set_text(nm, name);
    lv_obj_set_style_text_font(nm, UI_FONT_13, 0);
    lv_obj_align(nm, LV_ALIGN_BOTTOM_MID, 0, -6);

    s_grid[idx].cell = cell;
    s_grid[idx].mask = mask;
    s_grid[idx].icon = ic;
    s_grid[idx].name = nm;
    s_grid[idx].scene = GRID_SCENE[idx];
    return cell;
}

static void build_scene_grid(lv_obj_t * scr)
{
    lv_obj_t * card = ui_card(scr, 738, 358, 260, 218);   /* 内容区 224x182 */
    s_scene_pill = ui_head_pill(ui_card_head(card, tr(T_SCENE),
                                             tr(HOME_SCENE_TAP), 1));

    for (int r = 0; r < 2; r++) {
        lv_obj_t * line = ui_row(card, lv_pct(100), 16);
        ui_between(line);
        if (r == 0) lv_obj_set_style_margin_bottom(line, 12, 0);
        for (int c = 0; c < 2; c++) {
            int k = r * 2 + c;                     /* k = 0..3 */
            int sc = GRID_SCENE[k];
            const lv_image_dsc_t * ph =
                (sc == 0) ? &img_scene_home_sm  : (sc == 1) ? &img_scene_away_sm :
                (sc == 2) ? &img_scene_movie_sm : &img_scene_sleep_sm;
            const lv_image_dsc_t * ic =
                (sc == 0) ? &door_d : (sc == 1) ? &moon_d :
                (sc == 2) ? &film_w : &sofa_d;
            scene_cell(line, ph, ic, ui_scene_name(sc), k);
        }
    }
}

/* ==================== 页面入口 ==================== */
static lv_obj_t * s_topbar;

static void refresh_home(void)
{
    refresh_thermostat();
    refresh_music();
    refresh_lights();
    refresh_grid();
    ui_topbar_set_sub(s_topbar, tr(SUB_HOME));
}

lv_obj_t * page_home_create(void)
{
    lv_obj_t * scr = ui_base_screen();
    ui_nav_build(scr, UI_PAGE_HOME);
    s_topbar = ui_topbar_build(scr, tr(T_HOME), tr(SUB_HOME));
    build_thermostat(scr);
    build_music(scr);
    build_lights(scr);
    build_chart(scr);
    build_scene_grid(scr);

    ui_state_subscribe_scr(refresh_home, scr);
    refresh_home();
    return scr;
}
