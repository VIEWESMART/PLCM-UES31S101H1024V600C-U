/**
 * @file sd_player.h
 * @brief SD 卡 MP3 播放器后端（仅 ESP32 真机，PC 渲染器里实现为空）
 *
 * 参考本仓库 16_sd_music 示例：esp_audio_simple_player 解码 -> esp_codec_dev 出声。
 * 差别在于：
 *  - 初始化放到独立后台任务里（SD 卡没插时不再卡住 app_main）
 *  - 增加了播放进度 / 时长估算，供界面显示进度条与时间
 */
#pragma once
#include "ui_music.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 创建互斥锁 / 命令队列 / 后台任务，立即返回。
 * 返回 0 成功，非 0 失败（不影响 UI 运行）。 */
int  sd_player_init(void);

/* 取快照（内部加锁，可在任意任务调用） */
void sd_player_get(ui_music_info_t * out);

void sd_player_toggle(void);
void sd_player_prev(void);
void sd_player_next(void);
void sd_player_rescan(void);
void sd_player_set_volume(int vol);

#ifdef __cplusplus
}
#endif
