#!/bin/sh
# v1.7 host checks (both boards): the pad / chord synth (EDIT pages after DRUM LANE).
#  1. a fresh unit starts with the pad OFF
#  2. saves from v1.5, v1.4 and v1.3 load with the pad OFF
#  3. PAD 1/2 SEL (SMK: SCALE) ON -> SAVE -> reload ON; OFF -> SAVE -> reload OFF
#  4. pad OFF: the demo scripts' WAV SHA-256 = the v1.5 / v1.6 builds (bit-identical)
#  5. pad ON while playing: the WAV differs from the same script with the pad OFF
#  6. GENERATE (SEL on PAD 2/2) makes a new timbre (two generates -> two WAVs); LOCK SOUND refuses a further generate
#     (message SOUND LOCKED) and the WAV stays the first generate
#  7. LARGE screenshots of PAD 1/2 OFF, PAD 1/2 ON, PAD 2/2 (renders/pad/, 1x and 3x)
# Nothing leaves the box.
set -e
cd "$(dirname "$0")"
OUT=${OUT:-/workspace/tb303-firmware/renders/pad}
V15=${V15_HOST_DIR:-/tmp/v15tree}
SNAP=${V15_SRC:-/workspace/tb303-v15-snapshot}
for b in fm1 smk37; do
  [ -x $V15/h15_$b ] && continue
  mkdir -p $V15/$b/firmware; rm -rf $V15/$b/firmware/src; cp -r $SNAP/$b-src $V15/$b/firmware/src
  rm -rf $V15/$b/tests; cp -r ../$b/tests $V15/$b/tests; cp -r ../$b/firmware/hal ../$b/firmware/gen $V15/$b/firmware/
  D=""; [ $b = smk37 ] && D="-DBOARD_SMK37=1"
  cc -O2 -w -DDINGHY_HOST -DAPP_VER=\"1.5-3030\" $D -I$V15/$b/firmware/hal -I$V15/$b/firmware/src -I$V15/$b/firmware/gen -o $V15/h15_$b $V15/$b/firmware/src/volt.c
