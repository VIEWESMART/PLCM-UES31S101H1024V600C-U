/**
 * @file sd_player.c
 * @brief SD 卡 MP3 播放器后端（移植自本仓库 16_sd_music 示例）
 *
 * 结构：
 *   audio_task  —— 唯一一个既初始化硬件又消费命令队列的任务：
 *                  1) 初始化 ES8389 codec（I2S 48k / 16bit / 立体声）
 *                  2) 挂载 SD 卡（未插卡时每 1.5s 重试，不阻塞 app_main）
 *                  3) 扫描 mp3（根目录 + 一级子目录，覆盖 /music、/Music、歌手目录…）
 *                  4) 创建 esp_audio_simple_player（MP3 解码 -> codec 出声）
 *                  5) 进入命令循环：播放 / 暂停 / 上一首 / 下一首 / 音量 / 重扫
 *   player_event_cb —— 解码器事件：播完自动下一首；码率仅作兜底
 *
 * 进度计算（v7 重做，之前「时间对不上」的两个原因都修掉了）：
 *   - 已播时间 = 真正写进 codec 的 PCM 字节数 / (48000 x 2ch x 16bit)
 *     这是音频时钟，不是墙钟：SD 读取或解码卡一下，秒数会跟着停，
 *     不会像之前那样「声音停着、时间照走」越播越偏；暂停也会自然停住。
 *   - 总时长 = 解析 MP3 的 Xing / Info / VBRI 帧数（见 mp3_probe.c），
 *     对 VBR 文件同样精确；原来用「文件字节 / 码率」估算，VBR 能偏几成。
 *
 * 与示例的差别：
 *   - 初始化搬到任务里，SD 未插卡不会卡在 app_main
 *   - 失败不再静默：每个环节都有日志，并把原因写进快照，界面能显示
 *     「卡里没有 MP3 / 播放器初始化失败 / 播放失败」，而不是一律说没卡
 *   - codec / 播放器可按需重建，一次初始化失败不会永久失效
 *   - 上电后才插卡的情况：点播放时若曲单为空会自动重扫
 *   - 快照接口带锁，UI 侧 200ms 轮询即可，不需要跨任务调 LVGL
 */
#include "sd_player.h"
#include "mp3_probe.h"

#ifndef UI_SIM          /* PC 渲染器没有 SD / I2S，整个文件编译为空 */

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

#include "bsp/esp-bsp.h"
#include "esp_audio_simple_player.h"
#include "esp_codec_dev.h"
#include "esp_err.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "sdmmc_cmd.h"

static const char * TAG = "sd_music";

#define SAMPLE_RATE    48000
#define DEFAULT_VOL    70
#define MAX_ENTRIES    128
#define NAME_MAX_LEN   96
#define PATH_MAX_LEN   288
#define MAX_DIR_DEPTH  2          /* 根目录 + 一层子目录 */

/* 解码输出被统一成 48 kHz / 立体声 / 16 bit（见 sdkconfig 的
 * AUDIO_SIMPLE_PLAYER_RESAMPLE_DEST_RATE / CH_CVT_DEST / BIT_CVT_DEST_16BIT），
 * 所以「写进 codec 的字节数」可以直接换算成播放时间——这就是音频时钟。 */
#define PCM_RATE        48000
#define PCM_CHANNELS    2
#define PCM_BYTES_PER_S ((uint32_t)(PCM_RATE * PCM_CHANNELS * 2))

/* 命令 */
#define CMD_PLAY_IDX   2
#define CMD_PREV       3
#define CMD_NEXT       4
#define CMD_TOGGLE     5
#define CMD_VOL        6
#define CMD_EOF        7
#define CMD_RESCAN     8

typedef struct {
    int cmd;
    int arg;
} sd_cmd_t;

typedef struct {
    char name[NAME_MAX_LEN];
    char path[PATH_MAX_LEN];
} sd_ent_t;

static esp_codec_dev_handle_t s_codec;
static esp_asp_handle_t       s_player;
static SemaphoreHandle_t      s_mu;
static QueueHandle_t          s_cmdq;
static TaskHandle_t           s_audio_task;
static sd_ent_t             * s_ent;      /* 放 PSRAM，省内部 RAM */

static bool     s_mounted;
static int      s_count;
static int      s_index = -1;
static bool     s_playing;
static bool     s_paused;
static int      s_volume = DEFAULT_VOL;
static unsigned s_gen;
static char     s_title[UI_MUSIC_NAME_MAX];

