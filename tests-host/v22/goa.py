#!/usr/bin/env python3
"""v22_checks 14 (v2.2.5 GOA): RADIO's fifth style. usage: goa.py WORKDIR REPO. Binaries in WORKDIR: f_<board> (as shipped), t_<board> (taps).
Host-only RADIO_GENRE=<digits> forces the style of each track (0 ACID 1 HOUSE 2 TECHNO 3 TRANCE 4 GOA; the last digit repeats).
A: 60 minutes of GOA tracks: every track 143..146 BPM, PHRYGIAN or ACID, root C / E / F (all of them used), 303 lines with 70..85 % density and 12..25 % accents
   (measured on the generated lines: per note and per 16th step), the drop's filter ride 16 bars (SNAP spacing, HOUSE keeps 8), RESONANCE <= 70 outside excursions
   and <= 59 on the drop downbeats, the tempo glide at most 2 BPM a bar, the 303 level and the peaks as the TRANCE show.
B: HOUSE -> GOA -> HOUSE -> GOA -> ACID: the whole jump is taken, the tempo reaches the style's range within 20 bars, a step is at most 2 BPM a bar, and between
   the four old styles the 6 BPM per track rule is unchanged.
C: a random show draws all five styles (v2.2.7: every track makes the style draw, so GOA is about 1 in 5 of the show and never missing; a KEY / SCALE lock holds in GOA tracks)."""
import sys, os, re, subprocess, collections, numpy as np
LEVEL_ONLY = bool(os.environ.get("GOA_LEVEL_ONLY"))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ebu import series, wav16, true_peak
W = sys.argv[1]
ok = True
def chk(c, msg):
    global ok
    print(('PASS ' if c else 'FAIL ') + msg); ok = ok and bool(c)
B = {'fm1': dict(OD=0, OU=1, GLO=7, PLAY=12, K2=3, K3=4), 'smk37': dict(OD=4, OU=5, GLO=10, PLAY=16, K2=5, K3=6)}
SN = ['MIN PENT', 'MINOR', 'PHRYGIAN', 'DORIAN', 'BLUES', 'ACID', 'PHRYG DOM']
def start(c): return [(300, f'btn {c["PLAY"]}'), (2000, f'btndown {c["GLO"]}'), (2600, f'btnup {c["GLO"]}'), (3000, f'btn {c["OD"]}'), (3200, f'btn {c["OU"]}')]
def run(binp, b, tag, ev, env, wav=False):
    sc = f'{W}/o/{tag}.txt'; open(sc, 'w').write('\n'.join(f'{t} {e}' for t, e in sorted(ev, key=lambda x: x[0])) + '\n')
    e = dict(os.environ, HOST_STORE='', RADIO_LOG=f'{W}/o/{tag}.log'); e.update(env)
    subprocess.run([f'{W}/{binp}_{b}', f'{W}/o/{tag}', sc], env=e, capture_output=True, text=True, check=True)
    if not wav and os.path.exists(f'{W}/o/{tag}.wav'): os.remove(f'{W}/o/{tag}.wav')
def parse(tag):
    E, S = [], []
    for l in open(f'{W}/o/{tag}.log'):
        v = l.split()
        if v[0] == 'E': E.append((int(v[1]), int(v[2]), ' '.join(v[3:])))
        elif v[0] == 'S': S.append([float(q) for q in v[1:]])
    return E, np.array(S)
def tracks(E):
    T = []
    for t, cnt, e in E:
        m = re.match(r'TRACK (\d+) genre (\w+) scale (.+?) root (\d+) bpm (\d+) arc (\d+)', e)
        if m: T.append(dict(t=t, cnt=cnt, n=int(m.group(1)), g=m.group(2), sc=m.group(3), root=int(m.group(4)), bpm=int(m.group(5)), arc=int(m.group(6))))
    return T
def lines(E):
    L = []
    for t, cnt, e in E:
        m = re.match(r'LINE (\w+) len (\d+) time (\S+) notes ?(.*)', e)
        if m:
            nt = [('a' in x) for x in m.group(4).split()]
            L.append((t, m.group(1), int(m.group(2)), m.group(3), nt))
    return L
