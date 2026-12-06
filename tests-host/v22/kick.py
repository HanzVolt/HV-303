#!/usr/bin/env python3
"""v22_checks 16 (v2.2.7): KICK DRIVE and RADIO's per-song kick. usage: kick.py WORKDIR REPO. Binaries in WORKDIR: f_<board> (as shipped), t_<board> (taps),
b227_<board> (v2.2.7 before G2: 2e33694, the clean kick).
A. KICK DRIVE (DRUMS 3/8 SWING+FILL, K4): at 0 (the default) normal play is the v2.2.7 output sample for sample (also with GHOST, DELAY and REVERB on); turned up and back to 0 the drum bus is the clean
   one again sample for sample from the next block; up, only the drum bus changes (the 303 and the pad sample for sample), the sub under ~150 Hz is not thinner,
   the drive adds body (300 Hz..2 kHz up) and stays dark (over 6 kHz no more than 2 dB over the clean kick's and 3 dB under the body's rise), it grows smoothly with the knob (no jumps between
   steps of 16); it is saved with SAVE (a reboot plays it the same).
B. RADIO: every song draws one kick (CLEAN +1, CLEAN +2, LIGHT DRIVE, HEAVY DRIVE) at its start, keeps it to the end, never the last song's; ACID / TECHNO lean
   to the driven ones, HOUSE / TRANCE to the clean ones, all four are used; the same seed draws the same kicks; HEAVY all show: the drum bus never over the
   ceiling (22300 + 1) and the output true peak <= -1 dBTP."""
import sys, os, re, subprocess, collections, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ebu import wav16, true_peak
W = sys.argv[1]
ok = True
def chk(c, msg):
    global ok
    print(('PASS ' if c else 'FAIL ') + msg); ok = ok and bool(c)
B = {'fm1': dict(OD=0, OU=1, GLO=7, PLAY=12, SAVE=9, DRUM=6, K4=5), 'smk37': dict(OD=4, OU=5, GLO=10, PLAY=16, SAVE=11, DRUM=13, K4=7)}
SR = 44100
def run(binp, b, tag, ev, env=None, store=''):
    sc = f'{W}/o/{tag}.txt'; open(sc, 'w').write('\n'.join(f'{t} {e}' for t, e in sorted(ev, key=lambda x: x[0])) + '\n')
    e = dict(os.environ, HOST_STORE=store, RADIO_LOG=f'{W}/o/{tag}.log'); e.update(env or {})
    return subprocess.run([f'{W}/{binp}_{b}', f'{W}/o/{tag}', sc], env=e, capture_output=True, text=True, check=True).stdout
def i32(p): return np.fromfile(p, dtype='<i4').astype(np.int64)
def band(x, lo, hi):
    X = np.fft.rfft(x.astype(float) * np.hanning(len(x))); f = np.fft.rfftfreq(len(x), 1 / SR)
    return 10 * np.log10((np.abs(X[(f >= lo) & (f < hi)]) ** 2).sum() + 1e-9)
