# -*- coding: utf-8 -*-
"""扫描 UI 源码里用到的 lv_* API / LV_* 宏，检查在 LVGL 9.5 里是否真实存在。"""
import io, os, re, glob

UI_DIR = r'E:\idf-debuging\ues31s043h1024v600c_u\examples\esp-idf\19_viewe_smarthome\main\ui_viewe'
LVGL_SRC = r'E:\idf-debuging\ues31s043h1024v600c_u\examples\esp-idf\19_viewe_smarthome\managed_components\lvgl__lvgl\src'

def lvgl_text():
    txt = []
    for dp, dn, fn in os.walk(LVGL_SRC):
        for f in fn:
            if f.endswith(('.h', '.c')):
                txt.append(io.open(os.path.join(dp, f), encoding='utf-8', errors='ignore').read())
    return '\n'.join(txt)

def main():
    base = lvgl_text()
    used = {}
    for f in sorted(glob.glob(os.path.join(UI_DIR, '*.c')) + glob.glob(os.path.join(UI_DIR, '*.h'))):
        if os.path.basename(f) in ('ui_images.c', 'ui_icons.c'):
            continue
        src = io.open(f, encoding='utf-8').read()
        for m in re.finditer(r'\b(lv_[a-z0-9_]+|LV_[A-Z0-9_]+)\b', src):
            used.setdefault(m.group(1), os.path.basename(f))
    miss = []
    for name, where in sorted(used.items()):
        # 符号定义：函数定义或宏/枚举定义
        if re.search(r'\b' + re.escape(name) + r'\s*\(', base) or \
           re.search(r'#\s*define\s+' + re.escape(name) + r'\b', base) or \
           re.search(r'\b' + re.escape(name) + r'\b\s*[,;)]', base):
            continue
        miss.append((name, where))
    print('共引用 %d 个 LVGL 符号，疑似不存在的 %d 个' % (len(used), len(miss)))
    for n, w in miss:
        print('   ?', n, '  (', w, ')')

if __name__ == '__main__':
    main()
