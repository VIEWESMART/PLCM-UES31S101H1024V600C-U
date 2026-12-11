/**
 * @file net_manager.c
 * @brief 真机网络后端：Wi-Fi STA 连接 / 扫描 / NVS 记忆 / SNTP 校时 / 时区
 *
 * 线程模型：
 *   - 所有 Wi-Fi 操作（扫描、连接、断开）都投递到 net_task 里执行，
 *     UI 线程只改一个状态位，绝不会被 4 秒的扫描阻塞；
 *   - wifi/ip 事件在系统事件任务里跑，只更新状态并投递命令；
 *   - 状态由互斥锁保护，UI 侧每秒 net_get_status() 拷一份快照。
 *
 * 凭据存在 NVS（namespace "hubnet"），上电自动重连最后使用的网络。
 */
#include "ui_net_port.h"
#include "ui_net.h"

#include "esp_event.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_netif_sntp.h"
#include "esp_timer.h"
#include "esp_task_wdt.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "nvs.h"
#include "nvs_flash.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static const char *TAG = "netmgr";

#define NVS_NS       "hubnet"
#define MAX_SCAN_AP  32
#define CONN_TIMEOUT_US (15 * 1000 * 1000)

typedef enum {
    CMD_SCAN = 1,
    CMD_CONNECT,
    CMD_DISCONNECT,
    CMD_FORGET,
    CMD_SET_TZ,
    CMD_SYNC_TIME,
} net_cmd_id_t;

typedef struct {
    int  id;
    int  arg;
    char ssid[33];
    char pass[65];
} net_cmd_t;

static SemaphoreHandle_t s_mtx;
static QueueHandle_t     s_q;
static ui_net_info_t     s_st;

static char s_ssid[33];
static char s_pass[65];
static bool s_have_creds;
static int  s_retry;
static int64_t s_conn_deadline;
/* 主动断开（换网络 / 用户断开）时屏蔽一次旧断线事件，避免旧配置抢在新配置前回连。
 * 以下事件标志由系统事件任务写入、net_task 清除；凭据/重试计数/截止时间
 * 只在 net_task 中修改，避免跨上下文保存新旧混合状态。 */
static volatile bool s_reconn_suppress;
static volatile bool s_got_ip_pending;
static volatile bool s_disconnect_pending;
static volatile bool s_accept_ip;   /* 主动断开后忽略迟到的旧 GOT_IP */
static bool s_time_inited;
static bool s_started;

/* 扫描结果缓冲放静态区：事件/任务栈都很小，32 条 ap_record 放栈上会溢出 */
static wifi_ap_record_t s_recs[MAX_SCAN_AP];

/* ---------------- NVS ---------------- */
static void creds_load(void)
{
    nvs_handle_t h;
    if (nvs_open(NVS_NS, NVS_READONLY, &h) != ESP_OK) return;

    size_t n = sizeof(s_ssid);
    if (nvs_get_str(h, "ssid", s_ssid, &n) == ESP_OK && s_ssid[0]) {
        n = sizeof(s_pass);
        if (nvs_get_str(h, "pass", s_pass, &n) != ESP_OK) s_pass[0] = '\0';
        s_have_creds = true;
        ESP_LOGI(TAG, "saved network: %s", s_ssid);
    }
    int32_t tz = 0;
    if (nvs_get_i32(h, "tz", &tz) == ESP_OK && tz >= 0 && tz < ui_net_tz_count()) {
        s_st.tz = (int)tz;
    }
    nvs_close(h);
}

static void creds_save(void)
{
    nvs_handle_t h;
    if (nvs_open(NVS_NS, NVS_READWRITE, &h) != ESP_OK) return;
    nvs_set_str(h, "ssid", s_ssid);
    nvs_set_str(h, "pass", s_pass);
    nvs_commit(h);
    nvs_close(h);
}

static void tz_save(int tz)
{
    nvs_handle_t h;
    if (nvs_open(NVS_NS, NVS_READWRITE, &h) != ESP_OK) return;
    nvs_set_i32(h, "tz", tz);
    nvs_commit(h);
    nvs_close(h);
}

