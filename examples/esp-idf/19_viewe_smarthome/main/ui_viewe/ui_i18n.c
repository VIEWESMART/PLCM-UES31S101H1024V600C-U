/**
 * @file ui_i18n.c
 * @brief 文案表实现 + 双语业务数据（场景 / 情景光效 / 曲目）
 */
#include "ui_i18n.h"
#include "ui_state.h"

/* ---------------- 文案表（由 X-macro 展开，顺序与枚举严格一致） ---------------- */
static const char * const TBL_ZH[STR_COUNT] = {
#define UI_STR_ZH(id, zh, en) zh,
    UI_STR_TABLE(UI_STR_ZH)
#undef UI_STR_ZH
};

static const char * const TBL_EN[STR_COUNT] = {
#define UI_STR_EN(id, zh, en) en,
    UI_STR_TABLE(UI_STR_EN)
#undef UI_STR_EN
};

const char * tr(ui_str_t id)
{
    if (id < 0 || id >= STR_COUNT) return "";
    return (ui_state()->lang == UI_LANG_EN) ? TBL_EN[id] : TBL_ZH[id];
}

/* 语言名：两种语言下都显示各自本名，方便用户认得出 */
const char * ui_lang_name(int lang)
{
    return (lang == UI_LANG_EN) ? "English" : "中文";
}

/* ---------------- 双语业务数据 ---------------- */
static const char * const SCENE_NAME[UI_LANG_COUNT][UI_SCENE_COUNT] = {
    {"回家", "离家", "观影", "起床", "会客", "睡眠"},
    {"Home", "Away", "Movie", "Wake Up", "Guests", "Sleep"},
};

/* 英文版刻意压短，保证在 249px 宽的卡片里两行内放得下 */
static const char * const SCENE_DESC[UI_LANG_COUNT][UI_SCENE_COUNT] = {
    {"开玄关灯 · 空调 26°C · 播放歌单",
     "全屋断电 · 安防布防 · 关闭窗帘",
     "灯光调暗 15% · 幕布下降 · 静音通知",
     "窗帘渐开 · 轻音乐 · 地暖预热",
     "全屋亮起 80% · 香氛开启 · 舒缓音乐",
     "仅留夜灯 5% · 空调 27°C · 白噪音"},
    {"Lights on · AC 26°C · Music",
     "Power off · Armed · Curtains shut",
     "Dim 15% · Screen down · Silent",
     "Curtains open · Music · Heating",
     "Lights 80% · Diffuser · Music",
     "Night 5% · AC 27°C · White noise"},
};

static const char * const GLOW_NAME[UI_LANG_COUNT][UI_GLOW_COUNT] = {
    {"暖光", "自然", "夜灯", "影院", "派对"},
    {"Warm", "Natural", "Night", "Cinema", "Party"},
};

static const char * const GLOW_DESC[UI_LANG_COUNT][UI_GLOW_COUNT] = {
    {"2700K 暖白", "4000K 自然光", "2200K 夜灯", "深蓝 氛围", "多彩 派对"},
    {"2700K Warm", "4000K Natural", "2200K Night", "Deep Blue", "Party Mix"},
};

/* 单灯预设色（与 ui_rgb.c 的 PRESET 表一一对应） */
static const char * const PRESET_NAME[UI_LANG_COUNT][UI_COLOR_PRESET_COUNT] = {
    {"暖白", "中性白", "冷白", "珊瑚", "玫瑰",
     "琥珀", "森林", "湖蓝", "靛蓝", "紫罗兰"},
    {"Warm White", "Neutral", "Cool White", "Coral", "Rose",
     "Amber", "Forest", "Lagoon", "Indigo", "Violet"},
};

/* 时区（POSIX TZ 字符串在 ui_net.c，顺序必须一致） */
static const char * const TZ_NAME[UI_LANG_COUNT][UI_TZ_COUNT] = {
    {"中国 · 北京", "美国 · 纽约", "美国 · 洛杉矶", "德国 · 柏林",
     "英国 · 伦敦", "日本 · 东京", "澳大利亚 · 悉尼"},
    {"China · Beijing", "US · New York", "US · Los Angeles", "Germany · Berlin",
     "UK · London", "Japan · Tokyo", "Australia · Sydney"},
};

static const char * const WEEKDAY[UI_LANG_COUNT][7] = {
    {"周日", "周一", "周二", "周三", "周四", "周五", "周六"},
    {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"},
};

static const char * const TRACK_TITLE[UI_LANG_COUNT][UI_TRACK_COUNT] = {
    {"晴天", "稻香", "告白气球"},
    {"Sunny Day", "Rice Fragrance", "Love Confession"},
};

static const char * const TRACK_ARTIST[UI_LANG_COUNT][UI_TRACK_COUNT] = {
    {"周杰伦 · 叶惠美", "周杰伦 · 魔杰座", "周杰伦 · 床边故事"},
    {"Jay Chou · Ye Hui Mei", "Jay Chou · Capricorn", "Jay Chou · Bedtime"},
};

#define LANG_IDX()  ((ui_state()->lang == UI_LANG_EN) ? UI_LANG_EN : UI_LANG_ZH)

const char * ui_scene_name(int i)
{
    if (i < 0 || i >= UI_SCENE_COUNT) return "";
    return SCENE_NAME[LANG_IDX()][i];
}

const char * ui_scene_desc(int i)
{
    if (i < 0 || i >= UI_SCENE_COUNT) return "";
    return SCENE_DESC[LANG_IDX()][i];
}

const char * ui_glow_name(int i)
{
    if (i < 0 || i >= UI_GLOW_COUNT) return "";
    return GLOW_NAME[LANG_IDX()][i];
}

const char * ui_glow_desc(int i)
{
    if (i < 0 || i >= UI_GLOW_COUNT) return "";
    return GLOW_DESC[LANG_IDX()][i];
}

/* 场景页 / 首页格子的名字（与 ui_glow_name 同一套数据） */
const char * ui_mood_name(int i) { return ui_glow_name(i); }
const char * ui_mood_desc(int i) { return ui_glow_desc(i); }

const char * ui_color_preset_name(int i)
{
    if (i < 0 || i >= UI_COLOR_PRESET_COUNT) return "";
    return PRESET_NAME[LANG_IDX()][i];
}

const char * ui_tz_name(int i)
{
    if (i < 0 || i >= UI_TZ_COUNT) return "";
    return TZ_NAME[LANG_IDX()][i];
}

const char * ui_weekday_name(int tm_wday)
{
    if (tm_wday < 0 || tm_wday > 6) return "";
    return WEEKDAY[LANG_IDX()][tm_wday];
}

const char * ui_track_title(int i)
{
    if (i < 0 || i >= UI_TRACK_COUNT) return "";
    return TRACK_TITLE[LANG_IDX()][i];
}

const char * ui_track_artist(int i)
{
    if (i < 0 || i >= UI_TRACK_COUNT) return "";
    return TRACK_ARTIST[LANG_IDX()][i];
}
