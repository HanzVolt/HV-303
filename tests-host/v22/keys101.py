#!/usr/bin/env python3
"""v22_checks 22 (v2.2.13, FM-1 only): KEYS 303 / 101. usage: keys101.py WORKDIR REPO.
Binaries in WORKDIR: f_<board> (this tree), t_<board> (this tree, tapped: TAP303 / TAP101), b2212_<board> (5c1b7ec: v2.2.12).
A. OCT+ then OCT- within 0.4 s switches the keys (KEYS: 101 / KEYS: 303); a lone OCT+ moves the octave only after 0.4 s; OCT- 0.45 s after OCT+ is the octave
   (up, then down); the switch is ignored in RADIO. B. RADIO's OCT- then OCT+ is v2.2.12's, sample for sample (start, 30 s, stop).
C. keys on the 101, stopped, 101 ON off: a key sounds the 101 (not the 303) at its pitch; key up = release to silence; legato = PORTA MODE AUTO glide.
D. held key over the running 101 line: before the key the line is untouched; the key's pitch holds while held; the line comes back after.
E. MIDI notes (USB and TRS) follow the switch. F. LEVEL 0 = the keys' 101 silent. G. the switch opens the 101 pages: K1-K4 + SELECT reach all 34 settings
   (saved, blob 3); back on the 303: the page it came from (K1 = the 303's CUTOFF, not the 101). H. boot: always the 303 (the switch is not saved).
I. keys on the 303: v2.2.12 sample for sample (live keys, MIDI, PLAY, transpose, knobs, a save); SMK-37 Elite: the same script, OCT+ OCT- included."""
import sys, os, subprocess, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ebu import wav16
W, REPO = sys.argv[1], sys.argv[2]
ok = True; SR = 44100
def chk(c, msg):
    global ok
    print(('PASS ' if c else 'FAIL ') + msg); ok = ok and bool(c)
os.makedirs(f'{W}/o', exist_ok=True)
OD, OU, SEL, PLAY, SAVE, HOME = 0, 1, 3, 12, 9, 8
ENC_SEL, K = 0, [2, 3, 4, 5]
C4 = 1 << 7; G4 = 1 << 14
def run(binp, tag, ev, store='', taps=False, b='fm1'):
    sc = f'{W}/o/{tag}.txt'; open(sc, 'w').write('\n'.join(f'{t} {e}' for t, e in sorted(ev, key=lambda x: x[0])) + '\n')
    e = dict(os.environ, HOST_STORE=store)
    if taps:
        for k in ('TAP303', 'TAP101'): e[k] = f'{W}/o/{tag}.{k}'
    return subprocess.run([f'{W}/{binp}_{b}', f'{W}/o/{tag}', sc], env=e, capture_output=True, text=True, check=True).stdout
def i32(p): return np.fromfile(p, dtype='<i4').astype(np.int64)
def tap(tag, q): return i32(f'{W}/o/{tag}.{q}') if os.path.exists(f'{W}/o/{tag}.{q}') else np.zeros(1, np.int64)   # (a tap never written = never ran = silent)
def ui(out): return [l[4:] for l in out.splitlines() if l.startswith('ui: ')]
def f0(x):   # autocorrelation pitch of a window (Hz)
    x = x.astype(float) - x.mean()
    if not np.any(x): return 0.0
    n = len(x); a = np.fft.irfft(np.abs(np.fft.rfft(x, 2 * n)) ** 2)[:n]
    lo, hi = int(SR / 1000), int(SR / 50)
    l = lo + int(np.argmax(a[lo:hi])); return SR / l