/* 不可播放的原因（界面据此显示具体提示） */
static ui_music_reason_t s_reason = UI_MUSIC_NO_SD;
static char     s_detail[64];
/* UI 在锁短暂不可用时继续显示上一份完整快照，避免清零状态造成界面闪烁。 */
static ui_music_info_t s_last_snapshot;

/* 播放进度 */
static uint32_t        s_bytes;       /* 当前文件字节数 */
static uint32_t        s_bitrate;     /* 平均码率 bps（mp3_probe 给出，兜底用） */
static uint32_t        s_dur_ms;      /* 精确总时长（毫秒），0 = 未知 */
static volatile uint32_t s_out_bytes; /* 累计写进 codec 的 PCM 字节数 = 音频时钟 */
static TickType_t      s_run_tick;    /* 本次播放的墙钟起点，只用于「3 秒无输出」监督 */
static bool            s_clock;       /* 本次播放应出声音（监督用，与进度无关） */

/* 输出侧统计：确认 PCM 是否真的写进了 codec */
static uint32_t   s_out_ok;
static uint32_t   s_out_err;

/* ---------------- 工具 ---------------- */
static bool has_mp3_ext(const char * name)
{
    size_t n = strlen(name);
    return n > 4 && strcasecmp(name + n - 4, ".mp3") == 0;
}

static void title_from_name(const char * name, char * out, size_t out_sz)
{
    size_t n = strlen(name);
    if (has_mp3_ext(name)) n -= 4;
    if (n >= out_sz) n = out_sz - 1;
    memcpy(out, name, n);
    out[n] = '\0';
}

static int cmp_ent(const void * a, const void * b)
{
    return strcasecmp(((const sd_ent_t *)a)->name, ((const sd_ent_t *)b)->name);
}

/* 已播毫秒数：按实际写进 codec 的 PCM 字节换算（音频时钟，不是墙钟） */
static uint32_t elapsed_ms_locked(void)
{
    uint32_t ms = (uint32_t)((uint64_t)s_out_bytes * 1000ull / PCM_BYTES_PER_S);
    if (s_dur_ms > 0 && ms > s_dur_ms) ms = s_dur_ms;   /* 收尾时别超过总长 */
    return ms;
}

/* 总时长（毫秒）：mp3_probe 解析结果优先，否则退回码率估算 */
static uint32_t duration_ms_locked(void)
{
    if (s_dur_ms > 0) return s_dur_ms;
    if (s_bitrate == 0 || s_bytes == 0) return 0;
    return (uint32_t)(((uint64_t)s_bytes * 8ull * 1000ull) / s_bitrate);
}

static void set_reason_locked(ui_music_reason_t r, const char * detail)
{
    s_reason = r;
    if (detail) snprintf(s_detail, sizeof(s_detail), "%s", detail);
    else        s_detail[0] = '\0';
    s_gen++;
}

/* ---------------- 扫描（根目录 + 一级子目录） ---------------- */
/* 只在 audio_task 上下文调用。s_ent 由该任务独占，count 是本次扫描的临时值；
 * 这里绝不持 s_mu 做文件 I/O，避免慢卡/坏扇区把 UI 一起堵住。 */
static void scan_dir(const char * dir, int depth, int * count)
{
    DIR * d = opendir(dir);
    if (!d) {
        ESP_LOGW(TAG, "opendir %s 失败 (errno=%d)", dir, errno);
        return;
    }

    struct dirent * de;
    while ((de = readdir(d)) != NULL && *count < MAX_ENTRIES) {
        if (de->d_name[0] == '.') continue;
        if (strcmp(de->d_name, "System Volume Information") == 0) continue;

        char full[PATH_MAX_LEN];
        if (strcmp(dir, "/") == 0) snprintf(full, sizeof(full), "/%s", de->d_name);
        else                       snprintf(full, sizeof(full), "%s/%s", dir, de->d_name);

        struct stat sb;
        if (stat(full, &sb) != 0) continue;

        if (S_ISDIR(sb.st_mode)) {
            if (depth + 1 < MAX_DIR_DEPTH) scan_dir(full, depth + 1, count);
            continue;
        }
        if (!S_ISREG(sb.st_mode) || !has_mp3_ext(de->d_name)) continue;

        sd_ent_t * e = &s_ent[*count];
        snprintf(e->path, sizeof(e->path), "%s", full);
        snprintf(e->name, sizeof(e->name), "%s", de->d_name);
        (*count)++;
    }
    closedir(d);
}

