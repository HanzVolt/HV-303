#!/bin/sh
# v1.6 host checks (both boards): the LARGE skin and the DISPLAY page (SETUP 3/3, SKIN CLASSIC / LARGE).
#  1. a fresh unit (no save) starts in LARGE
#  2. saves from v1.5 (fixtures/v15-store-*.bin.gz, written by the v1.5 host build from the v1.5 sources), v1.4 and
#     v1.3 load in CLASSIC (bit 7 of the palette byte is 0 in every older save), the rest of the save as before
#  3. DISPLAY: K1 (SMK-37: K5) to CLASSIC -> SAVE -> reload CLASSIC; to LARGE -> SAVE -> reload LARGE; the screens
#  4. the skin does not touch the sound: the demo scripts give the same WAV (SHA-256) in CLASSIC, in LARGE and from the
#     v1.5 build (V15_HOST_DIR: the v1.5 host binaries h15_fm1 / h15_smk37)
#  5. every label / value / title / message fits (TB_FIT_CHECK), the page titles (TB_TITLE_CHECK)
#  6. no "TB-303" / "TB303" text in anything drawn (the wordmark generators, the strings the screens use)
# Nothing leaves the box.
set -e
cd "$(dirname "$0")"
OUT=${OUT:-$(cd "$(dirname "$0")/.." && pwd)/renders/large}
V15=${V15_HOST_DIR:-/tmp/v15tree}
SNAP=${V15_SRC:-/workspace/tb303-v15-snapshot}     # the v1.5 sources as released (saved before the v1.6 work)
for b in fm1 smk37; do                             # the v1.5 host builds, from those sources, with this tree's host model
  [ -x $V15/h15_$b ] && continue
  mkdir -p $V15/$b/firmware; rm -rf $V15/$b/firmware/src; cp -r $SNAP/$b-src $V15/$b/firmware/src
  rm -rf $V15/$b/tests; cp -r ../$b/tests $V15/$b/tests; cp -r ../$b/firmware/hal ../$b/firmware/gen $V15/$b/firmware/
  D=""; [ $b = smk37 ] && D="-DBOARD_SMK37=1"
  cc -O2 -w -DDINGHY_HOST -DAPP_VER=\"1.5-3030\" $D -I$V15/$b/firmware/hal -I$V15/$b/firmware/src -I$V15/$b/firmware/gen -o $V15/h15_$b $V15/$b/firmware/src/volt.c
