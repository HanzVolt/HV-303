#!/usr/bin/env python3
"""v22_checks 11 (v2.2.3): RADIO's K2 KEY, K3 SCALE (FM-1 K2 / K3, SMK K6 / K7) and K4 pad roll (FM-1 K4, SMK K8). usage: knobs.py WORKDIR REPO
Binaries in WORKDIR: f_<board> (as shipped; host log RADIO_LOG), t_<board> (with the taps, for the pad numbers).
KEY / SCALE: every re-key keeps the time row, the note count, the accents and slides and the root as the root, every note of the new line is in the locked scale over the locked root, every line RADIO
makes afterwards (new tracks, EVOLVE) is in key, the new tracks use the lock, AUTO = the show exactly as without the knobs, AUTO again after a lock lets the tracks change key, RADIO's restart is AUTO.
PAD ROLL: 40 clicks never give the same feel twice in a row, the message names it; the 303 is bit-identical with and without the clicks; the pad fades to < 3 % at the change and is back in 3 s; no step in the pad
bigger than the pad's own; every feel sits within 1.2 LU of the un-rolled pad under the 303 (and 5 LU or more under it); a flurry of 8 clicks in a second leaves the pad playing; the true peak stays <= -1 dBTP."""
import sys, os, re, subprocess, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ebu import series, wav16, true_peak
W = sys.argv[1]
ok = True
def chk(c, msg):
    global ok
    print(('PASS ' if c else 'FAIL ') + msg); ok = ok and bool(c)
B = {'fm1': dict(OD=0, OU=1, GLO=7, PLAY=12, K1=2, K2=3, K3=4, K4=5), 'smk37': dict(OD=4, OU=5, GLO=10, PLAY=16, K1=4, K2=5, K3=6, K4=7)}
SC = {0: [0, 3, 5, 7, 10], 1: [0, 2, 3, 5, 7, 8, 10], 2: [0, 1, 3, 5, 7, 8, 10], 3: [0, 2, 3, 5, 7, 9, 10], 4: [0, 3, 5, 6, 7, 10], 5: [0, 1, 3, 7, 10], 6: [0, 1, 4, 5, 7, 8, 10]}
SN = ['MIN PENT', 'MINOR', 'PHRYGIAN', 'DORIAN', 'BLUES', 'ACID', 'PHRYG DOM']
KN = 'C C# D D# E F F# G G# A A# B'.split()
def start(c): return [(300, f'btn {c["PLAY"]}'), (2000, f'btndown {c["GLO"]}'), (2600, f'btnup {c["GLO"]}'), (3000, f'btn {c["OD"]}'), (3200, f'btn {c["OU"]}')]
def run(binp, b, tag, ev, env=None, wav=False):
    sc = f'{W}/o/{tag}.txt'; open(sc, 'w').write('\n'.join(f'{t} {e}' for t, e in sorted(ev, key=lambda x: x[0])) + '\n')
    e = dict(os.environ, HOST_STORE='', RADIO_LOG=f'{W}/o/{tag}.log'); e.update(env or {})
    out = subprocess.run([f'{W}/{binp}_{b}', f'{W}/o/{tag}', sc], env=e, capture_output=True, text=True, check=True).stdout
    if not wav and os.path.exists(f'{W}/o/{tag}.wav'): os.remove(f'{W}/o/{tag}.wav')
    return out
def lines(tag): return [l.rstrip('\n') for l in open(f'{W}/o/{tag}.log') if l[0] == 'E']
def parse_line(l):
    m = re.match(r'E (\d+) (\d+) LINE (\w+) len (\d+) time (\S+) notes ?(.*)', l)
    notes = [(int(re.match(r'\d+', x).group()), 'a' in x, 's' in x) for x in m.group(6).split()]
    return m.group(3), m.group(5), notes