/* ---------------- 状态更新（加锁） ---------------- */
static void st_lock(void)   { if (s_mtx) xSemaphoreTake(s_mtx, portMAX_DELAY); }
static void st_unlock(void) { if (s_mtx) xSemaphoreGive(s_mtx); }

static void st_set_state(int state)
{
    st_lock();
    s_st.state = state;
    st_unlock();
}

static void st_set_err(int err)
{
    st_lock();
    s_st.err = err;
    st_unlock();
}

/* ---------------- SNTP ---------------- */
static void on_time_sync(struct timeval *tv)
{
    (void)tv;
    st_lock();
    s_st.time_synced = true;
    st_unlock();
    ESP_LOGI(TAG, "SNTP synced");
}

static void sntp_begin(void)
{
    if (!s_time_inited) {
        esp_sntp_config_t cfg = ESP_NETIF_SNTP_DEFAULT_CONFIG_MULTIPLE(
            3, ESP_SNTP_SERVER_LIST("ntp.aliyun.com",
                                    "pool.ntp.org",
                                    "time.cloudflare.com"));
        cfg.start         = false;
        cfg.wait_for_sync = false;
        cfg.sync_cb       = on_time_sync;
        esp_err_t err = esp_netif_sntp_init(&cfg);
        if (err != ESP_OK) {
            ESP_LOGW(TAG, "sntp init: %s", esp_err_to_name(err));
            return;
        }
        s_time_inited = true;
    }
    esp_err_t err = esp_netif_sntp_start();
    ESP_LOGI(TAG, "sntp start: %s", esp_err_to_name(err));
}

/* ---------------- 时区 ---------------- */
static void apply_tz(int idx)
{
    if (idx < 0 || idx >= ui_net_tz_count()) return;
    setenv("TZ", ui_net_tz_posix(idx), 1);
    tzset();
    st_lock();
    s_st.tz = idx;
    st_unlock();
    tz_save(idx);
    ESP_LOGI(TAG, "tz -> %s", ui_net_tz_posix(idx));
}

/* ---------------- 扫描 ---------------- */
static void do_scan(void)
{
    st_lock();
    s_st.scanning = true;
    st_unlock();

    esp_err_t err = esp_wifi_scan_start(NULL, true);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "scan: %s", esp_err_to_name(err));
        st_lock();
        s_st.scanning = false;
        st_unlock();
        return;
    }

    uint16_t num = MAX_SCAN_AP;
    if (esp_wifi_scan_get_ap_records(&num, s_recs) != ESP_OK) num = 0;

    st_lock();
    s_st.ap_count = 0;
    for (int i = 0; i < num; i++) {
        /* wifi_ap_record_t.ssid 是固定 32 字节字段，满长 SSID 不保证 NUL。
         * 先规范化到 33 字节本地缓冲，再做任何字符串操作。 */
        char ssid[33];
        size_t ssid_len = strnlen((const char *)s_recs[i].ssid, 32);
        memcpy(ssid, s_recs[i].ssid, ssid_len);
        ssid[ssid_len] = '\0';
        if (!ssid[0]) continue;

        /* 同名 AP（多路由器 Mesh）只留信号最好的那条 */
        int found = -1;
        for (int k = 0; k < s_st.ap_count; k++) {
            if (strcmp(s_st.ap[k].ssid, ssid) == 0) { found = k; break; }
        }
        if (found >= 0) {
            if (s_recs[i].rssi > s_st.ap[found].rssi) {
                s_st.ap[found].rssi = s_recs[i].rssi;
            }
            continue;
        }
        if (s_st.ap_count >= UI_NET_MAX_AP) continue;

        ui_net_ap_t *a = &s_st.ap[s_st.ap_count++];
        snprintf(a->ssid, sizeof(a->ssid), "%s", ssid);
        a->rssi   = s_recs[i].rssi;
        a->secure = (s_recs[i].authmode != WIFI_AUTH_OPEN);
        a->saved  = (s_have_creds && strcmp(s_ssid, ssid) == 0);
    }

    /* 按信号从强到弱冒泡，列表第一屏就是最可能连的那个 */
    for (int i = 0; i < s_st.ap_count; i++) {
        for (int k = i + 1; k < s_st.ap_count; k++) {
            if (s_st.ap[k].rssi > s_st.ap[i].rssi) {
                ui_net_ap_t t = s_st.ap[i];
                s_st.ap[i] = s_st.ap[k];
                s_st.ap[k] = t;
            }
        }
    }
    s_st.scanning = false;
    s_st.gen++;
    st_unlock();

    ESP_LOGI(TAG, "scan done: %d ap", s_st.ap_count);
}

