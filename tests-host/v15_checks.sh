#!/bin/sh
# v1.5 host checks (both boards): BASS ON/OFF (SEL on DEVILFISH 3/3; SMK-37: SCALE).
#  1. OFF = BASS 0: OFF, then the knob to 127 while OFF -> the WAV's SHA-256 = the BASS 0 render of v1.3 / v1.4
#  2. ON = v1.4: BASS 127 ON -> the WAV's SHA-256 = the v1.4 build's (fixtures/v14-reference.sha256)
#  3. the toggle while playing (OFF at 4 s, ON at 6 s): no click (ramp), and OFF settles to the BASS 0 output
#  4. a v1.4 save (fixtures/v14-store-*.bin.gz, written by the v1.4 host build) loads with BASS OFF, the amount kept,
#     sounds as BASS 0, and saves again as ver 6 (v1.9); a v1.3 save (v14_checks.sh) migrates to ver 6 with BASS OFF and the pad OFF
#  5. the switch is saved: OFF -> SAVE -> reload OFF; ON -> SAVE -> reload ON
#  6. the screens (renders/bass/)
# Nothing leaves the box.
set -e
cd "$(dirname "$0")"
OUT=${OUT:-$(cd "$(dirname "$0")/.." && pwd)/renders}
W=/tmp/v15c; mkdir -p "$OUT/bass" $W
fail=0
sha() { sha256sum "$1" | cut -d' ' -f1; }
want13=$(grep "ref13_bass0_fm1.wav" fixtures/v13-reference.sha256 | cut -d' ' -f1)     # BASS 0 at RESONANCE 127 (v1.3 = v1.4)
for b in fm1 smk37; do
  T=../$b; D=""; [ $b = smk37 ] && D="-DBOARD_SMK37=1"
  cc -O2 -w -DDINGHY_HOST -DTB_LEGACY_ACC_DRAIN=1 -DAPP_VER=\"1.5-3030\" $D -I$T/firmware/hal -I$T/firmware/src -I$T/firmware/gen -o $W/h_$b $T/firmware/src/volt.c
  H=$W/h_$b; X=""; [ $b = smk37 ] && X=_smk37
  SEL=3; SAVE=9; [ $b = smk37 ] && { SEL=8; SAVE=11; }
  # 1.
  $H "$OUT/bass/off_$b" bass_off$X.txt > "$OUT/bass/off_$b.log"
  g=$(sha "$OUT/bass/off_$b.wav")
  [ "$g" = "$want13" ] && echo "PASS OFF = BASS 0 $b (bass_off$X.txt: OFF, then BASS to 127 while OFF): WAV SHA-256 = the v1.3 / v1.4 BASS 0 render ($g)" \
                       || { echo "FAIL OFF = BASS 0 $b: $g != $want13"; fail=1; }
  # 2.
  S=bass127$X.txt; $H $W/on_$b $S > /dev/null; $H $W/zero_$b bass0$( [ $b = smk37 ] && echo _smk37).txt > /dev/null
  g=$(sha $W/on_$b.wav); w=$(grep "r14_bass127_$b.wav" fixtures/v14-reference.sha256 | cut -d' ' -f1)
  [ "$g" = "$w" ] && echo "PASS ON = v1.4 $b ($S, BASS 127 ON): WAV SHA-256 = the v1.4 build's ($g)" || { echo "FAIL ON = v1.4 $b: $g != $w"; fail=1; }
  # 3.
  $H "$OUT/bass/toggle_$b" bass_toggle$X.txt > "$OUT/bass/toggle_$b.log"
  python3 - "$OUT/bass/toggle_$b.wav" $W/on_$b.wav $W/zero_$b.wav $b <<'PY' || fail=1
import sys, wave, numpy as np
def ld(p):
    w = wave.open(p); return np.frombuffer(w.readframes(w.getnframes()), np.int16).reshape(-1, w.getnchannels())[:, 0].astype(float)
t, on, z = (ld(p) for p in sys.argv[1:4]); b = sys.argv[4]
# the button is read in the UI loop: find the sample where the toggle run leaves the ON run
d = np.nonzero(t[:int(5.5 * 44100)] != on[:int(5.5 * 44100)])[0]; k = d[0]
pre_ok = k > int(3.99 * 44100)
# a hard switch would jump from the ON output to the BASS 0 output at k: that step, against the ramp's largest step
hard = abs(on[k] - z[k]); w = slice(k, k + int(0.02 * 44100))
def steps(x): return np.abs(np.diff(x[w]))
ramp_extra = (steps(t) - np.minimum(steps(on), steps(z))).max()
# after OFF: the toggle run against the BASS 0 run
def rel(a, c, s0, s1):
    e = a[s0:s1] - c[s0:s1]; return 20 * np.log10(max(1e-9, np.sqrt((e ** 2).mean())) / np.sqrt((c[s0:s1] ** 2).mean()))