static void rescan_tracks(void)
{
    if (!s_ent) return;

    char keep_path[PATH_MAX_LEN] = {0};
    if (s_index >= 0 && s_index < s_count) {
        snprintf(keep_path, sizeof(keep_path), "%s", s_ent[s_index].path);
    }

    int count = 0;
    scan_dir(BSP_SDCARD_MOUNT_POINT, 0, &count);
    if (count > 1) qsort(s_ent, (size_t)count, sizeof(sd_ent_t), cmp_ent);

    /* 先在局部变量里算好新状态，再用一次短临界区发布。扫描期间 UI 仍看到
     * 上一份完整快照，不会看到半个曲单，也不会等待 opendir/readdir/stat。 */
    int new_index = -1;
    for (int i = 0; i < count; i++) {
        if (keep_path[0] && strcmp(s_ent[i].path, keep_path) == 0) {
            new_index = i;
            break;
        }
    }
    if (new_index < 0 && count > 0) new_index = 0;
    char new_title[UI_MUSIC_NAME_MAX] = {0};
    if (new_index >= 0) title_from_name(s_ent[new_index].name, new_title, sizeof(new_title));

    ESP_LOGI(TAG, "扫描完成：%d 首%s", count,
             count ? "" : "（根目录与一级子目录都没有 .mp3）");
    for (int i = 0; i < count && i < 5; i++) {
        ESP_LOGI(TAG, "  [%d] %s", i, s_ent[i].path);
    }
    if (count > 5) ESP_LOGI(TAG, "  ... 另有 %d 首", count - 5);

    xSemaphoreTake(s_mu, portMAX_DELAY);
    s_count = count;
    s_index = new_index;
    snprintf(s_title, sizeof(s_title), "%s", new_title);
    if (count == 0) {
        set_reason_locked(UI_MUSIC_NO_FILE, "no mp3 found");
    } else if (s_reason != UI_MUSIC_INIT_FAIL && s_reason != UI_MUSIC_PLAY_FAIL) {
        set_reason_locked(UI_MUSIC_OK, NULL);
    } else {
        s_gen++;
    }
    xSemaphoreGive(s_mu);
}

static int next_index_locked(int from, int dir)
{
    if (s_count <= 0) return -1;
    int i = (from < 0) ? (dir > 0 ? -1 : 0) : from;
    i += dir;
    if (i < 0)             i = s_count - 1;
    else if (i >= s_count) i = 0;
    return i;
}

static void apply_volume_locked(int vol)
{
    if (vol < 0)   vol = 0;
    if (vol > 100) vol = 100;
    s_volume = vol;
    if (s_codec) esp_codec_dev_set_out_vol(s_codec, vol);
}

/* ---------------- 输出回调：解码后的 PCM 写进 codec ---------------- */
/* 注意：这里累加的字节数就是进度条的时间来源，只有真正写进 codec 的
 * 数据才算「播出去了」。解码卡住 / 暂停时不再写入，秒数自然停住。 */
static int audio_out_cb(uint8_t * data, int data_size, void * ctx)
{
    if (data_size <= 0) return 0;
    esp_codec_dev_handle_t dev = (esp_codec_dev_handle_t)ctx;
    if (!dev || !data) return ESP_GMF_IO_FAIL;

    esp_err_t err = esp_codec_dev_write(dev, data, data_size);
    if (err != ESP_OK) {
        if (s_out_err++ < 5) {
            ESP_LOGE(TAG, "esp_codec_dev_write 失败：%s", esp_err_to_name(err));
        }
        /* 不能返回 data_size 假装 PCM 已消费，否则 codec 失效后解码器仍
         * 永远运行。向 GMF 返回失败，让 pipeline 进入 ERROR 并由任务停止。 */
        return ESP_GMF_IO_FAIL;
    }

    s_out_bytes += (uint32_t)data_size;
    if (s_out_ok++ == 0) {
        ESP_LOGI(TAG, "首个 PCM 数据块已写入 codec（%d 字节），扬声器应有声音", data_size);
    }
    return data_size;
}

