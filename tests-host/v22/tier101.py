#!/usr/bin/env python3
"""v22_checks 23 (v2.2.14, FM-1): RADIO's 101 tiers. usage: tier101.py WORKDIR REPO   (WORKDIR: v22_checks' work dir, with tree/ = the tapped scratch copy)
Builds in WORKDIR/t101 (FM-1 only; the SMK-37 Elite builds without the tiers, v2.2.12): f (this tree), z (-DTBR_TIER=0), v (v2.2.13, eaa0654), t / tz (the tapped copy, with / without).
A. the draw, through the real t1r_plan (20,000 songs a genre, many seeds and arcs): QUIET / SUPPORT / FEATURED per genre within 1.5 points of
   ACID 20/55/25, HOUSE 40/50/10, TECHNO 25/55/20, TRANCE 25/60/15, GOA 10/55/35; never FEATURED twice in a row; half-time ~15 %, triplets ~10 % of songs (HOUSE none).
B. tiers off (-DTBR_TIER=0) = v2.2.13 sample for sample: RADIO (AUTO, 10 min, and each genre locked, 7 min), the 303 alone, the user's 101 with the 303. Tiers on, RADIO off = v2.2.13.
C. tiers on (taps, per genre, several seeds, 13 min each): the drum bus, the pad and every non-101 RADIO event are the show without the tiers sample for sample;
   the 303 is the same up to the first FEATURED window and its dip / darkening (303 level, CUTOFF offset) moves only inside FEATURED windows;
   every window hands back over its last bar and lands on a DROP bar with everything back (303 0 dB, CUTOFF offset 0, the 101 at its SUPPORT level);
   triplet runs are whole bars flagged by the plan, no straight 101 note inside them, each run is whole bars and its last triplet ends on a beat line (8T / roll: the last onset 8/12 into a beat's 3rd 16th,
   16T: 4/12 into its 4th), straight again from the bar line; half-time bars: new notes only on even steps, ties on odd; the 101's event queue never drops an event;
   levels (short-term loudness, median, re the 303): SUPPORT drops in the v2.2.11 bands (bass roles -8..-2 LU, stabs -11..-4; where the song without the tiers is already over, no louder than it + 0.5); QUIET songs 4..9 dB under the same song
   without tiers; FEATURED windows: the 101 up 2..8 LU on the 303 vs. the same bars without tiers and at most +2 LU over the 303; true peak <= -1 dBTP
   (or, where the show without tiers is over it, at most +0.3 dB over that)."""
import sys, os, re, subprocess, collections, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ebu import series, wav16, true_peak
W0, REPO = sys.argv[1], sys.argv[2]
W = f'{W0}/t101'; os.makedirs(f'{W}/o', exist_ok=True)
ok = True
def chk(c, msg):
    global ok
    print(('PASS ' if c else 'FAIL ') + msg, flush=True); ok = ok and bool(c)
C = dict(PLAY=12, SAVE=9, SEL=3, LFO=5, EDIT=6, ARP=10, GLO=7, OD=0, OU=1, GS=0, SEQ=11)
GEN = ['ACID', 'HOUSE', 'TECHNO', 'TRANCE', 'GOA']
SPLIT = {'ACID': (20, 55, 25), 'HOUSE': (40, 50, 10), 'TECHNO': (25, 55, 20), 'TRANCE': (25, 60, 15), 'GOA': (10, 55, 35)}
vdir = f'{W}/v2213'
if not os.path.isdir(vdir):
    os.makedirs(vdir); subprocess.run(f'git -C {REPO} archive eaa0654 | tar -x -C {vdir} && sh {vdir}/common/sync.sh > /dev/null', shell=True, check=True)
def build(root, out, *fl):
    return subprocess.Popen(['cc', '-O2', '-w', '-DDINGHY_HOST', '-DAPP_VER="2.2.14-3030"'] + list(fl) + [f'-I{root}/fm1/firmware/hal', f'-I{root}/fm1/firmware/src', f'-I{root}/fm1/firmware/gen', '-o', out, f'{root}/fm1/firmware/src/volt.c', '-lm'])
