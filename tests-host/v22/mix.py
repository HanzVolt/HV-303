#!/usr/bin/env python3
"""v22_checks 17 (v2.2.8): RADIO MIX. usage: mix.py WORKDIR REPO. Binaries in WORKDIR: f_<board> (as shipped), fz_<board> (v2.2.11: as shipped without RADIO's 101 part, -DTBR_101=0), t_<board> (taps), b228_<board> (v2.2.7 as shipped: cd85698).
FX while RADIO plays opens RADIO MIX (the robot gives way to a LARGE page, title "RADIO MIX <section> n/m", the FX LED lit); its knobs (FM-1 K1-K4, SMK-37 Elite K5-K8) are
DRUMS, 303, PAD (0 = mute, 1..127 = -24..+6 dB, 64 = 0 dB = v2.2.7) and KICK DRIVE (0 = AUTO: the song's own kick; 1..127 the user's drive, held across songs).
A. untouched (64 64 64 AUTO), FX opened and closed, SEQ, stop and hand-back: the show is v2.2.7's sample for sample.
B. mute: DRUMS 0 / 303 0 / PAD 0 each silence their own bus exactly from the block after (the others untouched until then); all three: the output is silent after the tails.
C. no zipper: a mute glides down a straight line over one audio block (never above the untouched bus; all zero after it).
D. all three at +6 dB for 60 s: the drum bus stays under its ceiling (22300 + 1; boosted, 20800 + 1: a boost lowers the ceiling by up to 1500), the output true peak <= -1 dBTP.
E. KICK DRIVE 127 is RADIO's HEAVY kick on every song (the AUTO draws go on in the log), held across songs.
F. saved: a v2.2.7 save (ver 8) loads with 64 64 64 AUTO and plays as v2.2.7 does from it; the mix is stored only after RADIO's 2-bar hand-back, never while RADIO plays
   (SAVE during RADIO is refused, no flash write at all between RADIO ON and the hand-back's end); the stored record is ver 9 with the 4 levels, everything else as it was stored;
   it loads after a reboot; SAVE stores it too. A device with no save keeps the mix until SAVE.
G. the screen: the RADIO MIX page is drawn (not the robot), the FX LED is lit only while it is up."""
import sys, os, re, subprocess, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ebu import wav16, true_peak
W = sys.argv[1]
ok = True
def chk(c, msg):
    global ok
    print(('PASS ' if c else 'FAIL ') + msg); ok = ok and bool(c)
B = {'fm1': dict(OD=0, OU=1, GLO=7, PLAY=12, SAVE=9, FX=2, SEQ=11, K=[2, 3, 4, 5]), 'smk37': dict(OD=4, OU=5, GLO=10, PLAY=16, SAVE=11, FX=14, SEQ=15, K=[4, 5, 6, 7])}
SR = 44100
os.makedirs(f'{W}/o', exist_ok=True)
def run(binp, b, tag, ev, env=None, store='', fps=None):
    sc = f'{W}/o/{tag}.txt'; open(sc, 'w').write('\n'.join(f'{t} {e}' for t, e in sorted(ev, key=lambda x: x[0])) + '\n')
    e = dict(os.environ, HOST_STORE=store, RADIO_LOG=f'{W}/o/{tag}.log'); e.update(env or {})
    a = [f'{W}/{binp}_{b}', f'{W}/o/{tag}', sc] + ([str(fps)] if fps else [])
    return subprocess.run(a, env=e, capture_output=True, text=True, check=True).stdout
def i32(p): return np.fromfile(p, dtype='<i4').astype(np.int64)
def rm(*fs):
    for f in fs:
        if os.path.exists(f'{W}/o/{f}'): os.remove(f'{W}/o/{f}')
