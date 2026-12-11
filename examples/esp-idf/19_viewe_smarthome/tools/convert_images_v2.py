# -*- coding: utf-8 -*-
"""
VIEWE SmartHome Hub — 图片资源转换器 v2

与 v1 的区别：每个资源都按 UI 实际显示尺寸生成（含同一张图的多尺寸变体），
运行时不再调用 lv_image_set_scale()，避免每帧软件缩放带来的卡顿。

用法:  python convert_images_v2.py
依赖:  Pillow
"""
import os
from PIL import Image

ASSETS = r'D:\WorkBuddyData\dist\smarthome_hub\assets\web'
OUT_DIR = r'E:\idf-debuging\ues31s043h1024v600c_u\examples\esp-idf\19_viewe_smarthome\main\ui_viewe'
SWAP_16 = False   # 若成品出现红蓝反色，改为 True

# (资源名, 源文件, 目标宽, 目标高)
# 尺寸 = 代码里 ui_photo / ui_image_cover 的实际显示尺寸
IMAGES = [
    # 首页恒温器顶部横幅：内容宽 280
    ('img_banner_home',   'bg_living.jpg',     280,  60),
    # 首页音乐封面
    ('img_cover_music',   'cover.jpg',          88,  88),
    # 场景页大图：内容宽 249
    ('img_scene_home',    'scene_home.jpg',    249, 140),
    ('img_scene_away',    'scene_away.jpg',    249, 140),
    ('img_scene_movie',   'scene_movie.jpg',   249, 140),
    ('img_scene_morning', 'scene_morning.jpg', 249, 140),
    ('img_scene_guest',   'scene_guest.jpg',   249, 140),
    ('img_scene_night',   'scene_sleep.jpg',   249, 140),
    # 首页「场景」2x2 小图：(224-16)/2 = 104 x 66
    ('img_scene_home_sm',  'scene_home.jpg',   104,  66),
    ('img_scene_away_sm',  'scene_away.jpg',   104,  66),
    ('img_scene_movie_sm', 'scene_movie.jpg',  104,  66),
    ('img_scene_sleep_sm', 'scene_sleep.jpg',  104,  66),
    # 灯光页灯具大图：内容宽 249
    ('img_light_living',  'light_living.jpg',  249, 212),
    ('img_light_dining',  'light_dining.jpg',  249, 212),
    ('img_light_bed',     'light_bed.jpg',     249, 212),
    # 灯光页底部「全屋情景光效」条：容器内容高 86
    ('img_glow_bar',      'bg_living.jpg',     152,  86),
    # 空气质量页（高度受卡片内容区限制，压扁）
    ('img_air_plant',     'air_plant.jpg',     500, 160),
    ('img_air_window',    'air_window.jpg',    298,  88),
    # 设置页
    ('img_set_preview',   'set_device.jpg',    240, 170),
    ('img_set_net',       'bg_living.jpg',     274,  84),
    ('img_set_about',     'set_device.jpg',    270,  84),
]

def fit_crop(im, w, h):
    """中心裁切到目标比例后缩放（cover）"""
    tr = w / h
    iw, ih = im.size
    if iw / ih > tr:
        nw = int(ih * tr)
        im = im.crop(((iw - nw) // 2, 0, (iw - nw) // 2 + nw, ih))
    else:
        nh = int(iw / tr)
        im = im.crop((0, (ih - nh) // 2, iw, (ih - nh) // 2 + nh))
    return im.resize((w, h), Image.LANCZOS)

def rgb565(im):
    """返回 uint16_t 数组（宿主小端存放时即 RGB565 字节流）"""
    px = im.convert('RGB').load()
    w, h = im.size
    out = []
    row_cache = {}
    if SWAP_16:
        for y in range(h):
            for x in range(w):
                r, g, b = px[x, y]
                v = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
                out.append(((v & 0xFF) << 8) | (v >> 8))
    else:
        for y in range(h):
            for x in range(w):
                r, g, b = px[x, y]
                out.append(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3))
    return out, w, h

def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    h_lines, c_parts, total = [], [], 0

    for name, src, w, h in IMAGES:
        path = os.path.join(ASSETS, src)
        if not os.path.exists(path):
            print('!! 缺少素材:', src); continue
        im = fit_crop(Image.open(path), w, h)
        data, w, h = rgb565(im)
        total += len(data) * 2

        lines = ['/* %s : %dx%d RGB565 (%d KB) */' % (name, w, h, len(data) * 2 // 1024)]
        lines.append('static const uint16_t %s_data[%d] = {' % (name, len(data)))
        for i in range(0, len(data), 12):
            lines.append('    ' + ','.join('0x%04X' % v for v in data[i:i + 12]) + ',')
        lines.append('};')
        lines.append('const lv_image_dsc_t %s = {'
                     '    .header = { .magic = LV_IMAGE_HEADER_MAGIC,'
                     ' .cf = LV_COLOR_FORMAT_RGB565, .w = %d, .h = %d, .stride = %d },'
                     '    .data_size = sizeof(%s_data),'
                     '    .data = (const uint8_t *)%s_data,'
                     '};' % (name, w, h, w * 2, name, name))
        c_parts.append('\n'.join(lines))
        h_lines.append('extern const lv_image_dsc_t %s;' % name)
        print('%-20s %dx%d  %4d KB' % (name, w, h, len(data) * 2 // 1024))

    c_src = ('/*\n * ui_images.c — 自动生成，勿手改。生成器: convert_images_v2.py\n'
             ' * RGB565 直存（无压缩），总资源约 %d KB。\n'
             ' * 每张图已按 UI 显示尺寸预裁切，运行时请勿再缩放。\n'
             ' */\n#include "ui_images.h"\n\n' % (total // 1024)
             + '\n\n'.join(c_parts) + '\n')
    h_src = ('#pragma once\n#include "lvgl.h"\n\n'
             '#ifdef __cplusplus\nextern "C" {\n#endif\n\n'
             + '\n'.join(h_lines)
             + '\n\n#ifdef __cplusplus\n}\n#endif\n')

    with open(os.path.join(OUT_DIR, 'ui_images.c'), 'w', encoding='utf-8') as f:
        f.write(c_src)
    with open(os.path.join(OUT_DIR, 'ui_images.h'), 'w', encoding='utf-8') as f:
        f.write(h_src)
    print('\n生成完毕: ui_images.c / ui_images.h  共 %d KB' % (total // 1024))

if __name__ == '__main__':
    main()