/* ---------------- 解码器事件 ---------------- */
static int player_event_cb(esp_asp_event_pkt_t * pkt, void * ctx)
{
    (void)ctx;
    if (!pkt) return 0;

    if (pkt->type == ESP_ASP_EVENT_TYPE_MUSIC_INFO && pkt->payload) {
        esp_asp_music_info_t * info = (esp_asp_music_info_t *)pkt->payload;
        uint32_t dur;
        xSemaphoreTake(s_mu, portMAX_DELAY);
        /* probe 没给出时长/码率时才用解码器上报的值兜底（例如少见的编码变体） */
        if (s_bitrate == 0 && info->bitrate > 0) s_bitrate = (uint32_t)info->bitrate;
        dur = duration_ms_locked();
        xSemaphoreGive(s_mu);
        ESP_LOGI(TAG, "解码信息：%d Hz / %u ch / %u bit / %d bps；进度用时长 %u ms%s",
                 info->sample_rate, info->channels, info->bits, info->bitrate,
                 (unsigned)dur, s_dur_ms ? "（来自 MP3 帧头）" : "（码率估算）");
    } else if (pkt->type == ESP_ASP_EVENT_TYPE_STATE && pkt->payload) {
        esp_asp_state_t st = *(esp_asp_state_t *)pkt->payload;
        ESP_LOGI(TAG, "解码器状态：%s", esp_audio_simple_player_state_to_str(st));
        if (st == ESP_ASP_STATE_FINISHED) {
            sd_cmd_t cmd = { .cmd = CMD_EOF, .arg = 0 };
            if (s_cmdq) xQueueSend(s_cmdq, &cmd, 0);
        }
        else if (st == ESP_ASP_STATE_ERROR) {
            xSemaphoreTake(s_mu, portMAX_DELAY);
            s_playing = false;
            s_paused  = false;
            s_clock   = false;
            set_reason_locked(UI_MUSIC_PLAY_FAIL, "decoder error");
            xSemaphoreGive(s_mu);
        }
    }
    return 0;
}

/* ---------------- codec / 播放器（失败后可重建） ---------------- */
/* 返回 true 表示可以播放。只在 audio_task 上下文调用，内部不自持 s_mu。 */
static bool ensure_audio(void)
{
    /* ---- 1) codec ---- */
    if (!s_codec) {
        ESP_LOGI(TAG, "初始化 codec（ES8389）… 空闲内部堆 %u B / PSRAM %u B",
                 (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
                 (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));

        s_codec = bsp_audio_codec_speaker_init();
        if (!s_codec) {
            ESP_LOGE(TAG, "bsp_audio_codec_speaker_init 返回 NULL（I2C/I2S 初始化失败）");
            xSemaphoreTake(s_mu, portMAX_DELAY);
            set_reason_locked(UI_MUSIC_INIT_FAIL, "codec init failed");
            xSemaphoreGive(s_mu);
            return false;
        }

        esp_codec_dev_sample_info_t fs = {
            .bits_per_sample = 16,
            .channel         = 2,
            .channel_mask    = 0x03,
            .sample_rate     = SAMPLE_RATE,
            .mclk_multiple   = I2S_MCLK_MULTIPLE_256,
        };
        esp_err_t err = esp_codec_dev_open(s_codec, &fs);
        ESP_LOGI(TAG, "esp_codec_dev_open -> %s", esp_err_to_name(err));
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "codec 打开失败，音乐无法出声（检查 ES8389 / I2S 引脚）");
            xSemaphoreTake(s_mu, portMAX_DELAY);
            set_reason_locked(UI_MUSIC_INIT_FAIL, "codec open failed");
            xSemaphoreGive(s_mu);
            s_codec = NULL;
            return false;
        }

        esp_err_t verr = esp_codec_dev_set_out_vol(s_codec, s_volume);
        esp_codec_dev_set_out_mute(s_codec, false);        /* 防御：确保 DAC 未静音 */
        bsp_audio_poweramp_enable(true);
        ESP_LOGI(TAG, "codec 就绪：%d Hz / 16 bit / 2 ch，音量 %d (%s)，功放已使能",
                 SAMPLE_RATE, s_volume, esp_err_to_name(verr));
    }

    /* ---- 2) 解码器：上电失败过也没关系，这里会重试 ---- */
    if (s_player) return true;

    esp_asp_cfg_t cfg = {
        .out.cb            = audio_out_cb,
        .out.user_ctx      = s_codec,
        .task_prio         = 5,
        .task_stack        = 8192,
        .task_core         = 1,
        .task_stack_in_ext = true,
    };
    esp_err_t perr = esp_audio_simple_player_new(&cfg, &s_player);
    ESP_LOGI(TAG, "esp_audio_simple_player_new -> %s (handle=%p, 内部堆剩 %u B)",
             esp_err_to_name(perr), (void *)s_player,
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
    if (perr != ESP_OK || s_player == NULL) {
        ESP_LOGE(TAG, "解码器创建失败（多半是内存不足）");
        s_player = NULL;
        xSemaphoreTake(s_mu, portMAX_DELAY);
        set_reason_locked(UI_MUSIC_INIT_FAIL, "player new failed");
        xSemaphoreGive(s_mu);
        return false;
    }
    esp_audio_simple_player_set_event(s_player, player_event_cb, NULL);
    return true;
}

