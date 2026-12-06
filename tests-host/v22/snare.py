#!/usr/bin/env python3
"""v22_checks 17 (v2.2.8): RADIO's snare rolls. usage: snare.py WORKDIR REPO. Binaries in WORKDIR: f_<board> (as shipped; host logs RADIO_LOG, TB_DRUMLOG, TB_LIMLOG).
Hans: snare rolls are fine as the build into a drop and as a fill at a phrase or section end, and nowhere else (no rolls in the body of an intro, groove, drop, break or
outro, no constant rolling). A 30-minute RADIO render per genre lock and board (ACID HOUSE TECHNO TRANCE GOA): every drum step is classed BUILD (the drum lane's build),
FILL (the 8-bar phrase-end fill in a drop, or a planned fill bar) or GROOVE. Checks: no run of 4+ snare hits (each at most two 16ths after the last) made of GROOVE steps
(the factory ROLL patterns never play as a groove: ACID 12, TECHNO 12, TRANCE 9-12), no snare / clap / tom run longer than 4 bars anywhere (the 4-bar build is the longest
legitimate one), the safety net behind it never had to cut a hit, and the builds and the fills still happen."""
import sys, os, re, subprocess, collections
W = sys.argv[1]
ok = True
def chk(c, msg):
    global ok
    print(('PASS ' if c else 'FAIL ') + msg); ok = ok and bool(c)
B = {'fm1': dict(OD=0, OU=1, GLO=7, PLAY=12, SEL=0), 'smk37': dict(OD=4, OU=5, GLO=10, PLAY=16, SEL=1)}
GN = ['ACID', 'HOUSE', 'TECHNO', 'TRANCE', 'GOA']
MIN = int(os.environ.get('V22_SNARE_MIN', '30'))
def run(b, g, tag):
    c = B[b]
    ev = [(300, f'btn {c["PLAY"]}'), (2000, f'btndown {c["GLO"]}'), (2600, f'btnup {c["GLO"]}'), (3000, f'btn {c["OD"]}'), (3200, f'btn {c["OU"]}'),
          (3800, f'enc {c["SEL"]} {g + 1}'), (MIN * 60000, 'end')]
    sc = f'{W}/o/{tag}.txt'; open(sc, 'w').write('\n'.join(f'{t} {e}' for t, e in ev) + '\n')
    for x in ('log', 'dl', 'lim'):
        if os.path.exists(f'{W}/o/{tag}.{x}'): os.remove(f'{W}/o/{tag}.{x}')
    e = dict(os.environ, HOST_STORE='', RADIO_LOG=f'{W}/o/{tag}.log', TB_DRUMLOG=f'{W}/o/{tag}.dl', TB_LIMLOG=f'{W}/o/{tag}.lim')
    subprocess.run([f'{W}/f_{b}', f'{W}/o/{tag}', sc], env=e, capture_output=True, check=True)
    os.remove(f'{W}/o/{tag}.wav')
    fills = set(); tracks = []
    for l in open(f'{W}/o/{tag}.log'):
        if l[0] != 'E': continue
        m = re.match(r'E \d+ (\d+) FILL bar (\d+) tier', l)
        if m: fills.add(int(m[2]))
        m = re.match(r'E \d+ (\d+) TRACK \d+ genre (\w+)', l)
        if m: tracks.append((int(m[1]), m[2]))
    D = {}
    for l in open(f'{W}/o/{tag}.dl'):
        p = l.split(); D[int(p[1])] = tuple(int(x) for x in p[2:])   # brk, drift fill, fill_on, snare, clap, tom, kick
    lim = os.path.exists(f'{W}/o/{tag}.lim') and os.path.getsize(f'{W}/o/{tag}.lim') > 0
    return fills, tracks, D, lim
def runs(steps, maxgap, minhits):
    out = []; cur = []
    for n in steps:
        if cur and n - cur[-1] <= maxgap: cur.append(n)
        else:
            if len(cur) >= minhits: out.append(cur)
            cur = [n]
    if len(cur) >= minhits: out.append(cur)
    return out
for b in B:
    for g, name in enumerate(GN):
        fills, tracks, D, lim = run(b, g, f'sn_{b}_{name}')
        songs = [t for t in tracks if t[1] == name]
        cls = {}
        for n, d in D.items():
            cls[n] = 'BUILD' if d[0] >= 2 else 'FILL' if d[1] or (n >> 4) in fills else 'GROOVE'
        snare = sorted(n for n, d in D.items() if d[3])
        groove = [r for r in runs([n for n in snare if cls[n] == 'GROOVE'], 2, 4)]
        allr = runs(sorted(n for n, d in D.items() if d[3] or d[4] or d[5]), 2, 4)
        longest = max([(r[-1] - r[0] + 1) / 16.0 for r in allr] or [0])
        nb = len(runs([n for n in snare if cls[n] == 'BUILD'], 2, 4)); nf = len(runs([n for n in snare if cls[n] == 'FILL'], 2, 4))
        chk(len(songs) >= 3, f'{b} {name}: {len(songs)} songs in {MIN} min')
        chk(not groove, f'{b} {name}: no snare roll in a groove ({len(groove)} found; builds {nb}, fills {nf})')
        chk(longest <= 4.0, f'{b} {name}: the longest snare / clap / tom roll is {longest:.2f} bars (limit 4, the build)')
        chk(not lim, f'{b} {name}: the safety net cut nothing')
        chk(nb >= 1 and len(fills) >= 1, f'{b} {name}: the build rolls and the planned fills are still there ({nb} build rolls, {len(fills)} fill bars, {nf} snare fills)')
sys.exit(0 if ok else 1)
