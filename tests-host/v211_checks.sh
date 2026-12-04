#!/bin/sh
# v2.1.1 host checks (both boards, each its own build): the faint tone that kept sounding after accented notes (HV-303 v1.8 .. v2.1).
#  1. a fresh unit idles in digital silence (every sample 0), GHOST and the effects off
#  2. default pattern (it has accents), PLAY 8.5 s, STOP: the output is a constant line within 1 s of STOP and stays so to 40 s (no effects)
#  3. the same with the strong DELAY / REVERB / 303 EQ settings used when the hum was chased: a constant line within 10 s (the tails ring out), to 40 s
#  4. the same renders by a build with the old drain (-DTB_LEGACY_ACC_DRAIN=1, host only) still sound at the end: the test can see the tone
#  5. nothing but the drain changed: a pattern with no accent (the drain never runs) renders bit for bit the same with either drain
#  (core: common/host/test_tail.c, 120 random-knob trials, run by release.sh.) A constant DC level can remain: not a tone, reported.
# Nothing leaves the box.
set -e
cd "$(dirname "$0")"
../common/sync.sh > /dev/null
W=/tmp/v211c; mkdir -p $W
fail=0
pass() { echo "PASS $*"; }
bad() { echo "FAIL $*"; fail=1; }
FXS="3 90 100 70 100 100 100 100 18 6 24 12 0 20 4 12 24 0 1"     # delay 1/8 dotted FB 90 MIX 100, reverb SIZE 70 DECAY 100 both sends 100, 303 EQ +12 / -6 ... ON
tail_an() {   # wav stop_s -> "lastchange_s pp_final dc"
  python3 - "$1" "$2" <<'PY'
import sys, wave, numpy as np
w = wave.open(sys.argv[1]); x = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16).reshape(-1, 2).astype(int)
L = x[:, 0]; sr = 44100; st = int(float(sys.argv[2]) * sr)
d = np.nonzero(np.diff(L[st:]) != 0)[0]
last = (d[-1] + 1) / sr if len(d) else 0.0
fin = L[-5 * sr:]
print("%.2f %d %.1f" % (last, fin.max() - fin.min(), fin.mean()))
PY
}
for b in fm1 smk37; do
  T=../$b; D=""; [ $b = smk37 ] && D="-DBOARD_SMK37=1"
  cc -O2 -w -DDINGHY_HOST -DAPP_VER=\"2.1.1-3030\" $D -I$T/firmware/hal -I$T/firmware/src -I$T/firmware/gen -o $W/n_$b $T/firmware/src/volt.c
  cc -O2 -w -DDINGHY_HOST -DTB_LEGACY_ACC_DRAIN=1 -DAPP_VER=\"2.1.1-3030\" $D -I$T/firmware/hal -I$T/firmware/src -I$T/firmware/gen -o $W/l_$b $T/firmware/src/volt.c
  printf "10000 end\n" > $W/idle10.txt
  rm -f $W/st.bin; HOST_STORE=$W/st.bin $W/n_$b $W/idle_$b $W/idle10.txt > /dev/null
  nz=$(python3 -c "
import wave, numpy as np
w = wave.open('$W/idle_$b.wav'); x = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16); print(int(np.count_nonzero(x)), len(x))")
  set -- $nz; [ "$1" = 0 ] && pass "fresh $b idle 10 s: every sample 0 ($2 samples)" || bad "fresh $b idle: $1 of $2 samples not 0"

  for fxn in nofx fx; do
    FX=""; LIM=1.0; PPMAX=0; [ $fxn = fx ] && { FX="$FXS"; LIM=10.0; PPMAX=1; }
    rm -f $W/st.bin; HOST_STORE=$W/st.bin TB_FX="$FX" $W/n_$b $W/tn_${b}_$fxn tail_$b.txt > /dev/null
    rm -f $W/st.bin; HOST_STORE=$W/st.bin TB_FX="$FX" $W/l_$b $W/tl_${b}_$fxn tail_$b.txt > /dev/null
    set -- $(tail_an $W/tn_${b}_$fxn.wav 9.0); a=$1; pp=$2; dc=$3
    ok=$(python3 -c "print(1 if $a <= $LIM and $pp <= $PPMAX else 0)")
    [ "$ok" = 1 ] && pass "$b $fxn: after STOP the output is a constant line from $a s (limit $LIM s); last 5 s peak-to-peak $pp, level $dc (a steady offset, not a tone)" || bad "$b $fxn: last change $a s after STOP (limit $LIM), last 5 s peak-to-peak $pp"
    set -- $(tail_an $W/tl_${b}_$fxn.wav 9.0)
    ok=$(python3 -c "print(1 if $2 > 100 else 0)")
    [ "$ok" = 1 ] && pass "$b $fxn: the old drain still sounds 31 s after STOP (peak-to-peak $2): the test sees the tone" || bad "$b $fxn: the old drain did not show the tone (peak-to-peak $2)"
  done

  # 5.
  P="0 - 3 - 5 - 7 - 0 - 3 - 5 - 7 -"
  rm -f $W/st.bin; HOST_STORE=$W/st.bin TB_PAT0="$P" $W/n_$b $W/pn_$b tail_$b.txt > /dev/null
  rm -f $W/st.bin; HOST_STORE=$W/st.bin TB_PAT0="$P" $W/l_$b $W/pl_$b tail_$b.txt > /dev/null
  g=$(sha256sum $W/pn_$b.wav | cut -d' ' -f1); r=$(sha256sum $W/pl_$b.wav | cut -d' ' -f1)
  [ "$g" = "$r" ] && pass "$b no-accent pattern: new drain = old drain, bit for bit ($g)" || bad "$b no-accent pattern: $g vs $r"
done
[ $fail = 0 ] && echo "v2.1.1 host checks: ALL PASS" || { echo "v2.1.1 host checks: FAIL"; exit 1; }