def rms(x): return float(np.sqrt(np.mean(x.astype(float) ** 2))) if len(x) else 0.0
S = lambda t: int(t * SR / 1000)
TOG = lambda t: [(t, f'btn {OU}'), (t + 200, f'btn {OD}')]
# ---- A
o = ui(run('f', 'ka1', TOG(1000) + [(2000, 'end')]))
chk('KEYS: 101' in o and not any(m.startswith('KEYS: UP') or m.startswith('KEYS: MID') or m.startswith('KEYS: DOWN') for m in o), f'A OCT+ then OCT- (0.2 s): {o}')
o = ui(run('f', 'ka2', TOG(1000) + TOG(3000) + [(4000, 'end')]))
chk(o.count('KEYS: 101') == 1 and o.count('KEYS: 303') == 1 and o.index('KEYS: 101') < o.index('KEYS: 303'), f'A twice: back to the 303: {o}')
o1 = ui(run('f', 'ka3', [(1000, f'btn {OU}'), (1350, 'end')])); o2 = ui(run('f', 'ka4', [(1000, f'btn {OU}'), (1500, 'end')]))
chk(o1 == [] and o2 == ['KEYS: UP'], f'A lone OCT+: nothing at 0.35 s {o1}, KEYS: UP after 0.4 s {o2}')
o = ui(run('f', 'ka5', [(1000, f'btn {OU}'), (1450, f'btn {OD}'), (2000, 'end')]))
chk(o == ['KEYS: UP', 'KEYS: MID'], f'A OCT- 0.45 s after OCT+: the octave up then down, no switch: {o}')
RADIO = [(300, f'btn {PLAY}'), (2700, f'btn {OD}'), (2900, f'btn {OU}')]
o = ui(run('f', 'ka6', RADIO + TOG(8000) + [(10000, 'end')]))
chk('KEYS: 101' not in o, f'A in RADIO OCT+ then OCT- does not switch')
# ---- B
ev = RADIO + [(30000, f'btn {OD}'), (30200, f'btn {OU}'), (36000, 'end')]
run('fq', 'kb1', ev); run('b2212', 'kb2', ev)   # (v2.2.14: fq_ = without the 101 tiers (= v2.2.13, v22/tier101.py B): this checks the OCT combo, not RADIO's 101)
x, y = wav16(f'{W}/o/kb1.wav'), wav16(f'{W}/o/kb2.wav')
chk(len(x) == len(y) and np.array_equal(x, y) and np.abs(x).max() > 1000, f'B RADIO by OCT- then OCT+ (start, 30 s, stop): v2.2.12 sample for sample')
# ---- C
run('t', 'kc', TOG(500) + [(1000 + 40 * j, f'enc {ENC_SEL} 1') for j in range(5)] + [(1400, f'enc {K[2]} 127'), (2000, f'keys {C4}'), (3000, f'keys {C4 | G4}'), (4000, f'keys {G4}'), (5000, 'keys 0'), (8000, 'end')], taps=True)
a, p = tap('kc', 'TAP101'), tap('kc', 'TAP303')
chk(np.all(a[:S(1990)] == 0) and rms(a[S(2100):S(2900)]) > 200 and np.abs(p).max() == 0, f'C key on the 101 (101 ON off, stopped): the 101 sounds (rms {rms(a[S(2100):S(2900)]):.0f}), the 303 is silent')
fa, fg, fm = f0(a[S(2400):S(2900)]), f0(a[S(3600):S(3990)]), f0(a[S(3010):S(3060)])
chk(abs(fa / 65.41 - 1) < 0.03 and abs(fg / 98.0 - 1) < 0.03, f'C pitch: middle C = C3 at 8 FT (the default SUB -1 OCT makes the period C2: {fa:.1f} Hz), G = {fg:.1f} Hz')
chk(fa * 1.01 < fm < fg * 0.99, f'C legato (PORTA MODE AUTO, PORTA 40): it glides, {fm:.1f} Hz 10-60 ms after the second key')
fq = f0(a[S(4010):S(4200)]); chk(rms(a[S(4010):S(4200)]) > 20 and abs(fq / 98.0 - 1) < 0.03, f'C first key up, G held: G stays ({fq:.1f} Hz)')
chk(np.all(a[S(7500):] == 0), f'C key up: the release ends in silence (SUSTAIN 127 for this run)')
# ---- D (101 ON by SEL on 101 PLAY, PLAY; a key held 5-7 s)
base = TOG(500) + [(1000, f'btn {SEL}'), (1500, f'btn {PLAY}')]
run('t', 'kd0', base + [(12000, 'end')], taps=True); run('t', 'kd1', base + [(5000, f'keys {C4}'), (7000, 'keys 0'), (12000, 'end')], taps=True)
d0, d1 = tap('kd0', 'TAP101'), tap('kd1', 'TAP101')
chk(rms(d0[S(2000):S(4900)]) > 200 and np.array_equal(d0[:S(4990)], d1[:S(4990)]), 'D the line plays; before the key it is untouched')
fr = [f0(d1[S(t):S(t + 200)]) for t in (5050, 5250, 5450)]
chk(all(abs(f / 65.41 - 1) < 0.03 for f in fr), f'D held key over the running line: the key\'s C3 holds ({", ".join(f"{f:.0f}" for f in fr)} Hz)')
chk(rms(d1[S(6300):S(6990)]) < 0.05 * rms(d0[S(6300):S(6990)]), f'D while the key is held the line rests (its decayed key, sustain 0: rms {rms(d1[S(6300):S(6990)]):.0f} vs the line {rms(d0[S(6300):S(6990)]):.0f})')
r0, r1 = rms(d0[S(8000):S(11500)]), rms(d1[S(8000):S(11500)])
chk(r1 > 200 and 0.5 < r1 / r0 < 2, f'D the line comes back after the key (rms {r1:.0f} vs {r0:.0f} without the key)')
p1 = tap('kd1', 'TAP303'); p0 = tap('kd0', 'TAP303')
chk(np.array_equal(p0, p1), 'D the 303 is not touched by the 101 key')
# ---- E
for kind in ('midi', 'trs'):
    run('t', f'ke1{kind}', TOG(500) + [(2000, f'{kind} 0x90 60 100'), (3000, f'{kind} 0x80 60 0'), (6000, 'end')], taps=True)
    run('t', f'ke2{kind}', [(2000, f'{kind} 0x90 60 100'), (3000, f'{kind} 0x80 60 0'), (6000, 'end')], taps=True)
    a1, p1 = tap(f'ke1{kind}', 'TAP101'), tap(f'ke1{kind}', 'TAP303'); a2, p2 = tap(f'ke2{kind}', 'TAP101'), tap(f'ke2{kind}', 'TAP303')
    chk(rms(a1[S(2100):S(2900)]) > 200 and np.abs(p1).max() == 0 and abs(f0(a1[S(2400):S(2900)]) / 130.81 - 1) < 0.03 and np.all(a1[S(5500):] == 0),
        f'E {kind} note 60 on the 101 (period C3 with the sub: {f0(a1[S(2400):S(2900)]):.1f} Hz), note off ends it, the 303 silent')
    chk(np.abs(a2).max() == 0 and rms(p2[S(2100):S(2900)]) > 200, f'E {kind} keys on the 303: the note plays the 303, the 101 silent')
