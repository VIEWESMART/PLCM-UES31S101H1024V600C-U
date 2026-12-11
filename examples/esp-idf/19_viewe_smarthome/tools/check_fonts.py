# -*- coding: utf-8 -*-
"""检查 VIEWE UI 源码里用到的字符是否被字库覆盖。"""
import io, re, os, glob, sys

UI_DIR = r'E:\idf-debuging\ues31s043h1024v600c_u\examples\esp-idf\19_viewe_smarthome\main\ui_viewe'
FDIR = os.path.join(UI_DIR, 'fonts')

def used_chars():
    chars = {}
    for f in glob.glob(os.path.join(UI_DIR, '*.c')) + glob.glob(os.path.join(UI_DIR, '*.h')):
        src = io.open(f, encoding='utf-8').read()
        for m in re.finditer(r'"([^"\n]*)"', src):
            for ch in m.group(1):
                chars.setdefault(ch, os.path.basename(f))
    return chars

def font_codes(path):
    s = io.open(path, encoding='utf-8', errors='ignore').read()
    codes = set()
    for m in re.finditer(r'\.range_start\s*=\s*(\d+)\s*,\s*\.range_length\s*=\s*(\d+)', s):
        start, length = int(m.group(1)), int(m.group(2))
        codes.update(range(start, start + length))
    for m in re.finditer(r'static const uint16_t unicode_list_\d+\[\] = \{(.*?)\};', s, re.S):
        codes.update(int(v, 16) for v in re.findall(r'0x([0-9A-Fa-f]+)', m.group(1)))
    return codes

def main():
    used = used_chars()
    cjk = {c: f for c, f in used.items() if ord(c) > 127}
    print('源码用到的字符总数: %d (含非ASCII %d)' % (len(used), len(cjk)))
    for cf in sorted(glob.glob(os.path.join(FDIR, '*.c'))):
        codes = font_codes(cf)
        miss = sorted(c for c in used if ord(c) not in codes and not c.isspace())
        print('\n%-20s 覆盖 %d 个码位, 缺失 %d' % (os.path.basename(cf), len(codes), len(miss)))
        if miss:
            for c in miss:
                print('   U+%04X %s   (%s)' % (ord(c), c, used[c]))

if __name__ == '__main__':
    main()
