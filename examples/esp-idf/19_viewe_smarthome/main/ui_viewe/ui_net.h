/**
 * @file ui_net.h
 * @brief Wi-Fi / 网络时间 的 UI 侧状态快照（可移植层）
 *
 * 分层：
 *   net_manager.c（真机，只编译进固件）  ── esp_wifi + SNTP + NVS + POSIX TZ
 *            │  写入 ui_net_info_t（互斥保护）
 *            ▼
 *   ui_net.c（本文件实现，PC 模拟器共用） ── 1s 轮询快照 + 模拟数据
 *            │
 *            ▼
 *   页面 / 面板只管读 ui_net_info()，不碰任何 esp 头文件
 *
 * 这样 PC 模拟器能完整渲染 Wi-Fi 列表、时区、时间，不需要真实网卡。
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UI_NET_MAX_AP    24
#define UI_NET_SSID_LEN  33

/* 连接状态 */
typedef enum {
    UI_NET_OFF = 0,        /* 底层未启动 */
    UI_NET_IDLE,           /* 就绪，未连接 */
    UI_NET_SCANNING,
    UI_NET_CONNECTING,
    UI_NET_CONNECTED,
    UI_NET_FAILED,
} ui_net_state_t;

/* 失败原因（UI 上给出人话提示） */
typedef enum {
    UI_NET_ERR_NONE = 0,
    UI_NET_ERR_PWD,        /* 密码错误 */
    UI_NET_ERR_NOAP,       /* 找不到该网络 */
    UI_NET_ERR_TIMEOUT,    /* 超时 */
    UI_NET_ERR_OTHER,
} ui_net_err_t;

typedef struct {
    char ssid[UI_NET_SSID_LEN];
    int  rssi;             /* dBm，-30 强 / -90 弱 */
    bool secure;
    bool saved;            /* 已保存过密码 */
} ui_net_ap_t;

typedef struct {
    int  state;            /* ui_net_state_t */
    char ssid[UI_NET_SSID_LEN];
    char ip[16];
    int  rssi;
    int  err;              /* ui_net_err_t */
    bool scanning;
    int  ap_count;
    ui_net_ap_t ap[UI_NET_MAX_AP];
    bool time_synced;
    int  tz;               /* 0..UI_TZ_COUNT-1 */
    int  gen;              /* AP 列表版本号，变了才重建列表 */
} ui_net_info_t;

/* 当前快照（始终有效，未启动时 state=UI_NET_OFF） */
const ui_net_info_t * ui_net_info(void);

/* 从底层拉一次状态；由 1s 定时器调用，幂等 */
void ui_net_poll(void);

/* 启动 1s 轮询（在 ui_app_create 里调一次） */
void ui_net_attach(void);

/* ---------------- 操作 ---------------- */
void ui_net_scan(void);
void ui_net_connect(const char * ssid, const char * pass);
void ui_net_disconnect(void);
void ui_net_forget(void);
void ui_net_set_tz(int idx);
void ui_net_sync_time(void);

/* ---------------- 时区 / 时间 ---------------- */
int  ui_net_tz_count(void);
const char * ui_net_tz_posix(int idx);     /* POSIX TZ 串，底层 setenv 用 */
bool ui_net_local_time(struct tm * out);   /* 本地时间；未校时返回 false */
const char * ui_net_status_text(void);     /* 已连接 / 连接中 / 未连接… */

#ifdef __cplusplus
}
#endif
