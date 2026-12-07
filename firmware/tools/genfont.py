#!/usr/bin/env python3
"""Generate firmware/engine/font.c: 6x8 pixel glyphs for ASCII 32..126."""
from PIL import Image, ImageFont, ImageDraw

GLYPHS = 95
CELL_W, CELL_H = 6, 8

font = ImageFont.load_default()
rows = []
for i in range(GLYPHS):
    ch = chr(32 + i)
    img = Image.new("1", (CELL_W, CELL_H), 0)
    d = ImageDraw.Draw(img)
    d.text((0, 0), ch, fill=1, font=font)
    px = img.load()
    cols = []
    for x in range(CELL_W):
        bits = 0
        for y in range(CELL_H):
            bits |= (1 << y) if px[x, y] else 0
        cols.append(bits)
    rows.append(cols)

out = []
out.append("#include \"font.h\"")
out.append("")
out.append("const uint8_t font6x8[%d][%d] = {" % (GLYPHS, CELL_W))
for i, cols in enumerate(rows):
    body = ", ".join("0x%02X" % c for c in cols)
    ch = chr(32 + i).replace("\\", "\\\\").replace("\"", "\\\"")
    out.append('    { %s }, /* %s */' % (body, ch))
out.append("};")
out.append("")

with open("engine/font.c", "w") as f:
    f.write("\n".join(out))
print("wrote engine/font.c (%d glyphs)" % GLYPHS)
