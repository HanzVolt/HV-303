#!/usr/bin/env python3
"""v2.2.4 robot poses, step 1: Hans's approved pose frames (full-screen images an image model drew from his picture, 1024 x 1024) aligned to his
240 x 240 screen. Each frame is registered to his picture (tools/robot_assets/../hans-robot-dj-screen.jpg scaled as robot-ref/py/base.py does:
1500 x 1508 -> 240 x 240, Lanczos) by an affine ECC fit on the background only (the robot, the synth top and the text bars masked out),
then resampled (4x supersampled, Lanczos down) into the screen's own grid: tools/robot_assets/poses/src_<name>.png (RGB) + poses.json.
The generated frames are not kept in the tree (they live in the bot's asset store); this records which frame each pose came from.
  python3 tools/robot_pose_import.py <asset dir>"""
import os, sys, json
import numpy as np, cv2
from PIL import Image
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, 'tools', 'robot_assets', 'poses')
SRC = os.environ.get('RB_SCREEN', '/workspace/hv303-radio-vis/ref/hans-robot-dj-screen.jpg')
# pose name, the generated frame (sha256 file name in the asset store), what it shows
POSES = [
    ('cutoff',  '78e408b1081701e890d184c41658052e8607c49eb5c614192502ff77ada56b9e', 'right fingers on CUTOFF'),
    ('cutoff2', 'bb88ba421f2711a80924fa037dabaed5cabfe9d03b18cc5251ef5013029586ea', 'right hand gripping CUTOFF (Hans\'s approved A)'),
    ('res',     '04ab96532a8a21882a529d74831da182c364616abb6b9c62239f61b9d63c1ead', 'right arm stretched to RESONANCE'),
    ('env',     '28ec64beee590f952a2a090bbdf4ebb5c7019af65a711f0ffdbb78ddca2534e5', 'right fingers on ENV MOD'),
    ('accent',  '158dafdb58a2c1b6565e1e7b1b7f37b65869eec4c48079c98212961ef9db4687', 'right hand down on the lower row (ACCENT / DECAY)'),
    ('both',    'c7f8ae2fa2e3b3f431749565b64acdb12027f1494165ed6a82c903137f6c08a2', 'both hands on knobs (Hans\'s approved B)'),
    ('keys1',   '838d97a5009ff3473e949e41407406209bace6fd546e61a73199e326fdf82431', 'fill: both hands on the step keys'),
    ('keys2',   'e491e6f61238a862f4a22e838a874ff252ce056a0e68e2f17d95ed02a152fe43', 'fill: right hand up over the keys'),
    ('keys3',   '8c24df051dd2244fa6aaebf00ce33fa34c54ddad4520a75359efc4d473ff6af2', 'fill: right hand pressing further left (replaces the drifted C)'),
    ('fist_r',  '00c135e8dd53e06d6aeebadf8a1d0b36885a6b61190a4bc875688f05c8683e9a', 'right fist pump, left hand on the keys (Hans\'s approved D)'),
    ('fist_l',  'd20e10d701cbeb50d0dc867c25115be515d4e154b20e059d3f3e2dc13714e38f', 'left fist pump'),
    ('idle',    '245b837df7da2a29cb7f79b4e1d35324feee05e4ed148549af9a96c1bfd8bd0d', 'idle: hands back, resting'),
]
def ref(n): return np.asarray(Image.open(SRC).convert('RGB').resize((n, n), Image.LANCZOS))
def align(path, n=480, out=240):
    R = ref(n).astype(np.float32); G = np.asarray(Image.open(path).convert('RGB').resize((n, n), Image.LANCZOS)).astype(np.float32); s = n / 240
    m = np.ones((n, n), np.uint8); m[int(25 * s):int(195 * s), int(55 * s):int(215 * s)] = 0; m[:int(40 * s), :] = 0; m[int(215 * s):, :] = 0
    rg = cv2.GaussianBlur(cv2.cvtColor(R, cv2.COLOR_RGB2GRAY), (0, 0), 1.5); gg = cv2.GaussianBlur(cv2.cvtColor(G, cv2.COLOR_RGB2GRAY), (0, 0), 1.5)
    cc, W = cv2.findTransformECC(rg, gg, np.eye(2, 3, dtype=np.float32), cv2.MOTION_AFFINE, (cv2.TERM_CRITERIA_EPS | cv2.TERM_CRITERIA_COUNT, 300, 1e-6), m, 5)
    big = np.asarray(Image.open(path).convert('RGB')).astype(np.float32); B = big.shape[0]; k = 4
    M = (np.diag([B / n, B / n, 1.0]) @ np.vstack([W, [0, 0, 1]]) @ np.diag([n / out, n / out, 1.0]) @ np.diag([1 / k, 1 / k, 1.0]))[:2]
    w = cv2.warpAffine(big, M, (out * k, out * k), flags=cv2.INTER_LINEAR | cv2.WARP_INVERSE_MAP, borderMode=cv2.BORDER_REFLECT)
    return float(cc), W, np.asarray(Image.fromarray(w.clip(0, 255).astype(np.uint8)).resize((out, out), Image.LANCZOS))
def main():
    d = sys.argv[1]; os.makedirs(OUT, exist_ok=True); meta = []
    for name, h, what in POSES:
        cc, W, img = align(os.path.join(d, h + '.jpg'))
        Image.fromarray(img).save(os.path.join(OUT, f'src_{name}.png'), optimize=True)
        meta.append(dict(name=name, frame=h + '.jpg', what=what, ecc=round(cc, 4), affine=[[round(float(v), 5) for v in r] for r in W]))
        print(f'{name:8s} ecc {cc:.4f}  {what}')
    json.dump(meta, open(os.path.join(OUT, 'poses.json'), 'w'), indent=1)
if __name__ == '__main__': main()