/* ---------------- 播放一个文件 ---------------- */
/* stop() 是异步事件驱动的，并带自己的同步超时；这里再等待公开状态真正
 * 离开 RUNNING/PAUSED。固定延时无法证明旧 pipeline 已释放 SD 文件。 */
static bool player_stop_and_wait(void)
{
    if (!s_player) return true;

    esp_gmf_err_t err = esp_audio_simple_player_stop(s_player);
    if (err != ESP_GMF_ERR_OK && err != ESP_GMF_ERR_INVALID_STATE &&
        err != ESP_GMF_ERR_NOT_SUPPORT) {
        ESP_LOGE(TAG, "停止播放器失败：%x", err);
        return false;
    }

    TickType_t deadline = xTaskGetTickCount() + pdMS_TO_TICKS(2000);
    for (;;) {
        esp_asp_state_t state = ESP_ASP_STATE_NONE;
        esp_audio_simple_player_get_state(s_player, &state);
        if (state == ESP_ASP_STATE_NONE || state == ESP_ASP_STATE_STOPPED ||
            state == ESP_ASP_STATE_FINISHED || state == ESP_ASP_STATE_ERROR) {
            return true;
        }
        if ((int32_t)(xTaskGetTickCount() - deadline) >= 0) {
            ESP_LOGE(TAG, "等待播放器停止超时，state=%d", (int)state);
            return false;
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

/* audio_task 独占命令队列消费。旧曲自然结束事件可能排在新切换命令之后，
 * 新 run 前只丢弃过期 EOF，其他用户命令按原顺序放回。 */
static void discard_stale_eof(void)
{
    sd_cmd_t saved[8];
    int n = 0;
    sd_cmd_t c;
    while (xQueueReceive(s_cmdq, &c, 0) == pdTRUE) {
        if (c.cmd != CMD_EOF && n < (int)(sizeof(saved) / sizeof(saved[0]))) {
            saved[n++] = c;
        }
    }
    for (int i = 0; i < n; i++) {
        xQueueSend(s_cmdq, &saved[i], 0);
    }
}

/* 调用前不要持锁（内部会加锁更新状态）。 */
static void play_file(const char * path, const char * name, int index)
{
    char uri[PATH_MAX_LEN + 16];
    struct stat sb;

    if (!ensure_audio()) {
        ESP_LOGE(TAG, "播放器不可用，跳过播放");
        return;
    }

    if (!player_stop_and_wait()) {
        xSemaphoreTake(s_mu, portMAX_DELAY);
        s_playing = false;
        s_paused  = false;
        s_clock   = false;
        set_reason_locked(UI_MUSIC_PLAY_FAIL, "player stop timeout");
        xSemaphoreGive(s_mu);
        return;
    }
    discard_stale_eof();

    /* 音频时钟必须在 run 之前清零：run 一返回解码线程可能已经开始写 PCM，
     * 清晚了几帧就被漏掉，进度会从一开始就差一点。 */
    s_out_bytes = 0;
    s_out_ok    = 0;
    s_out_err   = 0;

    /* 解析 MP3 帧头拿精确总时长（有 Xing/Info/VBRI 时 VBR 也准） */
    mp3_probe_t pi;
    bool probed = mp3_probe_file(path, &pi);
    if (probed) {
        ESP_LOGI(TAG, "MP3 探测：%u ms / %u bps / %u Hz / %u ch / %u 帧%s",
                 (unsigned)pi.duration_ms, (unsigned)pi.bitrate, (unsigned)pi.sample_rate,
                 pi.channels, (unsigned)pi.frames, pi.vbr ? "（VBR 头）" : "");
    } else {
        ESP_LOGW(TAG, "MP3 帧头解析失败，时长退回码率估算：%s", path);
    }

    snprintf(uri, sizeof(uri), "file://%s", path);
    esp_err_t err = esp_audio_simple_player_run(s_player, uri, NULL);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_audio_simple_player_run 失败：%s  uri=%s",
                 esp_err_to_name(err), uri);
        xSemaphoreTake(s_mu, portMAX_DELAY);
        s_playing = false;
        s_paused  = false;
        s_clock   = false;
        set_reason_locked(UI_MUSIC_PLAY_FAIL, esp_err_to_name(err));
        xSemaphoreGive(s_mu);
        return;
    }

    uint32_t bytes = (stat(path, &sb) == 0 && sb.st_size > 0) ? (uint32_t)sb.st_size : 0;

    xSemaphoreTake(s_mu, portMAX_DELAY);
    s_index   = index;
    s_playing = true;
    s_paused  = false;
    s_bytes   = bytes;
    s_bitrate = probed ? pi.bitrate : 0;     /* 兜底：MUSIC_INFO 事件还会补一次 */
    s_dur_ms  = probed ? pi.duration_ms : 0;
    s_run_tick = xTaskGetTickCount();
    s_clock   = true;
    title_from_name(name, s_title, sizeof(s_title));
    set_reason_locked(UI_MUSIC_OK, NULL);
    xSemaphoreGive(s_mu);

    ESP_LOGI(TAG, "开始播放 [%d] %s (%u B, %u ms)", index, uri,
             (unsigned)bytes, (unsigned)s_dur_ms);
}

/* ---------------- 命令处理（在 audio_task 内） ---------------- */
static void handle_cmd(const sd_cmd_t * c)
{
    char path[PATH_MAX_LEN] = {0};
    char name[NAME_MAX_LEN] = {0};
    int  play_idx = -1;
    bool do_play = false, do_pause = false, do_resume = false, do_rescan = false;

    xSemaphoreTake(s_mu, portMAX_DELAY);
    ESP_LOGI(TAG, "收到命令 cmd=%d arg=%d（曲目 %d 首，当前 %d）",
             c->cmd, c->arg, s_count, s_index);

    /* 卡是后来插上的：曲单为空时先重扫一次。扫描前必须放锁，
     * 否则慢卡文件 I/O 会经 sd_player_get() 把 UI 一并堵住。 */
    bool need_rescan = (c->cmd == CMD_TOGGLE || c->cmd == CMD_NEXT || c->cmd == CMD_PREV) &&
                       s_count == 0;
    xSemaphoreGive(s_mu);
    if (need_rescan) {
        rescan_tracks();
    }

    xSemaphoreTake(s_mu, portMAX_DELAY);
    switch (c->cmd) {
    case CMD_PLAY_IDX:
        play_idx = c->arg;
        do_play  = (play_idx >= 0 && play_idx < s_count);
        break;
    case CMD_PREV:
        play_idx = next_index_locked(s_index, -1);
        do_play  = play_idx >= 0;
        break;
    case CMD_NEXT:
    case CMD_EOF:
        play_idx = next_index_locked(s_index, +1);
        do_play  = play_idx >= 0;
        break;
    case CMD_TOGGLE:
        if (s_playing) {
            do_pause = true;
        } else if (s_paused) {
            do_resume = true;
        } else {
            play_idx = (s_index >= 0) ? s_index : next_index_locked(-1, +1);
            do_play  = play_idx >= 0;
        }
        break;
    case CMD_RESCAN:
        do_rescan = true;
        break;
    case CMD_VOL:
        apply_volume_locked(c->arg);
        break;
    default:
        break;
    }

    if (do_play && play_idx >= 0 && play_idx < s_count) {
        snprintf(path, sizeof(path), "%s", s_ent[play_idx].path);
        snprintf(name, sizeof(name), "%s", s_ent[play_idx].name);
    }
    if (!do_play && !do_pause && !do_resume && !do_rescan && c->cmd != CMD_VOL) {
        ESP_LOGW(TAG, "命令 %d 无动作（曲目 %d 首，index=%d）", c->cmd, s_count, s_index);
    }
    xSemaphoreGive(s_mu);

    if (do_rescan) {
        rescan_tracks();
        return;
    }

    if (do_play) {
        if (path[0]) play_file(path, name, play_idx);
    } else if (do_pause) {
        esp_err_t err = s_player ? esp_audio_simple_player_pause(s_player) : ESP_FAIL;
        ESP_LOGI(TAG, "pause -> %s（停在 %u ms）", esp_err_to_name(err),
                 (unsigned)elapsed_ms_locked());
        if (err == ESP_OK) {
            /* 音频时钟不用收尾：暂停后不再有 PCM 写入，字节数自然不再增长 */
            xSemaphoreTake(s_mu, portMAX_DELAY);
            s_clock   = false;
            s_playing = false;
            s_paused  = true;
            s_gen++;
            xSemaphoreGive(s_mu);
        }
    } else if (do_resume) {
        esp_err_t err = s_player ? esp_audio_simple_player_resume(s_player) : ESP_FAIL;
        ESP_LOGI(TAG, "resume -> %s（从 %u ms 继续）", esp_err_to_name(err),
                 (unsigned)elapsed_ms_locked());
        if (err == ESP_OK) {
            xSemaphoreTake(s_mu, portMAX_DELAY);
            s_run_tick = xTaskGetTickCount();
            s_clock    = true;
            s_playing  = true;
            s_paused   = false;
            s_gen++;
            xSemaphoreGive(s_mu);
        }
    }
}

/* ---------------- 后台任务 ---------------- */
static void audio_task(void * arg)
{
    (void)arg;

    /* ------------------------------------------------------------------
     * 【为什么这里不再先调 ensure_audio()】
     * esp_audio_simple_player_new 会从「内部 RAM」吃掉约 88 KB（GMF 的
     * pipeline pool 全部走内部堆）。上电就建它，内部堆只剩 82 KB，之后
     * SDMMC 的 DMA 描述符、Wi-Fi 的 STA 结构全部 alloc 失败，实测串口：
     *   E SD_HOST: no mem for dma descriptors
     *   E SD_HOST: no mem for sd host controller context
     * 结果就是「永远未插卡」+「Wi-Fi 永远正在扫描」。
     * 所以启动阶段只做「挂卡 + 扫曲目」（总共几 KB），codec 与解码器
     * 交给 play_file() -> ensure_audio() 按需创建。
     * ------------------------------------------------------------------ */

    /* 2) SD 卡：未插卡就等，不阻塞 UI；热拔卡也回到这里重新挂载。 */
mount_retry:
    ;
    bool warned = false;
    for (;;) {
        if (bsp_sdcard_mount() == ESP_OK) break;

        /* BSP 内部已改成「失败先 sdmmc_host_deinit() 再重试」，这里再兜一次
         * unmount：避免上一轮失败残留的 VFS 挂载点。 */
        bsp_sdcard_unmount();

        xSemaphoreTake(s_mu, portMAX_DELAY);
        s_mounted = false;
        set_reason_locked(UI_MUSIC_NO_SD, "mount failed");
        xSemaphoreGive(s_mu);

        if (!warned) {
            ESP_LOGW(TAG, "未检测到 SD 卡（需 FAT32），后台每 5s 重试一次");
            warned = true;
        }

        /* 「重扫」按钮可以立刻催一次，不用等满 5s */
        bool force = false;
        sd_cmd_t tmp;
        while (xQueueReceive(s_cmdq, &tmp, 0) == pdTRUE) {
            if (tmp.cmd == CMD_RESCAN) force = true;
        }
        if (!force) vTaskDelay(pdMS_TO_TICKS(5000));
    }
    xSemaphoreTake(s_mu, portMAX_DELAY);
    s_mounted = true;
    xSemaphoreGive(s_mu);
    ESP_LOGI(TAG, "SD 卡已挂载于 %s（内部堆剩 %u B）", BSP_SDCARD_MOUNT_POINT,
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));

    /* 3) 扫描曲目。曲单内存只分配一次，插拔卡不能重复泄漏。 */
    if (!s_ent) {
        /* 完整曲单约 48 KiB，只允许放 PSRAM。显示双帧缓冲本来就依赖
         * PSRAM；若这里都分不到，应只降级音乐功能，不能反噬内部 RAM。 */
        s_ent = heap_caps_malloc(sizeof(sd_ent_t) * MAX_ENTRIES, MALLOC_CAP_SPIRAM);
    }
    if (!s_ent) {
        ESP_LOGE(TAG, "曲目表内存不足");
        xSemaphoreTake(s_mu, portMAX_DELAY);
        set_reason_locked(UI_MUSIC_INIT_FAIL, "no mem for playlist");
        xSemaphoreGive(s_mu);
    } else {
        rescan_tracks();
        xSemaphoreTake(s_mu, portMAX_DELAY);
        s_playing = false;
        s_paused  = false;
        s_clock   = false;
        xSemaphoreGive(s_mu);
    }

    /* 4) 命令循环（500ms 超时用于播放监督和 SD 健康检查） */
    sd_cmd_t cmd;
    TickType_t last_sd_check = xTaskGetTickCount();
    int sd_errors = 0;
    for (;;) {
        if (xQueueReceive(s_cmdq, &cmd, pdMS_TO_TICKS(500)) == pdTRUE) {
            handle_cmd(&cmd);
        }

        TickType_t now = xTaskGetTickCount();
        if ((now - last_sd_check) >= pdMS_TO_TICKS(1000)) {
            last_sd_check = now;
            sdmmc_card_t * card = bsp_sdcard_get_handle();
            esp_err_t card_err = card ? sdmmc_get_status(card) : ESP_ERR_INVALID_STATE;
            if (card_err == ESP_OK) {
                sd_errors = 0;
            } else if (++sd_errors >= 2) {
                /* 连续两次失败才判定拔出，滤掉总线瞬时错误。必须先停 pipeline，
                 * 让它关闭文件，再卸载 VFS；停止失败时保留挂载并重试。 */
                ESP_LOGW(TAG, "SD 卡状态异常：%s，准备停止播放并重新挂载",
                         esp_err_to_name(card_err));
                if (!player_stop_and_wait()) {
                    sd_errors = 0;
                    continue;
                }
                discard_stale_eof();
                bsp_sdcard_unmount();

                xSemaphoreTake(s_mu, portMAX_DELAY);
                s_mounted = false;
                s_playing = false;
                s_paused  = false;
                s_clock   = false;
                s_count   = 0;
                s_index   = -1;
                s_title[0] = '\0';
                set_reason_locked(UI_MUSIC_NO_SD, "card removed");
                xSemaphoreGive(s_mu);
                goto mount_retry;
            }
        }

        /* 监督：显示在播、但 3 秒还没往 codec 写过一帧 PCM，说明解码/输出链路
         * 没跑起来（而不是「用户听不见」）。这种静默失败以前完全看不出来。
         * 判据用墙钟——音频时钟这时候本来就是 0，不能拿来判超时。 */
        xSemaphoreTake(s_mu, portMAX_DELAY);
        bool check = s_playing && s_clock && s_out_ok == 0 &&
                     (xTaskGetTickCount() - s_run_tick) >= pdMS_TO_TICKS(3000);
        char detail[64];
        snprintf(detail, sizeof(detail), "no pcm out (out_err=%u)", (unsigned)s_out_err);
        if (check) {
            s_playing = false;
            s_clock   = false;
            set_reason_locked(UI_MUSIC_PLAY_FAIL, detail);
        }
        xSemaphoreGive(s_mu);
        if (check) {
            ESP_LOGE(TAG, "播放 3 秒仍未输出任何 PCM：停止解码器并标记失败");
            if (!player_stop_and_wait()) {
                ESP_LOGE(TAG, "异常播放器未能停止，等待用户重试或拔卡恢复");
            }
            discard_stale_eof();
        }
    }
}