# ---- F (page 1 K2 = LEVEL to 0)
run('t', 'kf', TOG(500) + [(800, f'enc {K[1]} -127'), (2000, f'keys {C4}'), (3000, 'keys 0'), (5000, 'end')], taps=True)
chk(np.abs(tap('kf', 'TAP101')).max() == 0, 'F LEVEL 0: the keys\' 101 is silent')
# ---- G
st = f'{W}/o/kg.bin'
if os.path.exists(st): os.remove(st)
LO = [0, 0, 0, 0, 0, 0, 0, 1, 10, 0] + [0] * 24; HI = [1, 127, 3, 3, 100, 100, 2, 3, 100, 1, 127, 127, 127, 127, 127, 2, 2, 127, 127, 127, 127, 127, 127, 127, 127, 127, 2, 1, 127, 3, 127, 127, 127, 2]
DEF = [0, 48, 0, 1, 75, 20, 1, 2, 60, 0, 0, 110, 90, 0, 30, 0, 0, 64, 52, 45, 70, 127, 0, 30, 0, 20, 1, 0, 60, 0, 0, 0, 40, 2]
PAGES = [[0, 1, 2, 3], [4, 5, 6, 7], [10, 11, 12, 13], [14, 15, 16, 17], [18, 19, 20, 21], [22, 23, 24, 25], [26, 27, 28, 29], [30, 31, 32, 33], [8, 9]]
ev = TOG(500); t = 1000; want = list(DEF)
for pg in PAGES:
    for j, i in enumerate(pg):
        d = 1 if DEF[i] < HI[i] else -1; want[i] = DEF[i] + d; ev.append((t, f'enc {K[j]} {d}')); t += 100
    ev.append((t, f'enc {ENC_SEL} 1')); t += 100