/* ---------------- 连接 ---------------- */
static void do_connect(const char *ssid, const char *pass)
{
    st_lock();
    bool had_old_connection = (s_st.state == UI_NET_CONNECTED ||
                               s_st.state == UI_NET_CONNECTING);
    s_st.err = UI_NET_ERR_NONE;
    s_st.state = UI_NET_CONNECTING;
    s_st.ip[0] = '\0';
    s_st.rssi = 0;
    snprintf(s_st.ssid, sizeof(s_st.ssid), "%s", ssid);
    st_unlock();

    /* 在构造新配置之前就启用旧事件抑制，避免其间到达的旧断线事件
     * 修改新请求状态。只有确实存在旧连接时才需要抑制。 */
    s_reconn_suppress = had_old_connection;
    /* 清除上一连接遗留的延迟事件；否则新命令刚发出，旧重连/保存流程
     * 就可能在本轮 housekeeping 中再跑一次。 */
    s_disconnect_pending = false;
    s_got_ip_pending = false;
    s_accept_ip = true;

    wifi_config_t cfg = {0};
    /* 用带长度上限的 memcpy：gcc 的 format-truncation 检查会把 snprintf
     * 进 32/64 字节的 SSID/密码字段当成潜在截断，直接报错（-Werror）。 */
    size_t n = strnlen(ssid, sizeof(cfg.sta.ssid) - 1);
    memcpy(cfg.sta.ssid, ssid, n);
    const char * pw = pass ? pass : "";
    size_t m = strnlen(pw, sizeof(cfg.sta.password) - 1);
    memcpy(cfg.sta.password, pw, m);
    cfg.sta.threshold.authmode = WIFI_AUTH_OPEN;
    cfg.sta.pmf_cfg.capable = true;

    /* IDLE/FAILED 下 had_old_connection=false，disconnect 通常没有事件，
     * 不会误吞新连接的认证失败。 */
    esp_wifi_disconnect();
    esp_err_t err = esp_wifi_set_config(WIFI_IF_STA, &cfg);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "set_config: %s", esp_err_to_name(err));
        s_reconn_suppress = false;
        s_accept_ip = false;
        st_set_err(UI_NET_ERR_OTHER);
        st_set_state(UI_NET_FAILED);
        return;
    }

    snprintf(s_ssid, sizeof(s_ssid), "%s", ssid);
    snprintf(s_pass, sizeof(s_pass), "%s", pass ? pass : "");
    s_have_creds   = true;
    s_retry        = 0;
    s_conn_deadline = esp_timer_get_time() + CONN_TIMEOUT_US;

    err = esp_wifi_connect();
    if (err != ESP_OK) {
        /* 同步调用失败不会产生后续 CONNECTED 事件，必须立即解除屏蔽；
         * 成功时保持屏蔽，直到旧 DISCONNECTED 被消费或新 CONNECTED 到达。 */
        s_reconn_suppress = false;
        s_accept_ip = false;
        st_set_err(UI_NET_ERR_OTHER);
        st_set_state(UI_NET_FAILED);
    }
    ESP_LOGI(TAG, "connect %s -> %s", ssid, esp_err_to_name(err));
}

static void do_disconnect(void)
{
    st_lock();
    bool had_old_connection = (s_st.state == UI_NET_CONNECTED ||
                               s_st.state == UI_NET_CONNECTING);
    s_st.state = UI_NET_IDLE;
    s_st.ip[0] = '\0';
    s_st.rssi  = 0;
    st_unlock();

    s_reconn_suppress = had_old_connection;
    s_accept_ip = false;
    s_disconnect_pending = false;
    s_got_ip_pending = false;
    s_conn_deadline = 0;
    esp_wifi_disconnect();
}

