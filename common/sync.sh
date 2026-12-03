#!/bin/sh
# copy the shared TB-303 sources into both board trees (one source, two separate images)
set -e
cd "$(dirname "$0")"
python3 gen_tb303_tables.py > tb303_tables.h
python3 gen_skin_assets.py > tb303_skin_assets.h 2>/dev/null
python3 gen_large_assets.py > tb303_large_assets.h 2>/dev/null   # v1.6: the LARGE skin fonts and wordmarks
python3 drums/gen_drum_patterns.py > tb303_drum_pat.h         # v1.4: the genre patterns and tables (cited sources)
[ -f tb303_drum_samples.h ] || python3 ../tools/import_drums.py --synth   # v1.4: the PLACEHOLDER kit unless Hans's is in
for t in ../fm1 ../smk37; do
  cp tb303_dsp.c tb303_seq.c tb303_app.c tb303_tables.h tb303_skin.c tb303_skin_assets.h tb303_large.c tb303_large_assets.h tb303_mirror.c tb303_knob.h volt.c \
     tb303_clock.c tb303_drums.c tb303_pad.c tb303_fx.c tb303_drum_pat.h tb303_drum_samples.h "$t/firmware/src/"
done