ps = [build(REPO, f'{W}/f'), build(REPO, f'{W}/z', '-DTBR_TIER=0'), build(vdir, f'{W}/v'), build(f'{W0}/tree', f'{W}/t'), build(f'{W0}/tree', f'{W}/tz', '-DTBR_TIER=0')]
for p in ps: assert p.wait() == 0
def run(binp, tag, ev, taps=False, env=None):
    sc = f'{W}/o/{tag}.txt'; open(sc, 'w').write('\n'.join(f'{t} {e}' for t, e in sorted(ev, key=lambda x: x[0])) + '\n')
    e = dict(os.environ, HOST_STORE='', RADIO_LOG=f'{W}/o/{tag}.log', T101_LOG=f'{W}/o/{tag}.n', T101_TLOG=f'{W}/o/{tag}.tl')
    if taps:
        for k in ('TAP303', 'TAPPAD', 'TAPDRUM', 'TAP101'): e[k] = f'{W}/o/{tag}.{k}'
    e.update(env or {})
    return subprocess.run([f'{W}/{binp}', f'{W}/o/{tag}', sc], env=e, capture_output=True, text=True, check=True).stdout
def rm(tag, *ext):
    for x in ext:
        f = f'{W}/o/{tag}{x}'
        if os.path.exists(f): os.remove(f)
def tap(tag, k): return np.fromfile(f'{W}/o/{tag}.{k}', dtype=np.int32).astype(np.float64)
def start(t=300, d=0): return [(t, f'btn {C["PLAY"]}'), (t + 1700, f'btndown {C["GLO"]}'), (t + 2300, f'btnup {C["GLO"]}'), (t + 2700, f'btn {C["OD"]}'), (t + 2900 + d, f'btn {C["OU"]}')]
def load(tag):
    S, E = [], []
    for l in open(f'{W}/o/{tag}.log'):
        v = l.split()
        if v[0] == 'S': S.append([int(float(x)) for x in v[1:5]])
        elif v[0] == 'E': E.append((int(v[1]), int(v[2]), ' '.join(v[3:])))
    S = np.array(S); S = S[np.argsort(S[:, 0])]
    N = [tuple(int(x) for x in l.split()[1:]) for l in open(f'{W}/o/{tag}.n') if l.startswith('n ')]
    T = [l.split() for l in open(f'{W}/o/{tag}.tl')] if os.path.exists(f'{W}/o/{tag}.tl') else []
    return S, E, N, T
# ---- A. the draw
out = run('f', 'dr', start() + [(6000, 'end')], env={'T1R_DRAWS': '20000'}); rm('dr', '.wav')
D = {m[0]: [int(x) for x in m[1:]] for m in re.findall(r't1r draws (\w+) n (\d+) quiet (\d+) support (\d+) featured (\d+) ff (\d+) half (\d+) trip (\d+)', out)}
hs = ts = 0
for g in GEN:
    n, q, s, f, ff, h, tp = D[g]; pct = [100 * q / n, 100 * s / n, 100 * f / n]
    chk(all(abs(a - b) <= 1.5 for a, b in zip(pct, SPLIT[g])) and ff == 0, f'{g} draw: QUIET / SUPPORT / FEATURED {pct[0]:.1f} / {pct[1]:.1f} / {pct[2]:.1f} % of {n} songs (plan {SPLIT[g]}); FEATURED twice in a row: {ff}; half-time {100 * h / n:.1f} %, triplets {100 * tp / n:.1f} %')
    hs += h / n / 5; ts += tp / n / 5
chk(12 <= 100 * hs <= 18 and 7 <= 100 * ts <= 13 and D['HOUSE'][6] == 0, f'draw: half-time in {100 * hs:.1f} % of songs, triplets in {100 * ts:.1f} % (HOUSE {D["HOUSE"][6]})')
# ---- B. tiers off = v2.2.13
play = [(100, f'btn {C["PLAY"]}')]
nav = [(1000, f'btn {C["LFO"]}'), (1100, f'btn {C["LFO"]}'), (1200, f'btn {C["LFO"]}'), (1400, f'btn {C["SEL"]}')]
cases = [('RADIO AUTO 10 min', start() + [(600000, 'end')]), ('the 303', play + [(16000, 'end')]), ("the user's 101 ON with the 303", play + nav + [(20000, 'end')])]
cases += [(f'RADIO {g} locked 7 min', start(d=17 * i) + [(4000, f'enc {C["GS"]} {i + 1}'), (424000, 'end')]) for i, g in enumerate(GEN)]
for nm, ev in cases:
    run('z', 'b1', ev); run('v', 'b2', ev)
    x, y = wav16(f'{W}/o/b1.wav'), wav16(f'{W}/o/b2.wav')
    chk(len(x) == len(y) and np.array_equal(x, y) and np.abs(x).max() > 1000, f'tiers off: {nm} = v2.2.13 sample for sample ({len(x)} samples, peak {np.abs(x).max()})')
    if not nm.startswith('RADIO'):
        run('f', 'b3', ev); z = wav16(f'{W}/o/b3.wav')
        chk(np.array_equal(z, y), f'tiers on, RADIO off: {nm} = v2.2.13 sample for sample')
    rm('b1', '.wav'); rm('b2', '.wav'); rm('b3', '.wav')
