/**
 * @file mp3_probe.c
 * @brief MP3 时长探测实现（见 mp3_probe.h）
 *
 * 只看文件头，最多读 16 KB，几百微秒级，用来替换原来「字节数 / 码率」的估算。
 */
#include "mp3_probe.h"

#include "esp_heap_caps.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SCAN_BYTES   16384      /* 找第一帧的搜索窗口 */
#define TAG_READ     1024       /* ID3v2 头读取长度 */

typedef struct {
    uint32_t bitrate;           /* bps */
    uint32_t sample_rate;
    uint32_t frame_len;
    uint32_t samples_per_frame;
    bool     mpeg1;
    bool     mono;
} mp3_hdr_t;

static const uint16_t BR_MPEG1_L3[16] = {
    0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 0
};
static const uint16_t BR_MPEG2_L3[16] = {
    0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160, 0
};
static const uint32_t SR_MPEG1[4] = { 44100, 48000, 32000, 0 };

static uint32_t be32(const uint8_t * p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8)  |  (uint32_t)p[3];
}

/* ID3v2 的长度字段：每字节只用低 7 位 */
static uint32_t syncsafe32(const uint8_t * p)
{
    return (((uint32_t)p[0] & 0x7F) << 21) | (((uint32_t)p[1] & 0x7F) << 14) |
           (((uint32_t)p[2] & 0x7F) << 7)  |  ((uint32_t)p[3] & 0x7F);
}

/* 解析 Layer III 帧头；成功返回 true */
static bool parse_header(const uint8_t * b, mp3_hdr_t * h)
{
    if (b[0] != 0xFF || (b[1] & 0xE0) != 0xE0) return false;

    int ver_bits = (b[1] >> 3) & 0x03;      /* 0=2.5  1=保留  2=2  3=1 */
    if (ver_bits == 1) return false;

    int layer_bits = (b[1] >> 1) & 0x03;    /* 1 = Layer III */
    if (layer_bits != 1) return false;

    int br_idx = (b[2] >> 4) & 0x0F;
    if (br_idx == 0 || br_idx == 15) return false;   /* free / bad */

    int sr_idx = (b[2] >> 2) & 0x03;
    if (sr_idx == 3) return false;

    int padding = (b[2] >> 1) & 0x01;
    int ch_mode = (b[3] >> 6) & 0x03;

    h->mpeg1 = (ver_bits == 3);
    h->bitrate = (uint32_t)(h->mpeg1 ? BR_MPEG1_L3[br_idx] : BR_MPEG2_L3[br_idx]) * 1000u;

    uint32_t sr = SR_MPEG1[sr_idx];
    if (ver_bits == 2)      sr /= 2;        /* MPEG2   */
    else if (ver_bits == 0) sr /= 4;        /* MPEG2.5 */
    h->sample_rate = sr;

    h->mono              = (ch_mode == 3);
    h->samples_per_frame = h->mpeg1 ? 1152u : 576u;
    h->frame_len         = (uint32_t)(h->mpeg1 ? 144 : 72) * h->bitrate / sr + (uint32_t)padding;

    return h->frame_len > 0 && h->sample_rate > 0;
}

/* 帧头之后的 side info 长度（Xing 头就在它后面） */
static uint32_t side_info_len(const mp3_hdr_t * h)
{
    if (h->mpeg1) return h->mono ? 17u : 32u;
    return h->mono ? 9u : 17u;
}

/* 在缓冲里找第一个可信帧头：要求「按帧长跳过去的下一帧」也合法，
 * 避免把标签里的随机 0xFF 当成帧头。 */
static int find_frame(const uint8_t * buf, int len, mp3_hdr_t * h)
{
    for (int i = 0; i + 4 <= len; i++) {
        if (buf[i] != 0xFF || (buf[i + 1] & 0xE0) != 0xE0) continue;
        mp3_hdr_t cand;
        if (!parse_header(buf + i, &cand)) continue;

        uint32_t next = (uint32_t)i + cand.frame_len;
        if (next + 4 <= (uint32_t)len) {
            mp3_hdr_t nx;
            if (!parse_header(buf + next, &nx)) continue;   /* 下一帧不合法，重找 */
        }
        *h = cand;
        return i;
    }
    return -1;
}