done
W=/tmp/v16c; mkdir -p "$OUT" $W; rm -f "$OUT"/*.png
fail=0
sha() { sha256sum "$1" | cut -d' ' -f1; }
skin() { grep -o "skin [A-Z]*" "$1" | head -1 | cut -d' ' -f2; }
png() { python3 -c "
from PIL import Image; import sys
im = Image.open(sys.argv[1]); im.save(sys.argv[2] + '-1x.png'); im.resize((720, 720), Image.NEAREST).save(sys.argv[2] + '-3x.png')" "$1" "$2"; }
for b in fm1 smk37; do
  T=../$b; D=""; [ $b = smk37 ] && D="-DBOARD_SMK37=1"
  cc -O2 -w -DDINGHY_HOST -DTB_LEGACY_ACC_DRAIN=1 -DAPP_VER=\"1.6-3030\" $D -I$T/firmware/hal -I$T/firmware/src -I$T/firmware/gen -o $W/h_$b $T/firmware/src/volt.c
  H=$W/h_$b; DEMO=fm1_demo.txt; [ $b = smk37 ] && DEMO=smk_demo.txt
  # 1.
  rm -f $W/st_$b.bin; HOST_STORE=$W/st_$b.bin $H $W/fresh_$b display_large_$b.txt > $W/fresh_$b.log
  s=$(skin $W/fresh_$b.log); [ "$s" = LARGE ] && echo "PASS fresh $b: no save -> skin $s" || { echo "FAIL fresh $b: skin $s"; fail=1; }
  # 2.
  for v in 15 14 13; do
    gunzip -c fixtures/v$v-store-$b.bin.gz > $W/old_$b.bin
    HOST_STORE=$W/old_$b.bin $H $W/old${v}_$b display_large_$b.txt > $W/old${v}_$b.log
    s=$(skin $W/old${v}_$b.log); m=$(grep -o "app: model [A-Z]*" $W/old${v}_$b.log | cut -d' ' -f3)
    vv=$(echo $v | sed "s/^1/1./"); [ "$s" = CLASSIC ] && echo "PASS v$vv save $b: skin $s (model $m as saved)" || { echo "FAIL v$vv save $b: skin $s"; fail=1; }
  done
  # 3.
  rm -f $W/sd_$b.bin; HOST_STORE=$W/sd_$b.bin $H $W/disp_$b display_$b.txt > $W/disp_$b.log
  HOST_STORE=$W/sd_$b.bin $H $W/disp2_$b display_large_$b.txt > $W/disp2_$b.log
  s1=$(skin $W/disp2_$b.log)
  HOST_STORE=$W/sd_$b.bin $H $W/disp3_$b display_large_$b.txt > $W/disp3_$b.log
  s2=$(skin $W/disp3_$b.log)
  [ "$s1" = CLASSIC ] && [ "$s2" = LARGE ] && echo "PASS DISPLAY $b: CLASSIC saved -> reload $s1; LARGE saved -> reload $s2" \
      || { echo "FAIL DISPLAY $b: reload after CLASSIC $s1, after LARGE $s2"; fail=1; }
  png $W/disp_$b-1000.ppm "$OUT/$b-display-large"; png $W/disp_$b-1600.ppm "$OUT/$b-display-classic"
  png $W/disp_$b-300.ppm "$OUT/$b-fresh-home-large"
  # 4.
  TB_SKIN=0 $H $W/c_$b $DEMO > /dev/null; TB_SKIN=1 $H $W/l_$b $DEMO > /dev/null; $V15/h15_$b $W/o_$b $DEMO > /dev/null
  a=$(sha $W/c_$b.wav); l=$(sha $W/l_$b.wav); o=$(sha $W/o_$b.wav)
  [ "$a" = "$l" ] && [ "$a" = "$o" ] && echo "PASS sound $b ($DEMO): CLASSIC = LARGE = v1.5 build ($a)" || { echo "FAIL sound $b: CLASSIC $a LARGE $l v1.5 $o"; fail=1; }
  # 5.
  TB_FIT_CHECK=1 $H $W/fit_$b display_large_$b.txt > $W/fit_$b.log || true
  grep -E "^fit: .*checks|^paint" $W/fit_$b.log | sed "s/^/$b /"
  grep -q "checks, 0 fail: PASS" $W/fit_$b.log && echo "PASS fit $b" || { echo "FAIL fit $b"; grep FAIL $W/fit_$b.log | head; fail=1; }
  TB_TITLE_CHECK=1 $H $W/tt_$b display_large_$b.txt | grep "^title: .*combinations" | sed "s/^/$b /"
  TB_TITLE_CHECK=1 $H $W/tt_$b display_large_$b.txt | grep -q "over 23: PASS" || { echo "FAIL titles $b"; fail=1; }
  rm -f $W/*.ppm $W/*.wav
done
# 6.
if grep -nE '"[^"]*TB-?303[^"]*"' ../common/gen_skin_assets.py ../common/gen_large_assets.py; then echo "FAIL a TB-303 wordmark"; fail=1; fi
if grep -nE '"[^"]*TB-?303[^"]*"' ../common/tb303_app.c ../common/tb303_skin.c ../common/tb303_large.c ../common/volt.c | grep -v printf; then
  echo "FAIL a TB-303 string on screen"; fail=1; else echo "PASS no TB-303 / TB303 text drawn (wordmarks, screen strings, APP_NAME)"; fi
[ $fail = 0 ] && echo "v1.6 checks: ALL PASS" || echo "v1.6 checks: FAIL"
exit $fail