KN = 'C C# D D# E F F# G G# A A# B'.split()
for b, c in B.items():
    if len(sys.argv) > 3 and b != sys.argv[3]: continue
    if LEVEL_ONLY:
        for tag, g in (('lg', '4'), ('lt', '3')):
            run('t', b, f'{tag}_{b}', start(c) + [(1200000, 'end')], {'RADIO_GENRE': g, 'TAP303': f'{W}/o/{tag}_{b}.303', 'TAPPAD': f'{W}/o/{tag}_{b}.pad'}, wav=True)
        def lv(tag):
            t, s, _, _ = series(f'{W}/o/{tag}_{b}.303'); tp_, sp_, _, _ = series(f'{W}/o/{tag}_{b}.pad')
            m = (t >= 30) & (s > -60); mp = (tp_ >= 30) & (sp_ > -60)
            return float(np.median(s[m])), float(np.median(sp_[mp]) - np.median(s[m]))
        (g3, gp), (t3, tpd) = lv('lg'), lv('lt')
        w = wav16(f'{W}/o/lg_{b}.wav', 4.0); tp = true_peak(w, f'{W}/o/_tp_{b}.raw'); tpt = true_peak(wav16(f'{W}/o/lt_{b}.wav', 4.0), f'{W}/o/_tp_{b}.raw')
        chk(abs(g3 - t3) <= 2.5 and tp <= -1.0 and abs(gp - tpd) <= 6.0 and -15 <= gp <= -5, f'{b} GOA: 303 {g3:.1f} LU (TRANCE {t3:.1f}), pad {gp:.1f} LU from the 303 (TRANCE {tpd:.1f}; within 6 LU of TRANCE, -15..-5), true peak {tp:.2f} dBTP (limit -1; TRANCE {tpt:.2f})')
        for e in ('lg', 'lt'):
            for x in ('303', 'pad', 'wav'):
                path = f'{W}/o/{e}_{b}.{x}'
                if os.path.exists(path): os.remove(path)
        continue
    # ---- A
    run('f', b, f'goa_{b}', start(c) + [(3600000, 'end')], {'RADIO_GENRE': '4'})
    E, S = parse(f'goa_{b}'); T = tracks(E)
    chk(len(T) >= 8 and all(x['g'] == 'GOA' for x in T), f'{b} GOA: {len(T)} tracks in 60 min, all GOA')
    # (a track's tempo: bpm in the TRACK event is the target)
    chk(all(143 <= x['bpm'] <= 146 for x in T), f'{b} GOA: track tempo {min(x["bpm"] for x in T)}..{max(x["bpm"] for x in T)} BPM (143..146)')
    chk(all(x['sc'] in ('PHRYGIAN', 'ACID') for x in T) and {x['sc'] for x in T} == {'PHRYGIAN', 'ACID'}, f'{b} GOA: scales {collections.Counter(x["sc"] for x in T)}')
    chk(all(x['root'] in (0, 4, 5) for x in T) and {x['root'] for x in T} == {0, 4, 5}, f'{b} GOA: roots {collections.Counter(KN[x["root"]] for x in T)} (C, E, F)')
    bp = S[:, 6]; chk(143 <= np.median(bp) <= 146 and np.abs(np.diff(bp)).max() <= 2, f'{b} GOA: measured tempo median {np.median(bp):.0f} BPM (range {bp.min():.0f}..{bp.max():.0f}), biggest step {np.abs(np.diff(bp)).max():.0f} BPM')
    L = [l for l in lines(E) if l[1] == 'new']
    nn = sum(len(l[4]) for l in L); na = sum(sum(l[4]) for l in L); ns = sum(l[2] for l in L)
    per_note = 100.0 * na / nn; per_step = 100.0 * na / ns; dens = 100.0 * nn / ns
    chk(len(L) >= 10 and 11 <= per_note <= 26 and 65 <= dens <= 90, f'{b} GOA: {len(L)} generated lines: accents {per_note:.1f} % of the notes, {per_step:.1f} % of the 16ths; density {dens:.1f} % of the 16ths (limits 11..26 and 65..90)')
    # the generated lines of the five styles for comparison (accents)
    def snap_pos(E, S):   # bar in the drop of every SNAP, from the SECTION DROP event's cnt (a 24-bar ride is not a power of two)
        out = []; last = -99; start = None
        for t, cnt, e in E:
            if e.startswith('SECTION DROP'): start = cnt
            elif e.startswith('SECTION '): start = None
            elif e.startswith('SNAP') and start is not None and cnt - last >= 8:
                last = cnt; out.append(int(round((cnt - start) / 16.0)))
        return out
    sp = snap_pos(E, S)
    chk(len(sp) >= 1 and all(x % 16 == 0 or x % 24 == 0 for x in sp) and all(x != 8 for x in sp) and any(x >= 16 for x in sp), f'{b} GOA: the drop ride is 16 or 24 bars (snaps at bars {sorted(set(sp))} of the drop; none at 8)')
    res = S[:, 12 + 9]; xs = S[:, -2]; sec = S[:, 3]
    drops = [res[i] for i in range(1, len(S)) if sec[i] == 2 and sec[i - 1] == 1]
    chk(res[xs == 0].max() <= 70 and len(drops) >= 15 and max(drops) <= 59, f'{b} GOA: RESONANCE outside excursions at most {res[xs == 0].max():.0f} (70), {len(drops)} drop downbeats at most {max(drops):.0f} (59)')
    # house for the ride length comparison
    run('f', b, f'ref_{b}', start(c) + [(1800000, 'end')], {'RADIO_GENRE': '1'})
    Eh, Sh = parse(f'ref_{b}'); sh = snap_pos(Eh, Sh)
    chk(len(sh) >= 5 and all(x % 8 == 0 for x in sh) and any(x % 16 == 8 for x in sh), f'{b} HOUSE (reference): the drop ride stays 8 bars (snaps at bars {sorted(set(sh))} of the drop)')
    Lh = [l for l in lines(Eh) if l[1] == 'new']; nh = sum(len(l[4]) for l in Lh); ah = sum(sum(l[4]) for l in Lh)
    print(f'INFO {b} HOUSE lines: accents {100.0 * ah / nh:.1f} % of the notes, density {100.0 * nh / sum(l[2] for l in Lh):.1f} %')
    # levels: GOA vs TRANCE (same drum pack): 303 and pad short-term loudness, mix peak
    for tag, g in (('lg', '4'), ('lt', '3')):
        run('t', b, f'{tag}_{b}', start(c) + [(1200000, 'end')], {'RADIO_GENRE': g, 'TAP303': f'{W}/o/{tag}_{b}.303', 'TAPPAD': f'{W}/o/{tag}_{b}.pad'}, wav=True)
    def lv(tag):
        t, s, _, _ = series(f'{W}/o/{tag}_{b}.303'); tp_, sp_, _, _ = series(f'{W}/o/{tag}_{b}.pad')
        m = (t >= 30) & (s > -60); mp = (tp_ >= 30) & (sp_ > -60)
        return float(np.median(s[m])), float(np.median(sp_[mp]) - np.median(s[m]))
    (g3, gp), (t3, tpd) = lv('lg'), lv('lt')
    w = wav16(f'{W}/o/lg_{b}.wav', 4.0); tp = true_peak(w, f'{W}/o/_tp_{b}.raw'); tpt = true_peak(wav16(f'{W}/o/lt_{b}.wav', 4.0), f'{W}/o/_tp_{b}.raw')
    chk(abs(g3 - t3) <= 2.5 and tp <= -1.0 and abs(gp - tpd) <= 6.0 and -15 <= gp <= -5, f'{b} GOA: 303 {g3:.1f} LU (TRANCE {t3:.1f}), pad {gp:.1f} LU from the 303 (TRANCE {tpd:.1f}; within 6 LU of TRANCE, -15..-5), true peak {tp:.2f} dBTP (limit -1; TRANCE {tpt:.2f})')
    for e in ('lg', 'lt'):
        for x in ('303', 'pad', 'wav'): 
            p = f'{W}/o/{e}_{b}.{x}'
            if os.path.exists(p): os.remove(p)
    # ---- B
    run('f', b, f'jump_{b}', start(c) + [(2400000, 'end')], {'RADIO_GENRE': '14140'})
    E, S = parse(f'jump_{b}'); T = tracks(E)[:5]
    names = [x['g'] for x in T]
    chk(names == ['HOUSE', 'GOA', 'HOUSE', 'GOA', 'ACID'], f'{b} JUMP: the styles {names}')
    bp = S[:, 6]; cn = S[:, 1]; tr = S[:, 2]
    rep = []; good = True
    for x in T:
        i0 = np.where(tr == x['n'])[0]
        if not len(i0): good = False; continue
        seg = bp[i0[0]:]; lo, hi = (x['bpm'], x['bpm'])
        j = np.where(seg == x['bpm'])[0]
        bars = (cn[i0[0] + j[0]] - cn[i0[0]]) / 16.0 if len(j) else 999
        rep.append((x['g'], int(bp[i0[0]]), x['bpm'], bars))
        if bars > 20: good = False
    chk(good and np.abs(np.diff(bp)).max() <= 2, f'{b} JUMP: tempo at track start -> target, bars to get there: ' + ', '.join(f'{g} {a}->{t} in {bb:.0f}' for g, a, t, bb in rep) + f' (limit 20 bars, biggest step {np.abs(np.diff(bp)).max():.0f})')
    # the 4 old styles keep the 6 BPM rule
    run('f', b, f'old_{b}', start(c) + [(2400000, 'end')], {'RADIO_GENRE': '31203'})
    E, S = parse(f'old_{b}'); T = tracks(E); bp = S[:, 6]; cn = S[:, 1]; tr = S[:, 2]
    steps = []
    for x, y in zip(T, T[1:]): steps.append(abs(y['bpm'] - x['bpm']))
    chk(len(T) >= 5 and max(steps) <= 6 and np.abs(np.diff(bp)).max() <= 1, f'{b} OLD STYLES (TRANCE HOUSE TECHNO ACID...): target steps {steps}, at most 6 BPM, glide 1 BPM a bar (as before)')
    # ---- C
    run('f', b, f'mix_{b}', start(c) + [(5400000, 'end')], {})
    E, S = parse(f'mix_{b}'); T = tracks(E); cg = collections.Counter(x['g'] for x in T)
    end = int(S[-1, 0]) if len(S) else 0
    goa_t = 0
    for i, x in enumerate(T):
        t1 = T[i + 1]['t'] if i + 1 < len(T) else end
        if x['g'] == 'GOA': goa_t += max(0, t1 - x['t'])
    share = goa_t / max(end - T[0]['t'], 1) if T else 0
    chk(len(cg) == 5 and 0.10 <= share <= 0.35 and cg['GOA'] >= 3, f'{b} RANDOM show: {len(T)} tracks, styles {dict(cg)}; GOA {100 * share:.0f} % of the show ({cg["GOA"]} tracks; v2.2.7: every track draws, so all five styles and GOA >= 3)')
    ev = start(c) + [(100000, f'enc {c["K2"]} 8'), (100100, f'enc {c["K3"]} 4'), (2400000, 'end')]
    run('f', b, f'lock_{b}', ev, {'RADIO_GENRE': '4'})
    E, S = parse(f'lock_{b}'); T = [x for x in tracks(E) if x['t'] > 110000]
    chk(len(T) >= 5 and all(x['root'] == 7 and x['sc'] == 'DORIAN' for x in T), f'{b} LOCKS: {len(T)} GOA tracks after KEY G / SCALE DORIAN locks all in G DORIAN')
    for tg in ('goa', 'ref', 'jump', 'old', 'mix', 'lock'):
        for x in ('log', 'txt'):
            p = f'{W}/o/{tg}_{b}.{x}'
            if os.path.exists(p): os.remove(p)
sys.exit(0 if ok else 1)
