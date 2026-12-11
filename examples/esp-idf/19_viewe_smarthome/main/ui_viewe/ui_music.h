/**
 * @file ui_music.h
 * @brief 音乐播放的 UI 适配层（真机 = SD 卡 MP3；PC 渲染器 = 内置演示曲单）
 *
 * 页面只依赖这一层，不关心背后是 SD 卡解码器还是演示数据：
 *   ui_music_get() 取当前快照，ui_music_toggle()/prev()/next() 发控制命令。
 * 真机后端在 sd_player.c，PC 端由本文件的 UI_SIM 分支提供演示数据，
 * 因此同一份 UI 源码在 PC 上也能编译、渲染、点按验证。
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UI_MUSIC_NAME_MAX 64

/* 播放不可用时的原因：界面据此显示具体提示，
 * 而不是把所有失败都笼统显示成「未检测到 SD 卡」。 */
typedef enum {
    UI_MUSIC_OK = 0,        /* 正常 */
    UI_MUSIC_NO_SD,         /* 卡没插 / 挂载失败 */
    UI_MUSIC_NO_FILE,       /* 卡里没有 mp3 */
    UI_MUSIC_INIT_FAIL,     /* codec 或解码器初始化失败 */
    UI_MUSIC_PLAY_FAIL,     /* 打开 / 解码该文件失败 */
} ui_music_reason_t;

typedef struct {
    bool     mounted;                /* SD 卡已挂载 */
    bool     ready;                  /* 可播放（有曲目且播放器就绪） */
    bool     playing;                /* 正在出声 */
    bool     paused;                 /* 已暂停（有曲目、未出声） */
    int      index;                  /* 当前曲目下标，从 0 开始 */
    int      count;                  /* 曲目总数 */
    int      volume;                 /* 音量 0-100 */
    int      elapsed;                /* 已播秒数（= elapsed_ms / 1000） */
    int      duration;               /* 总秒数（= duration_ms / 1000），0 = 未知 */
    /* 毫秒精度的播放位置：由「真正写进 codec 的 PCM 字节数」换算，
     * 也就是音频时钟。用它算进度百分比，进度条不会一秒钟跳一格，
     * 解码/SD 读取卡顿时也不会像墙钟那样一直往前跑。 */
    uint32_t elapsed_ms;
    /* 毫秒精度总时长：解析 MP3 的 Xing/Info/VBRI 帧数得到，VBR 文件同样准。 */
    uint32_t duration_ms;
    unsigned gen;                    /* 曲单/曲目/状态变化计数 */
    ui_music_reason_t reason;        /* 不可播放的原因 */
    char     title[UI_MUSIC_NAME_MAX];   /* 当前曲名（文件名去掉 .mp3） */
    char     detail[64];                 /* 失败细节（串口日志用，界面不显示） */
} ui_music_info_t;

/* 启动后端：真机在后台任务里初始化 codec / 挂载 SD / 扫描曲目，立即返回。
 * 必须在 lv_init() 之后、UI 构建之前调用一次。 */
void ui_music_start(void);

/* UI 就绪后调用：启动 200ms 轮询定时器，把后端状态镜像进 ui_state 并刷新界面 */
void ui_music_attach_ui(void);

/* 取当前状态快照（线程安全，任何上下文都可调用） */
void ui_music_get(ui_music_info_t * out);

/* 控制：播放/暂停、上一首、下一首、音量 */
void ui_music_toggle(void);
void ui_music_prev(void);
void ui_music_next(void);
void ui_music_rescan(void);          /* 重新扫描 SD（插卡后 / 换卡后） */
void ui_music_set_volume(int vol);

#ifdef __cplusplus
}
#endif
