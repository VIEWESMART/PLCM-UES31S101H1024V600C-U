/**
 * @file ui_music.c
 * @brief 音乐播放 UI 适配层
 *
 * 真机：把请求转发给 sd_player.c 的后台播放器，并用 200ms 定时器把后端状态
 *       镜像进 ui_state（playing / track / progress），页面订阅刷新即可。
 * PC  ：UI_SIM 分支给出 3 首内置演示曲，行为与之前一致，方便离线渲染验证布局。
 */
#include <stdio.h>
#include <string.h>

#include "lvgl.h"

#include "ui_music.h"
#include "ui_state.h"
#include "ui_i18n.h"

#ifndef UI_SIM
#include "sd_player.h"
#endif

static lv_timer_t * s_poll_timer;
static unsigned     s_last_gen = 0xFFFFFFFFu;

/* ---------------- 把快照镜像进共享状态 ---------------- */
static void sync_state(void)
{
    ui_music_info_t m;
    ui_music_get(&m);

    ui_state_t * st = ui_state();
    bool playing = m.playing && !m.paused;
    int  prog    = 0;
    /* 用毫秒算百分比：elapsed_ms 是音频时钟（真正写进 codec 的 PCM 换算来的），
     * duration_ms 来自 MP3 帧头解析，两者的时间基准一致。 */
    if (m.duration_ms > 0) {
        prog = (int)((uint64_t)m.elapsed_ms * 100ull / m.duration_ms);
        if (prog > 100) prog = 100;
    }

    /* gen 是后端的「任何变化」计数：挂载完成、扫描完、换曲、出错都会 +1。
     * 只比较 playing/track/progress 的话，像「刚扫描完发现没有 mp3」这种
     * 状态变化不会触发刷新，界面就会一直停在初始的「未检测到 SD 卡」。 */
    if (m.gen == s_last_gen &&
        st->playing == playing && st->track == m.index && st->progress == prog) {
        return;
    }
    s_last_gen = m.gen;

    st->playing  = playing;
    st->track    = m.index;
    st->progress = prog;
    ui_state_notify();
}

static void poll_cb(lv_timer_t * t)
{
    (void)t;
    sync_state();
}

/* ======================================================================
 * 真机后端：直接转发
 * ==================================================================== */
#ifndef UI_SIM

void ui_music_start(void)
{
    if (sd_player_init() != 0) {
        /* 失败也算可运行：界面会显示「无 SD 卡」 */
    }
}

void ui_music_get(ui_music_info_t * out)
{
    sd_player_get(out);
}

void ui_music_toggle(void) { sd_player_toggle(); }
void ui_music_prev(void)   { sd_player_prev();   }
void ui_music_next(void)   { sd_player_next();   }
void ui_music_rescan(void) { sd_player_rescan(); }
void ui_music_set_volume(int vol) { sd_player_set_volume(vol); }

void ui_music_attach_ui(void)
{
    if (s_poll_timer) return;
    s_poll_timer = lv_timer_create(poll_cb, 200, NULL);
}

/* ======================================================================
 * PC 渲染器：内置演示曲单
 * ==================================================================== */
#else

static ui_music_info_t S_sim;
static uint32_t S_ms_base;      /* 已累计毫秒 */
static uint32_t S_ms_start;     /* 本次计时的起点（lv_tick） */
static bool     S_clock;        /* 计时中 */

static void sim_title(void)
{
    const char * t = ui_track_title(S_sim.index);
    snprintf(S_sim.title, sizeof(S_sim.title), "%s", t ? t : "");
}

static void sim_clock_start(void)
{
    S_ms_start = lv_tick_get();
    S_clock    = true;
}

static void sim_clock_stop(void)
{
    if (S_clock) {
        S_ms_base += lv_tick_get() - S_ms_start;
        S_clock    = false;
    }
}

static void sim_ensure(void)
{
    if (S_sim.ready) return;

    memset(&S_sim, 0, sizeof(S_sim));
    S_sim.mounted  = true;
    S_sim.ready    = true;
    S_sim.count    = UI_TRACK_COUNT;
    S_sim.index    = 0;
    S_sim.volume   = 60;
    S_sim.duration_ms = 242000;     /* 4:02，与设计稿一致 */
    S_sim.duration    = 242;
    S_sim.playing  = true;
    S_sim.paused   = false;
    S_ms_base      = 101000;        /* 从 1:41 开始，进度条看起来自然 */
    sim_title();
    sim_clock_start();
    S_sim.elapsed_ms = 101000;
    S_sim.elapsed    = 101;
    S_sim.gen      = 1;
}

static void sim_elapsed_sync(void)
{
    uint32_t ms = S_ms_base + (S_clock ? (lv_tick_get() - S_ms_start) : 0);

    /* 播完自动下一首，和真机行为一致 */
    if (S_sim.duration_ms > 0 && ms >= S_sim.duration_ms) {
        int n = S_sim.count > 0 ? S_sim.count : 1;
        S_sim.index = (S_sim.index + 1) % n;
        sim_title();
        S_ms_base  = 0;
        sim_clock_start();
        ms = 0;
        S_sim.gen++;
    }
    S_sim.elapsed_ms = ms;
    S_sim.elapsed    = (int)(ms / 1000);
}

void ui_music_start(void) { /* PC 上无硬件可初始化 */ }

void ui_music_get(ui_music_info_t * out)
{
    if (!out) return;
    sim_ensure();
    sim_elapsed_sync();
    *out = S_sim;
}

void ui_music_toggle(void)
{
    sim_ensure();
    if (S_sim.playing) {            /* 暂停 */
        sim_clock_stop();
        S_sim.playing = false;
        S_sim.paused  = true;
    } else if (S_sim.paused) {      /* 继续 */
        sim_clock_start();
        S_sim.playing = true;
        S_sim.paused  = false;
    } else {                        /* 从头播放 */
        S_ms_base     = 0;
        sim_clock_start();
        S_sim.playing = true;
        S_sim.paused  = false;
    }
    S_sim.gen++;
    sync_state();
}

void ui_music_prev(void)
{
    sim_ensure();
    int n = S_sim.count > 0 ? S_sim.count : 1;
    S_sim.index = (S_sim.index - 1 + n) % n;
    sim_title();
    S_ms_base = 0;
    sim_clock_start();
    S_sim.playing = true;
    S_sim.paused  = false;
    S_sim.gen++;
    sync_state();
}

void ui_music_next(void)
{
    sim_ensure();
    int n = S_sim.count > 0 ? S_sim.count : 1;
    S_sim.index = (S_sim.index + 1) % n;
    sim_title();
    S_ms_base = 0;
    sim_clock_start();
    S_sim.playing = true;
    S_sim.paused  = false;
    S_sim.gen++;
    sync_state();
}

void ui_music_set_volume(int vol)
{
    sim_ensure();
    if (vol < 0)   vol = 0;
    if (vol > 100) vol = 100;
    S_sim.volume = vol;
    S_sim.gen++;
}

void ui_music_rescan(void) { /* PC 演示曲单不需要重扫 */ }

void ui_music_attach_ui(void)
{
    if (s_poll_timer) return;
    s_poll_timer = lv_timer_create(poll_cb, 200, NULL);
}

#endif /* UI_SIM */
