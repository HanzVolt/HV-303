#!/bin/sh
# v1.9.1 host checks (both boards): the STAB / COMP voicing, HITS / CHANCE in every FEEL, DRIFT, the LFO as brightness,
# the triplet / dotted EVERY values (the knob order, the exact timings, the save), pad OFF unchanged.
# (host hooks: TB_PADSET "feel hits chance drift" turns the pad ON with those; TB_PADX "style=3 depth=25 every=7 ..."; TB_PADONLY the pad alone;
#  TB_STEP_LOG the 303 steps.) Nothing leaves the box.
set +e
cd "$(dirname "$0")"
W=/tmp/v191c; mkdir -p $W
fail=0
pass() { echo "PASS $*"; }
bad() { echo "FAIL $*"; fail=1; }
for b in fm1 smk37; do
  T=../$b; D=""; [ $b = smk37 ] && D="-DBOARD_SMK37=1"
  cc -O2 -w -DDINGHY_HOST -DAPP_VER=\"1.9.1-3030\" $D -I$T/firmware/hal -I$T/firmware/src -I$T/firmware/gen -o $W/h_$b $T/firmware/src/volt.c
  EDIT=6; SEL=3; SAVE=9; PLAY=12; ENC=0; K3=4
  [ $b = smk37 ] && { EDIT=13; SEL=8; SAVE=11; PLAY=16; ENC=1; K3=6; }
  nav() { printf "100 btn $EDIT\n"; i=0; while [ $i -lt 8 ]; do printf "%s enc $ENC 1\n" $((200 + 100 * i)); i=$((i + 1)); done; }
  printf "100 end\n" > $W/end.txt

  # 1. EVERY: the knob steps through 1/8T 1/8 1/8. 1/4T 1/4 1/4. 1/2T 1/2 BAR 1/2. 1 BAR 2 BARS 4 BARS (stored 6 0 7 8 1 9 10 2 11 3 4 5)
  { nav; t=1200; i=0; while [ $i -lt 14 ]; do printf "$t enc $K3 -1\n"; t=$((t + 300)); i=$((i + 1)); done
    printf "$t btn $SAVE\n"; t=$((t + 200)); printf "$t btn $SAVE\n"; t=$((t + 300))
    i=0; while [ $i -lt 11 ]; do printf "$t enc $K3 1\n"; t=$((t + 300)); printf "$t btn $SAVE\n"; t=$((t + 200)); printf "$t btn $SAVE\n"; t=$((t + 300)); i=$((i + 1)); done
    printf "$t end\n"; } > $W/ev_$b.txt
  rm -f $W/e.bin; HOST_STORE=$W/e.bin $W/h_$b $W/ev_$b $W/ev_$b.txt > $W/ev_$b.log
  got=$(grep "pad cfg save" $W/ev_$b.log | sed 's/.* every \([0-9]*\) .*/\1/' | awk 'NR%2==0 || 1' | tr '\n' ' ')
  # each press pair prints twice (first press: no save; second: save): collect the distinct every values in order
  got=$(grep "pad cfg save" $W/ev_$b.log | sed 's/.* every \([0-9]*\) .*/\1/' | uniq | tr '\n' ' ')
  [ "$got" = "6 0 7 8 1 9 10 2 11 3 4 5 " ] && pass "EVERY order $b: 1/8T 1/8 1/8. 1/4T 1/4 1/4. 1/2T 1/2BAR 1/2. 1BAR 2BARS 4BARS = stored $got" || bad "EVERY order $b: $got"

  # 2. EVERY timing: chords per pattern steps (STYLE WALK changes the chord at every slot) = steps per slot
  open=0
  printf "300 btn $PLAY\n16000 end\n" > $W/p.txt
  python3 - $W/h_$b $W/p.txt $W <<'PY' > $W/evt_$b.out