bool mp3_probe_file(const char * path, mp3_probe_t * out)
{
    if (!out) return false;
    memset(out, 0, sizeof(*out));
    if (!path) return false;

    FILE * fp = fopen(path, "rb");
    if (!fp) return false;

    /* ---- 文件大小（并扣除文件尾 128 字节的 ID3v1 标签） ---- */
    uint32_t file_size = 0;
    if (fseek(fp, 0, SEEK_END) == 0) {
        long sz = ftell(fp);
        if (sz > 0) file_size = (uint32_t)sz;
    }
    if (file_size < 128) { fclose(fp); return false; }

    uint32_t audio_end = file_size;
    if (fseek(fp, (long)file_size - 128, SEEK_SET) == 0) {
        uint8_t t[3] = {0};
        if (fread(t, 1, 3, fp) == 3 && memcmp(t, "TAG", 3) == 0) audio_end -= 128;
    }

    /* ---- 跳过 ID3v2 ---- */
    uint32_t audio_start = 0;
    if (fseek(fp, 0, SEEK_SET) == 0) {
        uint8_t tag[TAG_READ] = {0};
        size_t  got = fread(tag, 1, sizeof(tag), fp);
        if (got >= 10 && memcmp(tag, "ID3", 3) == 0) {
            uint32_t sz = syncsafe32(tag + 6);
            audio_start = 10u + sz;
            if (tag[5] & 0x10) audio_start += 10u;      /* footer */
            /* 有些文件 ID3v2 之后还跟着 APE / Lyrics 标签，顺着往后挪。
             * 所有边界都用「总量 - 当前位置」计算，避免 uint32_t 加法回绕；
             * 读到 8 字节标签头前先保证至少有 8 字节，读字段前保证完整 32 字节。 */
            while (audio_start <= got && got - audio_start >= 8) {
                const uint8_t * p = tag + audio_start;
                if (p[0] == 0xFF && (p[1] & 0xE0) == 0xE0) break;
                if (memcmp(p, "APETAGEX", 8) != 0) break;
                if (got - audio_start < 32) break;

                /* size + header + footer。必须用 64 位求和：损坏文件可让
                 * 32 位的 ape + 32 回绕成 0，导致 audio_start 永远不变。 */
                uint64_t skip = (uint64_t)be32(p + 12) +
                                (uint64_t)be32(p + 20) + 32u;
                uint64_t next = (uint64_t)audio_start + skip;
                if (skip == 0 || next <= audio_start || next >= audio_end) {
                    fclose(fp);
                    return false;
                }
                audio_start = (uint32_t)next;
            }
        }
    }
    if (audio_start >= audio_end) { fclose(fp); return false; }

    /* ---- 读扫描窗口，找第一帧 ---- */
    if (fseek(fp, (long)audio_start, SEEK_SET) != 0) { fclose(fp); return false; }

    int      cap = SCAN_BYTES;
    /* 16KB 临时缓冲优先走 PSRAM：本板内部堆只剩 ~80KB 量级，
     * 每次切歌都在内部 RAM 上开 16KB 会加剧碎片，与 Wi-Fi /
     * SDMMC DMA 描述符抢内存。这里只做 fread 顺序读，PSRAM 完全够用。 */
    uint8_t * buf = (uint8_t *)heap_caps_malloc((size_t)cap, MALLOC_CAP_SPIRAM);
    if (!buf) buf = (uint8_t *)malloc((size_t)cap);   /* PSRAM 拿不到再退回内部 RAM */
    if (!buf) { fclose(fp); return false; }

    size_t got = fread(buf, 1, (size_t)cap, fp);
    if (got < 4) { free(buf); fclose(fp); return false; }

    mp3_hdr_t h;
    int off = find_frame(buf, (int)got, &h);
    if (off < 0) { free(buf); fclose(fp); return false; }

    uint32_t frame_pos = audio_start + (uint32_t)off;

    /* ---- Xing / Info / VBRI：编码器写入的总帧数 ---- */
    uint32_t frames = 0;
    bool     vbr    = false;
    uint32_t xpos   = (uint32_t)off + 4u + side_info_len(&h);
    if (xpos + 12u <= got) {
        const uint8_t * p = buf + xpos;
        if (memcmp(p, "Xing", 4) == 0 || memcmp(p, "Info", 4) == 0) {
            vbr = true;
            uint32_t flags = be32(p + 4);
            if (flags & 0x01) frames = be32(p + 8);
        }
    }
    if (frames == 0 && xpos + 18u <= got) {
        const uint8_t * p = buf + (uint32_t)off + 4u + 32u;   /* VBRI 固定在 32 字节后 */
        if (p + 18 <= buf + got && memcmp(p, "VBRI", 4) == 0) {
            vbr    = true;
            frames = be32(p + 14);
        }
    }

    free(buf);
    fclose(fp);

    out->sample_rate = h.sample_rate;
    out->channels    = h.mono ? 1 : 2;
    out->frames      = frames;
    out->vbr         = vbr;

    uint32_t audio_bytes = (audio_end > frame_pos) ? (audio_end - frame_pos) : 0;

    if (frames > 0) {
        /* 帧数 x 每帧采样数 / 采样率 —— VBR 也准确 */
        uint64_t samples = (uint64_t)frames * h.samples_per_frame;
        out->duration_ms = (uint32_t)(samples * 1000ull / h.sample_rate);
        if (out->duration_ms > 0) {
            out->bitrate = (uint32_t)((uint64_t)audio_bytes * 8ull * 1000ull / out->duration_ms);
        }
    }
    else {
        /* 没有 Xing/VBRI：按第一帧码率当 CBR 推算 */
        out->bitrate = h.bitrate;
        if (audio_bytes > 0) {
            out->duration_ms = (uint32_t)((uint64_t)audio_bytes * 8ull * 1000ull / h.bitrate);
        }
    }

    return out->duration_ms > 0 || out->bitrate > 0;
}
