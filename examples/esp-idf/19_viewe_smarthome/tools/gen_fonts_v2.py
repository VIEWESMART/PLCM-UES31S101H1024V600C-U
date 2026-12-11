# -*- coding: utf-8 -*-
"""
VIEWE SmartHome Hub — 中文字库重新生成（修复缺字/方块）

上一版 bug: gen_font_cmd.py 把字符集文件 .strip() 后传给 lv_font_conv，
空格 U+0020 被吃掉 -> 所有带空格的文案渲染成方块。
本版强制额外加 --range 0x20-0x7E，并补常见符号。

用法:  python gen_fonts_v2.py
依赖:  node >= 18 + lv_font_conv (npx lv_font_conv --version 可运行)
"""
import io, os, re, glob, subprocess, shutil, sys

UI_DIR = r'E:\idf-debuging\ues31s043h1024v600c_u\examples\esp-idf\19_viewe_smarthome\main\ui_viewe'
OUT_DIR = os.path.join(UI_DIR, 'fonts')

NODE = r'C:\Users\PC\.workbuddy\binaries\node\versions\22.22.2-6\node.exe'
# 本机 npx 不在 PATH，直接指向 npx 缓存里的 CLI
LV_FONT_CONV = (r'C:\Users\PC\AppData\Local\npm-cache\_npx\b62fd1a864044392'
                r'\node_modules\lv_font_conv\lv_font_conv.js')
FONT_FILE = r'C:\Windows\Fonts\Deng.ttf'          # 等线，与上一版保持一致

# 兜底字符：即使源码暂时没用到也一并编进去，方便后续改文案不用重出字库
EXTRA = (
    ' '
    '°·℃℉％‰㎡'
    '、。，．：；！？…—～－／＼'
    '（）［］｛｝《》【】'
    '一二三四五六七八九十百千万亿'
    '开关灯帘空调地暖新风音乐影视'
    '客厅餐厅卧室厨房书房卫浴阳台玄关走廊'
    '倒计时次秒分钟小时天周月年'
    '正在播放暂停停止上一曲下一曲随机循环收藏'
    '自动手动强制高中低关闭'
    '升降合天地水汽电煤烟雾微信'
    '亮度色温音量风速模式的这个和或与上下左右'
    'ABCDEFGHIJKLMNOPQRSTUVWXYZ'
)

def collect_chars():
    chars = set()
    files = glob.glob(os.path.join(UI_DIR, '*.c')) + glob.glob(os.path.join(UI_DIR, '*.h'))
    for f in files:
        if os.path.basename(f) in ('ui_images.c', 'ui_icons.c'):
            continue
        src = io.open(f, encoding='utf-8').read()
        for m in re.finditer(r'"([^"\n]*)"', src):
            chars.update(m.group(1))
    chars.update(EXTRA)
    chars.update(chr(c) for c in range(0x20, 0x7F))
    return chars

def main():
    chars = collect_chars()
    ascii_set = ''.join(sorted(c for c in chars if ord(c) < 0x80))
    cjk_set = ''.join(sorted(c for c in chars if ord(c) >= 0x80))
    print('字符集: ASCII %d + 非ASCII %d = %d' % (len(ascii_set), len(cjk_set), len(chars)))

    os.makedirs(OUT_DIR, exist_ok=True)

    jobs = [
        ('ui_font_cn_13',  13, cjk_set),
        ('ui_font_cn_16',  16, cjk_set),
        ('ui_font_cn_20',  20, cjk_set),
        # 数字库：给恒温器大数字/时钟用，含常用单位符号
        ('ui_font_num_36', 36, '0123456789.:%-+/°℃ '),
    ]

    for name, size, symbols in jobs:
        out = os.path.join(OUT_DIR, name + '.c')
        cmd = [
            NODE, LV_FONT_CONV,
            '--no-compress', '--bpp', '4', '--size', str(size),
            '--font', FONT_FILE,
            '--range', '0x20-0x7E',          # ← 关键：保证空格等 ASCII 在库内
            '--symbols', symbols,
            '--format', 'lvgl', '-o', out,
        ]
        print('\n>>', name, size, 'px')
        r = subprocess.run(cmd, capture_output=True, text=True, encoding='utf-8', errors='ignore')
        if r.returncode != 0 or not os.path.exists(out):
            print(r.stdout[-2000:], r.stderr[-2000:])
            print('!! 生成失败:', name)
            continue
        # IDF 环境统一用 simple include
        s = io.open(out, encoding='utf-8').read()
        s = s.replace('#include "lvgl/lvgl.h"', '#include "lvgl.h"')
        io.open(out, 'w', encoding='utf-8').write(s)
        print('   OK  %.0f KB' % (os.path.getsize(out) / 1024))

if __name__ == '__main__':
    main()
