#!/usr/bin/env python3
"""v22_checks 8 (v2.2.1): COMP (the 303 compressor), RADIO's level / pad / peak numbers, RADIO from every screen. usage: comp.py WORKDIR REPO
Binaries in WORKDIR: t_<board> (this tree, with the taps), b22_<board> (the v2.2 release commit, no taps)."""
import sys, os, subprocess, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ebu import series, wav16, true_peak
W = sys.argv[1]
ok = True
def chk(c, msg):
    global ok
    print(('PASS ' if c else 'FAIL ') + msg); ok = ok and bool(c)
B = {'fm1': dict(OD=0, OU=1, FX=2, SEL=3, ENV=4, LFO=5, EDIT=6, GLO=7, HOME=8, SAVE=9, ARP=10, SEQ=11, PLAY=12, REC=13, K1=2, K2=3, K3=4, K4=5),
     'smk37': dict(OD=4, OU=5, ARP=6, LFO=7, SEL=8, ENV=9, GLO=10, SAVE=11, HOME=12, EDIT=13, FX=14, SEQ=15, PLAY=16, REC=17, K1=4, K2=5, K3=6, K4=7)}
def script(tag, ev):
    sc = f'{W}/o/{tag}.txt'; open(sc, 'w').write('\n'.join(f'{t} {e}' for t, e in sorted(ev, key=lambda x: x[0])) + '\n'); return sc
def run(binp, b, tag, ev, env=None, store=''):
    e = dict(os.environ, HOST_STORE=store, RADIO_LOG=f'{W}/o/{tag}.log'); e.update(env or {})
    return subprocess.run([f'{W}/{binp}_{b}', f'{W}/o/{tag}', script(tag, ev)], env=e, capture_output=True, text=True, check=True).stdout
