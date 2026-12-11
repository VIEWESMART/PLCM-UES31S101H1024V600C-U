/**
 * @file mp3_probe.h
 * @brief 轻量 MP3 时长探测（不依赖解码器，纯文件头解析）
 *
 * 只读文件开头几 KB，用于在播放前拿到「精确总时长」：
 *   1) 有 Xing / Info / VBRI 头（LAME 等编码器写的帧数）-> 帧数 x 每帧采样数 / 采样率
 *      —— 对 VBR 文件同样准确
 *   2) 没有上述头 -> 用第一帧码率按 CBR 推算（CBR 文件下误差 < 1 帧）
 *
 * 之前界面用「文件字节数 / 解码器上报码率」估算，VBR 文件偏差可达几成，
 * 码率上报为 0 时更是永远显示 --:--。
 */
#ifndef __MP3_PROBE_H
#define __MP3_PROBE_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t duration_ms;   /* 总时长（毫秒），0 = 无法确定 */
    uint32_t bitrate;       /* 平均码率 bps，0 = 未知 */
    uint32_t sample_rate;   /* 采样率 Hz */
    uint32_t frames;        /* Xing/VBRI 给出的帧数，0 = 未得到 */
    uint8_t  channels;      /* 1=单声道 2=立体声 */
    bool     vbr;           /* 是否有 Xing/VBRI（可变码率）头 */
} mp3_probe_t;

/**
 * @brief 解析 MP3 文件头，得到时长与码率
 * @param path 文件路径
 * @param out  输出（失败时清零）
 * @return true 表示至少拿到了时长或码率
 */
bool mp3_probe_file(const char * path, mp3_probe_t * out);

#endif /* __MP3_PROBE_H */