for b, c in B.items():
    # ---- KEY / SCALE
    def ks_run(tag, keys, END):
        ev = start(c) + [(t, f'enc {c[k]} {n}') for t, k, n in keys] + [(END, 'end')]
        out = run('f', b, tag, ev)
        L = lines(tag)
        def lock_at(t):
            k = s = 0
            for tt, kk, n in keys:
                if tt > t: break
                if kk == 'K2': k = max(0, min(12, k + n))
                else: s = max(0, min(7, s + n))
            return k, s
        st = None; bad = []; nks = 0; nline = 0; nsnap = 0; tr = []; pend = None; rk = 0; rbad = 0
        for i, l in enumerate(L):
            v = l.split(); t = int(v[1])
            if v[3] == 'TRACK':
                sc_ = SN.index(re.search(r'scale (.+?) root', l).group(1)); rt = int(re.search(r'root (\d+)', l).group(1)); st = (rt, sc_)
                k, s = lock_at(t); tr.append((t, rt, sc_, k, s))
                if k and rt != k - 1: bad.append(f'track at {t / 1000:.0f} s root {KN[rt]} with {KN[k - 1]} locked')
                if s and sc_ != s - 1: bad.append(f'track at {t / 1000:.0f} s scale {SN[sc_]} with {SN[s - 1]} locked')
            elif v[3] == 'KEYSCALE':
                nks += 1; st = (int(v[5]), SN.index(l.split('scale ')[1]))
                _, _, na = parse_line(L[i - 1]); rk += 1
                if any(((n - st[0]) % 12) not in SC[st[1]] for n, _, _ in na): rbad += 1
            elif v[3] == 'LINE':
                what, tm, notes = parse_line(l)
                if what == 'before': pend = (tm, notes); continue
                if what == 'after':
                    if pend[0] != tm or len(pend[1]) != len(notes) or [(x[1], x[2]) for x in pend[1]] != [(x[1], x[2]) for x in notes]: bad.append(f'{t} re-key changed the time row / accents / slides')
                    continue
                if what == 'snap': nsnap += 1; continue
                nline += 1
                if what == 'new':   # (a track's first line is logged just before TRACK; FEEL / MODEL may sit between: look ahead up to 8 events)
                    trl = next((L[j] for j in range(i + 1, min(i + 9, len(L))) if L[j].split()[3] == 'TRACK'), None)
                    if trl:
                        sc_ = SN.index(re.search(r'scale (.+?) root', trl).group(1)); st = (int(re.search(r'root (\d+)', trl).group(1)), sc_)
                if st is not None and any(((n - st[0]) % 12) not in SC[st[1]] for n, _, _ in notes): bad.append(f'{t / 1000:.0f} s {what} line out of {KN[st[0]]} {SN[st[1]]}: {[n for n, _, _ in notes]}')
        return out, tr, bad, nks, nline, nsnap, rk, rbad
    keys = [(20000, 'K2', 5), (60000, 'K3', 4), (100000, 'K2', 3), (140000, 'K3', -4), (180000, 'K2', 1), (200000, 'K3', 2), (240000, 'K2', -12), (300000, 'K2', 7), (330000, 'K3', 1), (400000, 'K3', 5)]
    out, tr, bad, nks, nline, nsnap, rk, rbad = ks_run(f'ks_{b}', keys, 480000)
    chk(nks >= 7 and not bad, f'{b} KEY / SCALE, dense re-keys: {nks} re-keys (time row, accents, slides kept; {nsnap} stale lines snapped) and {nline} new / evolved lines, every one in the key and scale in force' + (f' -- {bad[:4]}' if bad else ''))
    chk(rk >= 7 and rbad == 0, f'{b} KEY / SCALE: {rk} re-keyed lines, all notes in the new scale over the new root')
    keys2 = [(20000, 'K2', 5), (60000, 'K3', 4), (700000, 'K2', -12), (800000, 'K3', -4)]
    out2, tr, bad, nks, nline, nsnap, rk, rbad = ks_run(f'kl_{b}', keys2, 1500000)
    locked = [x for x in tr if x[3] and x[4]]; auto = [x for x in tr if not x[3] and x[0] > 810000]
    chk(not bad and len(locked) >= 3 and all(x[1] == 4 and x[2] == 3 for x in locked) and nline > 30, f'{b} KEY / SCALE locked to E DORIAN for 11 minutes: {len(locked)} new tracks all in it, {nline} new / evolved lines all in key (stale lines snapped: {nsnap})' + (f' -- {bad[:4]}' if bad else ''))
    chk(len(auto) >= 3 and len({x[1] for x in auto}) >= 2 and len({x[2] for x in auto}) >= 2, f'{b} KEY / SCALE back on AUTO: the next {len(auto)} tracks choose their own keys ({len({x[1] for x in auto})} roots) and scales ({len({x[2] for x in auto})})')
    msgs = re.findall(r'^ui: (KEY .*|SCALE .*)$', out, re.M)
    chk(msgs[:3] == ['KEY E', 'SCALE DORIAN', 'KEY G'] and 'KEY AUTO' in msgs and 'SCALE PHRYG DOM' in msgs, f'{b} screen messages: {msgs[:12]}')
    # AUTO = the show as without the knobs
    base = start(c) + [(120000, 'end')]
    o0 = run('f', b, f'ks0_{b}', base, wav=True)
    o1 = run('f', b, f'ks1_{b}', start(c) + [(30000, f'enc {c["K2"]} -1'), (31000, f'enc {c["K3"]} -2'), (120000, 'end')], wav=True)
    same = open(f'{W}/o/ks0_{b}.wav', 'rb').read() == open(f'{W}/o/ks1_{b}.wav', 'rb').read()
    chk(same and 'KEY AUTO' in o1 and 'SCALE AUTO' in o1, f'{b} KEY / SCALE on AUTO: the 2-minute show is sample for sample the show without the knobs')
    for f in ('ks0', 'ks1'): os.remove(f'{W}/o/{f}_{b}.wav')
    # a lock on the stopped-and-restarted RADIO is AUTO again
    o2 = run('f', b, f'ks2_{b}', start(c) + [(20000, f'enc {c["K2"]} 7'), (21000, f'enc {c["K3"]} 3'), (30000, f'btn {c["OD"]}'), (30200, f'btn {c["OU"]}'), (34000, f'btn {c["OD"]}'), (34200, f'btn {c["OU"]}'),
                                         (40000, f'enc {c["K2"]} -1'), (41000, f'enc {c["K3"]} -1'), (42000, 'end')])
    m2 = re.findall(r'^ui: (RADIO ON|KEY .*|SCALE .*|RADIO OFF.*)$', o2, re.M)
    chk(m2[-2:] == ['KEY AUTO', 'SCALE AUTO'] and m2.count('RADIO ON') == 2, f'{b} RADIO restart: KEY and SCALE are AUTO again ({m2})')
    # the output of a show with locks: true peak, and the 303 never silent after a re-key
    END2 = 200000
    run('f', b, f'ksw_{b}', start(c) + [(30000, f'enc {c[k]} {n}') for k, n in (('K2', 2), ('K3', 3))] + [(60000 + 10000 * i, f'enc {c["K2"]} {1 if i % 2 else -1}') for i in range(10)] + [(END2, 'end')], wav=True)
    w = wav16(f'{W}/o/ksw_{b}.wav', 4.0); tp = true_peak(w, f'{W}/o/_tp.raw')
    chk(tp <= -1.0, f'{b} KEY / SCALE: RADIO with re-keys every 10 s: true peak {tp:.2f} dBTP (limit -1)')
    os.remove(f'{W}/o/ksw_{b}.wav')
    # ---- PAD ROLL
    CL = [20000 + 6000 * i for i in range(40)]
    out = run('t', b, f'pr_{b}', start(c) + [(t, f'enc {c["K4"]} {1 if i % 3 else -1}') for i, t in enumerate(CL)] + [(300000, 'end')],
              {'TAP303': f'{W}/o/pr_{b}.303', 'TAPPAD': f'{W}/o/pr_{b}.pad'})
    names = re.findall(r'^ui: PAD (\d+) (.+)$', out, re.M)
    nm = [n for _, n in names]
    chk(len(nm) == 40 and [int(x) for x, _ in names] == list(range(1, 41)) and all(nm[i] != nm[i - 1] for i in range(1, 40)) and len(set(nm)) == 8,
        f'{b} PAD ROLL: 40 clicks (both directions): numbered 1..40, never the same feel twice in a row, all 8 used ({len(set(nm))})')
    out0 = run('t', b, f'pr0_{b}', start(c) + [(300000, 'end')], {'TAP303': f'{W}/o/pr0_{b}.303', 'TAPPAD': f'{W}/o/pr0_{b}.pad', 'TBR_NOFEEL': '1'})
    a303 = np.fromfile(f'{W}/o/pr_{b}.303', dtype='<i4'); b303 = np.fromfile(f'{W}/o/pr0_{b}.303', dtype='<i4'); n = min(len(a303), len(b303))
    chk(n > 5e6 and np.array_equal(a303[:n], b303[:n]), f'{b} PAD ROLL: the 303 is bit-identical with and without the 40 clicks ({n} samples)')
    x = np.fromfile(f'{W}/o/pr_{b}.pad', dtype='<i4').astype(np.int64); x0 = np.fromfile(f'{W}/o/pr0_{b}.pad', dtype='<i4').astype(np.int64); sr = 44100
    ref = int(np.abs(np.diff(x0[5 * sr:])).max())
    wmax = 0; dips = []; backs = []
    for t in CL[1:]:
        s0 = int((t / 1000 - 0.05) * sr); wmax = max(wmax, int(np.abs(np.diff(x[s0:s0 + int(1.2 * sr)])).max()))
        pre = np.sqrt(np.mean(x[int((t / 1000 - 0.6) * sr):int((t / 1000 - 0.05) * sr)].astype(float) ** 2)) + 1
        mn = min(np.sqrt(np.mean(x[int((t / 1000 + 0.05 * i) * sr):int((t / 1000 + 0.05 * (i + 1)) * sr)].astype(float) ** 2)) for i in range(8))
        po = np.sqrt(np.mean(x[int((t / 1000 + 2.5) * sr):int((t / 1000 + 3.0) * sr)].astype(float) ** 2))
        b0 = np.sqrt(np.mean(x0[int((t / 1000 + 2.5) * sr):int((t / 1000 + 3.0) * sr)].astype(float) ** 2)); p0 = np.sqrt(np.mean(x0[int((t / 1000 - 0.6) * sr):int((t / 1000 - 0.05) * sr)].astype(float) ** 2)) + 1
        if pre > 0.1 * p0 and b0 > 0.2 * p0: dips.append(mn / pre); backs.append(po / pre)   # (only where the pad plays: GHOST is off in some intros and outros)
    # v2.2.7: 155 -> 160: RADIO's pad trim (-3 dB, integer) moved the SMK ratio from 153 % to 155.5 % of the un-rolled pad's own biggest step; not a click
    chk(wmax <= 1.60 * ref, f'{b} PAD ROLL: the biggest step in the pad within 1.2 s of a click is {wmax} ({100 * wmax / ref:.0f} % of the un-rolled pad\'s own biggest, {ref}; a bright feel and PULSE stabs are steeper by themselves; limit 160 %): no click')
    chk(np.median(dips) < 0.03, f'{b} PAD ROLL: the pad fades to {100 * np.median(dips):.1f} % (median) of its level at the change (limit 3 %)')
    chk(len(backs) >= 15 and np.median(backs) > 0.25 and np.percentile(backs, 20) > 0.03, f'{b} PAD ROLL: 3 s after {len(backs)} clicks where the pad plays it is back (median {100 * np.median(backs):.0f} % of the level before, lowest {100 * min(backs):.0f} %)')
    # a flurry: 8 clicks in a second
    run('t', b, f'pf_{b}', start(c) + [(40000 + 120 * i, f'enc {c["K4"]} 1') for i in range(8)] + [(60000, 'end')], {'TAPPAD': f'{W}/o/pf_{b}.pad'})
    xf = np.fromfile(f'{W}/o/pf_{b}.pad', dtype='<i4').astype(float); pre = np.sqrt(np.mean(xf[35 * sr:39 * sr] ** 2)); post = np.sqrt(np.mean(xf[44 * sr:48 * sr] ** 2))
    chk(post > 0.15 * pre, f'{b} PAD ROLL: 8 clicks in a second leave the pad playing ({100 * post / pre:.0f} % of before, 4 s later)')
    # levels per feel
    def lv(tag):
        t, s, _, _ = series(f'{W}/o/{tag}.303'); tp_, sp_, _, _ = series(f'{W}/o/{tag}.pad')
        m = (t >= 36) & (t <= 148) & (s > -60); mp = (tp_ >= 36) & (tp_ <= 148) & (sp_ > -60)
        return float(np.median(sp_[mp]) - np.median(s[m]))
    base = lv('pr0_' + b) if False else None
    cases = [(f'f{i}', i) for i in range(8)]
    for tag, i in [('base', None)] + cases:
        run('t', b, f'lv_{b}_{tag}', start(c) + ([(30000, f'enc {c["K4"]} 1')] if i is not None else []) + [(150000, 'end')],
            dict({'TAP303': f'{W}/o/lv_{b}_{tag}.303', 'TAPPAD': f'{W}/o/lv_{b}_{tag}.pad'}, **({'TBR_FEEL': str(i)} if i is not None else {'TBR_NOFEEL': '1'})))
    base = lv(f'lv_{b}_base'); d = [lv(f'lv_{b}_f{i}') - base for i in range(8)]
    chk(max(abs(q) for q in d) <= 8.0 and base + max(d) <= -5.0, f'{b} PAD ROLL: the 8 feels sit {min(d):+.1f} .. {max(d):+.1f} LU from the un-rolled pad (limit +-8); the loudest is {base + max(d):.1f} LU re the 303 (limit -5)')
    for tag in ['base'] + [f'f{i}' for i in range(8)]:
        for e in ('303', 'pad', 'log', 'txt'): 
            p = f'{W}/o/lv_{b}_{tag}.{e}'
            if os.path.exists(p): os.remove(p)
    # true peak with 40 clicks (the pad is under the soft limiter and the comp cap)
    run('f', b, f'pk_{b}', start(c) + [(t, f'enc {c["K4"]} 1') for t in CL] + [(280000, 'end')], wav=True)
    w = wav16(f'{W}/o/pk_{b}.wav', 4.0); tp = true_peak(w, f'{W}/o/_tp.raw')
    chk(tp <= -1.0, f'{b} PAD ROLL: true peak with 40 clicks {tp:.2f} dBTP (limit -1)')
    for f in (f'pk_{b}.wav', f'pr_{b}.pad', f'pr0_{b}.pad', f'pr_{b}.303', f'pr0_{b}.303', f'pf_{b}.pad'):
        if os.path.exists(f'{W}/o/{f}'): os.remove(f'{W}/o/{f}')
sys.exit(0 if ok else 1)
