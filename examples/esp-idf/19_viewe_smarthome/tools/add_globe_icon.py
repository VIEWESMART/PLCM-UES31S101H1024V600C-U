# -*- coding: utf-8 -*-
"""生成 globe_grey（语言切换）图标并追加到 ui_icons.c / ui_icons.h"""
import sys
sys.path.insert(0, r'D:\WorkBuddyData\scripts')
import add_icons
from PIL import Image, ImageDraw

S = 8
SIZE = add_icons.ICON * S
COL = (0x9A, 0x91, 0x84, 255)      # C_T2 灰，与其它菜单图标一致
inst = Image.new('RGBA', (SIZE, SIZE), (0, 0, 0, 0))
d = ImageDraw.Draw(inst)

m = 3 * S
w = int(1.7 * S)
d.ellipse([m, m, SIZE - m, SIZE - m], outline=COL, width=w)          # 外圆
d.line([m + w // 2, SIZE // 2, SIZE - m - w // 2, SIZE // 2],
       fill=COL, width=w)                                            # 赤道
d.ellipse([int(SIZE * 0.33), m, int(SIZE * 0.67), SIZE - m],
          outline=COL, width=max(2, w - 2))                          # 经线

im = inst.resize((add_icons.ICON, add_icons.ICON), Image.LANCZOS)
add_icons.emit('globe_grey', im)
