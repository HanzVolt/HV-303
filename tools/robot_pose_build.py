#!/usr/bin/env python3
"""v2.2.4 robot poses, step 2: the aligned pose frames (tools/robot_pose_import.py: poses/src_<name>.png) -> the firmware's pose sprites
(poses/q_<name>.png: one 256-entry palette shared by every pose, index 0 = transparent: his picture shows there).
Per pose:
  1 the changed region: where the frame differs from his picture (max channel > RB_T after a light blur), inside the pose's allowed boxes
    (the arms' reach; the fists may rise into the sky), never on the head (it bops on its own) or the text bars; closed, holes filled,
    islands under RB_MINI px dropped, grown by 1 px. Everything outside it stays his picture's pixels: no stray bits of the frame.
  2 colour: an affine colour fit (3 x 4, least squares) of the frame to his picture on the unchanged pixels round the robot, so the drawn
    arm has his picture's tone and black level
  3 the rim (the region's outermost pixel): half frame, half his picture (no hard seam against his pixels)
  4 one palette for all poses: k-means in Lab (seeded: the same palette every run), 255 colours + transparent; RGB565 in the firmware.
  python3 tools/robot_pose_build.py [--sheet OUT.png] [--check: the committed q_*.png are this build's]"""
import os, sys, json
import numpy as np, cv2
from PIL import Image
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
A = os.path.join(ROOT, 'tools', 'robot_assets'); P = os.path.join(A, 'poses')
RB_T, RB_MINI = 48, 40
BOX = (55, 92, 226, 201)                       # x0 y0 x1 y1: the arms' reach on the synth
EXTRA = {'fist_r': [(118, 54, 206, 101)], 'fist_l': [(34, 38, 116, 101)]}
PRIO = ['l_hand', 'r_hand', 'head', 'l_fore', 'r_fore', 'l_up', 'r_up', 'torso']
def names(): return [m['name'] for m in json.load(open(os.path.join(P, 'poses.json')))]
def region(n, src, bg, head):
    pb = cv2.GaussianBlur(src.astype(np.float32), (0, 0), 0.8); bb = cv2.GaussianBlur(bg.astype(np.float32), (0, 0), 0.8)
    m = np.abs(pb - bb).max(2) > RB_T
    ok = np.zeros((240, 240), bool)
    for x0, y0, x1, y1 in [BOX] + EXTRA.get(n, []): ok[y0:y1, x0:x1] = True
    hd = cv2.dilate(head.astype(np.uint8), np.ones((3, 3), np.uint8)).astype(bool)
    ok &= ~hd; m &= ok
    m = cv2.morphologyEx(m.astype(np.uint8), cv2.MORPH_CLOSE, np.ones((3, 3), np.uint8)).astype(bool) & ok
    k, lab, st, _ = cv2.connectedComponentsWithStats(m.astype(np.uint8), connectivity=8)
    keep = np.zeros_like(m)
    for i in range(1, k):
        if st[i, 4] >= RB_MINI: keep |= lab == i
    ff = keep.astype(np.uint8).copy(); fm = np.zeros((242, 242), np.uint8); cv2.floodFill(ff, fm, (0, 0), 2); keep |= ff == 0
    return cv2.dilate(keep.astype(np.uint8), np.ones((3, 3), np.uint8)).astype(bool) & ok
def colour_fit(src, bg, m):
    ring = cv2.dilate(m.astype(np.uint8), np.ones((15, 15), np.uint8)).astype(bool) & ~cv2.dilate(m.astype(np.uint8), np.ones((3, 3), np.uint8)).astype(bool)
    d = np.abs(src.astype(np.float32) - bg).max(2); sel = ring & (d < 40)
    X = np.c_[src[sel].astype(np.float64), np.ones(sel.sum())]; Y = bg[sel].astype(np.float64)
    T, *_ = np.linalg.lstsq(X, Y, rcond=None)
    return (np.c_[src.reshape(-1, 3).astype(np.float64), np.ones(240 * 240)] @ T).reshape(240, 240, 3).clip(0, 255), int(sel.sum())