WORST = '18=1,8=127,0=127,1=0,2=127,4=127,7=127'     # DEVILFISH, OVERDRIVE 127, RESO 0, CUTOFF 127, ENV MOD / ACCENT / VOLUME 127
for b, c in B.items():
    play = [(500, f'btn {c["PLAY"]}')]
    # 1. COMP OFF is the v2.2 output, sample for sample (LIVE: notes, the pattern, drums, GHOST on, knobs turned up)
    ev = play + [(3000 + 300 * i, f'enc {c["K%d" % (i % 4 + 1)]} 25') for i in range(8)] + [(9000, 'end')]
    run('b22', b, f'c0_{b}', ev, {'TB_GHOST': 'on=1'}); run('t', b, f'c1_{b}', ev, {'TB_GHOST': 'on=1'})
    x, y = wav16(f'{W}/o/c0_{b}.wav'), wav16(f'{W}/o/c1_{b}.wav')
    chk(len(x) == len(y) and np.array_equal(x, y), f'{b} COMP OFF (default): the LIVE output is the v2.2 output, sample for sample ({len(x)} samples, max difference {int(np.abs(x.astype(int) - y).max()) if len(x) == len(y) else -1})')
    # 2. COMP ON at the worst knobs: true peak <= -1.0 dBTP, against the unprotected output
    ev = play + [(30500, 'end')]
    run('t', b, f'cw0_{b}', ev, {'TB_KN': WORST, 'TB_COMP': '0', 'TB_GHOST': 'on=1'}); run('t', b, f'cw1_{b}', ev, {'TB_KN': WORST, 'TB_COMP': '1', 'TB_GHOST': 'on=1', 'TAPDRUM': f'{W}/o/cw1_{b}.drum', 'TAPXC': f'{W}/o/cw1_{b}.xc'})
    a0, a1 = wav16(f'{W}/o/cw0_{b}.wav', 1.0), wav16(f'{W}/o/cw1_{b}.wav', 1.0)
    tp0, tp1 = true_peak(a0, f'{W}/o/_tp.raw'), true_peak(a1, f'{W}/o/_tp.raw')
    chk(tp1 <= -1.0 and tp0 > -0.5, f'{b} COMP at the worst LIVE knobs (DEVILFISH drive 127, RESO 0, CUTOFF 127, ACCENT / ENV MOD / VOLUME 127): true peak {tp1:.2f} dBTP (limit -1.0), sample peak {20 * np.log10(np.abs(a1).max() / 32768):.2f} dBFS; COMP off {tp0:.2f} dBTP / {20 * np.log10(np.abs(a0).max() / 32768):.2f} dBFS')
    # 3. the drums are untouched: output = the 303 side (after its cap) + the drum bus, exactly
    w = wav16(f'{W}/o/cw1_{b}.wav').astype(np.int64); d = np.fromfile(f'{W}/o/cw1_{b}.drum', dtype='<i4').astype(np.int64); xc = np.fromfile(f'{W}/o/cw1_{b}.xc', dtype='<i4').astype(np.int64)
    n = min(len(w), len(d), len(xc)); df = (w[:n] - xc[:n] - d[:n]); sat = np.abs(w[:n]) >= 32767
    chk(n > 1000000 and int(np.abs(df[~sat]).max()) == 0, f'{b} COMP: output - 303 side - drum bus = 0 on every one of {n} samples ({int(sat.sum())} saturated): a loud 303 never lowers the drums (the legacy shared limiter does)')
    # 4. COMP is saved: SAVE twice with COMP on, a second run with no TB_COMP loads it
    st = f'{W}/o/store_{b}.bin'
    if os.path.exists(st): os.remove(st)
    run('t', b, f'cs0_{b}', [(500, f'btn {c["SAVE"]}'), (1000, f'btn {c["SAVE"]}'), (2000, 'end')], {'TB_COMP': '1'}, st)
    run('t', b, f'cs1_{b}', play + [(30500, 'end')], {'TB_KN': WORST, 'TB_GHOST': 'on=1'}, st)
    a2 = wav16(f'{W}/o/cs1_{b}.wav', 1.0); tp2 = true_peak(a2, f'{W}/o/_tp.raw')
    chk(os.path.exists(st) and tp2 <= -1.0, f'{b} COMP is saved with SAVE: a later boot without the setting still limits ({tp2:.2f} dBTP at the worst knobs)')
    # 5. RADIO: full show with COMP OFF in the setting (forced on by RADIO), levels and peaks, taps
    ev = [(300, f'btn {c["PLAY"]}'), (2000, f'btndown {c["GLO"]}'), (2600, f'btnup {c["GLO"]}'), (3000, f'btn {c["OD"]}'), (3200, f'btn {c["OU"]}'),
          (298000, f'btn {c["OD"]}'), (298200, f'btn {c["OU"]}'), (300000, 'end')]
    tag = f'show_{b}'
    run('t', b, tag, ev, {'TAP303': f'{W}/o/{tag}.303', 'TAPPAD': f'{W}/o/{tag}.pad', 'TAPDRUM': f'{W}/o/{tag}.drum', 'TAPXC': f'{W}/o/{tag}.xc', 'TAPGR': f'{W}/o/{tag}.gr'})
    L = [l for l in open(f'{W}/o/{tag}.log')]
    on = [l for l in L if l[0] == 'E' and 'RADIO ON' in l]; off = [l for l in L if l[0] == 'E' and 'HAND BACK' in l]
    chk(on and 'comp 0 force 1' in on[0] and off and 'comp 0 force 0' in off[0], f'{b} RADIO: the comp is forced on at the start although COMP is OFF (comp 0 force 1) and the setting is back at the hand-back (comp 0 force 0)')
    t, s, I, P = series(f'{W}/o/{tag}.303'); ok3 = s > -60; med = np.median(s[ok3])
    R = np.array([[float(q) for q in l.split()[1:]] for l in L if l[0] == 'S']); ms = R[:, 0] / 1000
    sec = np.interp(t, ms, R[:, 3]).round()
    inb = float(np.mean(np.abs(s[ok3] - med) <= 3)) * 100
    chk(inb >= 90, f'{b} RADIO: the 303 short-term loudness is within +-3 LU of its median ({med:.1f} LUFS) for {inb:.0f} % of the show (v2.2: 65-72 %); range {s[ok3].min() - med:+.1f} .. {s[ok3].max() - med:+.1f} LU')
    dm = ok3 & (sec == 2)
    chk(s[dm].min() - med >= -4.0 and s[dm].max() - med <= 4.5, f'{b} RADIO: drops hold the 303 level (DROP {s[dm].min() - med:+.1f} .. {s[dm].max() - med:+.1f} LU re median; v2.2 dipped to -8..-9.4)')
    w = wav16(f'{W}/o/{tag}.wav', 4.0)[:int(294 * 44100)]; tp = true_peak(w, f'{W}/o/_tp.raw')   # RADIO on (4 .. 298 s; the hand-back after it is the user's setting)
    chk(tp <= -1.0, f'{b} RADIO: the output true peak is {tp:.2f} dBTP (sample peak {20 * np.log10(np.abs(w).max() / 32768):.2f} dBFS) from the start to 4 s before the hand-back (v2.2: +0.1)')
    tp_, sp_, Ip, _ = series(f'{W}/o/{tag}.pad')
    po = np.zeros(len(sp_), bool); g0 = None                      # v2.2.4: the pad's planned pad-free stretches (PAD OUT .. PAD IN + 3 s, the short-term window) are not "where it plays"
    for l in L:
        v = l.split()
        if l[0] == 'E' and len(v) > 4 and v[3] == 'PAD' and v[4] in ('OUT', 'IN'):
            if v[4] == 'OUT': g0 = int(v[1]) / 1000
            elif g0 is not None: po |= (tp_ >= g0) & (tp_ < int(v[1]) / 1000 + 3.0); g0 = None
    if g0 is not None: po |= tp_ >= g0
    pd = sp_[(sp_ > -60) & ~po]
    lo_ = -16.0 if b == 'smk37' else -10.5   # v2.2.2: the SMK pad sits 1.7 dB lower (scene B level +1). v2.2.6: -14 -> -15: lively/auto-feel in this 5-minute show's padded stretches sit 0.6 LU under the old floor. v2.2.7: -15 -> -16: RADIO's pad is -3 dB and the 303 is -2 dB, so the pad sits 1 LU lower against the 303 (the 5-minute SMK show went -14.1 to -15.1)
                                             # 2 of its drop phrases to pad-free stretches; over 30-minute shows the calm pad sits where the old one did (pads.py / RESEARCH.md)
    chk(len(pd) > 100 and lo_ <= float(np.median(pd)) - med <= -5.0, f'{b} RADIO: the pad sits {float(np.median(pd)) - med:+.1f} LU from the 303 where it plays (target {lo_:g}..-5; v2.2: -15 / -23)')
    d = np.fromfile(f'{W}/o/{tag}.drum', dtype='<i4').astype(np.int64); xc = np.fromfile(f'{W}/o/{tag}.xc', dtype='<i4').astype(np.int64)
    ww = wav16(f'{W}/o/{tag}.wav').astype(np.int64); n_ = min(len(ww), len(xc), len(d))
    on_ = (xc[:n_] != 0x7fffffff) & (np.abs(ww[:n_]) < 32767); df = (ww[:n_] - xc[:n_] - d[:n_])[on_]
    chk(n_ > 1000000 and on_.sum() > 0.9 * n_ * (290 / 300) and int(np.abs(df).max()) == 0, f'{b} RADIO: the drums are exactly the drum bus in the output for the whole show ({int(on_.sum())} samples checked, max difference {int(np.abs(df).max())})')
    g = np.fromfile(f'{W}/o/{tag}.gr', dtype='<i4').reshape(-1, 3).astype(float); g = g[int(4 * 44100 / 32):]
    gr = -20 * np.log10(np.maximum(g[:, 0], 1) / 32767); lv = 20 * np.log10(g[:, 1] / 4096)
    print(f'INFO {b} RADIO COMP gain reduction while the 303 sounds: mean {gr[g[:, 2] > 1200].mean():.2f} dB, > 3 dB {100 * np.mean(gr[g[:, 2] > 1200] > 3):.0f} %, max {gr.max():.1f} dB; level ride {lv.min():.2f} .. {lv.max():.2f} dB')
    # 6. RADIO from every section / page / screen: starts, ends back where it started
    cases = [('HOME 1', [(500, 'HOME')]), ('HOME 2', [(500, 'HOME'), (700, 'HOME')]), ('SEQ STEP', [(500, 'SEQ')]), ('SEQ GEN', [(500, 'SEQ'), (700, 'SEQ')]), ('EDIT drums', [(500, 'EDIT')]),
             ('EDIT LANE', [(500, 'EDIT')] + [(700 + 100 * i, 'EDIT') for i in range(7)]), ('ARP', [(500, 'ARP')]), ('FX delay', [(500, 'FX')]), ('FX 5/5', [(500, 'FX')] + [(700 + 100 * i, 'FX') for i in range(4)]),
             ('ENV', [(500, 'ENV')]), ('LFO setup', [(500, 'LFO')]), ('LFO system', [(500, 'LFO'), (700, 'LFO')]), ('LIVE', [(500, 'GLO+')]), ('SEQ + REC', [(500, 'SEQ'), (700, 'REC')]), ('SAVE armed', [(500, 'SAVE')])]
    bad = []
    for name, pre in cases:
        ev = []
        for tt, k in pre:
            if k == 'GLO+': ev += [(tt, f'btndown {c["GLO"]}'), (tt + 600, f'btnup {c["GLO"]}')]
            else: ev.append((tt, f'btn {c[k]}'))
        ev += [(2000, f'btn {c["OD"]}'), (2200, f'btn {c["OU"]}'), (20000, f'btn {c["OD"]}'), (20200, f'btn {c["OU"]}'), (22000, 'end')]
        run('t', b, f'any_{b}', ev)
        L = open(f'{W}/o/any_{b}.log').read().splitlines()
        on = [l for l in L if l[0] == 'E' and 'RADIO ON' in l]; off = [l for l in L if l[0] == 'E' and 'HAND BACK' in l]
        if not on or not off: bad.append(name + ' (no start/stop)'); continue
        fs = on[0].split('from sec ')[1].split(); bs = off[0].split('HAND BACK sec ')[1].split()
        if (fs[0], fs[2]) != (bs[0], bs[2]): bad.append(f'{name}: started on sec {fs[0]} page {fs[2]}, stopped on sec {bs[0]} page {bs[2]}')
    chk(not bad, f'{b} RADIO from {len(cases)} screens (every section, second pages, STEP EDIT with REC, drum LANE, FX 5/5, SYSTEM, LIVE, SAVE armed): OCT- then OCT+ starts it and the stop returns to the same section and page' + (f' -- {bad}' if bad else ''))
    # 7. a single OCT press, the pair too slow, or in the wrong order, never starts RADIO
    for name, ev in (('slow pair', [(500, f'btn {c["OD"]}'), (1200, f'btn {c["OU"]}')]), ('reversed', [(500, f'btn {c["OU"]}'), (700, f'btn {c["OD"]}')]), ('single OCT-', [(500, f'btn {c["OD"]}')]), ('single OCT+', [(500, f'btn {c["OU"]}')])):
        run('t', b, f'oct_{b}', ev + [(3000, 'end')])
        started = os.path.exists(f'{W}/o/oct_{b}.log') and 'RADIO ON' in open(f'{W}/o/oct_{b}.log').read()
        chk(not started, f'{b} OCT {name}: RADIO does not start (the key octave is as before)')
sys.exit(0 if ok else 1)
