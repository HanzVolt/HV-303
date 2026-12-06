#!/usr/bin/env python3
"""v22_checks 13 (v2.2.7 G2 pad; was the v2.2.4 calm pad): RADIO plays the v2.2.2 pad engine and voice, and every song draws a PAD PLAY STYLE from its genre's
bag. usage: pads.py WORKDIR REPO. Binaries in WORKDIR: t_<board> (taps; host PAD_LOG and RADIO_LOG). A 60-minute RADIO show per board:
 1. every song logs one style (EARLY HELD SWELL DRONE STABS ANSWER ARP HUSH), never the same twice in a row, EARLY on 15..45 % of the songs (3 in its 10-slot
    bag), at least 6 of the 8 styles in the hour; the same seed plays the same styles;
 2. the styles play as designed (from 8 s into the song, after the lanes settle): EARLY is v2.2.2's busy pad (plucks and stabs, the most onsets); HELD, SWELL,
    DRONE and HUSH hold chords (no plucks, no stabs); DRONE one chord for 16 bars (<= 2.5 changes a minute) on 3 voices; HUSH 3 voices; HELD / SWELL 5..6;
    STABS, ANSWER and ARP stab the chord on 4 voices, ARP the most (dotted 8ths); no LINE plucks outside EARLY; the lowest voice never under F2 (MIDI 41,
    v2.2.2's own floor: the DRONE pedal stays over it);
 3. no v2.2.4 pad-free plan (no PAD OUT / IN fades): GHOST is on at every drop;
 4. the pad sits behind the 303 in every style (median short-term pad - 303 on the drops <= -5 LU, the v2.2.1 rule; EARLY <= -8 LU) and the 303 is never over the drums
    (drums - 303 on the drops >= -2 LU in every genre)."""
import sys, os, re, subprocess, statistics, collections, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ebu import series
W = sys.argv[1]
ok = True
def chk(c, msg):
    global ok
    print(('PASS ' if c else 'FAIL ') + msg); ok = ok and bool(c)
B = {'fm1': dict(OD=0, OU=1, GLO=7, PLAY=12), 'smk37': dict(OD=4, OU=5, GLO=10, PLAY=16)}
MIN = int(os.environ.get('V22_PADS_MIN', '60'))
GR = 8000                                                         # ms into a song before its style's lanes are judged
def run(b, tag, mins, taps=True):
    ev = [(300, f'btn {B[b]["PLAY"]}'), (2000, f'btndown {B[b]["GLO"]}'), (2600, f'btnup {B[b]["GLO"]}'), (3000, f'btn {B[b]["OD"]}'), (3200, f'btn {B[b]["OU"]}'), (mins * 60000, 'end')]
    sc = f'{W}/o/{tag}.txt'; open(sc, 'w').write('\n'.join(f'{t} {e}' for t, e in ev) + '\n')
    e = dict(os.environ, HOST_STORE='', RADIO_LOG=f'{W}/o/{tag}.log', PAD_LOG=f'{W}/o/{tag}.plog')
    if taps: e.update(TAP303=f'{W}/o/{tag}.303', TAPPAD=f'{W}/o/{tag}.pad', TAPDRUM=f'{W}/o/{tag}.drum')
    subprocess.run([f'{W}/t_{b}', f'{W}/o/{tag}', sc], env=e, capture_output=True, check=True)
    os.remove(f'{W}/o/{tag}.wav')
    E = [(int(v[1]), ' '.join(v[3:])) for v in (l.split() for l in open(f'{W}/o/{tag}.log') if l[0] == 'E')]
    P = [l.split() for l in open(f'{W}/o/{tag}.plog')]
    return E, P
