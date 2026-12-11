
/*
 * VIEWE SmartHome Hub UI — VIEWE UES31S043H1024V600C-U
 * 10.1" 1024x600 RGB565 · ESP32-S31 · LVGL 9.5
 *
 * 沿用本仓库 18_lvgl 的 BSP 启动套路：
 *   bsp_display_start() -> brightness -> 先刷加载页 -> 在 display lock 内建 UI
 * LV_OS_NONE 时 LVGL 没有内部锁，必须与刷新任务互斥，所以 UI 构建整段包在
 * bsp_display_lock()/unlock() 之间。
 */
#include "bsp/esp-bsp.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"

#include "lvgl.h"
#include "ui_app.h"
#include "ui_music.h"
#include "ui_net.h"        /* ui_net_info_t：等 Wi-Fi 初始化完成的判据 */
#include "ui_net_port.h"
#include "ui_state.h"
#include "ui_fonts.h"   /* UI_FONT_20：工程自带字库（含 ASCII），不依赖 LVGL 内置字体开关 */

static const char *TAG = "viewe_ui";

/* 复位原因名字。现场「连 Wi-Fi 就重启」靠这一行定性：
 *   PANIC       → 有异常/abort，看紧邻的 backtrace
 *   TASK_WDT    → 某任务饿死（触摸 ISR 风暴、CPU 被占满）
 *   INT_WDT     → 中断里死循环
 *   BROWNOUT    → 电源跌落（射频功放电流冲击），与软件无关
 *   POWERON/SW  → 掉电或主动复位 */
static const char *reset_reason_name(esp_reset_reason_t r)
{
    switch (r) {
    case ESP_RST_POWERON:    return "POWERON";
    case ESP_RST_EXT:        return "EXT_PIN";
    case ESP_RST_SW:         return "SOFTWARE";
    case ESP_RST_PANIC:      return "PANIC";
    case ESP_RST_INT_WDT:    return "INT_WDT";
    case ESP_RST_TASK_WDT:   return "TASK_WDT";
    case ESP_RST_WDT:        return "OTHER_WDT";
    case ESP_RST_DEEPSLEEP:  return "DEEPSLEEP";
    case ESP_RST_BROWNOUT:   return "BROWNOUT";
    case ESP_RST_SDIO:       return "SDIO";
    case ESP_RST_USB:        return "USB";
    case ESP_RST_JTAG:       return "JTAG";
    case ESP_RST_EFUSE:      return "EFUSE";
    case ESP_RST_PWR_GLITCH: return "POWER_GLITCH";
    case ESP_RST_CPU_LOCKUP: return "CPU_LOCKUP";
    default:                 return "UNKNOWN";
    }
}

/* ------------------------------------------------------------------
 * 渲染性能观测
 * ------------------------------------------------------------------
 * 挂在显示对象的 RENDER_START / RENDER_READY 上，统计「一帧从开始绘制到
 * 真正提交上屏（含等待 VSYNC 交换）」的耗时。静默期 LVGL 不产生脏区、
 * 根本不发这两个事件，所以这份日志只在真正画帧时出现，不会刷屏。
 *
 * 判定标准（1024x600 @PCLK 40MHz，一帧屏扫描约 21ms）：
 *   - 单帧均值 ~20ms、峰值 <35ms  → 已经贴着 VSYNC 上限，交互是跟手的；
 *   - 均值 >50ms                  → 渲染本身是瓶颈（阴影 / 大图 / 全屏重绘）；
 *   - fps 明显低于 40 而帧耗时很低 → 定时器周期太长（LV_DEF_REFR_PERIOD）。
 * 交付版可把 UI_PERF_LOG 置 0 关掉。 */
#define UI_PERF_LOG 1
#if UI_PERF_LOG
#define UI_PERF_WIN_MS 5000

static int64_t  s_pr_t0;
static bool     s_pr_timing;
static uint32_t s_pr_n;
static uint32_t s_pr_sum_us;
static uint32_t s_pr_max_us;

static void perf_render_start(lv_event_t * e)
{
    (void)e;
    s_pr_t0     = esp_timer_get_time();
    s_pr_timing = true;
}