static void do_forget(void)
{
    s_have_creds = false;
    s_ssid[0] = '\0';
    s_pass[0] = '\0';
    do_disconnect();

    nvs_handle_t h;
    if (nvs_open(NVS_NS, NVS_READWRITE, &h) == ESP_OK) {
        nvs_erase_key(h, "ssid");
        nvs_erase_key(h, "pass");
        nvs_commit(h);
        nvs_close(h);
    }
    ESP_LOGI(TAG, "credentials erased");
}

/* ---------------- 事件 ---------------- */
static void wifi_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg; (void)base;

    if (id == WIFI_EVENT_STA_CONNECTED) {
        ESP_LOGI(TAG, "sta connected");
        /* 不在这里解除旧断线抑制：旧连接可能先补发 CONNECTED，再发
         * DISCONNECTED。由旧 DISCONNECTED 或新 GOT_IP 负责解除。 */
        st_lock();
        s_st.state = UI_NET_CONNECTING;    /* 等拿到 IP 才算成功 */
        st_unlock();
        return;
    }

    if (id == WIFI_EVENT_STA_DISCONNECTED) {
        wifi_event_sta_disconnected_t *d = (wifi_event_sta_disconnected_t *)data;
        int reason = d ? d->reason : 0;
        ESP_LOGW(TAG, "sta disconnected, reason=%d", reason);

        bool pwd_err = (reason == WIFI_REASON_AUTH_FAIL ||
                        reason == WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT ||
                        reason == WIFI_REASON_HANDSHAKE_TIMEOUT);
        bool no_ap   = (reason == WIFI_REASON_NO_AP_FOUND ||
                        reason == WIFI_REASON_NO_AP_FOUND_W_COMPATIBLE_SECURITY ||
                        reason == WIFI_REASON_NO_AP_FOUND_IN_AUTHMODE_THRESHOLD ||
                        reason == WIFI_REASON_NO_AP_FOUND_IN_RSSI_THRESHOLD);

        if (s_reconn_suppress) {
            /* 只消费一次主动断开对应的旧事件。不能在 esp_wifi_connect()
             * 返回后立即清零，否则异步旧事件会落在新连接状态机上。 */
            s_reconn_suppress = false;
            return;
        }

        st_lock();
        s_st.state = UI_NET_IDLE;
        s_st.ip[0] = '\0';
        s_st.rssi  = 0;
        if (pwd_err)      s_st.err = UI_NET_ERR_PWD;
        else if (no_ap)   s_st.err = UI_NET_ERR_NOAP;
        else              s_st.err = UI_NET_ERR_OTHER;
        st_unlock();

        /* 重连、重试计数和截止时间统一交给 net_task，事件任务不再直接
         * 操作 Wi-Fi，也不在这里读取/修改连接凭据。旧 GOT_IP 的延迟工作
         * 一并作废，由重连分支重新允许接收 IP。 */
        s_got_ip_pending = false;
        s_accept_ip = false;
        s_disconnect_pending = true;
        return;
    }
}

static void ip_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg; (void)base;
    if (id != IP_EVENT_STA_GOT_IP) return;
    if (!s_accept_ip) {
        ESP_LOGW(TAG, "忽略主动断开后迟到的 GOT_IP");
        return;
    }

    s_reconn_suppress = false;
    s_disconnect_pending = false;   /* 新连接已成功，不再执行旧断线重连 */
    ip_event_got_ip_t *e = (ip_event_got_ip_t *)data;
    char ip[16];
    snprintf(ip, sizeof(ip), IPSTR, IP2STR(&e->ip_info.ip));

    st_lock();
    s_st.state = UI_NET_CONNECTED;
    s_st.err   = UI_NET_ERR_NONE;
    snprintf(s_st.ip, sizeof(s_st.ip), "%s", ip);
    st_unlock();

    wifi_ap_record_t ap;
    if (esp_wifi_sta_get_ap_info(&ap) == ESP_OK) {
        st_lock();
        s_st.rssi = ap.rssi;
        st_unlock();
    }
    ESP_LOGI(TAG, "got ip %s", ip);

    /* NVS 写入、SNTP 和扫尾扫描都由 net_task 执行，避免与 do_forget()
     * 或换网命令并发时保存新旧混合凭据。 */
    s_got_ip_pending = true;
}