def lab(x): return cv2.cvtColor((np.asarray(x, np.float32).reshape(-1, 1, 3) / 255).astype(np.float32), cv2.COLOR_RGB2Lab).reshape(-1, 3)
def build():
    bg = np.asarray(Image.open(os.path.join(A, 'bg.png')).convert('RGB')).astype(np.float32)
    pm = np.asarray(Image.open(os.path.join(A, 'parts.png'))); head = ((pm >> PRIO.index('head')) & 1).astype(bool)
    out = {}
    for n in names():
        src = np.asarray(Image.open(os.path.join(P, f'src_{n}.png')).convert('RGB'))
        m = region(n, src, bg, head)
        c, nfit = colour_fit(src, bg, m)
        rim = m & ~cv2.erode(m.astype(np.uint8), np.ones((3, 3), np.uint8), borderType=cv2.BORDER_CONSTANT, borderValue=0).astype(bool)
        img = c.copy(); img[rim] = (c[rim] + bg[rim]) / 2
        out[n] = (m, img, nfit)
    X = np.vstack([img[m] for m, img, _ in out.values()])
    cv2.setRNGSeed(303)
    _, lb, _ = cv2.kmeans(lab(X), 255, None, (cv2.TERM_CRITERIA_EPS + cv2.TERM_CRITERIA_MAX_ITER, 60, 0.05), 3, cv2.KMEANS_PP_CENTERS)
    lb = lb.ravel(); pal = np.array([X[lb == i].mean(0) if (lb == i).any() else (0, 0, 0) for i in range(255)]).round().clip(0, 255).astype(np.uint8)
    o = 0; res = {}
    for n, (m, img, nfit) in out.items():
        k = int(m.sum()); q = np.zeros((240, 240), np.uint8); q[m] = lb[o:o + k] + 1; o += k
        res[n] = dict(q=q, m=m, img=img, nfit=nfit)
    return pal, res
def main():
    pal, res = build()
    flat = [0, 0, 0] + [int(v) for v in pal.ravel()]
    if '--check' in sys.argv:                  # (tests-host/v22/robot.py f) the committed sprites are this build's, index and palette
        bad = [n for n, r in res.items() if not (np.array_equal(np.asarray(Image.open(os.path.join(P, f'q_{n}.png'))), r['q'])
               and Image.open(os.path.join(P, f'q_{n}.png')).getpalette()[:768] == flat)]
        print(f'robot_pose_build: {len(res) - len(bad)}/{len(res)} pose sprites up to date' + (f' (stale: {" ".join(bad)})' if bad else ''))
        sys.exit(1 if bad else 0)
    for n, r in res.items():
        im = Image.fromarray(r['q'], 'P'); im.putpalette(flat); im.save(os.path.join(P, f'q_{n}.png'), optimize=False, transparency=0)
        e = np.sqrt(((pal[r['q'][r['m']] - 1].astype(float) - r['img'][r['m']]) ** 2).mean())
        print(f'{n:8s} {int(r["m"].sum()):5d} px, colour fit on {r["nfit"]} px, palette error {e:.1f} rms')
    if '--sheet' in sys.argv:
        out = sys.argv[sys.argv.index('--sheet') + 1]
        bg = np.asarray(Image.open(os.path.join(A, 'bg.png')).convert('RGB'))
        tiles = [('HOME (his picture)', bg)]
        for n, r in res.items():
            t = bg.copy(); t[r['m']] = pal[r['q'][r['m']] - 1]; tiles.append((n, t))
        from PIL import ImageDraw
        cw = (30, 34, 230, 206); s = 2; tw, th = (cw[2] - cw[0]) * s, (cw[3] - cw[1]) * s; cols = 4
        S = Image.new('RGB', (cols * tw, ((len(tiles) + cols - 1) // cols) * (th + 16)), (10, 12, 20)); d = ImageDraw.Draw(S)
        for i, (n, t) in enumerate(tiles):
            x, y = (i % cols) * tw, (i // cols) * (th + 16)
            S.paste(Image.fromarray(t).crop(cw).resize((tw, th), Image.NEAREST), (x, y + 16)); d.text((x + 4, y + 2), f'{i}: {n}', fill=(255, 240, 150))
        S.save(out)
if __name__ == '__main__': main()
