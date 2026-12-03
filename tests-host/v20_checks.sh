#!/bin/sh
# v2.0 FX + 303 EQ host checks (both boards, each its own build).
#  1. a fresh unit: DELAY 1/8. FEEDBACK 50 MIX 0 TONE 70, REVERB SIZE 48 DECAY 56 SENDS 0, EQ flat (ON) = everything off
#  2. FX off = v1.9.1, bit for bit: the same scripts rendered by a v1.9.1 host build (the `pad` branch = release v1.9.1)
#     give the same WAV SHA-256 (demo, drums, pad pages; also EQ bands moved with EQ OFF, and DELAY/REVERB settings moved with MIX/SENDS 0)
#  3. a v1.9.1 save (ver 6, made by the v1.9.1 build) loads: migrated, FX at defaults, the pad ON (v2.1: mapped to GHOST, checked in v21_checks.sh;
#     v2.0 checked that the demo from it = v1.9.1, which no longer holds with the pad ON since SCENES is gone)
#  4. a v1.8 save (ver 5) loads with the FX at defaults
#  5. ver 7 (v2.1: ver 8) round trip: DELAY / REVERB / EQ 1-3 knobs, SAVE x2, reload -> the same 20 FX bytes; load -> save again unchanged
#  6. in the app: DELAY MIX -> PLAY then STOP: the sound ends 1/8. (3 sixteenths) later, one repeat at FEEDBACK 0; REVERB 303 SEND -> a wet
#     signal while playing; EQ 125 Hz +12 dB -> more 125 Hz, the 2-4 kHz band about unchanged
#  7. page titles fit (TB_TITLE_CHECK), every FX / EQ label and value fits (TB_FIT_CHECK, LARGE)
# (host hook: TB_FX="time fb mix tone size decay s303 spad eq0..eq9 eq_on", any prefix.) Nothing leaves the box.
set +e
cd "$(dirname "$0")"
W=/tmp/v20c; mkdir -p $W
REF=${V191_SRC:-/tmp/v191src}       # a checkout of the v1.9.1 source (git worktree add /tmp/v191src pad)
fail=0
sha() { sha256sum "$1" | cut -d' ' -f1; }
pass() { echo "PASS $*"; }
bad() { echo "FAIL $*"; fail=1; }
fxline() { grep -m1 "fx cfg $2" "$1" | sed 's/fx cfg [a-z]*: //'; }
padline() { grep -m1 "pad cfg $2" "$1" | sed 's/pad cfg [a-z]*: //'; }
DEF="3 50 0 70 48 56 0 0 12 12 12 12 12 12 12 12 12 12 1 0"
[ -f $REF/common/tb303_app.c ] || { echo "FAIL no v1.9.1 source at $REF"; exit 1; }
for b in fm1 smk37; do
  T=../$b; D=""; [ $b = smk37 ] && D="-DBOARD_SMK37=1"
  cc -O2 -w -DDINGHY_HOST -DTB_LEGACY_ACC_DRAIN=1 -DAPP_VER=\"2.0-3030\" $D -I$T/firmware/hal -I$T/firmware/src -I$T/firmware/gen -o $W/h_$b $T/firmware/src/volt.c
  R=$REF/$b; cc -O2 -w -DDINGHY_HOST -DAPP_VER=\"1.9.1-3030\" $D -I$R/firmware/hal -I$R/firmware/src -I$R/firmware/gen -o $W/r_$b $R/firmware/src/volt.c
  H=$W/h_$b; O=$W/r_$b
  FX=2; EDIT=6; SEL=3; SAVE=9; PLAY=12; ENC=0; K1=2; K2=3; K3=4; K4=5
  [ $b = smk37 ] && { FX=14; EDIT=13; SEL=8; SAVE=11; PLAY=16; ENC=1; K1=4; K2=5; K3=6; K4=7; }
  DEMO=fm1_demo.txt; [ $b = smk37 ] && DEMO=smk_demo.txt
  printf "100 end\n" > $W/end.txt

  # 1.
  rm -f $W/f.bin; HOST_STORE=$W/f.bin $H $W/f_$b $W/end.txt > $W/f_$b.log
  [ "$(fxline $W/f_$b.log boot)" = "$DEF" ] && pass "fresh $b: DELAY 1/8. FB 50 MIX 0 TONE 70, REVERB SIZE 48 DECAY 56 SENDS 0, EQ flat ON ($DEF)" || bad "fresh $b: $(fxline $W/f_$b.log boot)"

  # 2.
  for s in $DEMO drums_$b.txt pad_pages_$b.txt; do     # (v2.1: pad_gen1 plays the pad, which is GHOST now: v21_checks.sh)
    rm -f $W/a.bin $W/b.bin
    HOST_STORE=$W/a.bin $H $W/n_$b $s > /dev/null; HOST_STORE=$W/b.bin $O $W/o_$b $s > /dev/null
    g=$(sha $W/n_$b.wav); r=$(sha $W/o_$b.wav)
    [ "$g" = "$r" ] && pass "FX off $b ($s): v2.0 = v1.9.1 build ($g)" || bad "FX off $b ($s): v2.0 $g v1.9.1 $r"
  done
  rm -f $W/a.bin $W/b.bin
  HOST_STORE=$W/a.bin TB_FX="6 127 0 0 127 127 0 0 24 0 24 0 24 0 24 0 24 0 0" $H $W/n_$b $DEMO > $W/n_$b.log; HOST_STORE=$W/b.bin $O $W/o_$b $DEMO > /dev/null
  g=$(sha $W/n_$b.wav); r=$(sha $W/o_$b.wav)
  [ "$g" = "$r" ] && grep -q "fx cfg env: 6 127 0 0 127 127 0 0 24 0" $W/n_$b.log && pass "FX off $b: delay/reverb settings moved with MIX 0 / SENDS 0 and EQ bands at +-12 with EQ OFF: still = v1.9.1 ($g)" || bad "FX off (moved, off) $b: $g vs $r"

  # 3.
  if [ ! -f fixtures/v191-store-$b.bin.gz ]; then        # made once by the v1.9.1 build: PAD ON, HARMONY / PLAY / SOUND moved, a new seed, SAVE x2
    { printf "100 btn $EDIT\n"; i=0; while [ $i -lt 8 ]; do printf "%s enc $ENC 1\n" $((200 + 100 * i)); i=$((i + 1)); done
      printf "1100 btn $SEL\n1200 enc $K1 -6\n1300 enc $K2 1\n1400 enc $K3 -2\n1500 enc $K4 2\n"
      printf "1600 enc $ENC 1\n1700 enc $K1 3\n1800 enc $K2 6\n1900 enc $K3 -17\n2000 enc $K4 23\n"
      printf "2100 enc $ENC 1\n2200 enc $K1 11\n2300 enc $K2 -7\n2400 enc $K3 5\n2500 enc $K4 1\n"
      printf "3000 btn $SAVE\n3200 btn $SAVE\n3600 end\n"; } > $W/mk191_$b.txt
    rm -f $W/mk.bin; HOST_STORE=$W/mk.bin $O $W/mk_$b $W/mk191_$b.txt > $W/mk_$b.log
    grep -q "save: ver 6" $W/mk_$b.log && gzip -9n -c $W/mk.bin > fixtures/v191-store-$b.bin.gz && echo "(made fixtures/v191-store-$b.bin.gz with the v1.9.1 build)"
  fi
  gunzip -c fixtures/v191-store-$b.bin.gz > $W/s191.bin; cp $W/s191.bin $W/s191r.bin
  HOST_STORE=$W/s191.bin $H $W/m_$b $DEMO > $W/m_$b.log; HOST_STORE=$W/s191r.bin $O $W/mr_$b $DEMO > $W/mr_$b.log
  p1=$(padline $W/m_$b.log boot); p2=$(padline $W/mr_$b.log boot); g=$(sha $W/m_$b.wav); r=$(sha $W/mr_$b.wav)
  if grep -q "v1.9 record (ver 6" $W/m_$b.log && [ "$(fxline $W/m_$b.log boot)" = "$DEF" ] && [ -n "$p1" ] && echo "$p1" | grep -q "^on 1" && ! echo "$p1" | grep -q "level 0 "; then
    pass "v1.9.1 save $b: ver 6 migrated, FX at defaults, pad ON kept and mapped to GHOST ($(echo "$p1" | cut -c1-60)...; v2.1: the mapping itself in v21_checks.sh)"
  else bad "v1.9.1 save $b: fx [$(fxline $W/m_$b.log boot)] pad [$p1] vs [$p2] wav $g vs $r"; fi

  # 4.
  gunzip -c fixtures/v18-store-$b.bin.gz > $W/o18.bin
  HOST_STORE=$W/o18.bin $H $W/m18_$b $W/end.txt > $W/m18_$b.log
  grep -q "v1.8 record (ver 5" $W/m18_$b.log && [ "$(fxline $W/m18_$b.log boot)" = "$DEF" ] && pass "v1.8 save $b: FX at defaults" || bad "v1.8 save $b: $(fxline $W/m18_$b.log boot)"

  # 5. FX: DEVILFISH 1/3 -> SELECT x3 DELAY (K1-K4), REVERB, EQ 1/3, 2/3, 3/3 (K3 = EQ ON/OFF stays ON), SAVE x2
  { printf "100 btn $FX\n200 enc $ENC 1\n300 enc $ENC 1\n400 enc $ENC 1\n"
    printf "500 enc $K1 -2\n600 enc $K2 7\n700 enc $K3 30\n800 enc $K4 -9\n"
    printf "900 enc $ENC 1\n1000 enc $K1 5\n1100 enc $K2 -6\n1200 enc $K3 12\n1300 enc $K4 3\n"
    printf "1400 enc $ENC 1\n1500 enc $K1 3\n1600 enc $K2 -2\n1700 enc $K3 1\n1800 enc $K4 -4\n"
    printf "1900 enc $ENC 1\n2000 enc $K1 -1\n2100 enc $K2 2\n2200 enc $K3 6\n2300 enc $K4 -12\n"
    printf "2400 enc $ENC 1\n2500 enc $K1 4\n2600 enc $K2 -3\n"
    printf "2800 btn $SAVE\n3000 btn $SAVE\n3400 end\n"; } > $W/rt_$b.txt
  rm -f $W/rt.bin; HOST_STORE=$W/rt.bin $H $W/rt_$b $W/rt_$b.txt > $W/rt_$b.log
  HOST_STORE=$W/rt.bin $H $W/rl_$b $W/end.txt > $W/rl_$b.log
  printf "100 btn $SAVE\n300 btn $SAVE\n700 end\n" > $W/rs.txt; HOST_STORE=$W/rt.bin $H $W/rs_$b $W/rs.txt > $W/rs_$b.log
  c1=$(fxline $W/rt_$b.log save); c2=$(fxline $W/rl_$b.log boot); c3=$(fxline $W/rs_$b.log save)
  python3 - "$c1" "$DEF" <<'PY' > $W/rt_$b.chk