static void perf_render_ready(lv_event_t * e)
{
    (void)e;
    if (!s_pr_timing) return;
    s_pr_timing = false;

    const uint32_t us = (uint32_t)(esp_timer_get_time() - s_pr_t0);
    s_pr_n++;
    s_pr_sum_us += us;
    if (us > s_pr_max_us) s_pr_max_us = us;
}

static void perf_report_cb(lv_timer_t * t)
{
    (void)t;
    if (s_pr_n == 0) return;            /* 静止不画帧，不输出 */

    const uint32_t n      = s_pr_n;
    const uint32_t avg_us = s_pr_sum_us / n;

    ESP_LOGI(TAG, "UI 渲染 %.1fs：%.1f fps，单帧均 %u.%u ms，峰 %u ms",
             UI_PERF_WIN_MS / 1000.0,
             (double)n * 1000.0 / (double)UI_PERF_WIN_MS,
             (unsigned)(avg_us / 1000), (unsigned)((avg_us % 1000) / 100),
             (unsigned)(s_pr_max_us / 1000));

    s_pr_n = 0;
    s_pr_sum_us = 0;
    s_pr_max_us = 0;
}

static void ui_perf_attach(lv_display_t * disp)
{
    lv_display_add_event_cb(disp, perf_render_start, LV_EVENT_RENDER_START, NULL);
    lv_display_add_event_cb(disp, perf_render_ready, LV_EVENT_RENDER_READY, NULL);
    lv_timer_create(perf_report_cb, UI_PERF_WIN_MS, NULL);
}
#else
static void ui_perf_attach(lv_display_t * disp) { (void)disp; }
#endif

/* ------------------------------------------------------------------
 * 【临时自检，交付前必须置 0】UI_SELFTEST
 * 本机无法注入触摸，为了量出「真实交互下的帧耗时 / fps」以及确认
 * 「按播放不再因内部 RAM 不足重启」，这段会在启动后自动：
 *   1) 等 9s（Wi-Fi / SD 就绪）-> sd_player_toggle() 播第一首；
 *   2) 播 12s 让播放器彻底建起来；
 *   3) 连续切页 10 轮（每页停 700ms，切页带滑动动画 = 连续全屏重绘）。
 * 全程日志里看 UI 渲染 xx fps / 单帧均 xx ms 与是否有 OOM。
 * 量完把 UI_SELFTEST 改回 0 重编即可，不留任何运行时代码。
 * ------------------------------------------------------------------ */
#define UI_SELFTEST 0
#if UI_SELFTEST

/* 递归把整棵树的投影宽度清零 / 隐藏全部图片，用于 A/B 定位绘制开销来源 */
static void walk_shadow_off(lv_obj_t * o)
{
    lv_obj_set_style_shadow_width(o, 0, 0);
    const uint32_t n = lv_obj_get_child_count(o);
    for (uint32_t i = 0; i < n; i++) walk_shadow_off(lv_obj_get_child(o, i));
}

static void walk_images_hide(lv_obj_t * o, bool hide)
{
    if (lv_obj_check_type(o, &lv_image_class)) {
        if (hide) lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
        else      lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
    }
    const uint32_t n = lv_obj_get_child_count(o);
    for (uint32_t i = 0; i < n; i++) walk_images_hide(lv_obj_get_child(o, i), hide);
}

static long long measure_full_redraw(void)
{
    const int64_t t0 = esp_timer_get_time();
    if (bsp_display_lock(500)) {
        lv_obj_invalidate(lv_screen_active());
        lv_refr_now(NULL);
        bsp_display_unlock();
    }
    return (esp_timer_get_time() - t0) / 1000;
}