for b in B:
    E, P = run(b, f'pads_{b}', MIN)
    tend = E[-1][0]
    tr = []                                                       # [ms, genre, style]
    drops = []; ghost = None; gh_drop = []
    for ms, t in E:
        if t.startswith('TRACK '): tr.append([ms, t.split()[3], None])
        elif t.startswith('PADSTYLE ') and tr and tr[-1][2] is None: tr[-1][2] = t.split()[1]
        elif t == 'GHOST ON': ghost = True
        elif t == 'GHOST OFF': ghost = False
        elif t.startswith('SECTION DROP'): drops.append((ms, int(t.split()[3]))); gh_drop.append(ghost)
    sty = [s for _, _, s in tr]
    cnt = collections.Counter(sty)
    rep = sum(1 for i in range(1, len(sty)) if sty[i] == sty[i - 1])
    chk(len(tr) >= 12 and None not in sty and rep == 0 and 0.15 <= cnt['EARLY'] / len(tr) <= 0.45 and len(cnt) >= 6,
        f'{b} {MIN} min: {len(tr)} songs, one style each {dict(cnt)}, {rep} repeats in a row, EARLY {100 * cnt["EARLY"] / max(len(tr), 1):.0f} % (15..45 %), {len(cnt)} of 8 styles (>= 6)')
    # 2. the styles' shapes
    ends = [x[0] for x in tr[1:]] + [tend]
    st = collections.defaultdict(lambda: dict(min=0.0, C=0, L=0, P=0, nv=collections.Counter(), low=99))
    for (ms, g, s), z in zip(tr, ends):
        d = st[s]; d['min'] += max(0, z - ms - GR) / 60000; last = None
        for v in P:
            t = int(v[0])
            if t < ms + GR or t >= z: continue
            if v[1] == 'C':
                nv = int(v[2]); vo = tuple(int(x) for x in v[3:3 + nv])
                if vo != last: d['C'] += 1; last = vo
                d['nv'][nv] += 1; d['low'] = min(d['low'], min(vo))
            elif v[1] == 'L': d['L'] += 1
            elif v[1] == 'P': d['P'] += 1
    r = lambda s, k: st[s][k] / max(st[s]['min'], 1e-9)
    on = lambda s: r(s, 'C') + r(s, 'L') + r(s, 'P')
    def nvs(s): return set(st[s]['nv'])
    bad = []
    for s, d in st.items():
        if d['min'] < 0.5: continue
        if s != 'EARLY' and d['L']: bad.append((s, 'LINE plucks', d['L']))
        if s in ('HELD', 'SWELL', 'DRONE', 'HUSH') and d['P']: bad.append((s, 'stabs', d['P']))
        if s in ('STABS', 'ANSWER', 'ARP') and r(s, 'P') < 10: bad.append((s, 'too few stabs', round(r(s, 'P'), 1)))
        if s == 'DRONE' and (r(s, 'C') > 2.5 or nvs(s) != {3}): bad.append((s, 'chords / voices', round(r(s, 'C'), 1), sorted(nvs(s))))
        if s == 'HUSH' and nvs(s) != {3}: bad.append((s, 'voices', sorted(nvs(s))))
        if s in ('HELD', 'SWELL') and not nvs(s) <= {5, 6}: bad.append((s, 'voices', sorted(nvs(s))))
        if s in ('STABS', 'ANSWER', 'ARP') and nvs(s) != {4}: bad.append((s, 'voices', sorted(nvs(s))))
        if d['low'] < 41: bad.append((s, 'under F2', d['low']))
    if 'EARLY' in st and st['EARLY']['min'] >= 0.5:
        if not (st['EARLY']['L'] and st['EARLY']['P'] and all(on('EARLY') > on(s) for s in st if s not in ('EARLY', 'ARP') and st[s]['min'] >= 0.5)): bad.append(('EARLY', 'not the busiest', round(on('EARLY'), 1)))
    if 'ARP' in st and st['ARP']['min'] >= 0.5 and not all(r('ARP', 'P') >= r(s, 'P') for s in ('STABS', 'ANSWER') if st[s]['min'] >= 0.5): bad.append(('ARP', 'not the most stabs'))
    chk(not bad, f'{b} the styles play as designed: ' + ', '.join(f'{s} {r(s, "C"):.1f} chords / {r(s, "L"):.0f} plucks / {r(s, "P"):.0f} stabs a min, voices {sorted(nvs(s))}, low {st[s]["low"]}' for s in sorted(st)) + (f' ({bad[:3]})' if bad else ''))
    # 3. no pad-free plan
    fades = [t for _, t in E if t.startswith(('PAD OUT', 'PAD IN'))]
    chk(not fades and drops and all(gh_drop), f'{b} no pad-free plan: {len(fades)} PAD OUT / IN fades; GHOST on at {sum(1 for g in gh_drop if g)} of {len(drops)} drops')
    # 4. levels on the drops: pad behind the 303, the 303 never over the drums
    t3, s3, _, _ = series(f'{W}/o/pads_{b}.303'); tp, sp, _, _ = series(f'{W}/o/pads_{b}.pad'); td, sd, _, _ = series(f'{W}/o/pads_{b}.drum')
    n = min(len(s3), len(sp), len(sd)); t3, s3, sp, sd = t3[:n], s3[:n], sp[:n], sd[:n]
    secs = [(ms, int(t.split()[3])) for ms, t in E if t.startswith('SECTION DROP')]
    per = collections.defaultdict(list); perg = collections.defaultdict(list)
    for ms, bars in secs:
        k = max(i for i in range(len(tr)) if tr[i][0] <= ms); g, s = tr[k][1], tr[k][2]
        bpm = next((int(re.search(r'bpm (\d+)', t).group(1)) for m2, t in E if t.startswith('TRACK ') and m2 == tr[k][0]), 128)
        a, z = ms / 1000 + 3.0, ms / 1000 + bars * 240 / bpm
        m = (t3 >= a) & (t3 < z) & (s3 > -50) & (sp > -70) & (sd > -50)
        per[s] += list(sp[m] - s3[m]); perg[g] += list(sd[m] - s3[m])
    lv = {s: float(np.median(v)) for s, v in per.items() if len(v) > 20}
    dg = {g: float(np.median(v)) for g, v in perg.items() if len(v) > 20}
    chk(lv and all(v <= -5.0 for v in lv.values()) and lv.get('EARLY', -99) <= -8.0, f'{b} the pad behind the 303 on the drops (median short-term pad - 303, limit -5 LU, EARLY -8): ' + ', '.join(f'{s} {v:+.1f}' for s, v in sorted(lv.items())))
    chk(dg and all(v >= -2.0 for v in dg.values()), f'{b} the 303 never over the drums on the drops (median drums - 303, limit -2 LU): ' + ', '.join(f'{g} {v:+.1f}' for g, v in sorted(dg.items())))
    for e in ('303', 'pad', 'drum'):
        if os.path.exists(f'{W}/o/pads_{b}.{e}'): os.remove(f'{W}/o/pads_{b}.{e}')
    # 1b. the same seed: the same styles
    E2, _ = run(b, f'pads2_{b}', 15, taps=False)
    s2 = [t.split()[1] for _, t in E2 if t.startswith('PADSTYLE ')]
    chk(len(s2) >= 3 and s2 == [t.split()[1] for _, t in E if t.startswith('PADSTYLE ')][:len(s2)], f'{b} the same seed plays the same styles ({s2})')
sys.exit(0 if ok else 1)