import sys
a = [int(x) for x in sys.argv[1].split()]; d = [int(x) for x in sys.argv[2].split()]
moved = sum(1 for i in range(18) if a[i] != d[i])
print('OK' if len(a) == 20 and moved == 18 and a[18] == 1 else 'BAD %d moved' % moved)
PY
  if [ -n "$c1" ] && [ "$c1" = "$c2" ] && [ "$c1" = "$c3" ] && grep -q "save: ver 8" $W/rt_$b.log && [ "$(cat $W/rt_$b.chk)" = OK ]; then
    pass "ver 8 save $b: all 18 DELAY / REVERB / EQ values moved by knob, SAVE x2, reload and resave the same ($c1)"
  else bad "ver 8 save $b: save [$c1] reload [$c2] resave [$c3] $(cat $W/rt_$b.chk)"; fi

  # 6.
  PLAYBTN=$PLAY python3 - $H $W $DEMO $b <<'PY' > $W/aud_$b.out
import subprocess, os, sys, wave, re
import numpy as np
H, W, S, B = sys.argv[1:5]; sr = 44100
def run(tag, fx=None, script=S):
    env = dict(os.environ, HOST_STORE=W + '/au.bin')
    if fx: env['TB_FX'] = fx
    if os.path.exists(W + '/au.bin'): os.remove(W + '/au.bin')
    o = subprocess.run([H, W + '/' + tag, script], env=env, capture_output=True, text=True).stdout
    w = wave.open(W + '/' + tag + '.wav'); x = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16).reshape(-1, w.getnchannels()).astype(float).mean(axis=1)
    return x, o