static void selftest_task(void * arg)
{
    (void)arg;

    vTaskDelay(pdMS_TO_TICKS(6000));

    /* 固定停在首页做 A/B：基线 -> 关投影 -> 藏图片 */
    if (bsp_display_lock(500)) {
        ui_app_goto(UI_PAGE_HOME);
        bsp_display_unlock();
    }
    vTaskDelay(pdMS_TO_TICKS(900));

    for (int k = 0; k < 3; k++) {
        ESP_LOGI(TAG, "SELFTEST 基线        整屏 %lld ms", measure_full_redraw());
        vTaskDelay(pdMS_TO_TICKS(150));
    }

    if (bsp_display_lock(500)) {
        walk_shadow_off(lv_screen_active());
        bsp_display_unlock();
    }
    vTaskDelay(pdMS_TO_TICKS(300));
    for (int k = 0; k < 3; k++) {
        ESP_LOGI(TAG, "SELFTEST 无投影      整屏 %lld ms", measure_full_redraw());
        vTaskDelay(pdMS_TO_TICKS(150));
    }

    if (bsp_display_lock(500)) {
        walk_images_hide(lv_screen_active(), true);
        bsp_display_unlock();
    }
    vTaskDelay(pdMS_TO_TICKS(300));
    for (int k = 0; k < 3; k++) {
        ESP_LOGI(TAG, "SELFTEST 无投影无图  整屏 %lld ms", measure_full_redraw());
        vTaskDelay(pdMS_TO_TICKS(150));
    }

    /* 复原：直接整页重建，避免把手改过的样式留在界面上 */
    ui_app_rebuild();
    ESP_LOGI(TAG, "SELFTEST: 结束");
    vTaskDelete(NULL);
}
#endif

/* 设置页的「屏幕亮度」滑条通过回调真正调节背光（PWM），
 * 未注册时 UI 仍可运行，PC 端渲染器也能编译这份源码。 */
static void backlight_cb(int percent)
{
    esp_err_t err = bsp_display_brightness_set(percent);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "bsp_display_brightness_set(%d) -> %d", percent, err);
    }
}

static lv_obj_t * s_splash = NULL;

