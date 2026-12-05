#!/bin/sh
# HV-303 v2.2 page screenshots on the host board model (tests/host.c): LARGE is the only skin (v2.2 dropped CLASSIC and DISPLAY).
# gui22_<board>.txt drives the v2.2 navigation (HOME 303 SOUND + DEVILFISH, SEQ pattern, EDIT drums, ARP GHOST, FX, ENV, LFO, LIVE, RADIO);
# every shot is written as <board>-<name>-1x.png and -3x.png (3x nearest) into renders/gui/.
set -e
cd "$(dirname "$0")"
OUT=${OUT:-$(cd "$(dirname "$0")/.." && pwd)/renders/gui}
mkdir -p "$OUT"; rm -f "$OUT"/*.png "$OUT"/*.ppm
NAMES_fm1="400:home 2300:devilfish-home 3600:devilfish-3-playing 4200:devilfish-4-playing 4900:devilfish-5-bass 5400:devilfish-5-bass-off 7500:new-melody 8000:melody-feel 8500:evolve-3 9500:evolve-3-on 9950:evolve-3-auto8 9000:edit-notes 10800:drums-playing 11500:drum-step 12100:ghost-1-off 14700:ghost-1-on 15300:ghost-2 15900:ghost-2-frozen 16500:ghost-3 17000:ghost-4 17600:delay 18200:reverb 18800:eq-3 19500:eq-5 20100:setup 20700:system 21300:sequencer 22500:live-a 23100:live-b 26600:radio"
NAMES_smk37="400:home 2300:devilfish-home 3600:devilfish-3-playing 4200:devilfish-4-playing 4900:devilfish-5-bass 5400:devilfish-5-bass-off 7500:new-melody 8000:melody-feel 8500:evolve-3 9500:evolve-3-on 9950:evolve-3-auto8 9000:edit-notes 10800:drums-playing 11500:drum-step 12100:ghost-1-off 14700:ghost-1-on 15300:ghost-2 15900:ghost-2-frozen 16500:ghost-3 17000:ghost-4 17500:ghost-5 18000:ghost-6 19100:delay 19700:reverb 20300:eq-3 21000:eq-5 21600:setup 22200:system 22800:sequencer 24000:live-a 24600:live-b 28100:radio"
for b in fm1 smk37; do
  T=../$b
  if [ $b = smk37 ]; then D="-DBOARD_SMK37=1"; NAMES=$NAMES_smk37; else D=""; NAMES=$NAMES_fm1; fi
  cc -O2 -w -DDINGHY_HOST -DAPP_VER=\"2.2.7-3030\" $D -I$T/firmware/hal -I$T/firmware/src -I$T/firmware/gen -o ${TMPDIR:-/workspace/hv303-src-v226/tmp-work}/tb303_gui_$b $T/firmware/src/volt.c
  rm -f /tmp/gui_st.bin; HOST_STORE=/tmp/gui_st.bin ${TMPDIR:-/workspace/hv303-src-v226/tmp-work}/tb303_gui_$b "$OUT/$b" gui22_$b.txt > "$OUT/$b-gui.log"
  for nm in $NAMES; do
    t=${nm%%:*}; n=${nm#*:}
    python3 -c "
from PIL import Image; import sys
im = Image.open(sys.argv[1]); im.save(sys.argv[2]); im.resize((720, 720), Image.NEAREST).save(sys.argv[3])" \
      "$OUT/$b-$t.ppm" "$OUT/$b-$n-1x.png" "$OUT/$b-$n-3x.png"
  done
  rm -f "$OUT"/$b-*.ppm "$OUT"/$b.wav
done
ls "$OUT" | wc -l