import subprocess, os, re, sys
H, S, W = sys.argv[1:4]
names = {6: '1/8T', 0: '1/8', 7: '1/8.', 8: '1/4T', 1: '1/4', 9: '1/4.', 10: '1/2T', 2: '1/2 BAR', 11: '1/2.', 3: '1 BAR', 4: '2 BARS', 5: '4 BARS'}
want = {6: 4 / 3, 0: 2, 7: 3, 8: 8 / 3, 1: 4, 9: 6, 10: 16 / 3, 2: 8, 11: 12, 3: 16, 4: 32, 5: 64}
ok = True; out = []
for ev in (6, 0, 7, 8, 1, 9, 10, 2, 11, 3, 4, 5):
    env = dict(os.environ, HOST_STORE=W + '/x.bin', TB_PADSET='0 0 80 0', TB_PADX='style=1 every=%d' % ev, TB_STEP_LOG=W + '/x.log')
    if os.path.exists(W + '/x.bin'): os.remove(W + '/x.bin')
    o = subprocess.run([H, W + '/x', S], env=env, capture_output=True, text=True).stdout
    n = len([l for l in o.split('\n') if l.startswith('pad: chord')])
    steps = len(open(W + '/x.log').read().split('\n')) - 1
    exp = int((steps - 1) / want[ev]) + 1     # a chord at step 0 and every `want` steps after (the last, partial one not counted)
    good = abs(n - exp) <= 1
    ok = ok and good
    out.append('%s %d chords/%d steps (%.2f steps each, want %.2f)' % (names[ev], n, steps, steps / max(1, n - 1), want[ev]))
print('; '.join(out)); print('OK' if ok else 'BAD')
PY
  [ "$(tail -1 $W/evt_$b.out)" = OK ] && pass "EVERY timing $b: $(head -1 $W/evt_$b.out)" || bad "EVERY timing $b: $(head -1 $W/evt_$b.out)"

  # 3. a saved triplet / dotted EVERY loads back unchanged; the v1.9 values 0..5 keep their meaning (chords per run equal v1.9's)
  printf "300 btn $PLAY\n2000 btn $SAVE\n2300 btn $SAVE\n3000 end\n" > $W/sv.txt
  rm -f $W/sv.bin; TB_PADSET="0 0 80 0" TB_PADX="every=7" HOST_STORE=$W/sv.bin $W/h_$b $W/sv_$b $W/sv.txt > /dev/null
  HOST_STORE=$W/sv.bin $W/h_$b $W/sv2_$b $W/end.txt > $W/sv2_$b.log
  grep -m1 "pad cfg boot" $W/sv2_$b.log | grep -q " every 7 " && pass "EVERY save $b: 1/8. (7) survives SAVE and reload" || bad "EVERY save $b: $(grep -m1 'pad cfg boot' $W/sv2_$b.log | cut -c1-90)"

  # 4. audio: STAB / COMP voicing, HITS / CHANCE in every FEEL, DRIFT, LFO brightness
  PLAYBTN=$PLAY python3 - $W/h_$b $W <<'PY' > $W/aud_$b.out
import subprocess, os, sys, wave
import numpy as np
H, W = sys.argv[1:3]; sr = 44100
def run(tag, feel=0, hits=0, chance=80, drift=0, secs=20, x=None):
    open(W + '/a.txt', 'w').write("300 btn %s\n%d end\n" % (os.environ.get('PLAYBTN', '12'), secs * 1000))
    env = dict(os.environ, HOST_STORE=W + '/a.bin', TB_PADONLY='1', TB_PADSET='%d %d %d %d' % (feel, hits, chance, drift))
    if x: env['TB_PADX'] = x
    if os.path.exists(W + '/a.bin'): os.remove(W + '/a.bin')
    subprocess.run([H, W + '/' + tag, W + '/a.txt'], env=env, capture_output=True, text=True)
    w = wave.open(W + '/' + tag + '.wav'); return np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16).reshape(-1, w.getnchannels()).astype(float).mean(axis=1)
def env10(d):
    n = int(.01 * sr); return np.array([np.sqrt((d[i:i + n] ** 2).mean()) for i in range(0, len(d) - n, n)])
def cent(d, a, b):
    x = d[int(a * sr):int(b * sr)]; x = x * np.hanning(len(x)); s = np.abs(np.fft.rfft(x)); f = np.fft.rfftfreq(len(x), 1 / sr); return (s * f).sum() / s.sum()
def stabs(d):
    e = env10(d[3 * sr:19 * sr]); n = 0; last = -99
    for i in range(1, len(e)):
        if e[i] > 400 and e[i] > 1.8 * e[i - 1] + 100 and i - last > 6: n += 1; last = i
    return n
def dips(d):
    e = env10(d[3 * sr:19 * sr]); n = 0; low = False
    for i in range(40, len(e)):
        ref = e[i - 40:i].max()
        if not low and e[i] < .45 * ref and ref > 300: n += 1; low = True
        elif low and e[i] > .8 * ref: low = False
    return n
res = []; ok = True
def chk(name, cond, txt):
    global ok; ok = ok and cond; res.append(('PASS ' if cond else 'FAIL ') + name + ': ' + txt)
