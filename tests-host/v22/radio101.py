#!/usr/bin/env python3
"""v22_checks 20 (v2.2.11): RADIO's 101 part. usage: radio101.py WORKDIR REPO   (WORKDIR: v22_checks' work dir, with tree/ = the tapped scratch copy)
Builds in WORKDIR/r101: f_<b> (this tree), z_<b> (this tree, -DTBR_101=0), v_<b> (v2.2.10, 8fa4065), t_<b> / tz_<b> (the tapped copy, with / without the part).
A. RADIO OFF is v2.2.10 sample for sample: the 303 line, the 303 with drums and GHOST, the user's 101 ON with the 303; -DTBR_101=0 RADIO (90 s) is v2.2.10's RADIO.
B. the show is the same show: with the part, the 303, the drum bus and the pad (taps, before the mix) and every RADIO event are those of the build without it.
C. per genre (GENRE locked, 7 min each): every song draws its 101 part with the genre's role; every 101 note is in the key and scale in force (root, scale,
   transpose at the note); INTRO silent; the BUILD enters (thin, then denser); the DROP is the fullest; the BREAK thins; the last 8 bars of an OUTRO are silent;
   level in the drops (median short-term loudness re the 303): bass roles -8..-2 LU, stabs -11..-4 LU; register: bass roles have >= 60 % of their energy
   under 160 Hz and sit >= 4 dB under the 303 in the 303's strongest octave; the stabs have < 5 % under 160 Hz (above the 303's fundamentals); true peak <= -1 dBTP (or, where the show without the part is already over it, at most +0.3 dB over that).
D. KEY / SCALE locks mid-song: every later 101 note is in the locked key and scale; INTENSITY up: more drop notes (TRANCE: the double offbeat), down: fewer (ACID).
E. SEQ skip: the 101 thins through the 8-bar mix and is silent on the land's bar; the next song draws a new part.
F. stop: the user's 101 settings come back exactly (ON, LEVEL turned before RADIO; SAVE after the stop stores them, never RADIO's patch)."""
import sys, os, re, subprocess, collections, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ebu import series, wav16, true_peak
W0, REPO = sys.argv[1], sys.argv[2]
W = f'{W0}/r101'; os.makedirs(f'{W}/o', exist_ok=True)
ok = True
def chk(c, msg):
    global ok
    print(('PASS ' if c else 'FAIL ') + msg); ok = ok and bool(c)
B = {'fm1': dict(PLAY=12, SAVE=9, SEL=3, LFO=5, EDIT=6, ARP=10, GLO=7, OD=0, OU=1, ES=0, GS=0, SEQ=11, K=[2, 3, 4, 5]),
     'smk37': dict(PLAY=16, SAVE=11, SEL=8, LFO=7, EDIT=13, ARP=6, GLO=10, OD=4, OU=5, ES=1, GS=1, SEQ=15, K=[4, 5, 6, 7])}
SR = 44100
SEC = ['INTRO', 'BUILD', 'DROP', 'BREAK', 'OUTRO']
ROLE = {'ACID': 0, 'HOUSE': 1, 'TECHNO': 2, 'TRANCE': 3, 'GOA': 4}
vdir = f'{W}/v2210'
if not os.path.isdir(vdir):
    os.makedirs(vdir); subprocess.run(f'git -C {REPO} archive 8fa4065 | tar -x -C {vdir} && sh {vdir}/common/sync.sh > /dev/null', shell=True, check=True)
def build(root, b, out, *fl):
    D = ['-DBOARD_SMK37=1'] if b == 'smk37' else []
    D += ['-DTBR_TIER=0']   # (v2.2.14: the part as v2.2.11-v2.2.13 wrote it; the FM-1's tiers change it on purpose and are checked by v22/tier101.py, which proves this build = v2.2.13)
    return subprocess.Popen(['cc', '-O2', '-w', '-DDINGHY_HOST', '-DAPP_VER="2.2.12-3030"'] + D + list(fl) + [f'-I{root}/{b}/firmware/hal', f'-I{root}/{b}/firmware/src', f'-I{root}/{b}/firmware/gen', '-o', out, f'{root}/{b}/firmware/src/volt.c', '-lm'])
