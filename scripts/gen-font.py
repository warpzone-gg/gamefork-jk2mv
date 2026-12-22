#!/usr/bin/env python3
# The Cyrillic and Chinese glyphs of our own UI text (assets/wz/i18n/*.ftl) as one
# atlas for the renderer (src/renderer/tr_font.cpp, "wz_intl"): JK2's fonts have
# Latin-1 only. Font: Noto Sans SC (SIL OFL 1.1; .toolchain/fonts, fetched once).
# Writes assets/fonts/wz_intl.tga and assets/fonts/wz_intl.dat. Rerun after tools/i18n.py.
import glob, os, sys
from PIL import Image, ImageDraw, ImageFont

root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
font_path = os.path.join(root, ".toolchain", "fonts", "NotoSansSC-Regular.otf")
EM = 48
PAD = 2
W = 1024

def cp1252_ok(ch):
    try:
        ch.encode("cp1252"); return True
    except UnicodeEncodeError:
        return False

chars = set(chr(c) for c in range(0x410, 0x450)) | {"Ё", "ё"}   # Cyrillic А..я, Ё ё
for f in glob.glob(os.path.join(root, "assets", "wz", "i18n", "*.ftl")):
    for line in open(f, encoding="utf-8"):
        if line.startswith("#"): continue
        for ch in line.rstrip("\n"):
            if not cp1252_ok(ch): chars.add(ch)
chars = sorted(chars)
font = ImageFont.truetype(font_path, EM)
asc, desc = font.getmetrics()
cells = []
x = y = 0
rowh = 0
for ch in chars:
    x0, y0, x1, y1 = font.getbbox(ch, anchor="ls")
    w, h = max(1, x1 - x0), max(1, y1 - y0)
    if x + w + PAD * 2 > W:
        x, y, rowh = 0, y + rowh, 0
    cells.append((ch, x + PAD, y + PAD, w, h, x0, -y0, font.getlength(ch)))
    x += w + PAD * 2
    rowh = max(rowh, h + PAD * 2)
H = 1
while H < y + rowh: H *= 2
img = Image.new("L", (W, H), 0)
d = ImageDraw.Draw(img)
for ch, cx, cy, w, h, ox, top, adv in cells:
    d.text((cx - ox, cy + top), ch, font=font, fill=255, anchor="ls")
rgba = Image.merge("RGBA", (Image.new("L", (W, H), 255),) * 3 + (img,))
rgba.save(os.path.join(root, "assets", "fonts", "wz_intl.tga"), compression="tga_rle")
with open(os.path.join(root, "assets", "fonts", "wz_intl.dat"), "w") as f:
    f.write("wz_intl 1 %d %d %d %d %d\n" % (EM, asc, desc, W, H))
    for ch, cx, cy, w, h, ox, top, adv in cells:
        f.write("%d %d %d %d %d %d %d %d\n" % (ord(ch), cx, cy, w, h, ox, top, round(adv)))
print("%d glyphs, atlas %dx%d" % (len(cells), W, H))
