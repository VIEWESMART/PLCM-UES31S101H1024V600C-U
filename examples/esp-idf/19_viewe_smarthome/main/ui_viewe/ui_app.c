/**
 * @file ui_app.c
 * @brief 应用入口：构建 5 个页面 + 页面切换 + 语言切换时的整界面重建
 *
 * 性能说明：
 *  本工程采用 BSP 的 DOUBLE_DIRECT 全帧直写模式，整屏 Move 动画会让每一帧
 *  都重新绘制整屏控件（大图 / 阴影 / 弧 / 图表），实测明显掉帧。
 *  因此切换默认改为即时加载（一次重绘完成）。若想要过渡效果，把 UI_PAGE_ANIM_MS
 *  改成 120 即启用 120ms 淡入，代价远低于 Move 位移。
 */
#include "ui_app.h"
#include "ui_statusbar.h"
#include "ui_common.h"
#include "ui_state.h"
#include "ui_music.h"
#include "ui_net.h"
#include "page_home.h"
#include "page_light.h"
#include "page_air.h"
#include "page_scene.h"
#include "page_settings.h"

#ifndef UI_PAGE_ANIM_MS
#define UI_PAGE_ANIM_MS 0
#endif

static lv_obj_t * s_screens[UI_PAGE_COUNT];
static ui_page_t  s_current = UI_PAGE_HOME;
static bool       s_ticker_on;

static void build_pages(void)
{
    s_screens[UI_PAGE_HOME]     = page_home_create();
    s_screens[UI_PAGE_LIGHT]    = page_light_create();
    s_screens[UI_PAGE_AIR]      = page_air_create();
    s_screens[UI_PAGE_SCENE]    = page_scene_create();
    s_screens[UI_PAGE_SETTINGS] = page_settings_create();
}

void ui_app_create(void)
{
    ui_state();                       /* 确保共享状态在页面构建前完成初始化 */
    build_pages();

    s_current = UI_PAGE_HOME;
    lv_screen_load(s_screens[UI_PAGE_HOME]);

    if (!s_ticker_on) {
        ui_state_start_ticker();      /* 滤芯消耗的演示时钟（只建一次） */
        s_ticker_on = true;
    }

    /* SD 卡音乐：启动 200ms 状态轮询（语言切换重建页面时不会重复创建） */
    ui_music_attach_ui();

    /* 网络状态 1s 轮询 + 顶栏实时时钟 */
    ui_net_attach();
    ui_statusbar_start_clock();
}

void ui_app_goto(ui_page_t page)
{
    if (page >= UI_PAGE_COUNT || page == s_current) return;
    if (s_screens[page] == NULL) return;    /* 页面尚未创建（防御） */

    s_current = page;
#if UI_PAGE_ANIM_MS > 0
    lv_screen_load_anim(s_screens[page], LV_SCR_LOAD_ANIM_FADE_ON,
                        UI_PAGE_ANIM_MS, 0, false);
#else
    lv_screen_load(s_screens[page]);
#endif
    /* 后台页在不可见期间不参与刷新（ui_state_notify 会跳过它们），
     * 所以切进来的这一帧必须补一次，把这段时间累积的状态变化全部落到界面上。 */
    ui_state_notify();
}

/* ---------------- 整界面重建（语言切换） ---------------- */
static void rebuild_task(void * arg)
{
    (void)arg;

    /* 先挂一张空白过渡屏：删除旧页面时显示系统始终有一个有效屏幕，
     * 否则删到当前屏的瞬间 active screen 会变成 NULL。 */
    lv_obj_t * blank = ui_base_screen();
    lv_screen_load(blank);

    ui_statusbar_reset();          /* 旧顶栏马上被删，先清空登记表 */
    ui_state_reset_subscribers();  /* 旧页面对象即将释放，订阅表里的屏幕指针同步作废 */

    for (int i = 0; i < UI_PAGE_COUNT; i++) {
        if (s_screens[i]) {
            lv_obj_delete(s_screens[i]);
            s_screens[i] = NULL;
        }
    }

    build_pages();                         /* 新语言下重新生成所有文案 */
    lv_screen_load(s_screens[s_current]);
    ui_state_notify();                     /* 新页面按当前状态对齐一次 */
    lv_obj_delete(blank);
}

void ui_app_rebuild(void)
{
    lv_async_call(rebuild_task, NULL);
}
