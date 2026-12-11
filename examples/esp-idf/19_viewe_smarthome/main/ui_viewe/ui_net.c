/**
 * @file ui_net.c
 * @brief Wi-Fi / 时间状态快照 + 操作转发（真机走 net_manager，模拟器走内置假数据）
 */
#include "ui_net.h"
#include "ui_state.h"
#include "ui_i18n.h"
#include "lvgl.h"

#include <stdio.h>
#include <string.h>

#ifndef UI_SIM
#include "ui_net_port.h"
#endif

/* 时区表：顺序必须与 ui_i18n.c 的 TZ_NAME 一致。
 * posix 串自带夏令时切换规则，newlib 的 tzset() 会按当前日期算出正确偏移，
 * 所以不需要自己做 DST 判断。 */
typedef struct {
    const char * posix;
    int          base_min;      /* 标准时偏移（分钟） */
    int          dst_min;       /* 夏令时偏移（分钟） */
} tz_ent_t;

static const tz_ent_t TZ_TBL[] = {
    { "CST-8",                        480,  480 },  /* 中国 北京 */
    { "EST5EDT,M3.2.0,M11.1.0",      -300, -240 },  /* 美国 纽约 */
    { "PST8PDT,M3.2.0,M11.1.0",      -480, -420 },  /* 美国 洛杉矶 */
    { "CET-1CEST,M3.5.0,M10.5.0/3",    60,  120 },  /* 德国 柏林 */
    { "GMT0BST,M3.5.0/1,M10.5.0",       0,   60 },  /* 英国 伦敦 */
    { "JST-9",                        540,  540 },  /* 日本 东京 */
    { "AEST-10AEDT,M10.1.0,M4.1.0/3", 600,  660 },  /* 澳大利亚 悉尼 */
};

#define TZ_N (int)(sizeof(TZ_TBL) / sizeof(TZ_TBL[0]))

static ui_net_info_t s_info;
static bool          s_attached;

/* ==================================================================
 * 模拟器专用假数据：让 PC 端能完整看到列表 / 连接流程 / 时间跳字
 * ================================================================== */
#ifdef UI_SIM
typedef struct {
    const char * ssid;
    int rssi;
    bool secure;
} fake_ap_t;

static const fake_ap_t FAKE_AP[] = {
    { "VIEWE-Home 5G",  -46, true  },
    { "VIEWE-Office",   -58, true  },
    { "ChinaNet-8f2c",  -67, true  },
    { "Xiaomi_AX3000",  -72, true  },
    { "TP-LINK_2.4G",   -78, true  },
    { "Starbucks-Free", -84, false },
};
#define FAKE_N (int)(sizeof(FAKE_AP) / sizeof(FAKE_AP[0]))

static uint32_t s_fake_tick0;
static uint32_t s_fake_scan_at;
static uint32_t s_fake_conn_at;
static int      s_fake_pending = -1;

static void sim_fill_aps(void)
{
    s_info.ap_count = FAKE_N;
    for (int i = 0; i < FAKE_N; i++) {
        snprintf(s_info.ap[i].ssid, UI_NET_SSID_LEN, "%s", FAKE_AP[i].ssid);
        s_info.ap[i].rssi   = FAKE_AP[i].rssi;
        s_info.ap[i].secure = FAKE_AP[i].secure;
        s_info.ap[i].saved  = (i == 0);
    }
    s_info.gen++;
}

static void sim_poll(void)
{
    uint32_t now = lv_tick_get();
    if (s_fake_tick0 == 0) {
        s_fake_tick0 = now;
        s_info.state = UI_NET_CONNECTED;
        snprintf(s_info.ssid, UI_NET_SSID_LEN, "VIEWE-Home 5G");
        snprintf(s_info.ip, sizeof(s_info.ip), "192.168.1.108");
        s_info.rssi        = -46;
        s_info.time_synced = true;
        sim_fill_aps();
    }

    if (s_info.scanning && now - s_fake_scan_at > 1200) {
        s_info.scanning = false;
        s_info.state    = (s_info.state == UI_NET_SCANNING) ? UI_NET_CONNECTED
                                                            : s_info.state;
        sim_fill_aps();
    }

    if (s_fake_pending >= 0 && now - s_fake_conn_at > 1500) {
        int idx = s_fake_pending;
        s_fake_pending = -1;
        snprintf(s_info.ssid, UI_NET_SSID_LEN, "%s", FAKE_AP[idx].ssid);
        snprintf(s_info.ip, sizeof(s_info.ip), "192.168.1.%d", 120 + idx);
        s_info.rssi        = FAKE_AP[idx].rssi;
        s_info.state       = UI_NET_CONNECTED;
        s_info.err         = UI_NET_ERR_NONE;
        s_info.time_synced = true;
    }
}
#endif /* UI_SIM */

/* ================================================================== */

const ui_net_info_t * ui_net_info(void)
{
    /* 首次访问先拉一次：模拟器里就是在这里铺好假 AP 列表与时钟起点；
     * 真机若 net_task 还没起来，poll 内部会安全地保持 OFF 状态。 */
    static bool inited;
    if (!inited) {
        inited = true;
        ui_net_poll();
    }
    return &s_info;
}

