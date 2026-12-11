# -*- coding: utf-8 -*-
"""给 ui_icons.c / ui_icons.h 追加新图标（用 PIL 直接绘制 ARGB8888）。

用途：为播放/暂停切换补一个 pause_white 图标，尺寸参照已有的 play_white。
"""
import io, os, re, sys
from PIL import Image, ImageDraw

ROOT = sys.argv[1] if len(sys.argv) > 1 else \
    r'E:\idf-debuging\ues31s043h1024v600c_u\examples\esp-idf\19_viewe_smarthome\main\ui_viewe'
ICON = 24


def load_icon(name):
    src = io.open(os.path.join(ROOT, 'ui_icons.c'), encoding='utf-8').read()
    m = re.search(r'static const uint32_t %s_data\[\d+\] = \{(.*?)\};' % name, src, re.S)
    if not m:
        return None
    vals = [int(v, 16) for v in re.findall(r'0x([0-9A-Fa-f]{8})', m.group(1))]
    im = Image.new('RGBA', (ICON, ICON))
    px = im.load()
    for i, v in enumerate(vals):
        x, y = i % ICON, i // ICON
        a = (v >> 24) & 0xFF
        r = (v >> 16) & 0xFF
        g = (v >> 8) & 0xFF
        b = v & 0xFF
        px[x, y] = (r, g, b, a)
    return im


def emit(name, im):
    c22 = io.open(os.path.join(ROOT, 'ui_icons.c'), encoding='utf-8').read()
    hxx = io.open(os.path.join(ROOT, 'ui_icons.h'), encoding='utf-8').read()
    px = im.load()
    lines = ['static const uint32_t %s_data[%d] = {' % (name, ICON * ICON)]
    row = []
    data = []
    for y in range(ICON):
        for x in range(ICON):
            r, g, b, a = px[x, y]
            data.append((a << 24) | (r << 16) | (g << 8) | b)
    for i in range(0, len(data), 8):
        lines.append('    ' + ','.join('0x%08X' % v for v in data[i:i + 8]) + ',')
    lines.append('};')
    lines.append('const lv_image_dsc_t %s = {'
                 '    .header = { .magic = LV_IMAGE_HEADER_MAGIC,'
                 ' .cf = LV_COLOR_FORMAT_ARGB8888, .w = %d, .h = %d, .stride = %d },'
                 '    .data_size = sizeof(%s_data),'
                 '    .data = (const uint8_t *)%s_data,'
                 '};' % (name, ICON, ICON, ICON * 4, name, name))
    lines.append('')

    if ' %s_data[' % name in c22:
        print('already exists:', name)
        return
    io.open(os.path.join(ROOT, 'ui_icons.c'), 'w', encoding='utf-8') \
        .write(c22.rstrip() + '\n\n' + '\n'.join(lines))
    if 'extern const lv_image_dsc_t %s;' % name not in hxx:
        hxx = hxx.replace('#ifdef __cplusplus',
                          'extern const lv_image_dsc_t %s;\n#ifdef __cplusplus' % name, 1)
        io.open(os.path.join(ROOT, 'ui_icons.h'), 'w', encoding='utf-8').write(hxx)
    print('added', name)


def make_pause(scale=4, bar=3, gap=4):
    """绘制暂停：两根圆角竖条，整体尺寸与 play_white 的可见区域对齐"""
    play = load_icon('play_white')
    bbox = play.getbbox() if play else (6, 6, 18, 18)
    w = bbox[2] - bbox[0]
    h = bbox[3] - bbox[1]
    S = scale
    big = (ICON * S, ICON * S)
    im = Image.new('RGBA', big, (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    total_w = bar * 2 + gap
    x0 = (ICON * S - total_w * S) // 2
    y0 = (ICON * S - h * S) // 2
    white = (255, 255, 255, 255)
    for i, bx in enumerate((x0, x0 + (bar + gap) * S)):
        x1 = bx + bar * S - 1
        d.rounded_rectangle([bx, y0, x1, y0 + h * S - 1],
                            radius=(bar * S) // 2, fill=white)
    return im.resize((ICON, ICON), Image.LANCZOS)


if __name__ == '__main__':
    emit('pause_white', make_pause())
