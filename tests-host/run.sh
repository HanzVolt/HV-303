#!/bin/sh
# full-app host runs (tests/host.c fake board): FM-1 and SMK-37 Elite builds, screens (PPM -> PNG) and WAV
set -e
cd "$(dirname "$0")"
OUT=${OUT:-$(cd "$(dirname "$0")/.." && pwd)/renders/host}
mkdir -p "$OUT"
for b in fm1 smk37; do
  T=../$b
  if [ $b = smk37 ]; then D="-DBOARD_SMK37=1"; S=smk_demo.txt; else D=""; S=fm1_demo.txt; fi
  cc -O2 -w -DDINGHY_HOST -DAPP_VER=\"1.4-3030\" $D -I$T/firmware/hal -I$T/firmware/src -I$T/firmware/gen -o /tmp/tb303_host_$b $T/firmware/src/volt.c
  /tmp/tb303_host_$b "$OUT/$b" $S > "$OUT/$b.log"
done
for f in "$OUT"/*.ppm; do python3 -c "
from PIL import Image; import sys; Image.open(sys.argv[1]).save(sys.argv[1][:-4]+'.png')" "$f" && rm "$f"; done
ls "$OUT"