done
W=/tmp/v17c; mkdir -p "$OUT" $W; rm -f "$OUT"/*.png
fail=0
sha() { sha256sum "$1" | cut -d' ' -f1; }
pad() { grep -o "pad [A-Z]*" "$1" | head -1 | cut -d' ' -f2; }
png() { python3 -c "
from PIL import Image; import sys
im = Image.open(sys.argv[1]); im.save(sys.argv[2] + '-1x.png'); im.resize((720, 720), Image.NEAREST).save(sys.argv[2] + '-3x.png')" "$1" "$2"; }
# v1.6 (and v1.5) demo hashes, pad OFF is the default in v1.7
WANT_FM1=19e33470cbf7af7cf00495b42365836c280ea33844e70d11690853210ed8dac4
WANT_SMK=6d5a754736e63ea60c1a15ebea632eaa440f9146e52e272ff283c2ff8e09c93d
for b in fm1 smk37; do
  T=../$b; D=""; [ $b = smk37 ] && D="-DBOARD_SMK37=1"
  cc -O2 -w -DDINGHY_HOST -DAPP_VER=\"1.7-3030\" $D -I$T/firmware/hal -I$T/firmware/src -I$T/firmware/gen -o $W/h_$b $T/firmware/src/volt.c
  H=$W/h_$b
  SEL=3; SAVE=9; EDIT=6; [ $b = smk37 ] && { SEL=8; SAVE=11; EDIT=13; }
  DEMO=fm1_demo.txt; [ $b = smk37 ] && DEMO=smk_demo.txt
  PAGES=pad_pages_${b}.txt; OFFS=pad_off_${b}.txt; ONS=pad_on_${b}.txt
  GEN1=pad_gen1_${b}.txt; GEN2=pad_gen2_${b}.txt; LOCK=pad_lock_${b}.txt
  WANT=$WANT_FM1; [ $b = smk37 ] && WANT=$WANT_SMK
  ENC=0; [ $b = smk37 ] && ENC=1
  # 1.
  rm -f $W/st_$b.bin
  HOST_STORE=$W/st_$b.bin $H $W/fresh_$b $PAGES > $W/fresh_$b.log
  s=$(pad $W/fresh_$b.log)
  [ "$s" = OFF ] && echo "PASS fresh $b: no save -> pad $s" || { echo "FAIL fresh $b: pad $s"; fail=1; }
  # 2.
  for v in 15 14 13; do
    gunzip -c fixtures/v$v-store-$b.bin.gz > $W/old_$b.bin
    HOST_STORE=$W/old_$b.bin $H $W/old${v}_$b $PAGES > $W/old${v}_$b.log
    s=$(pad $W/old${v}_$b.log); vv=$(echo $v | sed "s/^1/1./")
    [ "$s" = OFF ] && echo "PASS v$vv save $b: pad $s" || { echo "FAIL v$vv save $b: pad $s"; fail=1; }
  done
  # 3. ON -> SAVE -> reload ON; OFF -> SAVE -> reload OFF
  # (navigate to PAD 1/2, SEL ON, SAVE twice; then reload and shot; then SEL OFF, SAVE; reload)
  NAV=""; i=0; while [ $i -lt 8 ]; do NAV="${NAV}$((200 + i * 100)) enc $ENC 1\n"; i=$((i + 1)); done
  rm -f $W/sp_$b.bin
  printf "100 btn $EDIT\n${NAV}1000 btn $SEL\n1200 btn $SAVE\n1400 btn $SAVE\n1800 end\n" > $W/svon_$b.txt
  HOST_STORE=$W/sp_$b.bin $H $W/svon_$b $W/svon_$b.txt > $W/svon_$b.log
  HOST_STORE=$W/sp_$b.bin $H $W/rlon_$b $PAGES > $W/rlon_$b.log
  s1=$(pad $W/rlon_$b.log)
  printf "100 btn $EDIT\n${NAV}1000 btn $SEL\n1200 btn $SAVE\n1400 btn $SAVE\n1800 end\n" > $W/svoff_$b.txt
  HOST_STORE=$W/sp_$b.bin $H $W/svoff_$b $W/svoff_$b.txt > $W/svoff_$b.log
  HOST_STORE=$W/sp_$b.bin $H $W/rloff_$b $PAGES > $W/rloff_$b.log
  s2=$(pad $W/rloff_$b.log)
  [ "$s1" = ON ] && [ "$s2" = OFF ] && echo "PASS PAD switch $b: saved ON -> reload $s1; saved OFF -> reload $s2" \
      || { echo "FAIL PAD switch $b: after ON $s1, after OFF $s2"; fail=1; }
  # 4.
  $H $W/d17_$b $DEMO > /dev/null
  g=$(sha $W/d17_$b.wav); o=$(sha /tmp/v17id/n15_$b.wav 2>/dev/null || true)
  [ -x $V15/h15_$b ] && $V15/h15_$b $W/d15_$b $DEMO > /dev/null && o=$(sha $W/d15_$b.wav)
  [ "$g" = "$WANT" ] && [ "$g" = "$o" ] && echo "PASS sound pad OFF $b ($DEMO): v1.7 = v1.5 / v1.6 ($g)" \
      || { echo "FAIL sound pad OFF $b: v1.7 $g want $WANT v1.5 $o"; fail=1; }
  # 5.
  $H $W/poff_$b $OFFS > $W/poff_$b.log
  $H $W/pon_$b $ONS > $W/pon_$b.log
  a=$(sha $W/poff_$b.wav); c=$(sha $W/pon_$b.wav); msg=$(grep -c "PAD ON" $W/pon_$b.log || true)
  [ "$a" != "$c" ] && [ "$msg" -ge 1 ] && echo "PASS pad ON $b: WAV differs from pad OFF ($c != $a), log PAD ON" \
      || { echo "FAIL pad ON $b: off $a on $c PAD ON lines $msg"; fail=1; }
  # 6.
  $H $W/g1_$b $GEN1 > $W/g1_$b.log
  $H $W/g2_$b $GEN2 > $W/g2_$b.log
  $H $W/lk_$b $LOCK > $W/lk_$b.log
  g1=$(sha $W/g1_$b.wav); g2=$(sha $W/g2_$b.wav); lk=$(sha $W/lk_$b.wav)
  ngen=$(grep -c "NEW PAD SOUND" $W/g2_$b.log || true)
  nlock=$(grep -c "SOUND LOCKED" $W/lk_$b.log || true)
  [ "$g1" != "$g2" ] && [ "$g1" = "$lk" ] && [ "$ngen" -ge 2 ] && [ "$nlock" -ge 1 ] \
      && echo "PASS GENERATE / LOCK $b: gen1 != gen2, LOCK SOUND keeps gen1, NEW PAD SOUND x$ngen, SOUND LOCKED x$nlock" \
      || { echo "FAIL GENERATE / LOCK $b: gen1 $g1 gen2 $g2 lock $lk NEW $ngen LOCKED $nlock"; fail=1; }
  # 7.
  TB_SKIN=1 $H $W/pg_$b $PAGES > $W/pg_$b.log
  png $W/pg_$b-1800.ppm "$OUT/$b-large-pad1-off"
  png $W/pg_$b-2400.ppm "$OUT/$b-large-pad1-on"
  png $W/pg_$b-4000.ppm "$OUT/$b-large-pad2"
  png $W/pg_$b-5000.ppm "$OUT/$b-large-pad3"
  rm -f $W/*.ppm $W/*.wav
done
[ $fail = 0 ] && echo "v1.7 checks: ALL PASS" || echo "v1.7 checks: FAIL"
exit $fail