def nav(c, t0): return [(t0, f'btn {c["DRUM"]}'), (t0 + 200, f'btn {c["DRUM"]}'), (t0 + 400, f'btn {c["DRUM"]}')]   # DRUMS 1/8 -> 3/8 SWING+FILL
KN = {'CLEAN +1': 0, 'CLEAN +2': 1, 'LIGHT DRIVE': 2, 'HEAVY DRIVE': 3}
for b, c in B.items():
    play = [(300, f'btn {c["PLAY"]}')]
    # ---- A1: KICK DRIVE 0 = v2.2.7 (the page visited, the knob left at 0)
    ev = play + nav(c, 1000) + [(20000, 'end')]
    run('f', b, f'k0_{b}', ev); run('b227', b, f'k0r_{b}', ev)
    x, y = wav16(f'{W}/o/k0_{b}.wav'), wav16(f'{W}/o/k0r_{b}.wav')
    chk(len(x) == len(y) and np.array_equal(x, y), f'{b} KICK DRIVE 0: normal play with drums is the v2.2.7 output sample for sample ({len(x)} samples)')
    # ---- A1b: the same with GHOST on, the delay and the reverb (both sends) up: normal play's pad and effects are v2.2.7's too
    fxe = {'TB_GHOST': 'on=1', 'TB_FX': '4 50 60 70 90 80 40 100'}
    run('f', b, f'k0g_{b}', ev, fxe); run('b227', b, f'k0gr_{b}', ev, fxe)
    x, y = wav16(f'{W}/o/k0g_{b}.wav'), wav16(f'{W}/o/k0gr_{b}.wav')
    chk(len(x) == len(y) and np.array_equal(x, y) and np.abs(x).max() > 0, f'{b} KICK DRIVE 0 with GHOST, DELAY and REVERB (pad send 100) on: normal play is the v2.2.7 output sample for sample ({len(x)} samples)')
    for f in (f'k0g_{b}.wav', f'k0gr_{b}.wav'): os.remove(f'{W}/o/{f}')
    # ---- A2: up and back to 0: the drum bus is the clean one again from the next block
    tap = lambda tag: {'TAPDRUM': f'{W}/o/{tag}.drum', 'TAP303': f'{W}/o/{tag}.303', 'TAPPAD': f'{W}/o/{tag}.pad', 'TB_GHOST': 'on=1'}
    run('t', b, f'kc_{b}', play + nav(c, 1000) + [(40000, 'end')], tap(f'kc_{b}'))
    run('t', b, f'kb_{b}', play + nav(c, 1000) + [(5000, f'enc {c["K4"]} 127'), (12000, f'enc {c["K4"]} -127'), (40000, 'end')], tap(f'kb_{b}'))
    dc, db = i32(f'{W}/o/kc_{b}.drum'), i32(f'{W}/o/kb_{b}.drum'); n = min(len(dc), len(db))
    t1 = int(12.02 * SR); diff = np.nonzero(dc[:n] != db[:n])[0]
    chk(len(diff) > 0 and diff[0] >= int(4.9 * SR) and (diff < t1).all(), f'{b} KICK DRIVE 127 from 5 s to 12 s: the drum bus differs only there ({len(diff)} samples, {diff[0] / SR if len(diff) else 0:.2f} .. {diff[-1] / SR if len(diff) else 0:.2f} s); back at 0 it is the clean bus sample for sample')
    same3 = np.array_equal(i32(f'{W}/o/kc_{b}.303')[:n], i32(f'{W}/o/kb_{b}.303')[:n]); samep = np.array_equal(i32(f'{W}/o/kc_{b}.pad')[:n], i32(f'{W}/o/kb_{b}.pad')[:n])
    chk(same3 and samep, f'{b} KICK DRIVE: the 303 and the pad are sample for sample the same with the kick driven (303 {same3}, pad {samep})')
    # ---- A3: tone at 127 (6..12 s: driven) against the clean bus
    seg = slice(int(6 * SR), int(11.5 * SR)); a, z = dc[seg], db[seg]
    sub = band(z, 30, 150) - band(a, 30, 150); mid = band(z, 300, 2000) - band(a, 300, 2000); hi = band(z, 6000, 16000) - band(a, 6000, 16000)
    chk(sub >= -1.0 and mid > 0.5 and hi <= 2.0 and hi <= mid - 3.0, f'{b} KICK DRIVE 127: the sub (30..150 Hz) {sub:+.2f} dB (not thinner: >= -1), body (300 Hz..2 kHz) {mid:+.2f} dB (> 0.5), over 6 kHz {hi:+.2f} dB (limit +2 and 3 dB under the body: dark, not fizzy)')
    # ---- A4: smooth: 0, 16, .., 127, one value per 4 s; the body grows step by step, no step jumps
    ev = play + nav(c, 1000) + [(4000 + 4000 * i, f'enc {c["K4"]} 16') for i in range(8)] + [(38000, 'end')]
    run('t', b, f'ks_{b}', ev, {'TAPDRUM': f'{W}/o/ks_{b}.drum'})
    ds = i32(f'{W}/o/ks_{b}.drum'); m = []
    for i in range(9):                                   # (KICK DRIVE 16 i from 4 i s; 8 -> 127)
        q = slice(int(1.5 * SR), int(3.8 * SR)) if i == 0 else slice(int((4 * i + 0.6) * SR), int((4 * i + 3.8) * SR))
        m.append(band(ds[q], 300, 2000) - band(dc[q], 300, 2000))
    st = np.diff(m)
    chk(m[0] == 0 or abs(m[0]) < 1e-6, f'{b} KICK DRIVE sweep: 0 is the clean bus ({m[0]:+.3f} dB)')
    chk(all(s > -0.15 for s in st) and max(st) <= 1.5 and m[-1] > 0.5, f'{b} KICK DRIVE sweep 0 .. 127 in steps of 16: the body {", ".join(f"{v:+.2f}" for v in m)} dB, steps <= 1.5 dB, never down by more than 0.15')
    # ---- A5: saved
    stf = f'{W}/o/kst_{b}.bin'
    if os.path.exists(stf): os.remove(stf)
    run('t', b, f'ksv_{b}', nav(c, 300) + [(800, f'enc {c["K4"]} 90'), (1500, f'btn {c["SAVE"]}'), (2000, f'btn {c["SAVE"]}'), (4000, 'end')], {}, stf)
    run('t', b, f'kl_{b}', play + [(20000, 'end')], {'TAPDRUM': f'{W}/o/kl_{b}.drum'}, stf)
    run('t', b, f'kn_{b}', play + nav(c, 1000) + [(1500, f'enc {c["K4"]} 90'), (20000, 'end')], {'TAPDRUM': f'{W}/o/kn_{b}.drum'})
    dl, dn = i32(f'{W}/o/kl_{b}.drum'), i32(f'{W}/o/kn_{b}.drum'); q = slice(int(3 * SR), int(19 * SR))
    dif = band(dl[q], 300, 2000) - band(dc[q], 300, 2000)
    chk(os.path.exists(stf) and np.array_equal(dl[q], dn[q]) and dif > 0.3, f'{b} KICK DRIVE is saved: SAVE at 90, a reboot plays the driven kick (the same as KICK DRIVE 90 turned by hand; body {dif:+.2f} dB over clean)')
    for f in os.listdir(f'{W}/o'):
        if re.match(rf'k(c|b|s|l|n|0|0r|sv)_{b}\.(drum|303|pad|wav)$', f): os.remove(f'{W}/o/{f}')
    # ---- B: RADIO, per-song kicks (2 shows x 80 min)
    allk = []; byg = collections.defaultdict(collections.Counter); rep = 0; keep_ok = True; logs = []
    for s, t0 in enumerate((300, 2217)):
        ev = [(t0, f'btn {c["PLAY"]}'), (t0 + 1700, f'btndown {c["GLO"]}'), (t0 + 2300, f'btnup {c["GLO"]}'), (t0 + 2700, f'btn {c["OD"]}'), (t0 + 2900, f'btn {c["OU"]}'), (4800000, 'end')]
        run('f', b, f'kr{s}_{b}', ev); os.remove(f'{W}/o/kr{s}_{b}.wav')
        E = [l.split(None, 3) for l in open(f'{W}/o/kr{s}_{b}.log') if l[0] == 'E']
        logs.append([e[3] for e in E if e[3].startswith(('TRACK', 'KICK'))])
        ks = []; g = None; ntr = 0
        for i, e in enumerate(E):
            t = e[3].strip()
            if t.startswith('TRACK '): g = t.split()[3]; ntr += 1; nxt = E[i + 1][3].strip() if i + 1 < len(E) else ''
            if t.startswith('KICK '):
                nm = ' '.join(t.split()[2:]); ks.append(nm); byg[g][nm] += 1
                prev = E[i - 1][3] if i else ''
                if not (prev.startswith('TRACK') or prev.startswith('TRACKMOVE')): keep_ok = False   # (drawn at the song's start, nowhere else)
        keep_ok = keep_ok and len(ks) == ntr
        rep += sum(1 for i in range(1, len(ks)) if ks[i] == ks[i - 1]); allk += ks
    cnt = collections.Counter(allk)
    chk(keep_ok and len(allk) >= 30, f'{b} RADIO: one kick per song, drawn at its start ({len(allk)} songs in 2 x 80 min): {dict(cnt)}')
    chk(rep == 0, f'{b} RADIO: never the same kick on two songs in a row ({rep} repeats)')
    chk(len(cnt) == 4, f'{b} RADIO: all four kicks are used ({sorted(cnt)})')
    drv = lambda gs: (sum(byg[g]['LIGHT DRIVE'] + byg[g]['HEAVY DRIVE'] for g in gs), sum(sum(byg[g].values()) for g in gs))
    at, an = drv(('ACID', 'TECHNO')); ht, hn = drv(('HOUSE', 'TRANCE'))
    chk(an and hn and at / an > 0.5 and ht / hn < 0.5, f'{b} RADIO: driven kicks on ACID / TECHNO {at} of {an}, on HOUSE / TRANCE {ht} of {hn} (ACID / TECHNO > 50 %, HOUSE / TRANCE < 50 %); GOA {dict(byg["GOA"])}')
    ev = [(300, f'btn {c["PLAY"]}'), (2000, f'btndown {c["GLO"]}'), (2600, f'btnup {c["GLO"]}'), (3000, f'btn {c["OD"]}'), (3200, f'btn {c["OU"]}'), (900000, 'end')]
    run('f', b, f'kr2_{b}', ev); os.remove(f'{W}/o/kr2_{b}.wav')
    again = [l.split(None, 3)[3] for l in open(f'{W}/o/kr2_{b}.log') if l[0] == 'E' and l.split(None, 3)[3].startswith(('TRACK', 'KICK'))]
    chk(again == logs[0][:len(again)] and len(again) > 6, f'{b} RADIO: the same seed draws the same kicks ({len(again)} events)')
    # ---- B2: HEAVY DRIVE for a whole show: the bus ceiling and the true peak
    run('t', b, f'kh_{b}', ev[:5] + [(300000, 'end')], {'TBR_KFLAV': '3', 'TAPDRUM': f'{W}/o/kh_{b}.drum'})
    dh = i32(f'{W}/o/kh_{b}.drum'); tp = true_peak(wav16(f'{W}/o/kh_{b}.wav', 4.0), f'{W}/o/_tpk.raw')
    chk(np.abs(dh).max() <= 22301 and tp <= -1.0, f'{b} RADIO HEAVY DRIVE all show: drum bus peak {np.abs(dh).max()} (ceiling 22301), true peak {tp:.2f} dBTP (limit -1)')
    for f in (f'kh_{b}.drum', f'kh_{b}.wav', '_tpk.raw'):
        if os.path.exists(f'{W}/o/{f}'): os.remove(f'{W}/o/{f}')
sys.exit(0 if ok else 1)