#if 0 /* 纯白亮度测试：把 app_main 里的 ui_app_create() 换成 show_white_screen() */
static void show_white_screen(void)
{
    lv_obj_t *scr = lv_screen_active();
    lv_obj_clean(scr);
    lv_obj_set_scrollbar_mode(scr, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_style_bg_color(scr, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(scr, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(scr, 0, LV_PART_MAIN);
}
#endif

/* 进入正式界面前的过渡页，避免上电后长时间黑屏 */
static void show_loading_splash(void)
{
    if (!bsp_display_lock(0)) {
        return;
    }

    s_splash = lv_obj_create(NULL);
    lv_obj_remove_style_all(s_splash);
    lv_obj_set_size(s_splash, lv_pct(100), lv_pct(100));
    lv_obj_set_style_bg_color(s_splash, lv_color_hex(0xF4F0E9), 0);
    lv_obj_set_style_bg_opa(s_splash, LV_OPA_COVER, 0);

    lv_obj_t *bar = lv_obj_create(s_splash);
    lv_obj_remove_style_all(bar);
    lv_obj_set_size(bar, 120, 120);
    lv_obj_set_style_radius(bar, 60, 0);
    lv_obj_set_style_bg_color(bar, lv_color_hex(0xE0813C), 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    lv_obj_center(bar);

    lv_obj_t *lab = lv_label_create(s_splash);
    lv_label_set_text(lab, "VIEWE");
    lv_obj_set_style_text_color(lab, lv_color_white(), 0);
    lv_obj_set_style_text_font(lab, UI_FONT_20, 0);
    lv_obj_align(lab, LV_ALIGN_CENTER, 0, 0);

    lv_screen_load(s_splash);

    bsp_display_unlock();
}

void app_main(void)
{
    /* 复位原因先打，早于任何初始化：一次上电就能看清上一次是怎么没的。
     * 同时给出内部 RAM 余量 —— Wi-Fi 初始化要 60 KB 量级，若这里只剩
     * 十几 KB，「连 Wi-Fi 就重启」就是内存问题而不是触摸中断。 */
    const esp_reset_reason_t rr = esp_reset_reason();
    ESP_LOGW(TAG, "boot: reset=%s(%d) int_free=%u int_largest=%u",
             reset_reason_name(rr), (int)rr,
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
             (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));

    /* NVS 必须在任何任务之前初始化：Wi-Fi 凭据、PHY 校准、codec 配置都用它。
     * 放在这里而不是 net_task 里，可避免网络任务起来时的 NVS 擦/写
     * 与 audio_task 挂载 SD 卡撞在同一段时间（flash 写期间 cache 被禁用）。 */
    esp_err_t nvs_err = nvs_flash_init();
    if (nvs_err == ESP_ERR_NVS_NO_FREE_PAGES ||
        nvs_err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        nvs_err = nvs_flash_init();
    }
    if (nvs_err != ESP_OK) {
        /* NVS 起不来：Wi-Fi 凭据 / PHY 校准数据都读不到，net_task 会失败。
         * UI 其余功能不受影响，但必须留下明确线索，不能静默没网。 */
        ESP_LOGE(TAG, "nvs_flash_init failed: %s，Wi-Fi/时间功能将不可用",
                 esp_err_to_name(nvs_err));
    }

    lv_display_t *disp = bsp_display_start();
    if (disp == NULL) {
        ESP_LOGE(TAG, "bsp_display_start failed");
        return;
    }

    ui_perf_attach(disp);                /* 渲染帧耗时 / fps 观测（见文件头） */

    ui_set_backlight_cb(backlight_cb);   /* UI 亮度 -> 真实背光 */

    /* 板载 RGB 灯已按需求停用：不注册输出回调、不启动 RMT 任务。
     * UI 侧的灯光页 / 调色浮层 / 五档光效 / 状态色点全部保留，
     * ui_rgb_sync_led() 在回调为空时会安全地直接返回，界面照常工作。
     * 需要恢复硬件输出时：把 "rgb_led.c" 加回 main/CMakeLists.txt 的 SRCS，
     * 并在此处恢复 ui_rgb_bind_out(rgb_led_set_target) 与末尾的 rgb_led_start()。 */

    /* 先刷出加载页，再在锁里建界面 */
    show_loading_splash();
    vTaskDelay(pdMS_TO_TICKS(50));

    if (!bsp_display_lock(0)) {
        ESP_LOGE(TAG, "display lock failed");
        return;
    }

    const int64_t t0 = esp_timer_get_time();
    ui_app_create();   /* 5 个页面 + 共用状态栏/导航栏，最后 load 首页 */
    const int64_t cost_ms = (esp_timer_get_time() - t0) / 1000;

    bsp_display_unlock();

    /* 让硬件背光与设置页显示的初值保持一致 */
    ui_set_backlight(ui_state()->scr_bright);

    if (s_splash != NULL) {
        /* 首页已接管，释放过渡页对象（延迟一拍，确保画面已提交） */
        vTaskDelay(pdMS_TO_TICKS(20));
        if (bsp_display_lock(0)) {
            lv_obj_delete(s_splash);
            s_splash = NULL;
            bsp_display_unlock();
        }
    }

    /* ------------------------------------------------------------------
     * 启动顺序（本板内部 RAM 只有 170 KB，必须让 Wi-Fi 先拿）：
     *   1) UI 已经建好，用户先看到界面（不挡首屏）；
     *   2) 起 Wi-Fi：STA + NVS + PHY 校准，约 40–60 KB 内部 RAM；
     *   3) 等射频初始化跑完，再起 SD 卡 / 音频。
     *
     * 反过来（先音频）时实测串口就是这样：
     *   esp_audio_simple_player_new 一口气吃掉 88 KB 内部 RAM ->
     *   内部堆只剩 82 KB -> SDMMC 的 DMA 描述符申请不到：
     *   E SD_HOST: no mem for dma descriptors / no mem for sd host controller
     *   -> SD 卡永远「未插卡」，Wi-Fi 那边也抢不到，任务静默创建失败。
     * ------------------------------------------------------------------ */
    net_start();

    /* 等 net_task 把 esp_wifi_start() 跑完（state 从 OFF 变 IDLE / 连接中），
     * 最多 2s。这段期间 PHY 校准会写 flash，cache 短暂关闭。 */
    for (int i = 0; i < 20; i++) {
        const ui_net_info_t *n = ui_net_info();
        if (n && n->state != UI_NET_OFF) break;
        vTaskDelay(pdMS_TO_TICKS(100));
    }

    /* SD 卡 + 音频：此刻播放器还没创建，挂卡只需要几 KB 内部 RAM。
     * 播放器（那 88 KB）推迟到用户第一次按播放时才建。 */
    ui_music_start();

    ESP_LOGI(TAG, "VIEWE SmartHome UI up, %d pages built in %lld ms, 内部堆剩 %u B",
             UI_PAGE_COUNT, (long long)cost_ms,
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));

#if UI_SELFTEST
    /* 栈要给够：lv_refr_now() 是在调用者栈上跑整个渲染流程，
     * 4 KB 会直接 panic（Stack protection fault）。 */
    xTaskCreate(selftest_task, "ui_selftest", 16384, NULL, 2, NULL);
#endif
}
