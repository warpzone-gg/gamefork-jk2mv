#!/usr/bin/env bash
# Renders the kit's controller glyphs and keycaps (tools/gen-glyphs.c) into
# assets/gfx/wz/pad/. Rerun when libwarpzone's glyphs change; the TGAs are checked in.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$root"
. scripts/libwarpzone.sh
fetch_libwarpzone x86_64-linux-gnu
lw=.toolchain/libwarpzone/x86_64-linux-gnu
out=assets/gfx/wz/pad
mkdir -p scratch "$out"/{xbox,playstation,nintendo,key}
cc -O1 -I"$lw/include" tools/gen-glyphs.c "$lw/lib/libwarpzone.a" -lgcc_s -lutil -lrt -lpthread -ldl -lm -o scratch/gen-glyphs
scratch/gen-glyphs "$out"
# JK2 loads power-of-two images only: stretch the width (the UI draws each glyph
# with its own aspect, ui_wzmenu.c UI_WZ_GlyphAspect = sizes.txt); smaller files:
# RLE, bottom-up (what JK2's TGA loader takes for RLE)
python3 -I -c '
import sys, glob
from PIL import Image
for f in glob.glob(sys.argv[1] + "/*/*.tga"):
    im = Image.open(f).convert("RGBA")
    w = 1
    while w < im.width: w *= 2
    if w != im.width: im = im.resize((w, im.height), Image.LANCZOS)
    im.save(f, compression="tga_rle", orientation=-1)
' "$out"
