#!/usr/bin/env python3
"""v2.2 robot (both boards): the RADIO robot DJ screen's data, from Hans's picture, as common/tb303_robot_data.h.
v2.2.4 (pose frames): the arms and the body are his picture's own pixels in the plate (they no longer move as parts); the arms move as
whole pose frames drawn from his picture (tools/robot_pose_import.py, tools/robot_pose_build.py: poses/q_<name>.png, one shared palette),
stored here as sprites: only the pixels a pose changes, palette-indexed and run-coded per row, with strip offsets. The head is the one
part left (it bops on the beat).
Inputs (tools/robot_assets/, exported losslessly by the radio-vis pipeline robot-ref/py/export_fw.py):
  bg.png     his picture without its text (RGB565 widened): the frame at rest
  plate.png  the background inpainted under the moving parts plus a 1 px ring
  parts.png  bit k = moving part k (the v2 tight hand / forearm masks), in paint-priority order
Tables (all flash): the plate as 15 QOI-565 strips of 240 x 16; the light / crowd classes as row runs; each part's mask as row spans
and its pixels raw (byte-swapped as the LCD takes them: random access for the forearm's stretch, no RAM cache); the ring pixels with
the parts they border; the eye glow; the 5x7 font; the rig (knobs, keys, arms).
  python3 tools/gen_robot.py [--check]"""
import os, sys, math
import numpy as np, cv2
from PIL import Image
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
A = os.path.join(ROOT, 'tools', 'robot_assets')
OUT = os.path.join(ROOT, 'common', 'tb303_robot_data.h')
SH, NS = 16, 15
PRIO0 = ['l_hand', 'r_hand', 'head', 'l_fore', 'r_fore', 'l_up', 'r_up', 'torso']   # parts.png bit order
PRIO = ['head']        # v2.2.4: the one moving part
# the rig on his picture (robot-ref/py/rig.py): knob cap centre x, y, radius; RADIO lane (tb303_radio.c TBR_LANE) per knob; the pose
# that turns it (poses.json names: the right hand reaches CUTOFF, RESONANCE, ENV MOD and the lower row; the left-hand knobs show both hands)
KNOBS = [('CUTOFF', 172.5, 151.5, 4.5, 'cutoff', 8), ('RESONANCE', 193.5, 146.5, 4.5, 'res', 9), ('ENV MOD', 156.5, 157.0, 3.5, 'env', 10),
         ('DECAY', 170.5, 167.0, 3.5, 'accent', 11), ('ACCENT', 181.0, 165.0, 3.5, 'accent', 12), ('OVERDRIVE', 136.5, 175.8, 3.5, 'both', 14),
         ('DELAY MIX', 144.5, 172.8, 3.5, 'both', 26), ('303 SEND', 158.5, 170.0, 3.5, 'both', 30), ('GHOST LEVEL', 90.5, 174.5, 4.5, 'both', 51)]
