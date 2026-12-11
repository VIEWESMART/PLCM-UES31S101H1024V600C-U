/**
 * @file ui_net_port.h
 * @brief 真机网络后端接口（net_manager.c 实现）
 *
 * 仅在非 UI_SIM 构建里被 ui_net.c 引用。所有函数都必须在后台任务/事件里
 * 完成实际工作，不能阻塞 LVGL 线程 —— ui_net.c 里只做"投递命令"。
 */
#pragma once
#include "ui_net.h"

#ifdef __cplusplus
extern "C" {
#endif

void net_start(void);                              /* 建任务、读 NVS、自动重连 */
void net_scan(void);                               /* 触发一次扫描（非阻塞） */
void net_connect(const char * ssid, const char * pass);
void net_disconnect(void);
void net_forget(void);                             /* 清凭据 + 断开 */
void net_set_tz(int idx);                          /* setenv("TZ") + tzset() */
void net_sync_time(void);                          /* 重新发起 SNTP */

bool net_get_status(ui_net_info_t * out);          /* 拷贝一份快照（互斥） */
bool net_local_time(struct tm * out);              /* 本地时间，未校时返回 false */
bool net_has_time(void);

#ifdef __cplusplus
}
#endif