/* ---------------- 任务 ---------------- */
static void net_task(void *arg)
{
    (void)arg;

    /* 本任务显式纳入任务看门狗（sdkconfig 已不再监控 idle 任务，避免
     * LVGL 连续动画期间 CPU0 idle 缺席造成误报）。扫描阻塞最长 ~4s，
     * 看门狗 10s 超时留足余量；若任务卡死，10s 后打印 backtrace 并复位，
     * 「网络线程悄悄挂了、界面永远转圈」这类问题就有了现场。 */
    if (esp_task_wdt_add(NULL) != ESP_OK) {
        ESP_LOGW(TAG, "esp_task_wdt_add failed, 本任务不在看门狗监控内");
    }

    /* 注意：这里全部改成「失败就优雅退出」而不是 ESP_ERROR_CHECK。
     * 本板内部 RAM 只有 341 KB，Wi-Fi 初始化需要 60 KB 量级，一旦
     * 内存不足 esp_wifi_init 返回 ESP_ERR_NO_MEM —— 用 ESP_ERROR_CHECK
     * 会直接 abort() 让整机复位，用户看到的是「界面不停重启」，
     * 而不是「网络不可用」。UI 必须在没有 Wi-Fi 的情况下也能正常用。 */
#define NET_STEP(expr)                                                        \
    do {                                                                      \
        esp_err_t e_ = (expr);                                                \
        if (e_ != ESP_OK) {                                                   \
            ESP_LOGE(TAG, "%s -> %s (内部堆剩 %u B)", #expr,                  \
                     esp_err_to_name(e_),                                     \
                     (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));  \
            goto fail;                                                        \
        }                                                                     \
    } while (0)

    /* NVS 统一在 app_main() 最开头初始化（早于显示 / SD / 网络），
     * 这里不再重复 init/erase，避免 net_task 起来时的 flash 擦写
     * 撞上 audio_task 挂载 SD 卡。 */
    esp_err_t err;
    NET_STEP(esp_netif_init());
    err = esp_event_loop_create_default();
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
        ESP_LOGE(TAG, "event loop: %s", esp_err_to_name(err));
    }
    if (esp_netif_get_handle_from_ifkey("WIFI_STA_DEF") == NULL) {
        esp_netif_create_default_wifi_sta();
    }

    ESP_LOGI(TAG, "wifi init begin, 内部堆剩 %u B",
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
    wifi_init_config_t icfg = WIFI_INIT_CONFIG_DEFAULT();
    NET_STEP(esp_wifi_init(&icfg));
    NET_STEP(esp_wifi_set_storage(WIFI_STORAGE_RAM));   /* 凭据自己管，避免双份 */
    NET_STEP(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                        wifi_event, NULL));
    NET_STEP(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                        ip_event, NULL));
    NET_STEP(esp_wifi_set_mode(WIFI_MODE_STA));
    NET_STEP(esp_wifi_start());