# ---- C. tiers on
def ms2s(S):
    cnt = S[:, 1]; ms = S[:, 0]
    return lambda c: int(np.interp(c, cnt, ms) * 44.1)
def lu(x):
    open(f'{W}/o/lu.raw', 'wb').write(np.asarray(x, dtype='<i4').tobytes())
    t, s_, I, P = series(f'{W}/o/lu.raw'); s_ = s_[t >= 3]
    return float(np.median(s_)) if len(s_) > 3 else -99.0
seen = collections.Counter(); bandv = collections.defaultdict(list); quiet_d, feat_d, feat_rel = [], [], []
for gi, g in enumerate(GEN):
    for sd in range(3):
        tag = f'c{gi}{sd}'
        ev = start(d=13 * sd + 7 * gi) + [(4000, f'enc {C["GS"]} {gi + 1}'), (784000, 'end')]
        run('t', tag, ev, taps=True); run('tz', tag + 'z', ev, taps=True)
        S, E, N, T = load(tag); Sz, Ez, Nz, _ = load(tag + 'z')
        s2 = ms2s(S)
        e1 = [e for e in E if not e[2].startswith('101 ')]; e0 = [e for e in Ez if not e[2].startswith('101 ')]
        same = np.array_equal(tap(tag, 'TAPDRUM'), tap(tag + 'z', 'TAPDRUM'))
        ecnt = [e[1:] for e in e1] == [e[1:] for e in e0]   # every RADIO event, its 16th and its text; the ms below, outside the windows
        # songs, tiers, windows
        num = lambda e: [int(x) for x in re.findall(r'-?\d+', e.split(None, 2)[2])]   # the numbers after '101 TIER' / '101 BAR' / '101 LV'
        # (an event's count is tbd.cnt after the step: the 16th is cnt - 1)
        tiers = [(c - 1, num(e)) for _, c, e in E if e.startswith('101 TIER')]   # tier, w0, w1, half, trip
        bars = [(c - 1, num(e)) for _, c, e in E if e.startswith('101 BAR')]     # song bar, win (1 in, 3 hand-back), trip, half: planned in 16th c for the bar from the next multiple of 16
        lv = [(c - 1, num(e)) for _, c, e in E if e.startswith('101 LV')]       # 101 level, 303 level (Q12), 303 CUTOFF offset, from this 16th
        secat = lambda c: int(S[np.searchsorted(S[:, 1], c, side='left').clip(0, len(S) - 1), 3])
        wins = []
        for c, v in bars:                       # v: sbn, win, trip, half (planned at c for the bar starting at the next multiple of 16)
            b0 = (c // 16 + 1) * 16
            if v[1] & 1 and not any(w[0] <= b0 < w[1] for w in wins):
                end = next((cc for cc, vv in bars if cc > c and not vv[1] & 1), None)
                if end is not None: wins.append((b0, (end // 16 + 1) * 16))
        for t_, v in tiers: seen[(g, v[0])] += 1
        inw = lambda c: any(w0 - 2 <= c < w1 + 128 for w0, w1 in wins)
        ems = [(x, y) for x, y in zip(e1, e0) if x[0] != y[0] and not inw(x[1] - 1)]
        chk(same and ecnt and not ems, f'{g} seed {sd}: the drum bus and the {len(e0)} RADIO events (each on the same 16th; outside the windows to the ms) = the show without the tiers sample for sample'
            + f' ({sum(1 for x, y in zip(e1, e0) if x[0] != y[0])} event(s) a few ms off inside windows: an excursion glides back from the darker CUTOFF)' + (f' -- {ems[:2]}' if ems else ''))
        # the 303 and the pad (PAD DUCK follows the 303): sample for sample the show without the tiers outside [window, window end + 8 bars) (the COMP's follower settles)
        a3, z3 = tap(tag, 'TAP303'), tap(tag + 'z', 'TAP303')
        for k in ('TAP303', 'TAPPAD'):
            a, z = tap(tag, k), tap(tag + 'z', k); n = min(len(a), len(z)); m = np.ones(n, bool)
            for w0, w1 in wins: m[s2(w0 - 2):min(n, s2(w1 + 128))] = False   # (2 16ths of slack for the ms-resolution clock map)
            d = np.nonzero((a[:n] != z[:n]) & m)[0]
            chk(len(a) == len(z) and not len(d), f'{g} seed {sd}: {"the 303" if k == "TAP303" else "the pad"} = the show without the tiers sample for sample outside its {len(wins)} FEATURED window(s) (+ 8 bars to settle)' + (f' -- first difference at {d[0] / 44100:.1f} s' if len(d) else ''))
        outside = [(c, v) for c, v in lv if (v[1] != 4096 or v[2] != 0) and not any(w0 <= c < w1 for w0, w1 in wins)]
        chk(not outside, f'{g} seed {sd}: the 303 dip / darkening only inside FEATURED windows ({sum(1 for c, v in lv if v[1] != 4096)} level steps)' + (f' -- {outside[:3]}' if outside else ''))
        for w0, w1 in wins:
            inside = [v for c, v in lv if w0 <= c < w1]
            back = [v for c, v in lv if c < w1]
            last = back[-1] if back else None
            hand = [c for c, v in lv if w1 - 16 <= c < w1]
            sec = secat(w1)
            tr = next((v for c, v in reversed(tiers) if c <= w0), None)
            chk(inside and min(v[1] for v in inside) == 3547 and max(v[2] for v in inside) == 5 and last and last[1] == 4096 and last[2] == 0 and last[0] == 4096 and hand and min(hand) >= w1 - 16 and sec == 2,
                f'{g} seed {sd}: FEATURED window bars {w0 // 16}..{w1 // 16}: 303 -1.25 dB and 5 darker inside, handed back over the last bar ({len(hand)} steps), landing on a {["INTRO", "BUILD", "DROP", "BREAK", "OUTRO"][sec]} bar with 303 0 dB, CUTOFF offset 0, the 101 at its SUPPORT level' + ('' if last and last[0] == 4096 and last[1] == 4096 and last[2] == 0 and sec == 2 else f' -- last {last}, section {sec}'))
            # levels in the window vs the same bars without tiers
            x0, x1 = s2(w0 + 32), s2(w1 - 16)
            if x1 - x0 > 44100 * 6:
                a1, z1 = tap(tag, 'TAP101'), tap(tag + 'z', 'TAP101')
                r_on = lu(a1[x0:x1]) - lu(a3[x0:x1]); r_off = lu(z1[x0:x1]) - lu(z3[x0:x1])
                feat_d.append(r_on - r_off); feat_rel.append(r_on)
                chk(2 <= r_on - r_off <= 8 and r_on <= 2, f'{g} seed {sd}: FEATURED window: the 101 {r_on:+.1f} LU re the 303 ({r_on - r_off:+.1f} on the same bars without the tiers)')
        # triplets
        tb = collections.defaultdict(list)
        for x in T:
            if x[0] == 't': tb[int(x[1]) // 16].append((int(x[1]) % 16, int(x[3]), int(x[4])))
        drops = sum(1 for x in T if x[0] == 'drop')
        planned = {(c // 16 + 1): v[2] for c, v in bars}
        cur, flag = 0, {}
        for b in range(0, max(list(tb) + [0]) + 2):
            if b in planned: cur = planned[b]
            flag[b] = cur
        nb = collections.Counter(n_[0] // 16 for n_ in N)
        bad = [b for b, L in tb.items() if not flag.get(b) or nb[b]]
        runs, ends = [], []
        for b in sorted(tb):
            if b - 1 not in tb: runs.append([b, b])
            else: runs[-1][1] = b
        for b0, b1 in runs:
            q, u, m = tb[b1][-1]
            ends.append((q % 4 == 2 and u == 8) if m in (1, 3) else (q % 4 == 3 and u == 4))   # (the last triplet ends on a beat line; whole-bar runs: straight again on the bar line)
        chk(not bad and all(ends) and drops == 0, f'{g} seed {sd}: {len(runs)} triplet run(s), {sum(len(L) for L in tb.values())} triplet notes, all in planned triplet bars with no straight 101 note, each ending on a beat line, straight from the bar line; dropped 101 events: {drops}' + (f' -- bars {bad[:4]}' if bad else ''))
        # half-time
        hplan = {(c // 16 + 1): v[3] for c, v in bars}
        cur = 0; hbars = set()
        for b in range(0, (max(n_[0] for n_ in N) // 16 + 2) if N else 0):
            if b in hplan: cur = hplan[b]
            if cur: hbars.add(b)
        hn = [n_ for n_ in N if n_[0] // 16 in hbars]
        hbad = [n_ for n_ in hn if (n_[0] % 2 == 0) == bool(n_[5])]
        chk(not hbad, f'{g} seed {sd}: half-time: {len(hn)} notes in {len(hbars)} half-time bars, new notes on even steps, ties on odd' + (f' -- {hbad[:3]}' if hbad else ''))
        # levels: SUPPORT drops in the bands; QUIET songs under the same song without tiers
        a1, z1 = tap(tag, 'TAP101'), tap(tag + 'z', 'TAP101')
        allt = tiers + [(10 ** 9, None)]
        for k in range(len(tiers)):
            c0, v = tiers[k]; c1 = allt[k + 1][0]
            if k == 0 or c1 == 10 ** 9: continue      # (the first song is AUTO's; the last may be cut short)
            dr = [(s2(max(c, c0)), s2(min(cc, c1))) for c, cc in zip(S[:-1, 1], S[1:, 1]) if False]
            idx = np.nonzero((S[:, 1] >= c0) & (S[:, 1] < c1) & (S[:, 3] == 2))[0]
            if len(idx) < 64: continue
            segs, st_ = [], idx[0]
            for i0, i1 in zip(idx[:-1], idx[1:]):
                if i1 != i0 + 1: segs.append((st_, i0)); st_ = i1
            segs.append((st_, idx[-1]))
            sel = [(int(S[a, 0] * 44.1), int(S[b, 0] * 44.1)) for a, b in segs if S[b, 1] - S[a, 1] >= 64]
            sel = [(x0, x1) for x0, x1 in sel if not any(s2(w0) < x1 and s2(w1) > x0 for w0, w1 in wins)]
            if not sel: continue
            cat = lambda y: np.concatenate([y[x0:x1] for x0, x1 in sel])
            d_on = lu(cat(a1)) - lu(cat(a3)); d_off = lu(cat(z1)) - lu(cat(z3))
            if v[0] == 1:
                lo_, hi_ = (-11, -4) if g == 'TECHNO' else (-8, -2)
                good = lo_ - 0.5 <= d_on and (d_on <= hi_ or d_on <= d_off + 0.5)   # (the band, or no louder than the same song without the tiers where v2.2.13 is already over it)
                bandv[g].append(d_on)
                chk(good, f'{g} seed {sd} song at {c0}: SUPPORT, the 101 {d_on:+.1f} LU re the 303 in the drops ({d_off:+.1f} without the tiers)')
            elif v[0] == 0:
                quiet_d.append(d_on - d_off)
                chk(-9 <= d_on - d_off <= -4, f'{g} seed {sd} song at {c0}: QUIET, the 101 {d_on - d_off:+.1f} dB vs. the same song without the tiers ({d_on:+.1f} LU re the 303)')
        tp = true_peak(wav16(f'{W}/o/{tag}.wav', 4.0), f'{W}/o/tp.raw'); tz = true_peak(wav16(f'{W}/o/{tag}z.wav', 4.0), f'{W}/o/tp.raw')
        chk(tp <= max(-1.0, tz + 0.3), f'{g} seed {sd}: true peak {tp:.2f} dBTP with the tiers, {tz:.2f} without (limit -1, or without + 0.3 dB)')
        for x in ('.wav', '.TAP303', '.TAP101', '.TAPDRUM', '.TAPPAD', 'z.wav', 'z.TAP303', 'z.TAP101', 'z.TAPDRUM', 'z.TAPPAD'): rm(tag, x)
chk(all(seen[(g, 2)] for g in ('ACID', 'TECHNO', 'GOA')) and feat_d, f'renders: songs by tier {dict(sorted(seen.items()))}; FEATURED windows measured {len(feat_d)}')
print('tier101: SUPPORT levels ' + '; '.join(f'{k} {min(v):+.1f}..{max(v):+.1f}' for k, v in bandv.items()) + f'; QUIET {min(quiet_d, default=0):+.1f}..{max(quiet_d, default=0):+.1f} dB; FEATURED +{min(feat_d, default=0):.1f}..+{max(feat_d, default=0):.1f} LU (101 re 303 {min(feat_rel, default=0):+.1f}..{max(feat_rel, default=0):+.1f})')
sys.exit(0 if ok else 1)