ps = []
for b in B:
    ps += [build(REPO, b, f'{W}/f_{b}'), build(REPO, b, f'{W}/z_{b}', '-DTBR_101=0'), build(vdir, b, f'{W}/v_{b}'),
           build(f'{W0}/tree', b, f'{W}/t_{b}'), build(f'{W0}/tree', b, f'{W}/tz_{b}', '-DTBR_101=0')]
for p in ps: assert p.wait() == 0
SC = None
def scales():
    t = open(f'{REPO}/common/tb303_seq.c').read()
    m = re.search(r'TB_SCALES\[TBS_N\]\[9\] = \{(.*?)\n\};', t, re.S).group(1)
    return [[int(x) for x in r.split(',') if x.strip()] for r in re.findall(r'\{([^}]*)\}', m)]
SC = scales()
def run(binp, b, tag, ev, store='', taps=False, env=None):
    sc = f'{W}/o/{tag}.txt'; open(sc, 'w').write('\n'.join(f'{t} {e}' for t, e in sorted(ev, key=lambda x: x[0])) + '\n')
    e = dict(os.environ, HOST_STORE=store, RADIO_LOG=f'{W}/o/{tag}.log', T101_LOG=f'{W}/o/{tag}.n')
    if taps:
        for k in ('TAP303', 'TAPPAD', 'TAPDRUM', 'TAP101'): e[k] = f'{W}/o/{tag}.{k}'
    e.update(env or {})
    return subprocess.run([f'{W}/{binp}_{b}', f'{W}/o/{tag}', sc], env=e, capture_output=True, text=True, check=True).stdout
def rm(tag, *ext):
    for x in ext:
        f = f'{W}/o/{tag}{x}'
        if os.path.exists(f): os.remove(f)
def load(tag):
    S, E = [], []
    for l in open(f'{W}/o/{tag}.log'):
        v = l.split()
        if v[0] == 'S': S.append([int(float(x)) for x in v[1:5]])
        elif v[0] == 'E': E.append((int(v[1]), int(v[2]), ' '.join(v[3:])))
    N = [tuple(int(x) for x in l.split()[1:]) for l in open(f'{W}/o/{tag}.n') if l.startswith('n ')] if os.path.exists(f'{W}/o/{tag}.n') else []
    S = np.array(S); S = S[np.argsort(S[:, 0])] if len(S) else S
    return S, E, N
def inkey(n):
    cnt, note, root, scl, tr = n[:5]
    return (note - ((root + tr + 120) % 12)) % 12 in SC[scl][1:1 + SC[scl][0]]
def tap(tag, k): return np.fromfile(f'{W}/o/{tag}.{k}', dtype=np.int32).astype(np.float64)
def start(c, t=300): return [(t, f'btn {c["PLAY"]}'), (t + 1700, f'btndown {c["GLO"]}'), (t + 2300, f'btnup {c["GLO"]}'), (t + 2700, f'btn {c["OD"]}'), (t + 2900, f'btn {c["OU"]}')]
def segs(S, f):
    out, a0 = [], None
    for i in range(len(S) - 1):
        inn = f(S[i])
        if inn and a0 is None: a0 = S[i, 0]
        if not inn and a0 is not None: out.append((a0, S[i, 0])); a0 = None
    if a0 is not None: out.append((a0, S[-1, 0]))
    return out
