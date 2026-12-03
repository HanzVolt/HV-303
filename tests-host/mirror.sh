#!/bin/sh
# v1.3 screen mirror: run the host emulator with the mirror cases, decode its SysEx stream with fm1-base's
# fm1_mirror.py, compare with the screenshots, and also run fm1_mirror.py's own CLI (--from) on it
set -e
cd "$(dirname "$0")"
OUT=${OUT:-$(cd "$(dirname "$0")/.." && pwd)/renders/mirror}
TOOLS=${FM1_BASE_TOOLS:-/workspace/screen-mirror-research/fm1-base/tools}
mkdir -p "$OUT"; rm -f "$OUT"/*
rc=0
for b in fm1 smk37; do
  T=../$b
  if [ $b = smk37 ]; then D="-DBOARD_SMK37=1"; else D=""; fi
  cc -O2 -w -DDINGHY_HOST -DAPP_VER=\"1.4-3030\" $D -I$T/firmware/hal -I$T/firmware/src -I$T/firmware/gen -o /tmp/tb303_mirror_$b $T/firmware/src/volt.c
  /tmp/tb303_mirror_$b "$OUT/$b" mirror_$b.txt > "$OUT/$b-emulator.log"
  python3 mirror_check.py "$OUT/$b" $b "$OUT" || rc=1
  python3 "$TOOLS/fm1_mirror.py" "$OUT/$b-fm1_mirror-cli-3x.png" --from "$OUT/$b-mirror.syx" --scale 3
  for f in "$OUT"/$b-*.ppm; do python3 -c "
from PIL import Image; import sys; Image.open(sys.argv[1]).resize((720, 720), Image.NEAREST).save(sys.argv[1][:-4] + '-golden-3x.png')" "$f"; rm "$f"; done
  rm -f "$OUT/$b.wav"
done
ls "$OUT"
exit $rc
