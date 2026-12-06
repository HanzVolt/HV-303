#!/usr/bin/env python3
"""v22_checks 9: the robot DJ (both boards: SMK-37 Elite and FM-1) and the lossless kit it makes room with (branch v22-robot). usage: robot.py WORKDIR REPO
 a. generated header up to date (tools/gen_robot.py --check)
 b. the lossless kit (tb303_drum_samples_fm1.h, both boards): tools/fm1_kit_check.sh (regenerates it; every sound decodes exactly)
 c. each board in the player: a RADIO show on the lossless kit vs the same build on the shared kit (-DTBD_SHARED_KIT): bit for bit
 d. robot at rest (RB_REST=1): every pixel outside the text bars is his picture's (tools/robot_assets/bg.png); the text is the
    picture's font (font.py metrics) drawn by a float reference here: differing text pixels reported, must be 0
 f. the pose frames (tools/robot_assets/poses, tools/robot_pose_build.py --check: the sprites are that build's): each pose held
    (RB_POSE=n) is his picture plus its sprite exactly (outside the text bars); the pose log (RB_LOG=1, 150 s: every pose shown): every change is a
    crossfade of one whole pose into the next (>= 2 blended frames, 1 between two quick poses; <= 250 ms) landing on it, starting on a
    16th; knob poses and home are held >= 2 beats (keys and fists may be quicker; idle comes at once when the 303 rests); a knob pose is the pose of the knob RADIO turns most
 e. robot live: the robot screen is up, the parts move, core 1's share of the plate (RB_C1_ROWS=6) gives the same frames as core 0
    alone (RB_C1_ROWS=0), and the audio is the same as the build without the robot (-DTB_ROBOT=0), bit for bit"""
import sys, os, re, subprocess, math
import numpy as np
from PIL import Image
W, REPO = sys.argv[1], sys.argv[2]
sys.path.insert(0, os.path.join(REPO, 'tools'))
import import_drums as I
import gen_robot as GR
GR.build()                                   # (fills GR.SPRITES: the pose sprites as the firmware draws them)
ok = True
def chk(c, msg):
    global ok
    print(('PASS ' if c else 'FAIL ') + msg); ok = ok and bool(c)
O = f'{W}/o/robot'; os.makedirs(O, exist_ok=True)
# a
for t in ('gen_robot.py', 'robot_pose_build.py'):
    r = subprocess.run([sys.executable, f'{REPO}/tools/{t}', '--check'], capture_output=True, text=True)
    chk(r.returncode == 0, f'robot {t} --check: {r.stdout.strip().splitlines()[-1]}')
