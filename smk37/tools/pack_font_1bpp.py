#!/usr/bin/env python3
"""Pack the Terminus font data in gen/felucca_font.h from 4 bits to 1 bit a pixel (lossless: every pixel of FONT_S and FONT_L is 0 or 15).
Rows are (bw + 7) / 8 bytes, MSB = leftmost pixel. usage: pack_font_1bpp.py gen/felucca_font.h  (rewrites in place; refuses if a pixel is not 0 or 15)"""
import re, sys
p = sys.argv[1]; s = open(p).read()
if 'FONT_PACK1' in s: sys.exit('already packed')
for name in ('S', 'L'):
    m = re.search(rf'static const uint8_t FONT_{name}_DATA\[(\d+)\] = \{{(.*?)\}};', s, re.S)
    data = [int(x, 16) for x in re.findall(r'0x[0-9a-fA-F]+', m.group(2))]
    bw = [int(x) for x in re.search(rf'FONT_{name}_BW\[\d+\] = \{{(.*?)\}}', s).group(1).split(',')]
    off = [int(x) for x in re.search(rf'FONT_{name}_OFF\[\d+\] = \{{(.*?)\}}', s).group(1).split(',')]
    h = int(re.search(rf'FONT_{name} = \{{ (\d+),', s).group(1))
    assert len(data) == int(m.group(1))
    out, noff = [], []
    for g in range(len(bw)):
        w = bw[g]; bpr = (w + 1) // 2; noff.append(len(out))
        for y in range(h):
            px = []
            for x in range(w):
                v = data[off[g] + y * bpr + x // 2]; v = (v & 15) if x & 1 else (v >> 4)
                assert v in (0, 15), (name, g, y, x, v)
                px.append(v >> 3 & 1)
            px += [0] * (-len(px) % 8)
            out += [sum(b << (7 - i) for i, b in enumerate(px[k:k + 8])) for k in range(0, len(px), 8)]
    body = "\n".join("    " + ", ".join(f"0x{b:02x}" for b in out[i:i + 24]) + "," for i in range(0, len(out), 24))
    s = s[:m.start()] + f"static const uint8_t FONT_{name}_DATA[{len(out)}] = {{\n{body}\n}};" + s[m.end():]
    s = re.sub(rf'(FONT_{name}_OFF\[\d+\] = \{{)(.*?)(\}})', lambda mm: mm.group(1) + ", ".join(map(str, noff)) + mm.group(3), s, count=1)
    print(f"FONT_{name}: {len(data)} -> {len(out)} B")
s = s.replace("#pragma once", "#pragma once\n#define FONT_PACK1 1   /* glyph rows are 1 bit a pixel, (bw + 7) / 8 bytes, MSB left (tools/pack_font_1bpp.py) */", 1)
open(p, 'w').write(s)