POSES = [m['name'] for m in __import__('json').load(open(os.path.join(A, 'poses', 'poses.json')))]
SPRITES = []          # (filled by build(): per pose its bbox, mask and 565 pixels, for tests-host/v22/robot.py)
G = {
'A': ".###.|#...#|#...#|#####|#...#|#...#|#...#", 'B': "####.|#...#|#...#|####.|#...#|#...#|####.",
'C': ".###.|#...#|#....|#....|#....|#...#|.###.", 'D': "####.|#...#|#...#|#...#|#...#|#...#|####.",
'E': "#####|#....|#....|####.|#....|#....|#####", 'F': "#####|#....|#....|####.|#....|#....|#....",
'G': ".###.|#...#|#....|#.###|#...#|#...#|.####", 'H': "#...#|#...#|#...#|#####|#...#|#...#|#...#",
'I': "#####|..#..|..#..|..#..|..#..|..#..|#####", 'K': "#...#|#..#.|#.#..|##...|#.#..|#..#.|#...#",
'L': "#....|#....|#....|#....|#....|#....|#####", 'M': "#...#|##.##|#.#.#|#.#.#|#...#|#...#|#...#",
'N': "#...#|##..#|#.#.#|#..##|#...#|#...#|#...#", 'O': ".###.|#...#|#...#|#...#|#...#|#...#|.###.",
'P': "####.|#...#|#...#|####.|#....|#....|#....", 'R': "####.|#...#|#...#|####.|#.#..|#..#.|#...#",
'S': ".###.|#...#|#....|.###.|....#|#...#|.###.", 'T': "#####|..#..|..#..|..#..|..#..|..#..|..#..",
'U': "#...#|#...#|#...#|#...#|#...#|#...#|.###.", 'V': "#...#|#...#|#...#|#...#|#...#|.#.#.|..#..",
'X': "#...#|#...#|.#.#.|..#..|.#.#.|#...#|#...#", 'Y': "#...#|#...#|.#.#.|..#..|..#..|..#..|..#..",
'W': "#...#|#...#|#...#|#.#.#|#.#.#|##.##|#...#", 'Z': "#####|....#|...#.|..#..|.#...|#....|#####",
'J': "..###|...#.|...#.|...#.|...#.|#..#.|.##..", 'Q': ".###.|#...#|#...#|#...#|#.#.#|#..#.|.##.#",
'0': ".###.|#...#|#..##|#.#.#|##..#|#...#|.###.", '1': "..#..|.##..|..#..|..#..|..#..|..#..|.###.",
'2': ".###.|#...#|....#|...#.|..#..|.#...|#####", '3': "#####|...#.|..#..|...#.|....#|#...#|.###.",
'4': "...#.|..##.|.#.#.|#..#.|#####|...#.|...#.", '5': "#####|#....|####.|....#|....#|#...#|.###.",
'6': "..##.|.#...|#....|####.|#...#|#...#|.###.", '7': "#####|....#|...#.|..#..|.#...|.#...|.#...",
'8': ".###.|#...#|#...#|.###.|#...#|#...#|.###.", '9': ".###.|#...#|#...#|.####|....#|...#.|.##..",
':': "..|##|##|..|##|##|..", '-': ".....|.....|.....|#####|.....|.....|.....",
'.': "..|..|..|..|..|##|##", ' ': "..|..|..|..|..|..|..", '/': "....#|....#|...#.|..#..|.#...|#....|#....",
'>': "#....|.#...|..#..|...#.|..#..|.#...|#....",
}

def to565(a):
    a = a.astype(np.uint16); return ((a[..., 0] >> 3) << 11) | ((a[..., 1] >> 2) << 5) | (a[..., 2] >> 3)
def from565(p):
    p = p.astype(np.uint32); r = (p >> 11) & 31; g = (p >> 5) & 63; b = p & 31
    return np.stack([(r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2)], -1).astype(np.uint8)
def sw(v): v = int(v); return ((v >> 8) | (v << 8)) & 0xFFFF
def q565_enc(p565):
    out = bytearray(); idx = [0] * 64; prev = 0; run = 0
    for v in p565:
        v = int(v)
        if v == prev:
            run += 1
            if run == 62: out.append(0xC0 | 61); run = 0
            continue
        if run: out.append(0xC0 | (run - 1)); run = 0
        r, g, b = v >> 11, (v >> 5) & 63, v & 31; pr, pg, pb = prev >> 11, (prev >> 5) & 63, prev & 31
        h = (r * 3 + g * 5 + b * 7) % 64
        if idx[h] == v: out.append(h)
        else:
            idx[h] = v
            dr, dg, db = r - pr, g - pg, b - pb
            if -2 <= dr <= 1 and -2 <= dg <= 1 and -2 <= db <= 1: out.append(0x40 | (dr + 2) << 4 | (dg + 2) << 2 | (db + 2))
            elif -32 <= dg <= 31 and -8 <= dr - dg // 2 <= 7 and -8 <= db - dg // 2 <= 7: out += bytes((0x80 | (dg + 32), (dr - dg // 2 + 8) << 4 | (db - dg // 2 + 8)))
            else: out += bytes((0xFE, v >> 8, v & 255))
        prev = v
    if run: out.append(0xC0 | (run - 1))
    return bytes(out)
def q565_dec(c, n):
    out = []; idx = [0] * 64; prev = 0; i = 0; run = 0
    while len(out) < n:
        if run: run -= 1; out.append(prev); continue
        b0 = c[i]; i += 1
        if b0 == 0xFE: v = c[i] << 8 | c[i + 1]; i += 2
        elif b0 >> 6 == 0: v = idx[b0]
        elif b0 >> 6 == 1:
            r, g, b = prev >> 11, (prev >> 5) & 63, prev & 31; v = ((r + ((b0 >> 4) & 3) - 2) & 31) << 11 | ((g + ((b0 >> 2) & 3) - 2) & 63) << 5 | ((b + (b0 & 3) - 2) & 31)
        elif b0 >> 6 == 2:
            b1 = c[i]; i += 1; dg = (b0 & 63) - 32; r, g, b = prev >> 11, (prev >> 5) & 63, prev & 31
            v = ((r + (dg >> 1) + (b1 >> 4) - 8) & 31) << 11 | ((g + dg) & 63) << 5 | ((b + (dg >> 1) + (b1 & 15) - 8) & 31)
        else: run = b0 & 63; out.append(prev); continue
        idx[((v >> 11) * 3 + ((v >> 5) & 63) * 5 + (v & 31) * 7) & 63] = v; out.append(v); prev = v
    return out