ev += TOG(t + 200) + [(t + 1000, f'enc {K[0]} 10'), (t + 1500, f'btn {SAVE}'), (t + 1800, f'btn {SAVE}'), (t + 3000, 'end')]
run('f', 'kg', ev, store=st)
blob = open(st, 'rb').read(); i = blob.find(bytes([0x01, 0x31, 0x30, 0x31]))
got = list(blob[i + 4:i + 4 + 34]) if i >= 0 else []
want[0] = 1 if DEF[0] < HI[0] else 0   # (101 ON stays as set by its page: the switch does not touch it)
chk(got == want, f'G K1-K4 + SELECT over the nine 101 pages edit all 34 settings (saved in blob 3); K1 back on the 303 does not touch the 101' + ('' if got == want else f' got {got} want {want}'))
run('t', 'kg2', TOG(500) + TOG(1500) + [(2500, f'enc {K[0]} -60'), (3000, f'keys {C4}'), (4000, 'keys 0'), (6000, 'end')], taps=True)
run('t', 'kg3', TOG(500) + TOG(1500) + [(3000, f'keys {C4}'), (4000, 'keys 0'), (6000, 'end')], taps=True)
chk(not np.array_equal(tap('kg2', 'TAP303'), tap('kg3', 'TAP303')) and np.abs(tap('kg2', 'TAP101')).max() == 0, 'G back on the 303: its panel page again (K1 turns the 303\'s CUTOFF), the keys play the 303')
# ---- H
run('t', 'kh', [(1000, f'keys {C4}'), (2000, 'keys 0'), (3000, 'end')], store=st, taps=True)
chk(np.abs(tap('kh', 'TAP101')).max() == 0 and rms(tap('kh', 'TAP303')[S(1100):S(1900)]) > 200, 'H boot after a save made with the keys on the 101: the keys play the 303')
# ---- I
for b in ('fm1', 'smk37'):
    c = dict(PLAY=12, SAVE=9, HOME=8, OD=0, OU=1, K=K) if b == 'fm1' else dict(PLAY=16, SAVE=11, HOME=12, OD=4, OU=5, K=[4, 5, 6, 7])
    ev = [(500, f'keys {C4}'), (800, f'keys {C4 | G4}'), (1200, 'keys 0'), (1500, 'midi 0x90 50 110'), (1900, 'midi 0x80 50 0'), (2200, 'trs 0x90 55 60'), (2500, 'trs 0x80 55 0'),
          (3000, f'enc {c["K"][0]} -30'), (3200, f'enc {c["K"][1]} 20'), (3500, f'btn {c["PLAY"]}'), (6000, f'keys {G4}'), (6300, 'keys 0'), (9000, f'btn {c["OD"]}'), (9600, f'btn {c["OD"]}'),
          (12000, f'btn {c["PLAY"]}'), (12500, f'btn {c["HOME"]}'), (13000, f'btn {c["SAVE"]}'), (13300, f'btn {c["SAVE"]}'), (16000, 'end')]
    if b == 'smk37': ev += [(14000, f'btn {c["OU"]}'), (14200, f'btn {c["OD"]}'), (15000, f'keys {C4}'), (15500, 'keys 0')]   # (SMK: OCT+ then OCT- stays its octave keys, as v2.2.12)
    for q in ('ki1', 'ki2'):
        if os.path.exists(f'{W}/o/{q}{b}.bin'): os.remove(f'{W}/o/{q}{b}.bin')
    o1 = run('f', f'ki1{b}', ev, store=f'{W}/o/ki1{b}.bin', b=b); run('b2212', f'ki2{b}', ev, store=f'{W}/o/ki2{b}.bin', b=b)
    x, y = wav16(f'{W}/o/ki1{b}.wav'), wav16(f'{W}/o/ki2{b}.wav')
    same_store = os.path.exists(f'{W}/o/ki1{b}.bin') and open(f'{W}/o/ki1{b}.bin', 'rb').read() == open(f'{W}/o/ki2{b}.bin', 'rb').read()
    chk(len(x) == len(y) and np.array_equal(x, y) and np.abs(x).max() > 1000 and same_store and 'KEYS: 101' not in ui(o1), f'I {b} keys on the 303 (live keys, MIDI, TRS, knobs, PLAY, transpose, OCT, save): v2.2.12 sample for sample, the save byte for byte')
print('keys101: ALL PASS' if ok else 'keys101: FAIL')
sys.exit(0 if ok else 1)