#undef NET_STEP

    creds_load();
    apply_tz(s_st.tz);

    st_lock();
    s_st.state = UI_NET_IDLE;
    st_unlock();

    if (s_have_creds) {
        net_cmd_t c = {0};
        c.id = CMD_CONNECT;
        snprintf(c.ssid, sizeof(c.ssid), "%s", s_ssid);
        snprintf(c.pass, sizeof(c.pass), "%s", s_pass);
        xQueueSend(s_q, &c, 0);
        /* 拿到 IP 后 ip_event 会补一次扫描，避免连接过程中扫描抢射频 */
    } else {
        /* 没存过网络：上电就扫一次，打开面板即可看到 AP 列表 */
        net_cmd_t c = {0};
        c.id = CMD_SCAN;
        xQueueSend(s_q, &c, 0);
    }

    ESP_LOGI(TAG, "net task up, %s", s_have_creds ? "auto-connect" : "idle + scan");

    for (;;) {
        esp_task_wdt_reset();   /* 喂狗：每轮循环（含 500ms 队列等待）都会经过这里 */
        net_cmd_t c;
        if (xQueueReceive(s_q, &c, pdMS_TO_TICKS(500)) == pdTRUE) {
            switch (c.id) {
            case CMD_SCAN:        do_scan(); break;
            case CMD_CONNECT:     do_connect(c.ssid, c.pass); break;
            case CMD_DISCONNECT:  do_disconnect(); break;
            case CMD_FORGET:      do_forget(); break;
            case CMD_SET_TZ:      apply_tz(c.arg); break;
            case CMD_SYNC_TIME:   sntp_begin(); break;
            default: break;
            }
        }

        /* 断线重连只在这里修改 s_retry / s_conn_deadline。 */
        if (s_disconnect_pending) {
            s_disconnect_pending = false;
            if (s_have_creds) {
                st_lock();
                int err = s_st.err;
                st_unlock();
                if (err == UI_NET_ERR_PWD || s_retry >= 3) {
                    st_set_state(UI_NET_FAILED);
                } else {
                    s_retry++;
                    s_accept_ip = true;
                    s_conn_deadline = esp_timer_get_time() + CONN_TIMEOUT_US;
                    esp_wifi_connect();
                }
            }
        }

        /* GOT_IP 的持久化和后续工作也在本任务执行。若用户已经抢先选择
         * 「忘记网络」，s_have_creds 已为 false，不会把旧凭据重新写回。 */
        if (s_got_ip_pending) {
            s_got_ip_pending = false;
            s_retry = 0;
            s_conn_deadline = 0;
            if (s_have_creds) creds_save();
            sntp_begin();
            net_scan();
        }

        /* 连接超时看门狗：15s 还没拿到 IP 就判超时，别让 UI 一直转圈 */
        st_lock();
        bool connecting = (s_st.state == UI_NET_CONNECTING);
        st_unlock();
        if (connecting && s_conn_deadline &&
            esp_timer_get_time() > s_conn_deadline) {
            ESP_LOGW(TAG, "connect timeout");
            s_conn_deadline = 0;
            /* 随后的 DISCONNECTED 是本次主动超时断开的回执，不能覆盖
             * UI_NET_ERR_TIMEOUT 或额外触发一次自动重连。 */
            s_reconn_suppress = true;
            s_accept_ip = false;
            s_disconnect_pending = false;
            s_got_ip_pending = false;
            esp_wifi_disconnect();
            st_lock();
            s_st.state = UI_NET_FAILED;
            s_st.err   = UI_NET_ERR_TIMEOUT;
            st_unlock();
        }
    }

fail:
    /* 初始化中途失败：把状态标成不可用后退出任务。
     * 绝不能让整机复位 —— 屏和其余 UI 必须在没有 Wi-Fi 时照样能用。 */
    esp_task_wdt_delete(NULL);   /* 任务要退出了，先把自己从监控里摘掉 */
    st_lock();
    s_st.state = UI_NET_FAILED;
    s_st.err   = UI_NET_ERR_OTHER;
    st_unlock();
    s_started = false;   /* 任务已退出，公开接口不再往无人消费的队列投命令 */
    ESP_LOGE(TAG, "Wi-Fi 初始化失败，网络功能停用（其余 UI 不受影响）");
    vTaskDelete(NULL);
}