void ui_net_poll(void)
{
#ifndef UI_SIM
    ui_net_info_t tmp;
    if (net_get_status(&tmp)) {
        /* gen 由底层 do_scan() 在扫描结束时递增，必须原样透传。
         * Wi-Fi 面板靠 gen 变化重建 AP 列表；上层若强行覆盖成自己的旧值，
         * 扫描结果虽然已经进了 ap[]，界面却会永远停在「无可用网络」。 */
        s_info = tmp;
    }
#else
    sim_poll();
#endif
    /* 时区以网络层为准回填共享状态，设置页 / 状态栏直接读 */
    ui_state()->tz = s_info.tz;
}

static void net_tick_cb(lv_timer_t * t)
{
    (void)t;
    ui_net_poll();
}

void ui_net_attach(void)
{
    if (s_attached) return;
    s_attached = true;
    ui_net_poll();
    /* 1s 轮询：只在 LVGL 线程里跑，不跨线程碰 UI */
    lv_timer_create(net_tick_cb, 1000, NULL);
}

/* ==================================================================
 * 操作：真机只投递命令，绝不阻塞 UI 线程
 * ================================================================== */
void ui_net_scan(void)
{
    s_info.scanning = true;
#ifndef UI_SIM
    net_scan();
#else
    s_fake_scan_at = lv_tick_get();
    if (s_info.state == UI_NET_CONNECTED) s_info.state = UI_NET_SCANNING;
#endif
}

void ui_net_connect(const char * ssid, const char * pass)
{
    if (!ssid || !ssid[0]) return;
    snprintf(s_info.ssid, UI_NET_SSID_LEN, "%s", ssid);
    s_info.state = UI_NET_CONNECTING;
    s_info.err   = UI_NET_ERR_NONE;
#ifndef UI_SIM
    net_connect(ssid, pass ? pass : "");
#else
    s_fake_conn_at = lv_tick_get();
    s_fake_pending = 0;
    for (int i = 0; i < FAKE_N; i++) {
        if (strcmp(FAKE_AP[i].ssid, ssid) == 0) { s_fake_pending = i; break; }
    }
    if (s_fake_pending < 0) {
        s_info.state = UI_NET_FAILED;
        s_info.err   = UI_NET_ERR_NOAP;
    }
#endif
}

void ui_net_disconnect(void)
{
#ifndef UI_SIM
    net_disconnect();
#endif
    s_info.state = UI_NET_IDLE;
    s_info.ip[0] = '\0';
    s_info.rssi  = 0;
    s_info.ssid[0] = '\0';
}

void ui_net_forget(void)
{
#ifndef UI_SIM
    net_forget();
#endif
    s_info.state = UI_NET_IDLE;
    s_info.ip[0] = '\0';
    s_info.rssi  = 0;
    s_info.ssid[0] = '\0';
    for (int i = 0; i < s_info.ap_count; i++) s_info.ap[i].saved = false;
}

void ui_net_set_tz(int idx)
{
    if (idx < 0 || idx >= (int)TZ_N) return;
    s_info.tz = idx;
    ui_state()->tz = idx;
#ifndef UI_SIM
    net_set_tz(idx);
#endif
}

void ui_net_sync_time(void)
{
#ifndef UI_SIM
    net_sync_time();
#else
    s_info.time_synced = true;
#endif
}

/* ==================================================================
 * 时区 / 时间
 * ================================================================== */
int ui_net_tz_count(void)
{
    return (int)TZ_N;
}

const char * ui_net_tz_posix(int idx)
{
    if (idx < 0 || idx >= (int)TZ_N) return TZ_TBL[0].posix;
    return TZ_TBL[idx].posix;
}

bool ui_net_local_time(struct tm * out)
{
    if (!out) return false;
#ifdef UI_SIM
    /* 演示时钟：18:06 起走，每秒 +1s */
    if (s_fake_tick0 == 0) s_fake_tick0 = lv_tick_get();
    uint32_t ms = lv_tick_get() - s_fake_tick0;
    int sec = 18 * 3600 + 6 * 60 + (int)(ms / 1000);
    memset(out, 0, sizeof(*out));
    out->tm_sec  = sec % 60;
    out->tm_min  = (sec / 60) % 60;
    out->tm_hour = (sec / 3600) % 24;
    /* 2026-10-30 是周五 */
    out->tm_wday = 5;
    out->tm_mon  = 9;
    out->tm_mday = 30;
    out->tm_year = 126;
    return true;
#else
    if (!net_local_time(out)) return false;
    return true;
#endif
}

const char * ui_net_status_text(void)
{
    switch (s_info.state) {
    case UI_NET_CONNECTED:  return tr(NET_CONNECTED);
    case UI_NET_CONNECTING: return tr(NET_CONNECTING);
    case UI_NET_SCANNING:   return tr(WIFI_SCANNING);
    case UI_NET_FAILED:     return tr(NET_FAILED);
    case UI_NET_IDLE:       return tr(NET_NOT_CONN);
    default:                return tr(NET_OFF);
    }
}
