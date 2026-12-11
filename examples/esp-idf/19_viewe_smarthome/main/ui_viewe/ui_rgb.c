/**
 * @file ui_rgb.c
 * @brief 三盏灯的 HSV 色彩模型 + 混色 + 板载 RGB 灯输出
 */
#include "ui_rgb.h"
#include "ui_state.h"
#include "ui_i18n.h"

/* 预设色（顺序与 ui_i18n.c 的 PRESET_NAME 一致） */
static const int PRESET_HUE[UI_COLOR_PRESET_COUNT] = {
    32, 40, 48, 12, 340, 40, 110, 195, 225, 275,
};
static const int PRESET_SAT[UI_COLOR_PRESET_COUNT] = {
    28, 10,  3, 72,  55, 88,  62,  66,  72,  62,
};

static ui_rgb_out_cb_t s_out_cb;

static inline int clampi(int v, int lo, int hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

void ui_rgb_bind_out(ui_rgb_out_cb_t cb)
{
    s_out_cb = cb;
    ui_rgb_sync_led();
}

uint32_t ui_rgb_hsv_to_rgb(int hue, int sat, int val)
{
    hue = ((hue % 360) + 360) % 360;
    sat = clampi(sat, 0, 100);
    val = clampi(val, 0, 100);

    int v255 = val * 255 / 100;
    int s255 = sat * 255 / 100;
    int region = hue / 60;
    int rem = hue % 60;                       /* 0..59 */
    int p = v255 * (255 - s255) / 255;
    int q = v255 * (255 - s255 * rem / 60) / 255;
    int t = v255 * (255 - s255 * (60 - rem) / 60) / 255;

    int r, g, b;
    switch (region) {
    case 0:  r = v255; g = t;    b = p;    break;
    case 1:  r = q;    g = v255; b = p;    break;
    case 2:  r = p;    g = v255; b = t;    break;
    case 3:  r = p;    g = q;    b = v255; break;
    case 4:  r = t;    g = p;    b = v255; break;
    default: r = v255; g = p;    b = q;    break;
    }
    return ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

uint32_t ui_rgb_preset_color(int preset)
{
    if (preset < 0 || preset >= UI_COLOR_PRESET_COUNT) return 0;
    return ui_rgb_hsv_to_rgb(PRESET_HUE[preset], PRESET_SAT[preset], 100);
}

uint32_t ui_rgb_room_color(int room)
{
    ui_state_t * st = ui_state();
    if (room < 0 || room >= UI_LIGHT_COUNT) return 0;
    if (!st->light_on[room] || st->light_br[room] <= 0) return 0;
    return ui_rgb_hsv_to_rgb(st->light_hue[room], st->light_sat[room],
                             st->light_br[room]);
}

void ui_rgb_room_set(int room, int hue, int sat)
{
    ui_state_t * st = ui_state();
    if (room < 0 || room >= UI_LIGHT_COUNT) return;
    st->light_hue[room] = ((hue % 360) + 360) % 360;
    st->light_sat[room] = clampi(sat, 0, 100);
    if (!st->light_on[room] && st->light_br[room] <= 0) {
        st->light_br[room] = 60;             /* 关着灯拖色也顺手点亮，避免"调了没反应" */
    }
    if (!st->light_on[room]) st->light_on[room] = true;
    if (st->light_br[room] <= 0) st->light_br[room] = 60;
}

void ui_rgb_room_set_preset(int room, int preset)
{
    if (preset < 0 || preset >= UI_COLOR_PRESET_COUNT) return;
    ui_rgb_room_set(room, PRESET_HUE[preset], PRESET_SAT[preset]);
}

int ui_rgb_room_preset(int room)
{
    ui_state_t * st = ui_state();
    if (room < 0 || room >= UI_LIGHT_COUNT) return -1;
    for (int i = 0; i < UI_COLOR_PRESET_COUNT; i++) {
        int dh = st->light_hue[room] - PRESET_HUE[i];
        if (dh > 180)  dh -= 360;
        if (dh < -180) dh += 360;
        if (dh > -7 && dh < 7 && st->light_sat[room] >= PRESET_SAT[i] - 8 &&
            st->light_sat[room] <= PRESET_SAT[i] + 8) {
            return i;
        }
    }
    return -1;
}

void ui_rgb_apply_mood(int mood)
{
    ui_state_t * st = ui_state();
    if (mood < 0 || mood >= UI_GLOW_COUNT) return;
    st->glow = mood;
    for (int i = 0; i < UI_LIGHT_COUNT; i++) {
        st->light_br[i]  = ui_glow_br[mood][i];
        st->light_hue[i] = ui_glow_hue[mood][i];
        st->light_sat[i] = ui_glow_sat[mood][i];
        st->light_on[i]  = true;
    }
}

void ui_rgb_apply_scene(int scene)
{
    ui_state_t * st = ui_state();

    switch (scene) {
    case 0:  ui_rgb_apply_mood(0); break;                 /* 回家：暖光 */
    case 1:                                               /* 离家：全关 */
        for (int i = 0; i < UI_LIGHT_COUNT; i++) st->light_on[i] = false;
        break;
    case 2:  ui_rgb_apply_mood(3); break;                 /* 观影：深蓝低亮 */
    case 3:  ui_rgb_apply_mood(1); break;                 /* 起床：自然光 */
    case 4:  ui_rgb_apply_mood(1); break;                 /* 会客：明亮自然 */
    case 5:  ui_rgb_apply_mood(2); break;                 /* 睡眠：夜灯 5% */
    default: return;
    }
}

uint32_t ui_rgb_mixed(void)
{
    ui_state_t * st = ui_state();
    long ar = 0, ag = 0, ab = 0;
    int  wsum = 0;
    int  max_br = 0;

    for (int i = 0; i < UI_LIGHT_COUNT; i++) {
        if (!st->light_on[i] || st->light_br[i] <= 0) continue;
        uint32_t c = ui_rgb_hsv_to_rgb(st->light_hue[i], st->light_sat[i], 100);
        int w = st->light_br[i];
        ar += (long)((c >> 16) & 0xFF) * w;
        ag += (long)((c >> 8) & 0xFF) * w;
        ab += (long)(c & 0xFF) * w;
        wsum += w;
        if (st->light_br[i] > max_br) max_br = st->light_br[i];
    }
    if (wsum == 0) return 0;

    /* 加权平均得到"全屋氛围色"，再按最亮那盏灯的亮度收一档，
     * 这样夜灯模式整条灯带会更暗，而不是一直满亮。 */
    int scale = max_br * 235 / 100;
    if (scale <= 0) return 0;
    int r = (int)(ar / wsum) * scale / 255;
    int g = (int)(ag / wsum) * scale / 255;
    int b = (int)(ab / wsum) * scale / 255;
    return ((uint32_t)clampi(r, 0, 255) << 16) |
           ((uint32_t)clampi(g, 0, 255) << 8) |
           (uint32_t)clampi(b, 0, 255);
}

void ui_rgb_sync_led(void)
{
    if (!s_out_cb) return;
    uint32_t c = ui_rgb_mixed();
    s_out_cb((uint8_t)((c >> 16) & 0xFF), (uint8_t)((c >> 8) & 0xFF),
             (uint8_t)(c & 0xFF));
}
