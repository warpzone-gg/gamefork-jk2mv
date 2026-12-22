#!/usr/bin/env python3
# JK2 Warpzone's own achievement icons (our art, drawn from code):
#   packaging/warpzone/achievements/<id>.png  128x128, uploaded by `wz publish --descriptor`
#   assets/gfx/wz/ach/<id>.tga                64x64, the in-game toast (power of two)
# Run: python3 scripts/gen-achievements.py
import math, os
from PIL import Image, ImageDraw, ImageFilter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
S = 512

def blade(d, x0, y0, x1, y1, col, w=26):
    d.line([(x0, y0), (x1, y1)], fill=col + (255,), width=w)
    d.line([(x0, y0), (x1, y1)], fill=(255, 255, 255, 255), width=w // 3)

def hilt(d, x, y, ang):
    dx, dy = math.cos(ang) * 50, math.sin(ang) * 50
    d.line([(x, y), (x - dx, y - dy)], fill=(150, 150, 160, 255), width=34)

def star(d, cx, cy, r, col):
    pts = []
    for i in range(10):
        a = -math.pi / 2 + i * math.pi / 5
        rr = r if i % 2 == 0 else r * 0.45
        pts.append((cx + math.cos(a) * rr, cy + math.sin(a) * rr))
    d.polygon(pts, fill=col)

def person(d, cx, cy, col):
    d.ellipse([cx - 42, cy - 120, cx + 42, cy - 36], fill=col)
    d.rounded_rectangle([cx - 70, cy - 20, cx + 70, cy + 130], radius=50, fill=col)

def symbol(d, ident):
    W = (255, 255, 255, 255)
    if ident == "first-kill":
        d.polygon([(256, 110), (340, 270), (172, 270)], fill=(220, 40, 50, 255))
        d.ellipse([168, 200, 344, 376], fill=(220, 40, 50, 255))
        d.ellipse([210, 250, 250, 290], fill=(255, 150, 150, 255))
    elif ident == "saber-throw":
        d.arc([110, 110, 402, 402], 200, 520, fill=(80, 180, 255, 255), width=22)
        d.polygon([(130, 200), (100, 280), (175, 255)], fill=(80, 180, 255, 255))
        blade(d, 190, 330, 330, 190, (80, 200, 255))
        hilt(d, 190, 330, -math.pi / 4)
    elif ident == "lightning":
        d.polygon([(290, 90), (170, 280), (250, 280), (210, 430), (350, 220), (265, 220), (320, 90)],
                  fill=(170, 140, 255, 255))
    elif ident == "spree":
        for i in range(5):
            a = -math.pi / 2 + i * 2 * math.pi / 5
            star(d, 256 + math.cos(a) * 110, 256 + math.sin(a) * 110, 52, (255, 200, 60, 255))
        star(d, 256, 256, 40, W)
    elif ident == "match-win":
        g = (255, 200, 60, 255)
        d.pieslice([156, 60, 356, 300], 0, 180, fill=g)
        d.rectangle([156, 120, 356, 180], fill=g)
        d.arc([100, 120, 200, 230], 90, 270, fill=g, width=20)
        d.arc([312, 120, 412, 230], 270, 450, fill=g, width=20)
        d.rectangle([236, 290, 276, 360], fill=g)
        d.rounded_rectangle([180, 360, 332, 410], radius=12, fill=g)
    elif ident == "bookends-round":
        t = (50, 220, 210, 255)
        d.rounded_rectangle([110, 120, 170, 400], radius=14, fill=t)
        d.rounded_rectangle([342, 120, 402, 400], radius=14, fill=t)
        for i, y in enumerate((170, 260, 350)):
            d.ellipse([226, y - 30, 286, y + 30], fill=(160, 160, 170, 255) if i == 1 else W)
    elif ident == "hat-trick":
        for i, x in enumerate((150, 256, 362)):
            star(d, x, 270 - (30 if i == 1 else 0), 70, (255, 200, 60, 255))
        d.rounded_rectangle([120, 360, 392, 390], radius=12, fill=(50, 220, 210, 255))
    elif ident == "duelist":
        blade(d, 140, 380, 380, 140, (80, 200, 255))
        blade(d, 372, 380, 132, 140, (255, 70, 70))
        hilt(d, 140, 380, -math.pi / 4)
        hilt(d, 372, 380, -3 * math.pi / 4)
    elif ident == "flag-capture":
        d.rectangle([150, 90, 176, 420], fill=(200, 200, 210, 255))
        d.polygon([(176, 100), (380, 160), (176, 250)], fill=(255, 70, 70, 255))
        d.ellipse([120, 400, 206, 440], fill=(200, 200, 210, 255))
    elif ident == "together":
        person(d, 190, 270, (80, 180, 255, 255))
        person(d, 322, 270, (50, 220, 210, 255))
    elif ident == "push-off":
        d.rectangle([90, 330, 260, 420], fill=(140, 140, 150, 255))
        d.rectangle([330, 330, 422, 420], fill=(140, 140, 150, 255))
        for i in range(3):
            d.arc([60 + i * 40, 150, 260 + i * 40, 330], 300, 60, fill=(170, 140, 255, 255), width=16)
        d.ellipse([300, 150, 360, 210], fill=W)
        d.line([(330, 210), (300, 300)], fill=W, width=26)

def icon(ident, ring):
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.rounded_rectangle([8, 8, S - 8, S - 8], radius=90, fill=(14, 22, 44, 255))
    for r in range(220, 0, -4):
        a = int(60 * (1 - r / 220))
        d.ellipse([256 - r, 256 - r, 256 + r, 256 + r], fill=(30 + a, 50 + a, 90 + a, 255))
    d.rounded_rectangle([8, 8, S - 8, S - 8], radius=90, outline=ring + (255,), width=18)
    symbol(d, ident)
    return im

IDS = {
    "first-kill": (220, 60, 60), "saber-throw": (80, 180, 255), "lightning": (170, 140, 255),
    "spree": (255, 200, 60), "match-win": (255, 200, 60), "bookends-round": (50, 220, 210),
    "hat-trick": (50, 220, 210), "duelist": (200, 200, 210), "flag-capture": (255, 90, 90),
    "together": (80, 180, 255), "push-off": (170, 140, 255),
}

def main():
    png = os.path.join(ROOT, "packaging/warpzone/achievements")
    tga = os.path.join(ROOT, "assets/gfx/wz/ach")
    os.makedirs(png, exist_ok=True)
    os.makedirs(tga, exist_ok=True)
    for ident, ring in IDS.items():
        im = icon(ident, ring)
        im.resize((128, 128), Image.LANCZOS).save(os.path.join(png, ident + ".png"), optimize=True)
        # RLE, bottom-up (what JK2's TGA loader takes, as scripts/gen-glyphs.sh)
        im.resize((64, 64), Image.LANCZOS).save(os.path.join(tga, ident + ".tga"), compression="tga_rle", orientation=-1)
    print(len(IDS), "icons")

main()
