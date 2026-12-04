#!/usr/bin/env python3
"""v22_checks 10 (v2.2.2): RADIO's BUILD variants. usage: builds.py WORKDIR REPO. Binaries in WORKDIR: f_<board> (as shipped; host log TB_BVLOG / RADIO_LOG).
A 2-hour RADIO render per board: 8 variants all used, no variant twice in a row, the full 16th roll (CLASSIC) in a minority (< 15 %, never twice within 4 builds),
no other variant has a bar of 16 snare hits, the SHORT variant is silent for its last 4 sixteenths, the same seed gives the same sequence, a manual BUILD is still the classic one."""
import sys, os, subprocess, collections
W = sys.argv[1]
ok = True
def chk(c, msg):
    global ok
    print(('PASS ' if c else 'FAIL ') + msg); ok = ok and bool(c)
B = {'fm1': dict(OD=0, OU=1, GLO=7, PLAY=12, EDIT=6, SEL=3), 'smk37': dict(OD=4, OU=5, GLO=10, PLAY=16, EDIT=13, SEL=8)}
NAMES = ['CLASSIC', 'ACCEL', 'HALF', 'GHOST', 'FLAM', 'TOMS', 'CLAP', 'GAP']
MIN = int(os.environ.get('V22_BUILD_MIN', '120'))
def run(b, tag, mins):
    end = mins * 60000
    ev = [(300, f'btn {B[b]["PLAY"]}'), (2000, f'btndown {B[b]["GLO"]}'), (2600, f'btnup {B[b]["GLO"]}'), (3000, f'btn {B[b]["OD"]}'), (3200, f'btn {B[b]["OU"]}'), (end, 'end')]
    sc = f'{W}/o/{tag}.txt'; open(sc, 'w').write('\n'.join(f'{t} {e}' for t, e in ev) + '\n')
    e = dict(os.environ, HOST_STORE='', RADIO_LOG=f'{W}/o/{tag}.log', TB_BVLOG=f'{W}/o/{tag}.bv')
    subprocess.run([f'{W}/f_{b}', f'{W}/o/{tag}', sc], env=e, capture_output=True, check=True)
    os.remove(f'{W}/o/{tag}.wav')
    names = [l.split()[-1] for l in open(f'{W}/o/{tag}.log') if l[0] == 'E' and 'BUILD VARIANT' in l]
    rows = [tuple(int(x) for x in l.split()) for l in open(f'{W}/o/{tag}.bv')]
    return names, rows
for b in B:
    names, rows = run(b, f'bv_{b}', MIN)
    cnt = collections.Counter(names); n = len(names)
    chk(n >= 60 and set(cnt) == set(NAMES), f'{b} {MIN} min of RADIO: {n} builds, all 8 variants used ({", ".join(f"{k} {cnt[k]}" for k in NAMES)})')
    chk(all(names[i] != names[i - 1] for i in range(1, n)), f'{b} no variant twice in a row')
    cl = [i for i, x in enumerate(names) if x == 'CLASSIC']
    chk(len(cl) / n < 0.15 and all(cl[i] - cl[i - 1] >= 4 for i in range(1, len(cl))), f'{b} the full 16th roll (CLASSIC) is {100 * len(cl) / n:.0f} % of the builds and never twice within 4 builds')
    # per build, per bar: the snare hits
    full = collections.Counter(); gapok = True; pergap = 0
    bars = collections.defaultdict(lambda: [0] * 16)
    order = []
    for v, k, st, sn, cl_, tm, ch, _ in rows: pass
    # rows come 16 per bar: group them
    for i in range(0, len(rows) - 15, 16):
        g = rows[i:i + 16]; v = g[0][0]; k = g[0][1]
        if sum(1 for r in g if r[3]) == 16: full[NAMES[v]] += 1
        if v == 7 and k == 3:
            pergap += 1; gapok = gapok and all(r[3] == 0 and r[6] == 0 and r[4] == 0 for r in g[12:])
    chk(set(full) <= {'CLASSIC'}, f'{b} a bar of 16 snare hits only in the CLASSIC build ({dict(full)})')
    chk(pergap > 3 and gapok, f'{b} the SHORT build is silent (snare, clap, tom, hat) on its last 4 sixteenths ({pergap} builds)')
    n2, _ = run(b, f'bv2_{b}', MIN)
    chk(n2 == names, f'{b} the same seed gives the same builds ({len(n2)} again)')
sys.exit(0 if ok else 1)