r1 = rel(t, z, k + int(0.1 * 44100), k + int(0.5 * 44100)); r2 = rel(t, z, k + int(1.0 * 44100), k + int(1.9 * 44100))
d2 = np.nonzero(t[int(5.9 * 44100):] != z[int(5.9 * 44100):])[0]; k2 = int(5.9 * 44100) + d2[0]
r3 = rel(t, on, k2 + int(0.5 * 44100), int(8.9 * 44100))
ok = pre_ok and ramp_extra < 0.25 * hard and r2 < -40 and r3 < -40
print(("PASS" if ok else "FAIL") + f" toggle {b}: OFF at {k / 44.1:.1f} ms (identical to ON before it: {pre_ok}); a hard switch there would step "
      f"{hard:.0f}, the ramp's largest extra step in 20 ms is {ramp_extra:.0f}; after OFF vs BASS 0: {r1:.1f} dB (0.1-0.5 s), {r2:.1f} dB (1.0-1.9 s); "
      f"ON again at {k2 / 44.1:.1f} ms, vs the ON run from +0.5 s: {r3:.1f} dB")
sys.exit(0 if ok else 1)
PY
  # 4. a v1.4 save
  gunzip -c fixtures/v14-store-$b.bin.gz > $W/st14_$b.bin; cp $W/st14_$b.bin $W/st14orig_$b.bin; cp $W/st14_$b.bin $W/st14snd_$b.bin
  NAV="100 btn 2\n200 enc 0 1\n300 enc 0 1\n"; [ $b = smk37 ] && NAV="100 btn 14\n200 enc 1 1\n300 enc 1 1\n"
  printf "${NAV}600 shot\n900 btn $SAVE\n1000 btn $SAVE\n1500 end\n" > $W/mig14_$b.txt
  HOST_STORE=$W/st14_$b.bin $H "$OUT/bass/mig14_$b" $W/mig14_$b.txt > "$OUT/bass/mig14_$b.log"
  HOST_STORE=$W/st14snd_$b.bin $H $W/mig14snd_$b bass0$( [ $b = smk37 ] && echo _smk37).txt > /dev/null
  python3 - $W/st14orig_$b.bin $W/st14_$b.bin "$OUT/bass/mig14_$b.log" $b $(sha $W/mig14snd_$b.wav) $want13 <<'PY' || fail=1
import sys, struct
SEC = 4096 - 12 + 4; off = SEC + 2 * SEC
a = open(sys.argv[1], 'rb').read()[off:off + SEC]; b = open(sys.argv[2], 'rb').read()[off:off + SEC]
va, = struct.unpack_from('<I', a, 4); vb, = struct.unpack_from('<I', b, 4); log = open(sys.argv[3]).read()
la = a[1] | a[2] << 8 | a[3] << 16; lb = b[1] | b[2] << 8 | b[3] << 16
same = a[8:4 + 31] == b[8:4 + 31] and a[4 + 32:4 + la] == b[4 + 32:4 + la]   # v1.7: the pad is appended, so lb > la
ok = va == 2 and vb == 8 and lb > la and b[8 + 19] == 127 and b[4 + 31] == 0 and same and 'BASS OFF (amount 127 kept)' in log and sys.argv[5] == sys.argv[6]
print(("PASS" if ok else "FAIL") + f" v1.4 save {sys.argv[4]}: ver {va} ({la} B) -> ver {vb} ({lb} B), BASS {b[8 + 19]} kept, switch {'ON' if b[4 + 31] else 'OFF'}, "
      f"every other byte the same: {same}; log: {'BASS OFF (amount 127 kept)' in log}; played (bass0 script) = the BASS 0 render: {sys.argv[5] == sys.argv[6]}")
sys.exit(0 if ok else 1)
PY
  # 5. the switch round trip
  rm -f $W/rt_$b.bin
  printf "${NAV}500 btn $SEL\n600 shot\n900 btn $SAVE\n1000 btn $SAVE\n1500 end\n" > $W/rt1_$b.txt     # OFF, SAVE
  printf "${NAV}600 shot\n700 btn $SEL\n800 shot\n900 btn $SAVE\n1000 btn $SAVE\n1500 end\n" > $W/rt2_$b.txt   # (loads OFF) ON, SAVE
  printf "${NAV}600 shot\n1000 end\n" > $W/rt3_$b.txt                                                    # (loads ON)
  r=""
  for i in 1 2 3; do HOST_STORE=$W/rt_$b.bin $H "$OUT/bass/rt${i}_$b" $W/rt${i}_$b.txt > /dev/null
    r="$r $(python3 -c "
SEC=4096-12+4; off=SEC+2*SEC; b=open('$W/rt_$b.bin','rb').read()[off:off+SEC]; import struct
print(struct.unpack_from('<I',b,4)[0], b[4+31])")"; done
  [ "$r" = " 8 0 8 1 8 1" ] && echo "PASS save $b: OFF + SAVE -> (ver 8, switch 0); reload, ON + SAVE -> (8, 1); reload -> (8, 1)" || { echo "FAIL save $b: $r"; fail=1; }
done
for f in "$OUT"/bass/*.ppm; do python3 -c "
from PIL import Image; import sys; Image.open(sys.argv[1]).save(sys.argv[1][:-4]+'.png')" "$f" && rm "$f"; done
[ $fail = 0 ] && echo "v1.5 host checks: ALL PASS" || { echo "v1.5 host checks: FAIL"; exit 1; }