# b
r = subprocess.run(['sh', f'{REPO}/tools/fm1_kit_check.sh'], capture_output=True, text=True, env=dict(os.environ, FM1KIT_DIR=f'{O}/llkit'))
last = [l for l in r.stdout.strip().splitlines() if l.strip()]
chk(r.returncode == 0 and 'ALL PASS' in r.stdout, f'kit (both boards): the shared kit stored losslessly decodes exactly (tools/fm1_kit_check.sh: {last[-1] if last else r.stderr.strip()[-200:]})')
hs, hk = open(f'{REPO}/common/tb303_drum_samples.h').read(), open(f'{REPO}/common/tb303_drum_samples_fm1.h').read()
kb = int(re.search(r'TBD_SMP_BYTES (\d+)u', hs).group(1)) - int(re.search(r'TBD_SMP_BYTES (\d+)u', hk).group(1))
# builds, per board
for BD in ('smk37', 'fm1'):
    def hb(out, *fl):
        cmd = ['cc', '-O2', '-w', '-DDINGHY_HOST', '-DAPP_VER="2.2.8-3030"', *(['-DBOARD_SMK37=1'] if BD == 'smk37' else []), *fl, f'-I{REPO}/{BD}/firmware/hal', f'-I{REPO}/{BD}/firmware/src',
               f'-I{REPO}/{BD}/firmware/gen', '-o', out, f'{REPO}/{BD}/firmware/src/volt.c', '-lm']
        subprocess.run(cmd, check=True)
    B = {'k': f'{O}/{BD}_kit', 'sh': f'{O}/{BD}_shared', 'nr': f'{O}/{BD}_norobot'}
    hb(B['k']); hb(B['sh'], '-DTBD_SHARED_KIT'); hb(B['nr'], '-DTB_ROBOT=0')
    def run(binp, tag, ev, env=None, fps=None):
        sc = f'{O}/{tag}.txt'; open(sc, 'w').write('\n'.join(f'{t} {e}' for t, e in ev) + '\n')
        e = dict(os.environ, HOST_STORE=''); e.update(env or {})
        r = subprocess.run([binp, f'{O}/{tag}', sc] + ([str(fps)] if fps else []), env=e, capture_output=True, text=True)
        return r.stdout + r.stderr
    def wav(tag):
        import wave
        w = wave.open(f'{O}/{tag}.wav'); return np.frombuffer(w.readframes(w.getnframes()), np.int16).astype(float)
    c9 = dict(fm1=(12, 7, 0, 1), smk37=(16, 10, 4, 5))[BD]
    START = [(300, f'btn {c9[0]}'), (2000, f'btndown {c9[1]}'), (2600, f'btnup {c9[1]}'), (3000, f'btn {c9[2]}'), (3200, f'btn {c9[3]}')]
    # c
    run(B['k'], BD + '_kit_k', START + [(45000, 'end')]); run(B['sh'], BD + '_kit_sh', START + [(45000, 'end')])
    a, b = wav(BD + '_kit_k'), wav(BD + '_kit_sh')
    chk(len(a) == len(b) and np.array_equal(a, b) and np.abs(b).max() > 0, f'{BD} lossless kit in the player (RADIO 45 s): the mix is the shared kit\'s bit for bit ({len(a)} samples; kit {kb} B smaller)')
    # d
    log = run(B['k'], BD + '_rest', START + [(12000, 'end')], dict(RB_REST='1'), fps=10)
    bg = GR.to565(np.asarray(Image.open(f'{REPO}/tools/robot_assets/bg.png').convert('RGB')))
    fr = lambda tag, i: GR.to565(np.asarray(Image.open(f'{O}/{tag}-{i:05d}.ppm').convert('RGB')))
    f = fr(BD + '_rest', 110)
    txt = np.zeros((240, 240), bool); txt[0:20, :] = True; txt[20:38, 0:82] = True; txt[217:240, :] = True
    chk((f[~txt] != bg[~txt]).sum() == 0, f'{BD} robot at rest: {(f[~txt] != bg[~txt]).sum()} pixels outside the text bars differ from his picture ({(~txt).sum()} compared)')
    tl = [l.split('|') for l in log.splitlines() if l.startswith('robot text ')]
    tl = [t for t in tl if int(t[0].split()[2]) <= 11000][-1]
    G = {k: np.array([[c == '#' for c in r] for r in v.split('|')], np.float32) for k, v in GR.G.items()}
    S, SY, GAP, BOLD = 1.45, 1.66, 1.35, 0.55
    def cover(text, ox, oy, sub=4):              # robot-ref/py/font.py coverage(), as the picture was fitted
        xs = []; x = ox
        for ch in text: xs.append(x); x += (G[ch].shape[1] + BOLD) * S + GAP
        w = int(np.ceil(x)) + 2; h = int(np.ceil(oy + (7 + BOLD) * SY)) + 2
        big = np.zeros((h * sub, w * sub), np.float32)
        for ch, gx in zip(text, xs):
            g = G[ch]
            for r in range(7):
                for c in range(g.shape[1]):
                    if g[r, c]: big[int(round((oy + r * SY) * sub)):int(round((oy + (r + 1 + BOLD) * SY) * sub)), int(round((gx + c * S) * sub)):int(round((gx + (c + 1 + BOLD) * S) * sub))] = 1
        return big.reshape(h, sub, w, sub).mean((1, 3))
    def draw(img, t, x, y, col, right=False):
        if right: x = x - (sum((G[c].shape[1] + BOLD) * S + GAP for c in t) - GAP)
        ix, iy = int(np.floor(x)), int(np.floor(y)); cv = cover(t, x - ix, y - iy)
        h, w = cv.shape; h = min(h, 240 - iy); w = min(w, 240 - ix)
        A = cv[:h, :w, None]; reg = img[iy:iy + h, ix:ix + w].astype(np.float32)
        img[iy:iy + h, ix:ix + w] = (reg * (1 - A) + np.array(col, np.float32) * A).clip(0, 255).astype(np.uint8)
    ref = GR.from565(bg).copy(); BL, YE = (195, 232, 252), (240, 240, 156)
    for (x, y, rt), s, col in zip([(5.0, 3.9, 0), (5.0, 21.4, 0), (236.5, 3.9, 1), (2.75, 220.6, 0), (39.25, 220.6, 0), (91.25, 220.6, 0), (236.0, 220.6, 1)], tl[1:], [BL] * 4 + [YE] + [BL] * 2):
        if s: draw(ref, s, x, y, col, rt)
    r5 = GR.to565(ref); nd = int((f[txt] != r5[txt]).sum())
    chk(nd == 0, f'{BD} robot text "{tl[1]}" "{tl[2]}" "{tl[3]}" / "{tl[4]} {tl[5]}" "{tl[6]}" "{tl[7]}": {nd} pixels differ from the font reference')
    Image.fromarray(np.hstack([GR.from565(f), ref])).save(f'{O}/{BD}_rest_vs_ref.png')
    # e
    EV = START + [(40000, 'end')]
    run(B['k'], BD + '_live6', EV, dict(RB_C1_ROWS='6'), fps=5); l0 = run(B['k'], BD + '_live0', EV, dict(RB_C1_ROWS='0'), fps=5); run(B['nr'], BD + '_live_nr', EV)
    st6 = [l for l in open(f'{O}/{BD}_live6.txt').read().splitlines()]
    same = all(open(f'{O}/{BD}_live6-{i:05d}.ppm', 'rb').read() == open(f'{O}/{BD}_live0-{i:05d}.ppm', 'rb').read() for i in range(0, 200))
    rep6 = [l for l in run(B['k'], BD + '_live6b', EV, dict(RB_C1_ROWS='6')).splitlines() if l.startswith('robot:')]
    chk(same, f'{BD} robot: the frames with core 1 taking 6 plate rows a block are the frames of core 0 alone (200 frames, 40 s); {rep6[0] if rep6 else "no report"}')
    mv = 0; up = 0
    for i in range(50, 200):
        g = fr(BD + '_live6', i)
        up += int((g[150:206] == bg[150:206]).mean() > 0.9)
        mv += int((g[100:180, 70:200] != bg[100:180, 70:200]).sum() > 200)
    chk(up >= 140 and mv >= 100, f'{BD} robot live: the screen is the robot in {up}/150 frames (10-40 s), the robot / lights move in {mv}/150')
    chk(np.array_equal(wav(BD + '_live6'), wav(BD + '_live_nr')) and np.array_equal(wav(BD + '_live0'), wav(BD + '_live_nr')), f'{BD} robot: the audio (RADIO 40 s) is bit for bit the build without the robot (-DTB_ROBOT=0)')
    # f the pose frames (v2.2.4): every pose drawn on the screen is his picture plus that pose's sprite, exactly
    bad = []
    for k, S in enumerate(GR.SPRITES):
        log = run(B['k'], f'{BD}_po{k}', START + [(12000, 'end')], dict(RB_POSE=str(k)), fps=10)
        ref = bg.copy(); m = S['q'] > 0; ref[m] = S['px'][m]
        g = fr(f'{BD}_po{k}', 110); nd = int(((g != ref) & ~txt).sum())
        if nd: bad.append(f'{S["name"]} {nd} px')
    chk(not bad, f'{BD} robot poses: each of the {len(GR.SPRITES)} poses held (RB_POSE=n) is his picture plus its sprite pixel for pixel outside the text bars ({", ".join(bad) if bad else "0 pixels differ"})')
    # the moves (pose log, RB_LOG=1, 75 s): ms pa pb mix want kn d16 st running
    pl = [list(map(int, l.split()[2:])) for l in run(B['k'], BD + '_pose', START + [(150000, 'end')], dict(RB_LOG='1')).splitlines() if l.startswith('robot pose ')]
    PN = GR.POSES; QK = {PN.index(n) for n in ('keys1', 'keys2', 'keys3', 'fist_r', 'fist_l')}; KP = {PN.index(n) for n in ('cutoff', 'cutoff2', 'res', 'env', 'accent', 'both')}
    kpose = [PN.index(K[4]) for K in GR.KNOBS]
    mv = []; i = 1
    while i < len(pl):
        if pl[i][3] > 0 and pl[i - 1][3] == 0:
            j = i
            while j < len(pl) and pl[j][3] > 0 and pl[j][1:3] == pl[i][1:3]: j += 1
            mv.append(dict(i=i, t=pl[i][0], t_prev=pl[i - 1][0], a=pl[i][1], b=pl[i][2], n=j - i, end=pl[j][0] if j < len(pl) else None,
                           mono=all(pl[q][3] <= pl[q + 1][3] for q in range(i, j - 1)), land=j < len(pl) and pl[j][1] == pl[j][2] == pl[i][2] and pl[j][3] == 0,
                           st16=pl[i][7] != pl[i - 1][7] or not pl[i][8], run=pl[i][8], want=pl[i][4], kn=pl[i][5], d16=pl[i][6]))
            i = j
        else: i += 1
    whole = all(q[3] > 0 or q[1] == q[2] for q in pl)
    qq = lambda m: m['a'] in QK and m['b'] in QK
    badx = [m for m in mv if not (m['mono'] and m['land'] and m['n'] >= (1 if qq(m) else 2) and m['end'] - m['t'] <= 250)]
    used = sorted({q[1] for q in pl if q[3] == 0 and q[1] >= 0})
    chk(len(mv) >= 80 and whole and not badx and len(used) == len(PN), f'{BD} robot moves: {len(mv)} pose changes in 150 s, each a crossfade of one whole pose into the next ({min(m["n"] for m in mv) if mv else 0}-{max(m["n"] for m in mv) if mv else 0} blended frames, '
        f'{max(m["end"] - m["t"] for m in mv) if mv else 0} ms at most from its start to the first frame on the new pose, limit 250), landing on the pose; between moves a whole pose (every pose shown: {" ".join(["home"] + [PN[u] for u in used])}){"; bad: " + str(badx[:3]) if badx else ""}')
    hold = []; bh = []
    for m1, m2 in zip(mv, mv[1:]):
        if not (m1['run'] and m2['run']) or {m1['a'], m1['b'], m2['b']} & QK or m2['b'] == PN.index('idle') or any(q[4] in QK for q in pl[m1['i']:m2['i'] + 1]): continue
        hold.append(m2['t'] - m1['t'])
        if m2['t'] - m1['t'] < 8 * m2['d16'] - 2: bh.append((m1['t'], m2['t'], m2['d16']))
    ons = [m for m in mv if m['run']]
    chk(hold and not bh and all(m['st16'] for m in ons), f'{BD} robot timing: every move starts on a 16th ({len(ons)} moves); a knob pose or home is held at least 2 beats ({len(hold)} holds, shortest {min(hold) if hold else 0} ms){"; short: " + str(bh[:3]) if bh else ""}')
    km = [m for m in ons if m['b'] in KP]
    bk = [m for m in km if not (m['kn'] >= 0 and m['want'] == m['b'] and (kpose[m['kn']] == m['b'] or (PN[kpose[m['kn']]], PN[m['b']]) == ('cutoff', 'cutoff2')))]
    from collections import Counter
    kc = Counter(GR.KNOBS[m['kn']][0] for m in km if m['kn'] >= 0)
    chk(len(km) >= 15 and not bk, f'{BD} robot knob poses follow RADIO: {len(km)} moves to a knob pose, each to the pose of the knob RADIO turns most ({", ".join(f"{k} {v}" for k, v in kc.most_common())}){"; bad: " + str(bk[:3]) if bk else ""}')
sys.exit(0 if ok else 1)