def ev_ms(log, key): return [int(l.split()[1]) for l in open(log) if l[0] == 'E' and l.split(None, 3)[3].startswith(key)]
def saves(out): return [(int(m.group(1)), int(m.group(2))) for m in re.finditer(r'^\s*(\d+) ms  blob 2 saved \((\d+) B\)', out, re.M)]
for b, c in B.items():
    K = c['K']
    radio = lambda t0: [(t0, f'btn {c["PLAY"]}'), (t0 + 1700, f'btndown {c["GLO"]}'), (t0 + 2300, f'btnup {c["GLO"]}'), (t0 + 2700, f'btn {c["OD"]}'), (t0 + 2900, f'btn {c["OU"]}')]
    stop = lambda t: [(t, f'btn {c["OD"]}'), (t + 200, f'btn {c["OU"]}')]
    fx = lambda t: [(t, f'btn {c["FX"]}')]
    R = radio(300)                                       # RADIO ON at 3.2 s
    # ---- A: untouched = v2.2.7
    ev = R + fx(8000) + fx(20000) + fx(30000) + [(40000, f'btn {c["SEQ"]}')] + fx(50000) + fx(56000) + stop(90000) + [(100000, 'end')]
    run('fz', b, f'ma_{b}', ev); run('b228', b, f'mar_{b}', ev)   # (v2.2.11: fz_ = this tree without RADIO's own 101 part, which v22/radio101.py checks)
    x, y = wav16(f'{W}/o/ma_{b}.wav'), wav16(f'{W}/o/mar_{b}.wav')
    chk(len(x) == len(y) and np.array_equal(x, y) and np.abs(x).max() > 1000, f'{b} RADIO MIX untouched (64 64 64 AUTO; FX opened and closed 3 times, SEQ, stop, hand-back): the output is v2.2.7\'s sample for sample ({len(x)} samples)')
    rm(f'ma_{b}.wav', f'mar_{b}.wav')
    # ---- B / C: mutes (taps), each against the untouched run
    tap = lambda tag: {'TAPDRUM': f'{W}/o/{tag}.drum', 'TAP303': f'{W}/o/{tag}.303', 'TAPPAD': f'{W}/o/{tag}.pad'}
    base = R + fx(8000) + [(50000, 'end')]
    run('t', b, f'mb0_{b}', base, tap(f'mb0_{b}'))
    ref = {k: i32(f'{W}/o/mb0_{b}.{k}') for k in ('drum', '303', 'pad')}
    for j, (nm, k) in enumerate((('DRUMS', 'drum'), ('303', '303'), ('PAD', 'pad'))):
        on = np.nonzero(np.abs(ref[k][int(12 * SR):]) > 256)[0]           # (mute it while it plays: 1 s after it first sounds from 12 s on)
        s1 = int(12 * SR) + (on[0] if len(on) else 0) + SR
        env = np.convolve(np.abs(ref[k][s1:s1 + 4 * SR]).astype(float), np.ones(256) / 256, 'valid')
        loud = np.nonzero(env > 0.25 * env.max())[0]                     # (and where it is loud, so the ramp block is worth looking at)
        tm = int((s1 + (loud[0] if len(loud) else 0) + 320) * 1000 / SR) / 1000.0; im = int(tm * SR)   # (the drum / 303 / pad buses run a block ahead of the output: the change lands one block before the knob's time)
        run('t', b, f'mb{j + 1}_{b}', base + [(int(tm * 1000), f'enc {K[j]} -127')], tap(f'mb{j + 1}_{b}'))
        got = {q: i32(f'{W}/o/mb{j + 1}_{b}.{q}') for q in ('drum', '303', 'pad')}
        n = min(len(got[k]), len(ref[k]))
        d = np.nonzero(got[k][:n] != ref[k][:n])[0]
        t0 = d[0] - d[0] % 256 if len(d) else n                           # (the audio block, 256 samples, the change starts in)
        after = got[k][t0 + 256:n]
        others = all(np.array_equal(got[q][:t0], ref[q][:t0]) for q in ('drum', '303', 'pad') if q != k)
        chk(len(d) > 0 and t0 >= im - 3 * 256 and np.all(after == 0) and np.abs(ref[k][t0 + 256:n]).max() > 0 and others,
            f'{b} RADIO MIX {nm} 0 (at {tm:.3f} s): its bus is exactly silent from {(t0 + 256) / SR:.3f} s on (one block after the block the change starts in, at {t0 / SR:.3f} s; untouched it plays, peak {np.abs(ref[k][t0 + 256:n]).max()}); the other buses unchanged until then')
        blk = got[k][t0:t0 + 256].astype(float); rb = ref[k][t0:t0 + 256].astype(float)
        ii = np.arange(256); nz = np.abs(rb) >= 64
        lin = 1.0 - ii / 256.0; tol = 0.02 + 1.5 / np.maximum(np.abs(rb), 1)
        ratio = np.where(nz, blk / np.where(rb == 0, 1, rb), 0)
        lo_ok = np.all((ratio >= lin - 1 / 256.0 - tol)[nz])                # (the gain falls along a straight line over the block: no step anywhere)
        hi_ok = np.all((ratio <= (1.0 if k == 'drum' else lin) + tol)[nz])   # (the drums: the soft clip only makes it gentler)
        chk(lo_ok and hi_ok and np.all(np.abs(blk) <= np.abs(rb) + 1) and nz.sum() >= 32,
            f'{b} RADIO MIX {nm} 0: no zipper: the gain glides down a straight line over one block (5.8 ms), never above the untouched bus ({int(nz.sum())} samples looked at, within 2 % of the line)')
    rm(*[f'mb{j}_{b}.{q}' for j in range(4) for q in ('drum', '303', 'pad', 'wav')])
    # all three muted: silence after the tails (the delay / reverb of what was playing)
    run('fz', b, f'mbs_{b}', base + [(12000, f'enc {K[0]} -127'), (12100, f'enc {K[1]} -127'), (12200, f'enc {K[2]} -127')])   # (v2.2.11: the 101 part has no MIX knob of its own; without it)
    x = wav16(f'{W}/o/mbs_{b}.wav'); q = x[int(24 * SR):]
    chk(len(q) > SR and q.max() == q.min() and abs(int(q[0])) <= 32 and np.abs(x[int(9 * SR):int(12 * SR)]).max() > 1000,
        f'{b} RADIO MIX DRUMS, 303 and PAD 0: the output is silent from 24 s on, 12 s after (the effects tails die out): flat at {int(q[0])} (the output\'s DC rest; v2.2.7 stopped rests at 25), no signal at all')
    rm(f'mbs_{b}.wav')
    # ---- D: +6 dB all three, 60 s
    run('t', b, f'md_{b}', R + fx(5000) + [(5500, f'enc {K[0]} 127'), (5600, f'enc {K[1]} 127'), (5700, f'enc {K[2]} 127'), (70000, 'end')], {'TAPDRUM': f'{W}/o/md_{b}.drum'})
    dd = i32(f'{W}/o/md_{b}.drum'); tp = true_peak(wav16(f'{W}/o/md_{b}.wav', 6.0), f'{W}/o/_tpm.raw')
    d7 = np.abs(dd[int(7 * SR):]).max()                                  # (v2.2.8: a boost lowers the ceiling, up to 1500 at +6 dB, glided over about 0.3 s)
    chk(np.abs(dd).max() <= 22301 and d7 <= 20801 and tp <= -1.0, f'{b} RADIO MIX DRUMS, 303, PAD +6 dB for 64 s: drum bus peak {np.abs(dd).max()} (ceiling 22301; boosted from 7 s on {d7}, ceiling 20801), output true peak {tp:.2f} dBTP (limit -1)')
    rm(f'md_{b}.drum', f'md_{b}.wav', '_tpm.raw')
    # ---- E: KICK DRIVE 127 = HEAVY on every song
    run('t', b, f'me_{b}', R + fx(5000) + [(5500, f'enc {K[3]} 127'), (400000, 'end')], {'TAPDRUM': f'{W}/o/me_{b}.drum'})
    run('t', b, f'meh_{b}', R + fx(5000) + [(400000, 'end')], {'TAPDRUM': f'{W}/o/meh_{b}.drum', 'TBR_KFLAV': '3'})
    a, h = i32(f'{W}/o/me_{b}.drum'), i32(f'{W}/o/meh_{b}.drum'); n = min(len(a), len(h)); s0 = int(12 * SR)
    err = np.sqrt(np.mean((a[s0:n] - h[s0:n]).astype(float) ** 2)) / max(1.0, np.sqrt(np.mean(h[s0:n].astype(float) ** 2)))
    tr = len(ev_ms(f'{W}/o/me_{b}.log', 'TRACK ')); kd = [l.split(None, 3)[3].strip() for l in open(f'{W}/o/me_{b}.log') if l[0] == 'E' and l.split(None, 3)[3].startswith('KICK ')]
    chk(tr >= 2 and len(kd) >= 2 and err < 1e-3, f'{b} RADIO MIX KICK DRIVE 127: the drum bus is RADIO\'s HEAVY kick from 12 s to 400 s over {tr} songs (rms difference {err:.2e} of the bus); the AUTO draws go on underneath ({len(kd)}: {", ".join(k.split(None, 2)[2] for k in kd[:4])} ..)')
    rm(f'me_{b}.drum', f'meh_{b}.drum', f'me_{b}.wav', f'meh_{b}.wav')
    # ---- F: saves
    st8 = f'{W}/o/st8_{b}.bin'; rm(f'st8_{b}.bin')
    o = run('b228', b, f'msv_{b}', [(300, f'btn {c["SAVE"]}'), (600, f'btn {c["SAVE"]}'), (2000, 'end')], store=st8)
    chk('blob 2 saved (1800 B)' in o, f'{b} a v2.2.7 save made (ver 8, 1800 B)')
    play = [(300, f'btn {c["PLAY"]}'), (20000, 'end')]
    o1 = run('f', b, f'mf1_{b}', play, store=st8); run('b228', b, f'mf1r_{b}', play, store=st8)
    x, y = wav16(f'{W}/o/mf1_{b}.wav'), wav16(f'{W}/o/mf1r_{b}.wav')
    chk('migrated to ver 9' in o1 and 'load: RADIO MIX 64 64 64 0' in o1 and np.array_equal(x, y), f'{b} a v2.2.7 save loads as ver 9 with RADIO MIX 64 64 64 AUTO and plays as v2.2.7 plays it, sample for sample')
    st9 = f'{W}/o/st9_{b}.bin'; open(st9, 'wb').write(open(st8, 'rb').read())
    ev = R + fx(5000) + [(5500, f'enc {K[0]} -20'), (5600, f'enc {K[1]} 7'), (5700, f'enc {K[2]} -3'), (5800, f'enc {K[3]} 9'),
                         (9000, f'btn {c["SAVE"]}'), (9300, f'btn {c["SAVE"]}'), (12000, f'btn {c["PLAY"]}'), (16000, f'enc {K[0]} -1'), (20000, f'btn {c["PLAY"]}')] + stop(40000) + [(60000, 'end')]
    o2 = run('f', b, f'mf2_{b}', ev, store=st9)
    m = re.search(r'save: RADIO MIX (\d+) (\d+) (\d+) (\d+)', o2); sv = saves(o2)
    on = ev_ms(f'{W}/o/mf2_{b}.log', 'RADIO ON')[0]; hb = ev_ms(f'{W}/o/mf2_{b}.log', 'HAND BACK')[0]
    lv = tuple(int(v) for v in m.groups()) if m else ()
    chk('SAVE: STOP RADIO FIRST' in o2 and not [t for t, n in sv if on <= t <= hb], f'{b} no flash write while RADIO plays (RADIO ON {on} ms .. hand-back {hb} ms; SAVE refused, the transport paused and the levels turned meanwhile); writes: {sv}')
    chk(len(sv) == 1 and sv[0][1] == 1804 and sv[0][0] >= hb + 3000 and lv and lv[3] > 0 and lv[0] < 64 and lv[1] > 64 and lv[2] < 64,
        f'{b} RADIO MIX stored once, after the 2-bar hand-back ({sv[0][0] - hb if sv else -1} ms after it), as ver 9 (1804 B): levels {lv}')
    o3 = run('f', b, f'mf3_{b}', play, store=st9)
    x3 = wav16(f'{W}/o/mf3_{b}.wav')
    chk(lv and f'load: RADIO MIX {lv[0]} {lv[1]} {lv[2]} {lv[3]}' in o3 and np.array_equal(x3, x), f'{b} after a reboot RADIO MIX loads {lv}; the patterns, knobs and settings are the ones stored before (normal play sample for sample the v2.2.7 save\'s)')
    st0 = f'{W}/o/st0_{b}.bin'; rm(f'st0_{b}.bin')
    o4 = run('f', b, f'mf4_{b}', R + fx(5000) + [(5500, f'enc {K[1]} -5')] + stop(15000) + [(40000, f'btn {c["SAVE"]}'), (40300, f'btn {c["SAVE"]}'), (45000, 'end')], store=st0)
    o5 = run('f', b, f'mf5_{b}', [(2000, 'end')], store=st0)
    m4 = re.search(r'load: RADIO MIX (\d+ \d+ \d+ \d+)', o5)
    chk('SAVE TO KEEP THE MIX' in o4 and saves(o4) == [(40300, 1804)] and m4 and m4.group(1).startswith('64 ') and m4.group(1).split()[1] != '64',
        f'{b} no save on the device: the mix is kept until SAVE ("SAVE TO KEEP THE MIX"), SAVE stores it with the rest (ver 9), a reboot loads it ({m4.group(1) if m4 else None})')
    rm(*[f'mf{i}_{b}.wav' for i in range(1, 6)], f'mf1r_{b}.wav', f'msv_{b}.wav')
    # ---- G: the screen and the FX LED (2 frames a second)
    run('f', b, f'mg_{b}', R + fx(8000) + [(9000, f'enc {K[0]} -127')] + fx(14000) + [(17000, 'end')], fps=2)
    L = [l.split() for l in open(f'{W}/o/mg_{b}-log.txt')]
    led = {int(l[0]): (((int(l[2]) << 14) | int(l[3])) >> c['FX']) & 1 for l in L}
    on_ok = all(v == 1 for t, v in led.items() if 8600 <= t <= 13900); off_ok = all(v == 0 for t, v in led.items() if t <= 7900 or t >= 14600)
    fr = sorted(f for f in os.listdir(f'{W}/o') if f.startswith(f'mg_{b}-') and f.endswith('.ppm'))
    def px(f): return open(f'{W}/o/{f}', 'rb').read()[-240 * 240 * 3:]
    def at(t): return [f for f in fr if int(f.split('-')[-1][:5]) * 500 >= t][0]
    mixf, robf = px(at(12000)), px(at(7000))
    grey = np.frombuffer(mixf, np.uint8).reshape(240, 240, 3)[40:120, :, :].mean()
    chk(on_ok and off_ok and mixf != robf and px(at(16000)) != mixf, f'{b} the FX LED is lit only while RADIO MIX is up; the page is drawn in place of the robot and the robot comes back (mean {grey:.0f} in the knob row)')
    for f in fr: os.remove(f'{W}/o/{f}')
sys.exit(0 if ok else 1)