res = []; ok = True
def chk(n, c, t):
    global ok; ok = ok and c; res.append(('PASS ' if c else 'FAIL ') + n + ': ' + t)
dry, log = run('dry')
bpm = int(re.search(r'(\d+) BPM', log).group(1))
# the demo (about 8 s): from 2 s to its end
a, b = int(2 * sr), len(dry) - int(0.1 * sr)
open(W + '/ps.txt', 'w').write('300 btn %s\n2300 btn %s\n6000 end\n' % (os.environ['PLAYBTN'], os.environ['PLAYBTN']))   # PLAY 2 s, STOP
d0, lg0 = run('ps0', None, W + '/ps.txt'); d1, _ = run('ps1', '3 0 100 0', W + '/ps.txt')   # 1/8., FEEDBACK 0 (one repeat), MIX 100, TONE 0
bpm = int(re.search(r'(\d+) BPM', lg0).group(1))
last = lambda x, t: int(np.nonzero(np.abs(x) > t)[0][-1])
g = ((100 * 180) >> 7) / 256.0                   # MIX 100 -> the wet gain (tbfx_prep)
lag = 3 * 60.0 / bpm / 4 * sr; got = last(d1 - d0, 300) - last(d0, 300 / g)   # (after STOP the host keeps a steady ~140 floor: thresholds above it)
chk('DELAY time', abs(got - lag) < 0.005 * sr and len(d1) > last(d1 - d0, 300) + sr, '%d BPM, PLAY then STOP: the sound ends %d samples later with the delay (1/8. = %.0f; FEEDBACK 0 = one repeat, then silence)' % (bpm, got, lag))
dl, _ = run('dly', '3 0 100 0'); wet = (dl - dry)[a:b]
chk('DELAY wet', np.sqrt((wet ** 2).mean()) > 100, 'demo with MIX 100: wet RMS %.0f' % np.sqrt((wet ** 2).mean()))
rv, _ = run('rv', '3 50 0 70 48 56 100 0')       # REVERB 303 SEND 100
w2 = rv - dry; e_on = np.sqrt((w2[a:b] ** 2).mean())
chk('REVERB wet', e_on > 100, 'REVERB 303 SEND 100: wet RMS %.0f while playing' % e_on)
eq, _ = run('eq', '3 50 0 70 48 56 0 0 12 12 24 12 12 12 12 12 12 12 1')   # 125 Hz +12 dB
def band(x, lo, hi):
    X = np.abs(np.fft.rfft(x[a:b])) ** 2; f = np.fft.rfftfreq(b - a, 1 / sr); return X[(f >= lo) & (f < hi)].sum()
