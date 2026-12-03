#!/bin/sh
# HV-303 skin screenshots on the host board model (tests/host.c): each skin on each device, upscaled 3x (nearest)
# v1.7: CLASSIC (TB_SKIN=0) and LARGE (TB_SKIN=1: gui_large_<board>.txt -> large-*), including the pad pages
set -e
cd "$(dirname "$0")"
OUT=${OUT:-$(cd "$(dirname "$0")/.." && pwd)/renders/gui}
mkdir -p "$OUT"; rm -f "$OUT"/*.png "$OUT"/*.ppm
NAMES="400:original-stopped 1300:original-playing-reso-turned 3300:devilfish-playing-df-page 3600:devilfish-overdrive-turned 4200:devilfish-step-edit 6200:original-playing-home"
LNAMES="400:home 2400:devilfish-home 3000:devilfish-1-playing 3500:devilfish-2-playing 4000:devilfish-3-playing 6000:display 6500:step-edit 7300:drums-playing 8300:drum-step 9000:pad1-off 9600:pad1-on 10200:pad2"
for b in fm1 smk37; do
  T=../$b
  if [ $b = smk37 ]; then D="-DBOARD_SMK37=1"; else D=""; fi
  cc -O2 -w -DDINGHY_HOST -DAPP_VER=\"1.9.1-3030\" $D -I$T/firmware/hal -I$T/firmware/src -I$T/firmware/gen -o /tmp/tb303_gui_$b $T/firmware/src/volt.c
  TB_SKIN=0 /tmp/tb303_gui_$b "$OUT/$b" gui_$b.txt > "$OUT/$b-gui.log"
  for nm in $NAMES; do
    t=${nm%%:*}; n=${nm#*:}
    python3 -c "
from PIL import Image; import sys
im = Image.open(sys.argv[1]); im.save(sys.argv[2]); im.resize((720, 720), Image.NEAREST).save(sys.argv[3])" \
      "$OUT/$b-$t.ppm" "$OUT/$b-$n-1x.png" "$OUT/$b-$n-3x.png"
    rm -f "$OUT/$b-$t.ppm"
  done
  rm -f "$OUT"/$b-*.ppm "$OUT"/$b.wav
  TB_SKIN=1 /tmp/tb303_gui_$b "$OUT/$b-L" gui_large_$b.txt > "$OUT/$b-gui-large.log"
  for nm in $LNAMES; do
    t=${nm%%:*}; n=${nm#*:}
    python3 -c "
from PIL import Image; import sys
im = Image.open(sys.argv[1]); im.save(sys.argv[2]); im.resize((720, 720), Image.NEAREST).save(sys.argv[3])" \
      "$OUT/$b-L-$t.ppm" "$OUT/$b-large-$n-1x.png" "$OUT/$b-large-$n-3x.png"
  done
  rm -f "$OUT"/$b-L-*.ppm "$OUT"/$b-L.wav
done
ls "$OUT"