/* ---------------- 对外接口 ---------------- */
int sd_player_init(void)
{
    if (s_audio_task) return 0;

    if (!s_mu)   s_mu   = xSemaphoreCreateMutex();
    if (!s_cmdq) s_cmdq = xQueueCreate(8, sizeof(sd_cmd_t));
    if (!s_mu || !s_cmdq) return -1;

    TaskHandle_t task = NULL;
    if (xTaskCreatePinnedToCore(audio_task, "sd_music", 8192, NULL, 4, &task, 1) != pdPASS) {
        return -2;   /* 不用 s_mu 当已启动标志，下次调用仍可重试创建任务 */
    }
    s_audio_task = task;
    return 0;
}

void sd_player_get(ui_music_info_t * out)
{
    if (!out) return;
    memset(out, 0, sizeof(*out));
    if (!s_mu || !s_audio_task) return;

    /* 正常临界区只有内存操作，20ms 已很宽裕。若未来某个异常路径长期占锁，
     * UI 也不能被 portMAX_DELAY 一起拖死，退回上一份快照继续渲染。 */
    if (xSemaphoreTake(s_mu, pdMS_TO_TICKS(20)) != pdTRUE) {
        *out = s_last_snapshot;
        return;
    }
    uint32_t ems = elapsed_ms_locked();
    uint32_t dms = duration_ms_locked();
    out->mounted  = s_mounted;
    out->ready    = (s_count > 0) && (s_player != NULL);
    out->playing  = s_playing;
    out->paused   = s_paused;
    out->index    = (s_index < 0) ? 0 : s_index;
    out->count    = s_count;
    out->volume   = s_volume;
    out->elapsed_ms  = ems;
    out->duration_ms = dms;
    out->elapsed  = (int)(ems / 1000);
    out->duration = (int)(dms / 1000);
    out->gen      = s_gen;
    out->reason   = s_reason;
    memcpy(out->title,  s_title,  sizeof(out->title));
    memcpy(out->detail, s_detail, sizeof(out->detail));
    s_last_snapshot = *out;
    xSemaphoreGive(s_mu);
}

static void post(int cmd, int arg)
{
    sd_cmd_t c = { .cmd = cmd, .arg = arg };
    if (s_cmdq && s_audio_task) xQueueSend(s_cmdq, &c, pdMS_TO_TICKS(100));
}

void sd_player_toggle(void) { post(CMD_TOGGLE, 0); }
void sd_player_prev(void)   { post(CMD_PREV, 0);   }
void sd_player_next(void)   { post(CMD_NEXT, 0);   }
void sd_player_rescan(void) { post(CMD_RESCAN, 0); }
void sd_player_set_volume(int vol) { post(CMD_VOL, vol); }

#endif /* UI_SIM */