# v3 masks: the arm and hand masks keep only the robot's own pixels. parts.png (v2) took some of the picture round the hands and
# forearms with them (dark panel, lilac knob light, background between the fingers), which then travelled with the hand. Kept: the
# robot's colours (warm, or red over green: cream, tan, maroon, the purple side faces) and a 1 px dark outline touching them (the outline
# is near-black, not the navy panel); dropped: everything else, specks under 4 px, islands under 8 px, and the boxes below (checked
# by eye on a magenta ground, v2.2.3 tools/robot_handsheet.py; v2.2.4 draws the arms as pose sprites, these masks now only keep the
# lights and the crowd off his arms). Dropped pixels are the picture's background: the plate takes his pixel there.
ARMS = ('l_hand', 'r_hand', 'l_fore', 'r_fore', 'l_up', 'r_up')
ERASE = {'r_hand': [(160, 129, 171, 147), (183, 132, 183, 132), (187, 128, 188, 131)]}   # x0 y0 x1 y1: the lilac panel light left of the fingers
def clean_mask(n, old, bg8):
    q = bg8.astype(np.int32); r, g, b = q[..., 0], q[..., 1], q[..., 2]; L = q.mean(2)
    body = old & ((r >= b) | (r >= g + 10)) & (L >= 40)
    for x0, y0, x1, y1 in ERASE.get(n, ()): body[y0:y1 + 1, x0:x1 + 1] = False
    k, lab, st, _ = cv2.connectedComponentsWithStats(body.astype(np.uint8), connectivity=4)
    for i in range(1, k):
        if st[i, 4] < 4: body[lab == i] = False
    k4 = np.array([[0, 1, 0], [1, 1, 1], [0, 1, 0]], np.uint8)
    m = body | (old & ~body & cv2.dilate(body.astype(np.uint8), k4).astype(bool) & (L < 70) & ((b - r) < 30))
    k, lab, st, _ = cv2.connectedComponentsWithStats(m.astype(np.uint8), connectivity=8)
    for i in range(1, k):
        if st[i, 4] < 8: m[lab == i] = False
    return m
def masks(bg8, pm):
    old = {n: ((pm >> PRIO0.index(n)) & 1).astype(bool) for n in PRIO0}
    new = {n: (clean_mask(n, old[n], bg8) if n in ARMS else old[n]) for n in PRIO0}
    return old, new