/* ---------------- 对外接口 ---------------- */
void net_start(void)
{
    if (s_started) return;

    if (!s_mtx) s_mtx = xSemaphoreCreateMutex();
    if (!s_q)   s_q   = xQueueCreate(8, sizeof(net_cmd_t));
    if (!s_mtx || !s_q) {
        ESP_LOGE(TAG, "net_start: 同步对象创建失败（内部 RAM 不足）");
        if (s_mtx) { vSemaphoreDelete(s_mtx); s_mtx = NULL; }
        if (s_q)   { vQueueDelete(s_q);       s_q = NULL; }
        return;
    }

    memset(&s_st, 0, sizeof(s_st));
    s_st.state = UI_NET_OFF;
    s_st.tz    = 0;

    /* 钉在 CPU1：LVGL 刷新任务被 BSP 钉死在 CPU0（只有 CPU0 的 L1
     * writeback 会发布帧缓冲脏行），Wi-Fi 的 NVS / 扫描 / 事件处理若挤在
     * CPU0 会抢占 VSYNC 交换窗口，表现为撕裂漂屏。
     *
     * 栈 8KB -> 6KB：扫描结果已经放在静态区（s_recs / s_st.ap），栈上只有
     * 几个小结构。内部 RAM 紧张时 8KB 的连续块可能拿不到，而
     * xTaskCreatePinnedToCore 失败是**静默**的 —— 任务没起来，队列里投进去
     * 的扫描命令永远没人取，界面就卡在「正在扫描」。所以这里必须检查返回值。 */
    BaseType_t ok = xTaskCreatePinnedToCore(net_task, "net_task", 6144,
                                             NULL, 3, NULL, 1);
    if (ok != pdPASS) {
        ESP_LOGE(TAG, "net_task 创建失败（内部 RAM 剩 %u B）",
                 (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
        st_lock();
        s_st.state = UI_NET_FAILED;
        s_st.err = UI_NET_ERR_OTHER;
        st_unlock();
        return;
    }
    /* 只有任务真实创建成功才锁存启动状态，失败后允许重试。 */
    s_started = true;
    ESP_LOGI(TAG, "net_task started, 内部堆剩 %u B",
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
}

static bool net_post(const net_cmd_t * c)
{
    if (!s_q || !s_started) return false;
    if (xQueueSend(s_q, c, 0) != pdTRUE) {
        ESP_LOGW(TAG, "command %d dropped: queue full or net_task unavailable", c->id);
        return false;
    }
    return true;
}

void net_scan(void)
{
    net_cmd_t c = {0};
    c.id = CMD_SCAN;
    /* 先在快照里置 scanning：UI 下一次 poll 立刻能看到「扫描中」，
     * 不用等 net_task 从队列里取到命令（最多 500ms 的窗口）。 */
    st_lock();
    s_st.scanning = true;
    st_unlock();
    if (!net_post(&c)) {
        st_lock();
        s_st.scanning = false;
        st_unlock();
    }
}

void net_connect(const char *ssid, const char *pass)
{
    if (!ssid) return;
    net_cmd_t c = {0};
    c.id = CMD_CONNECT;
    snprintf(c.ssid, sizeof(c.ssid), "%s", ssid);
    snprintf(c.pass, sizeof(c.pass), "%s", pass ? pass : "");
    if (!net_post(&c)) {
        st_set_err(UI_NET_ERR_OTHER);
        st_set_state(UI_NET_FAILED);
    }
}

void net_disconnect(void)
{
    net_cmd_t c = {0};
    c.id = CMD_DISCONNECT;
    (void)net_post(&c);
}

void net_forget(void)
{
    net_cmd_t c = {0};
    c.id = CMD_FORGET;
    (void)net_post(&c);
}

void net_set_tz(int idx)
{
    net_cmd_t c = {0};
    c.id  = CMD_SET_TZ;
    c.arg = idx;
    (void)net_post(&c);
}

void net_sync_time(void)
{
    net_cmd_t c = {0};
    c.id = CMD_SYNC_TIME;
    (void)net_post(&c);
}

bool net_get_status(ui_net_info_t *out)
{
    if (!out) return false;
    if (!s_mtx) return false;
    st_lock();
    *out = s_st;
    st_unlock();
    return true;
}

bool net_local_time(struct tm *out)
{
    if (!out) return false;
    time_t now = 0;
    time(&now);
    /* 未校时的时候 RTC 是 1970，直接返回 false，UI 显示 "--:--" */
    if (now < 1700000000) return false;
    localtime_r(&now, out);
    return true;
}

bool net_has_time(void)
{
    time_t now = 0;
    time(&now);
    return now >= 1700000000;
}