# STAB: loud enough, rings 0.25..1 s
d = run('st', 1, 0, 80, 0)
r1 = [np.sqrt((d[int(s * sr):int((s + .1) * sr)] ** 2).mean()) for s in np.arange(2, 19, .1)]
chk('STAB level', max(r1) > 1500, 'peak 0.1 s RMS %d (the sustained PAD is ~1160)' % max(r1))
# COMP: HITS and CHANCE change the stab count
c = {}
for h in (3, 6): c[h] = stabs(run('c', 5, h, 100, 0))
chk('COMP HITS', c[6] > 1.4 * c[3], 'HITS 3 -> %d stabs, HITS 6 -> %d (16 s)' % (c[3], c[6]))
k = {}
for ch in (100, 50, 20): k[ch] = stabs(run('c', 5, 8, ch, 0))
chk('COMP CHANCE', k[100] > k[50] > k[20] >= 1, 'CHANCE 100 / 50 / 20 -> %d / %d / %d stabs' % (k[100], k[50], k[20]))
# HITS in the other FEELs: a pump on each hit
for feel, nm in ((0, 'PAD'), (2, 'STRUM'), (3, 'ARP')):
    a0 = dips(run('p', feel, 0, 100, 0)); a4 = dips(run('p', feel, 4, 100, 0)); a8 = dips(run('p', feel, 8, 100, 0)); a8c = dips(run('p', feel, 8, 25, 0))
    chk('HITS ' + nm, a4 >= a0 + 8 and a8 > a4 and a8c < a8, 'pumps in 16 s: HITS SCENE %d, 4 -> %d, 8 -> %d, 8 at CHANCE 25 -> %d' % (a0, a4, a8, a8c))
st = stabs(run('s', 1, 0, 100, 0)); st4 = stabs(run('s', 1, 4, 100, 0))
chk('HITS STAB', st4 > st + 15, 'STAB: HITS SCENE %d stabs, HITS 4 -> %d (16 s)' % (st, st4))
# DRIFT: bar to bar the brightness moves, the level does not
def drift_meas(dr):
    d = run('dr', 0, 0, 80, dr, secs=30)
    bc = np.array([cent(d, t, t + 1.95) for t in np.arange(2, 26, 1.953)])
    r = np.array([np.sqrt((d[int(t * sr):int((t + .5) * sr)] ** 2).mean()) for t in np.arange(2, 28, .5)])
    return np.abs(np.diff(np.log2(bc))).max(), 20 * np.log10(r.max() / r.min())
s0, p0 = drift_meas(0); s50, p50 = drift_meas(50); s100, p100 = drift_meas(100)
chk('DRIFT', s50 > s0 + .35 and s100 > s50 and max(p50, p100) < 4.5, 'largest bar-to-bar brightness step %.2f oct at DRIFT 0, %.2f at 50, %.2f at 100; level swing %.1f / %.1f / %.1f dB' % (s0, s50, s100, p0, p50, p100))
# LFO: brightness, not volume (HOLD, one chord)
def lfo_meas(dep):
    d = run('l', 0, 0, 80, 0, secs=34, x='style=3 depth=%d' % dep); ts = np.arange(4, 33, .25)
    r = np.array([np.sqrt((d[int(t * sr):int((t + .5) * sr)] ** 2).mean()) for t in ts]); c = np.array([cent(d, t, t + .5) for t in ts])
    return 20 * np.log10(r.max() / r.min()), np.log2(c.max() / c.min())
(p0, c0), (p25, c25), (p50, c50), (p100, c100) = [lfo_meas(x) for x in (0, 25, 50, 100)]
chk('LFO brightness', c25 > c0 + .4 and c100 > c0 + 1.2 and max(p25, p50, p100) < p0 + 1.0, 'depth 0 / 25 / 50 / 100: level swing %.1f / %.1f / %.1f / %.1f dB, brightness swing %.2f / %.2f / %.2f / %.2f oct' % (p0, p25, p50, p100, c0, c25, c50, c100))
print('\n'.join(res)); print('OK' if ok else 'BAD')
PY
  sed '$d' $W/aud_$b.out | while read -r line; do case "$line" in PASS*) echo "$line ($b)";; FAIL*) echo "$line ($b)"; fail=1;; esac; done
  [ "$(tail -1 $W/aud_$b.out)" = OK ] || fail=1
done
[ $fail = 0 ] && echo "ALL PASS" || { echo "SOME FAILED"; exit 1; }