def spec(x):
    n = 8192; w = np.hanning(n); P = np.zeros(n // 2 + 1); k = 0
    for i in range(0, len(x) - n, n): P += np.abs(np.fft.rfft(x[i:i + n] * w)) ** 2; k += 1
    return P / max(k, 1)
ED = [20, 40, 80, 160, 320, 640, 1280, 2560, 5120, 10240]
def bands(P):
    f = np.fft.rfftfreq(8192, 1 / SR)
    return np.array([P[(f >= ED[i]) & (f < ED[i + 1])].sum() + 1e-9 for i in range(len(ED) - 1)])
for b, c in B.items():
    K = c['K']
    # ---- A. RADIO OFF = v2.2.10
    play = [(100, f'btn {c["PLAY"]}')]
    drums = [(100, f'btn {c["EDIT"]}'), (200, f'btn {c["SEL"]}'), (300, f'btn {c["ARP"]}'), (400, f'btn {c["SEL"]}'), (500, f'btn {c["PLAY"]}')]
    nav = [(1000, f'btn {c["LFO"]}'), (1100, f'btn {c["LFO"]}'), (1200, f'btn {c["LFO"]}'), (1400, f'btn {c["SEL"]}')]   # SETUP, SYSTEM INFO, 101 PLAY: ON
    for nm, ev, bz in (('303', play + [(16000, 'end')], 'f'), ('303 + drums + GHOST', drums + [(20000, 'end')], 'f'), ('the user\'s 101 ON with the 303', play + nav + [(20000, 'end')], 'f'),
                       ('RADIO 90 s built -DTBR_101=0', start(c) + [(93000, 'end')], 'z')):
        run(bz, b, f'a1_{b}', ev); run('v', b, f'a2_{b}', ev)
        x, y = wav16(f'{W}/o/a1_{b}.wav'), wav16(f'{W}/o/a2_{b}.wav')
        chk(len(x) == len(y) and np.array_equal(x, y) and np.abs(x).max() > 1000, f'{b} {nm}: v2.2.10 sample for sample ({len(x)} samples, peak {np.abs(x).max()})')
        rm(f'a1_{b}', '.wav'); rm(f'a2_{b}', '.wav')
    # ---- C (and B on the same runs). GENRE lock g + 1 at 4 s: the first song is AUTO's, then the locked genre
    allrole, allkey, levels = [], [], collections.defaultdict(list)
    for g, gn in enumerate(ROLE):
        tag = f'g{g}_{b}'
        ev = start(c) + [(4000, f'enc {c["GS"]} {g + 1}'), (430000, 'end')]
        run('t', b, tag, ev, taps=True); run('tz', b, tag + 'z', ev, taps=True)
        same = all(np.array_equal(tap(tag, k), tap(tag + 'z', k)) for k in ('TAP303', 'TAPDRUM', 'TAPPAD'))
        S, E, N = load(tag); Sz, Ez, _ = load(tag + 'z')
        e1 = [e for e in E if not e[2].startswith('101 ')]
        chk(same and e1 == Ez and len(N) > 200, f'{b} {gn} lock: with the 101 part the 303, drum bus and pad are sample for sample the show without it, the {len(Ez)} RADIO events the same; {len(N)} 101 notes')
        tr = {int(e.split()[1]): e.split()[3] for _, _, e in E if e.startswith('TRACK ')}
        songs = [(ms, cnt, e) for ms, cnt, e in E if e.startswith('101 SONG')]
        roles = [int(e.split()[3]) for _, _, e in songs]
        allrole.append(len(roles) == len(tr) and all(r == ROLE[tr[i + 1]] for i, r in enumerate(roles)))
        bad = [n for n in N if not inkey(n)]; allkey.append(len(bad))
        cm = {int(r[1]): (int(r[2]), int(r[3])) for r in S}
        # sections: notes per bar by section, BUILD halves, OUTRO's last 8 bars
        bars, notes = collections.Counter(), collections.Counter()
        secb = {}
        for i, (cnt, (t, s)) in enumerate(sorted(cm.items())):
            if cnt % 16 == 0: bars[s] += 1
        for n in N:
            if n[0] in cm: notes[cm[n[0]][1]] += 1
        # per section instance: bar index inside it
        inst, last = [], None
        for cnt in sorted(cm):
            t, s = cm[cnt]
            if last is None or (t, s) != tuple(last[:2]) or cnt - last[3] > 16:
                inst.append([t, s, cnt, cnt]); last = inst[-1]
            last[3] = cnt
        nc = collections.Counter(n[0] for n in N)
        b1 = b2 = 0; bh1 = bh2 = 0; out8 = 0; intro = 0
        for t, s, c0, c1 in inst:
            L = c1 - c0 + 1
            k = sum(nc[x] for x in range(c0, c1 + 1))
            if s == 0: intro += k
            if s == 1 and L >= 64:
                b1 += sum(nc[x] for x in range(c0, c0 + L // 2)); b2 += sum(nc[x] for x in range(c0 + L // 2, c1 + 1)); bh1 += 1
            if s == 4 and L >= 128: out8 += sum(nc[x] for x in range(c1 - 127, c1 + 1))
        npb = {s: notes[s] / max(1, bars[s]) for s in range(5)}
        chk(allrole[-1] and not bad, f'{b} {gn} lock: {len(roles)} songs, each with its genre\'s 101 role {roles}; all {len(N)} notes in key and scale' + (f' -- {bad[:3]}' if bad else ''))
        chk(intro == 0 and out8 == 0 and npb[1] > 0 and b2 > b1 and npb[2] >= npb[1] and npb[3] < npb[2] and npb[2] > 0,
            f'{b} {gn} lock: sections: notes a bar ' + ' '.join(f'{SEC[s]} {npb[s]:.2f}' for s in range(5)) + f'; INTRO notes {intro}; BUILD halves {b1} -> {b2}; OUTRO last 8 bars {out8}')
        # levels and register in each locked song's drops (songs 2..)
        ser = {k: series(f'{W}/o/{tag}.{k}') for k in ('TAP303', 'TAP101')}
        a3, a1 = tap(tag, 'TAP303'), tap(tag, 'TAP101')
        for trk, gg in tr.items():
            if trk < 2 or gg != gn: continue
            ss = segs(S, lambda r: r[2] == trk and r[3] == 2)
            if not ss: continue
            med = {}
            for k, (t, s_, I, P) in ser.items():
                m = np.zeros(len(t), bool)
                for x0, x1 in ss: m |= (t >= x0 / 1000 + 3) & (t < x1 / 1000)
                med[k] = float(np.median(s_[m])) if m.sum() > 3 else -99
            x3 = np.concatenate([a3[int(x0 * 44.1):int(x1 * 44.1)] for x0, x1 in ss]); x1_ = np.concatenate([a1[int(x0 * 44.1):int(x1 * 44.1)] for x0, x1 in ss])
            B3, B1 = bands(spec(x3)), bands(spec(x1_)); top = int(np.argmax(B3)); lo = B1[:3].sum() / B1.sum()
            d = med['TAP101'] - med['TAP303']; rel = 10 * np.log10(B1[top] / B3[top])
            if gn == 'TECHNO':
                good = -11 <= d <= -4 and lo < 0.05
            else:
                good = -8 <= d <= -2 and lo >= 0.60 and rel <= -4
            chk(good, f'{b} {gn} song {trk}: the 101 at {d:+.1f} LU re the 303 in the drops; {100 * lo:.0f} % of its energy under 160 Hz; {rel:+.1f} dB re the 303 in its strongest octave ({ED[top]}-{ED[top + 1]} Hz)')
            levels[gn].append(d)
        tp = true_peak(wav16(f'{W}/o/{tag}.wav', 4.0), f'{W}/o/tp.raw')   # (RADIO from 4 s; before it the user's 303 plays without the COMP)
        tz = true_peak(wav16(f'{W}/o/{tag}z.wav', 4.0), f'{W}/o/tp.raw')
        chk(tp <= max(-1.0, tz + 0.3), f'{b} {gn} lock: true peak {tp:.2f} dBTP with the 101 part, {tz:.2f} without it (limit: -1, or the show without it + 0.3 dB)')
        for k in ('.wav', '.TAP303', '.TAP101', '.TAPDRUM', '.TAPPAD', 'z.wav', 'z.TAP303', 'z.TAP101', 'z.TAPDRUM', 'z.TAPPAD'): rm(tag, k)
    # ---- D. KEY / SCALE locks mid-song, INTENSITY (TRANCE locked: the double offbeat)
    ev = start(c) + [(4000, f'enc {c["GS"]} 4'), (60000, f'enc {K[1]} 3'), (61000, f'enc {K[2]} 2'), (240000, 'end')]
    run('f', b, f'ks_{b}', ev); S, E, N = load(f'ks_{b}')
    kev = [l for l in open(f'{W}/o/ks_{b}.log') if 'KEY' in l or 'SCALE' in l]
    t0 = next(int(l.split()[2]) for l in kev) if kev else 10 ** 9
    late = [n for n in N if n[0] > t0 + 32]
    roots, scl = {n[2] for n in late}, {n[3] for n in late}
    chk(len(late) > 100 and all(inkey(n) for n in late) and len(roots) == 1 and len(scl) == 1, f'{b} KEY / SCALE locked mid-song: {len(late)} later 101 notes, all in the one locked root {roots} and scale {scl}')
    dens = {}
    for nm, g, turns in (('T64', 4, []), ('Tup', 4, [(30000 + 40 * i, f'enc {K[0]} 6') for i in range(8)]), ('A64', 1, []), ('Adown', 1, [(30000 + 40 * i, f'enc {K[0]} -6') for i in range(8)])):
        run('f', b, f'in_{b}_{nm}', start(c) + [(4000, f'enc {c["GS"]} {g}')] + turns + [(330000, 'end')]); S, E, N = load(f'in_{b}_{nm}')
        cm = {int(r[1]): (int(r[2]), int(r[3])) for r in S}
        dn = sum(1 for n in N if n[0] in cm and cm[n[0]][1] == 2 and cm[n[0]][0] >= 2); db_ = sum(1 for k, v in cm.items() if k % 16 == 0 and v[1] == 2 and v[0] >= 2)
        dens[nm] = dn / max(1, db_)
    chk(dens['Tup'] > dens['T64'] and 0 < dens['Adown'] < dens['A64'], f'{b} INTENSITY: TRANCE drop notes a bar {dens["T64"]:.2f} at 64, {dens["Tup"]:.2f} turned up (the double offbeat); ACID {dens["A64"]:.2f} at 64, {dens["Adown"]:.2f} turned down')
    # ---- E. SEQ skip
    run('f', b, f'sk_{b}', start(c) + [(4000, f'enc {c["GS"]} 4'), (80000, f'btn {c["SEQ"]}'), (160000, 'end')]); S, E, N = load(f'sk_{b}')
    mb = next((cnt for _, cnt, e in E if e.startswith('MIX begin')), None); tr2 = [cnt for _, cnt, e in E if e.startswith('TRACK ')]
    land = next((x for x in tr2 if mb is not None and x > mb), None)
    nb = lambda a, z: sum(1 for n in N if a <= n[0] < z)
    if mb and land:
        pre, first, lastb = nb(mb - 64, mb), nb(mb, mb + 32), nb(land - 16, land)
        songs = [cnt for _, cnt, e in E if e.startswith('101 SONG')]
        chk(lastb == 0 and first <= pre and any(abs(s - land) <= 1 for s in songs), f'{b} SEQ skip: the 101 thins through the mix ({pre} notes in the 4 bars before it, {first} in its first 2), silent on the bar before the land ({lastb}), a new part with the next song')
    else: chk(False, f'{b} SEQ skip: no mix / land found ({mb}, {land})')
    # ---- F. the user's 101 back after RADIO, and SAVE stores it (not RADIO's patch)
    user = play + nav + [(1600 + 40 * i, f'enc {K[0]} 3') for i in range(4)]
    o1 = run('f', b, f'us1_{b}', user + start(c, 3000)[1:] + [(70000, f'btn {c["OD"]}'), (70200, f'btn {c["OU"]}'), (80000, f'btn {c["SAVE"]}'), (80600, f'btn {c["SAVE"]}'), (82000, 'end')], store=f'{W}/o/us1_{b}.st')
    o2 = run('f', b, f'us2_{b}', user + [(80000, f'btn {c["SAVE"]}'), (80600, f'btn {c["SAVE"]}'), (82000, 'end')], store=f'{W}/o/us2_{b}.st')
    g1 = re.findall(r'^sh101 cfg save: (.*)$', o1, re.M); g2 = re.findall(r'^sh101 cfg save: (.*)$', o2, re.M)
    chk(g1 and g2 and g1[-1] == g2[-1] and 'RADIO ON' in o1, f'{b} RADIO stop: the user\'s 101 settings back exactly; SAVE stores them ({g1[-1] if g1 else "?"})')
    for f in os.listdir(f'{W}/o'):
        if f.endswith('.wav'): os.remove(f'{W}/o/{f}')
print('radio101 levels (LU re the 303, drops): ' + '; '.join(f'{k} {min(v):+.1f}..{max(v):+.1f}' for k, v in levels.items()))
sys.exit(0 if ok else 1)