g1 = 10 * np.log10(band(eq, 105, 150) / band(dry, 105, 150)); g2 = 10 * np.log10(band(eq, 2000, 4000) / band(dry, 2000, 4000))
chk('EQ 125 Hz +12', g1 > 4 and abs(g2) < 1.5, '105-150 Hz %+.1f dB, 2-4 kHz %+.1f dB (drums dry in both)' % (g1, g2))
print('\n'.join(res)); print('OK' if ok else 'BAD')
PY
  sed '$d' $W/aud_$b.out | while read -r line; do echo "$line ($b)"; done
  [ "$(tail -1 $W/aud_$b.out)" = OK ] || fail=1

  # 7.
  TB_TITLE_CHECK=1 $H $W/tt_$b $W/end.txt | grep -q "over 23: PASS" && pass "titles $b fit 23 characters (DELAY / REVERB / 303 EQ n/3 + OFF)" || bad "titles $b"
  TB_SKIN=1 TB_FIT_CHECK=1 $H $W/fit_$b $W/end.txt > $W/fit_$b.log
  grep -q "checks, 0 fail: PASS" $W/fit_$b.log && pass "fit $b: $(grep -m1 '^fit: .*checks' $W/fit_$b.log)" || { bad "fit $b"; grep FAIL $W/fit_$b.log | head -5; }
  rm -f $W/*.ppm
done
[ $fail = 0 ] && echo "ALL PASS" || { echo "SOME FAILED"; exit 1; }
