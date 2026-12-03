#!/bin/sh
# v1.4 host checks (both boards): v1.3 bit-identity (BASS 0, drums off), the v1.3 -> v1.4 save migration, the title
# fit, the Cubase-style clock through the whole app, the drum-page demo, the demo WAVs (BASS, 303 + drums, one per genre)
# and the kit check (every genre's AUTO sounds played back as stored). Nothing leaves the box.
set -e
cd "$(dirname "$0")"
OUT=${OUT:-$(cd "$(dirname "$0")/.." && pwd)/renders}
mkdir -p "$OUT/drums" "$OUT/clock" "$OUT/demo" /tmp/v14c
fail=0
for b in fm1 smk37; do
  T=../$b
  D=""; [ $b = smk37 ] && D="-DBOARD_SMK37=1"
  cc -O2 -w -DDINGHY_HOST -DTB_LEGACY_ACC_DRAIN=1 -DAPP_VER=\"${TB303_VER:-1.5-3030}\" $D -I$T/firmware/hal -I$T/firmware/src -I$T/firmware/gen -o /tmp/tb303_v14_$b $T/firmware/src/volt.c
  H=/tmp/tb303_v14_$b
  # 1. v1.3 identity: the same input scripts, compared with the v1.3 renders' SHA-256 (fixtures/v13-reference.sha256)
  for s in eq bass0; do
    S=v13_equiv.txt; [ $s = bass0 ] && S=bass0.txt
    $H /tmp/v14c/${s}_$b $S > /dev/null
    got=$(sha256sum /tmp/v14c/${s}_$b.wav | cut -d' ' -f1); want=$(grep "ref13_${s}_$b.wav" fixtures/v13-reference.sha256 | cut -d' ' -f1)
    if [ "$got" = "$want" ]; then echo "PASS v1.3 identity $b $s ($S): WAV SHA-256 = v1.3's"; else echo "FAIL v1.3 identity $b $s: $got != $want"; fail=1; fi
  done
  # 2. migration: a v1.3 save (fixtures/v13-store-$b.bin.gz, written by the v1.3 host build) loaded by v1.4, saved again
  gunzip -c fixtures/v13-store-$b.bin.gz > /tmp/v14c/store_$b.bin
  cp /tmp/v14c/store_$b.bin /tmp/v14c/store13_$b.bin
  SAVE=9; [ $b = smk37 ] && SAVE=11
  printf '300 shot\n900 btn %s\n1000 btn %s\n1500 end\n' $SAVE $SAVE > /tmp/v14c/mig_$b.txt
  HOST_STORE=/tmp/v14c/store_$b.bin $H /tmp/v14c/mig_$b /tmp/v14c/mig_$b.txt > /tmp/v14c/mig_$b.log
  python3 - /tmp/v14c/store13_$b.bin /tmp/v14c/store_$b.bin /tmp/v14c/mig_$b.log $b <<'PY' || fail=1
import sys, struct
SEC = 4096 - 12 + 4; off = SEC + 2 * SEC          # host_set, then host_blob[2] (TB_BLOB)
a = open(sys.argv[1], 'rb').read()[off:off + SEC]; b = open(sys.argv[2], 'rb').read()[off:off + SEC]
la = a[1] | a[2] << 8 | a[3] << 16; lb = b[1] | b[2] << 8 | b[3] << 16
va, = struct.unpack_from('<I', a, 4); vb, = struct.unpack_from('<I', b, 4)
kna, knb = a[8:8 + 19], b[8:8 + 20]
log = open(sys.argv[3]).read()
sw = b[4 + 31]                                     # BASS switch (OFF for a migrated save); v2.1 saves as ver 8 (v2.0: 7, v1.9: 6)
ok = va == 1 and vb == 8 and kna == knb[:19] and knb[19] == 0 and sw == 0 and 'migrated' in log
print(("PASS" if ok else "FAIL") + f" migration {sys.argv[4]}: v1.3 record ver {va} {la} B -> ver {vb} {lb} B; the 19 v1.3 knobs kept: {kna == knb[:19]}; BASS {knb[19]}, switch {'ON' if sw else 'OFF'}; log: {'migrated' in log}")
sys.exit(0 if ok else 1)
PY
  # 3. titles: every page x state fits the 23-character title line
  TB_TITLE_CHECK=1 $H /tmp/v14c/t_$b /tmp/v14c/mig_$b.txt | grep "^title:" | sed "s/^/$b /"
  TB_TITLE_CHECK=1 $H /tmp/v14c/t_$b /tmp/v14c/mig_$b.txt | grep -q "over 23: PASS" || fail=1
  # 4. the Cubase-style clock through the whole app (USB): SPP 0 + Start, 24 PPQN at 128 BPM, Stop, SPP 16, Continue, Stop
  S=cubase_clock.txt; [ $b = smk37 ] && S=cubase_clock_smk37.txt
  TB_STEP_LOG="$OUT/clock/$b-steps.txt" $H "$OUT/clock/$b" $S > "$OUT/clock/$b.log"
  python3 - "$OUT/clock/$b-steps.txt" $b <<'PY' || fail=1