def build():
    bg8 = np.asarray(Image.open(f'{A}/bg.png').convert('RGB')); pl8 = np.asarray(Image.open(f'{A}/plate.png').convert('RGB'))
    pm = np.asarray(Image.open(f'{A}/parts.png'))
    bg, plate0 = to565(bg8), to565(pl8)
    old, m = masks(bg8, pm)
    taken0 = pm != 0
    dil = lambda x: cv2.dilate(x.astype(np.uint8), np.ones((3, 3), np.uint8)).astype(bool)
    cover0 = dil(taken0)                         # (every v2 part and its ring: the robot, kept out of the light / crowd classes)
    assert (plate0[~cover0] == bg[~cover0]).all()
    # v2.2.4: the plate is his picture everywhere but under the head (and its 1 px ring): the arms and the body are his pixels in the plate
    cover = dil(old['head'])
    plate = bg.copy(); plate[cover] = plate0[cover]
    taken = m['head']
    sz = {}; out = ['/* SPDX-License-Identifier: GPL-3.0-only */', '/* GENERATED by tools/gen_robot.py from tools/robot_assets (Hans\'s robot DJ picture). Do not edit. */',
                     '#ifndef TB303_ROBOT_DATA_H', '#define TB303_ROBOT_DATA_H', '#include <stdint.h>', f'#define RB_SH {SH}', f'#define RB_NS {NS}']
    def arr(name, typ, vals, per_line=24, attr=''):
        vals = [int(v) for v in vals]; per = {'uint8_t': 1, 'int8_t': 1, 'uint16_t': 2, 'int16_t': 2, 'uint32_t': 4}[typ]; sz[name] = len(vals) * per
        fmt = (lambda v: f'0x{v:04X}') if typ == 'uint16_t' and name in ('rb_pix', 'rb_ring_c') else str
        body = ',\n'.join('    ' + ','.join(fmt(v) for v in vals[i:i + per_line]) for i in range(0, len(vals), per_line))
        out.append(f'static const {typ} {name}[{len(vals)}]{attr} = {{\n{body}\n}};')
    # 1 the plate: per strip QOI-565 (strip-local state: any strip decodes on its own, resumably)
    st = b''; offs = []
    for i in range(NS):
        offs.append(len(st)); st += q565_enc(plate[i * SH:(i + 1) * SH].ravel())
    offs.append(len(st))
    for i in range(NS): assert q565_dec(st[offs[i]:offs[i + 1]], 240 * SH) == [int(v) for v in plate[i * SH:(i + 1) * SH].ravel()]
    arr('rb_plate', 'uint8_t', st, 32); arr('rb_plate_off', 'uint32_t', offs, 16)
    # 2 the light classes (1 purple haze, 2 cyan beams, 3 lamps, 4 crowd), from the plate outside the parts and their ring (render.py Art)
    p = from565(plate).astype(np.int32); r, g, b = p[..., 0], p[..., 1], p[..., 2]; L = p.mean(2)
    sky = np.zeros((240, 240), bool); sky[21:122, :] = True; sky[21:38, :82] = False; sky &= ~cover0
    purple = sky & (r > g + 20) & (b > g + 30) & (L > 60)
    cyan = sky & (b > 130) & (g > 100) & (b - r > 30) & (L > 100) & ~purple
    lamp = sky & (L > 185)
    cz = np.zeros((240, 240), np.uint8); cv2.fillPoly(cz, [np.array([(150, 66), (240, 66), (240, 148), (214, 140), (190, 128), (186, 116), (152, 106)], np.int32)], 1)
    crowd = cz.astype(bool) & ~cover0
    C = np.zeros((240, 240), np.uint8); C[crowd] = 4; C[lamp] = 3; C[cyan] = 2; C[purple] = 1
    runs = []; ro = []
    for y in range(240):
        ro.append(len(runs)); x = 0
        while x < 240:
            j = x
            while j < 240 and C[y, j] == C[y, x] and j - x < 240: j += 1
            runs += [j - x, C[y, x]]; x = j
    ro.append(len(runs))
    arr('rb_cls', 'uint8_t', runs, 32); arr('rb_cls_off', 'uint16_t', ro, 20)
    fxs = sum(1 << s for s in range(NS) if ((C[s * SH:(s + 1) * SH] >= 1) & (C[s * SH:(s + 1) * SH] <= 3)).any())
    crs = sum(1 << s for s in range(NS) if (C[s * SH:(s + 1) * SH] == 4).any())
    cy0 = [int(np.where(C[:, x] == 4)[0].min()) if (C[:, x] == 4).any() else 255 for x in range(150, 240)]
    cy1 = [int(np.where(C[:, x] == 4)[0].max()) if (C[:, x] == 4).any() else 0 for x in range(150, 240)]
    out.append(f'#define RB_FX_STRIPS 0x{fxs:04X}u\n#define RB_CROWD_STRIPS 0x{crs:04X}u')
    arr('rb_crowd_y1', 'uint8_t', cy1, 30)
    # 3 the parts: bbox, row spans (skip, length from the bbox's left / the last span's end), pixels raw and byte-swapped
    spans = []; prow = []; ppx = []; pix = []; parts = []
    for k, n in enumerate(PRIO):
        mk = m[n]; ys, xs = np.where(mk); x0, y0, x1, y1 = xs.min(), ys.min(), xs.max() + 1, ys.max() + 1
        parts.append((x0, y0, x1 - x0, y1 - y0, len(prow)))
        for v in range(y0, y1):
            prow.append(len(spans)); ppx.append(len(pix)); row = mk[v, x0:x1]; sp = []; x = 0; last = 0
            while x < len(row):
                while x < len(row) and not row[x]: x += 1
                s = x
                while x < len(row) and row[x]: x += 1
                if x > s: sp.append((s - last, x - s)); last = x
            spans.append(len(sp))
            for a, l in sp: spans += [a, l]
            pix += [sw(c) for c in bg[v, x0:x1][row]]
    prow.append(len(spans)); ppx.append(len(pix))
    assert len(spans) < 65536 and len(pix) < 65536
    out.append('typedef struct { uint8_t x, y, w, h; uint16_t r0; } rb_part_t;   /* bbox; r0: the first row in rb_prow / rb_ppx */')
    out.append(f'#define RB_NP {len(PRIO)}\n' + '\n'.join(f'#define RB_P_{n.upper()} {k}' for k, n in enumerate(PRIO)))
    out.append('static const rb_part_t rb_part[RB_NP] = {' + ', '.join('{%d, %d, %d, %d, %d}' % q for q in parts) + '};'); sz['rb_part'] = 6 * len(PRIO)
    arr('rb_span', 'uint8_t', spans, 32); arr('rb_prow', 'uint16_t', prow, 20); arr('rb_ppx', 'uint16_t', ppx, 20); arr('rb_pix', 'uint16_t', pix, 16)
    # 4 the ring (cover minus the parts): his pixel, shown while every part it borders is at rest (else the plate's inpaint)
    ring = cover & ~taken & (plate != bg); rx = []; radj = []; rc = []; rro = []
    dm = {n: dil(m[n] | old[n]) for n in PRIO}
    for y in range(240):
        rro.append(len(rx))
        for x in np.where(ring[y])[0]:
            rx.append(x); radj.append(sum(1 << k for k, n in enumerate(PRIO) if dm[n][y, x])); rc.append(sw(bg[y, x]))
    rro.append(len(rx))
    assert all(radj)
    arr('rb_ring_x', 'uint8_t', rx, 32); arr('rb_ring_adj', 'uint8_t', radj, 32); arr('rb_ring_c', 'uint16_t', rc, 16); arr('rb_ring_row', 'uint16_t', rro, 20)
    # 5 the eyes (render.py Art): his bright eye pixels on the head (brightened with the glow) and a soft halo around them (added light)
    eyes = np.zeros((240, 240), bool); eyes[70:90, 104:140] = True
    q = bg8.astype(np.int32); eye = eyes & m['head'] & (q[..., 2] > 150) & (q[..., 1] > 120) & (q.mean(2) > 120)
    soft = cv2.GaussianBlur(eye.astype(np.float32), (0, 0), 1.6)
    E = []
    for y, x in zip(*np.where((soft > 0.04) | eye)):
        E += [x, y, min(63, int(soft[y, x] * 0.55 * 0.6 * 64 + 0.5)), int(eye[y, x])]
    out.append(f'#define RB_NEYE {len(E) // 4}'); arr('rb_eye', 'uint8_t', E, 32)
    ey = [E[i + 1] for i in range(0, len(E), 4)]
    out.append(f'#define RB_EYE_Y0 {min(ey)}\n#define RB_EYE_Y1 {max(ey)}')
    # 6 the font: 5x7 (2-wide for ': . space'), ' '..'Z'; byte 7 = the width
    F = []
    for c in range(32, 91):
        gs = G.get(chr(c)); rows7 = [0] * 7; w = 5
        if gs:
            rr = gs.split('|'); w = len(rr[0])
            for i, s in enumerate(rr): rows7[i] = sum(1 << (w - 1 - j) for j, ch in enumerate(s) if ch == '#')
        F += rows7 + [w if gs else 0]
    arr('rb_font', 'uint8_t', F, 32)
    # 7 the rig
    out.append('typedef struct { uint16_t x2, y2; uint8_t r4, lane; } rb_knob_t;   /* cap centre x2 = 2x, y2 = 2x; radius x4; RADIO lane */')
    out.append(f'#define RB_NK {len(KNOBS)}')
    out.append('static const rb_knob_t rb_knob[RB_NK] = {' + ', '.join('{%d, %d, %d, %d}' % (round(x * 2), round(y * 2), round(r4 * 4), l) for _, x, y, r4, _, l in KNOBS) + '};'); sz['rb_knob'] = 8 * len(KNOBS)
    # 8 the pose sprites (v2.2.4): poses/q_<name>.png, index 0 = his picture. Per row of the bbox, ops: 0x00-0x3F skip n + 1; 0x40-0x7F n + 1
    # literal indices follow; 0x80-0xFF a run of n + 1 of the next index. Each sprite's rows start a new op; rb_sso: the offset of the
    # first row of every strip the sprite touches (a strip decodes on its own).
    qs = {n: Image.open(f'{A}/poses/q_{n}.png') for n in POSES}
    pal = np.array(qs[POSES[0]].getpalette()[:768], np.uint8).reshape(-1, 3)
    for n in POSES: assert np.array_equal(np.array(qs[n].getpalette()[:768], np.uint8).reshape(-1, 3), pal)
    p565 = to565(pal[1:256]); arr('rb_pal', 'uint16_t', [sw(v) for v in p565], 16)
    spd = bytearray(); sso = []; spr = []; SPRITES.clear()
    for n in POSES:
        q = np.asarray(qs[n]); ys, xs = np.where(q > 0); x0, y0, x1, y1 = int(xs.min()), int(ys.min()), int(xs.max()) + 1, int(ys.max()) + 1
        spr.append((x0, y0, x1 - x0, y1 - y0, len(sso)))
        for y in range(y0, y1):
            if y == y0 or y % SH == 0: sso.append(len(spd))
            row = q[y, x0:x1]; x = 0; w = x1 - x0
            while x < w:
                if not row[x]:
                    j = x
                    while j < w and not row[j] and j - x < 64: j += 1
                    spd.append(j - x - 1); x = j; continue
                j = x
                while j < w and row[j] == row[x] and j - x < 128: j += 1
                if j - x >= 2: spd += bytes((0x80 | (j - x - 1), int(row[x]))); x = j; continue
                j = x
                while j < w and row[j] and j - x < 64 and not (j + 1 < w and row[j + 1] == row[j]): j += 1
                if j == x: j = x + 1
                spd.append(0x40 | (j - x - 1)); spd += bytes(int(v) for v in row[x:j]); x = j
        SPRITES.append(dict(name=n, x=x0, y=y0, w=x1 - x0, h=y1 - y0, q=q, px=to565(pal[q])))
    assert len(spd) < 65536
    for k, S in enumerate(SPRITES):                # the decoder (tb303_robot.c rb_spr_row), strip by strip: every sprite decodes to its pose exactly
        x0, y0, w, h, s0 = spr[k]; got = np.zeros((h, w), np.uint8); si = s0; i = None
        for y in range(y0, y0 + h):
            if y == y0 or y % SH == 0: i = sso[si]; si += 1
            x = 0
            while x < w:
                b0 = spd[i]; i += 1
                if b0 < 0x40: x += b0 + 1
                elif b0 < 0x80: n = (b0 & 63) + 1; got[y - y0, x:x + n] = list(spd[i:i + n]); i += n; x += n
                else: n = (b0 & 127) + 1; got[y - y0, x:x + n] = spd[i]; i += 1; x += n
            assert x == w
        assert np.array_equal(got, S['q'][y0:y0 + h, x0:x0 + w]), S['name']
    out.append(f'#define RB_NPOSE {len(POSES)}\n' + '\n'.join(f'#define RB_PO_{n.upper()} {k}' for k, n in enumerate(POSES)))
    out.append('typedef struct { uint8_t x, y, w, h; uint16_t s0; } rb_spr_t;   /* bbox; s0: its first strip offset in rb_sso */')
    out.append('static const rb_spr_t rb_spr[RB_NPOSE] = {' + ', '.join('{%d, %d, %d, %d, %d}' % q for q in spr) + '};'); sz['rb_spr'] = 6 * len(spr)
    arr('rb_sso', 'uint16_t', sso, 20); arr('rb_spd', 'uint8_t', spd, 32)
    out.append('static const uint8_t rb_kpose[RB_NK] = {' + ', '.join(str(POSES.index(ps)) for _, _, _, _, ps, _ in KNOBS) + '};   /* the pose that turns knob k */'); sz['rb_kpose'] = len(KNOBS)
    arr('rb_sin', 'int8_t', [round(127 * math.sin(math.pi / 2 * i / 64)) for i in range(65)], 33)
    arr('rb_jump', 'uint8_t', [round(255 * max(0, math.sin(math.pi * i / 64)) ** 1.5) for i in range(65)], 33)
    out.append('#endif')
    return '\n'.join(out) + '\n', sz, dict(bg=bg, plate=plate)

def main():
    s, sz, _ = build()
    tot = sum(sz.values())
    for k, v in sorted(sz.items(), key=lambda a: -a[1]): print(f'  {k:14s} {v:6d} B')
    print(f'robot data: {tot} B')
    if '--check' in sys.argv:
        ok = os.path.exists(OUT) and open(OUT).read() == s; print('robot data header: ' + ('UP TO DATE' if ok else 'STALE')); return 0 if ok else 1
    open(OUT, 'w').write(s); print('wrote', OUT); return 0
if __name__ == '__main__': sys.exit(main())
