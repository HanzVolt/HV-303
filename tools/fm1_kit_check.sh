#!/bin/sh
# v2.2 FM-1 kit check: regenerate tb303_drum_samples_fm1.h from the shared kit (must be the shipped one), then decode every
# lossless sound with the firmware's own decoder and compare with the shared kit (common/host/test_fm1_kit.c).
set -e
cd "$(dirname "$0")/.."
W=${FM1KIT_DIR:-/tmp/fm1kit}; rm -rf $W; mkdir -p $W
python3 tools/fm1_kit.py --out $W/regen.h > $W/kit.txt
cmp $W/regen.h common/tb303_drum_samples_fm1.h
python3 - common/tb303_drum_samples.h $W/kit_shared.h <<'PY'
import sys, re
s = open(sys.argv[1]).read()
s = "\n".join(l for l in s.split("\n") if not l.startswith(("#define", "#ifndef", "#endif", "#include")))
s = re.sub(r'\b(TBD_(?!NSMP\b|FMT_)[A-Za-z0-9_]+|tbd_smp_t)\b', r'\1_SH', s)
open(sys.argv[2], 'w').write(s)
PY
cp common/tb303_drum_samples_fm1.h $W/kit_fm1.h
python3 - common/tb303_drums.c $W/dec_extract.c <<'PY'
import sys, re
s = open(sys.argv[1]).read()
v = re.search(r'typedef struct \{\n    const uint8_t \*d; uint32_t n, ip.*?\} tbd_voice_t;\n', s, re.S).group(0)
b = s.index('#ifdef TBD_FMT_LL\n/* v2.2 FM-1: one block'); e = s.index('\n}\n', s.index('int32_t tbd_dec(tbd_voice_t *v)')) + 3
open(sys.argv[2], 'w').write(v + s[b:e])
PY
gcc -O2 -Wall -Wno-unused-function -Wno-unused-variable -std=gnu11 -I $W -o $W/test_fm1_kit common/host/test_fm1_kit.c
$W/test_fm1_kit