import sys
d = [tuple(map(int, l.split())) for l in open(sys.argv[1])]
r1 = [x for x in d if x[0] < 8600 * 44.1]; r2 = [x for x in d if x[0] >= 8600 * 44.1]
iv = [b[0] - a[0] for a, b in zip(r1, r1[1:])]; m = sum(iv) / len(iv); exact = 44100 * 60 / 128 / 4
ok = len(r1) == 64 and r1[0][1] == 0 and abs(r1[0][0] / 44.1 - 1000) < 6 and abs(m - exact) / exact < 0.002 \
     and r2 and r2[0][1] == 0 and abs(r2[0][0] / 44.1 - 9000) < 6 and max(iv) - min(iv) < 100
print(("PASS" if ok else "FAIL") + f" clock {sys.argv[2]}: Start at 1000 ms -> step 1 at {r1[0][0]/44.1:.1f} ms; {len(r1)} steps for 384 clocks (64); "
      f"16th mean {m:.1f} samples (exact {exact:.2f}), spread {min(iv)}..{max(iv)} (host MIDI is on 1 ms ticks); "
      f"SPP 16 + Continue at 9000 ms -> step index {r2[0][1] if r2 else None} at {r2[0][0]/44.1 if r2 else 0:.1f} ms; {len(r2)} steps to the Stop")
sys.exit(0 if ok else 1)
PY
  # 5. the drum pages (screens) and, FM-1, the demo WAVs
  $H "$OUT/drums/$b" drums_$b.txt > "$OUT/drums/$b.log"
done
for s in bass0 bass127 drums303 genre_acid genre_house genre_techno genre_trance; do /tmp/tb303_v14_fm1 "$OUT/demo/$s" $s.txt > "$OUT/demo/$s.log"; done
# 6. the kit (FM-1 build; the drum code is shared): each lane's AUTO sound per genre, auditioned with the 303 silent, must be
#    the stored sound x a gain (PCM16 as stored, ADPCM decoded by the import tool's decoder)
for g in acid:0 house:1 techno:2 trance:3; do n=${g%%:*}
  /tmp/tb303_v14_fm1 /tmp/v14c/kit_$n kit_check_$n.txt > /dev/null
  python3 kit_check.py /tmp/v14c/kit_$n.wav ${g##*:} || fail=1
done
for f in "$OUT"/drums/*.ppm "$OUT"/clock/*.ppm "$OUT"/demo/*.ppm; do [ -e "$f" ] && python3 -c "
from PIL import Image; import sys; Image.open(sys.argv[1]).save(sys.argv[1][:-4]+'.png')" "$f" && rm "$f"; done
python3 - "$OUT/demo" <<'PY'
import sys, wave, numpy as np
d = sys.argv[1]
def ld(n):
    w = wave.open(f"{d}/{n}.wav"); x = np.frombuffer(w.readframes(w.getnframes()), np.int16).astype(float)
    return x.reshape(-1, w.getnchannels())[:, 0]
a, b = ld("bass0")[2 * 44100:int(8.5 * 44100)], ld("bass127")[2 * 44100:int(8.5 * 44100)]
def band(x, lo, hi):
    X = np.abs(np.fft.rfft(x * np.hanning(len(x)))) ** 2; f = np.fft.rfftfreq(len(x), 1 / 44100)
    return 10 * np.log10(X[(f >= lo) & (f < hi)].sum())
print("demo BASS 127 vs 0 (RESONANCE 127, FM-1):", ", ".join(f"{lo}-{hi} Hz {band(b, lo, hi) - band(a, lo, hi):+.1f} dB" for lo, hi in ((20, 80), (80, 200), (200, 1000), (1000, 5000))))
for n in ("bass0", "bass127", "drums303", "genre_acid", "genre_house", "genre_techno", "genre_trance"):
    x = ld(n); pk = abs(x).max()
    print(f"demo {n}.wav: {len(x)/44100:.1f} s, peak {int(pk)} ({20*np.log10(pk/32768):.2f} dBFS), RMS {20*np.log10(np.sqrt((x**2).mean())/32768):.1f} dBFS, "
          f"in the limiter (> 24575, -2.5 dBFS) {100*(abs(x) > 24575).mean():.2f} %, at the ceiling (32767) {(abs(x) >= 32767).sum()}")
PY
[ $fail = 0 ] && echo "v1.4 host checks: ALL PASS" || { echo "v1.4 host checks: FAIL"; exit 1; }
