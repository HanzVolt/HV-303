#!/bin/sh
# copy the shared TB-303 sources into both board trees (one source, two separate images)
set -e
cd "$(dirname "$0")"
python3 gen_tb303_tables.py > tb303_tables.h
python3 gen_skin_assets.py > tb303_skin_assets.h 2>/dev/null
python3 gen_large_assets.py > tb303_large_assets.h 2>/dev/null   # v1.6: the LARGE skin fonts and wordmarks
python3 gen_sh101_tables.py > tb303_sh101_tab.h              # v2.2.9: the SH-101 voice's tables (cited in docs/SH101.md)
python3 drums/gen_drum_patterns.py > tb303_drum_pat.h         # v1.4: the genre patterns and tables (cited sources)
[ -f tb303_drum_samples.h ] || python3 ../tools/import_drums.py --synth   # v1.4: the PLACEHOLDER kit unless Hans's is in
for t in ../fm1 ../smk37; do
  cp tb303_dsp.c tb303_seq.c tb303_app.c tb303_tables.h tb303_skin.c tb303_skin_assets.h tb303_large.c tb303_slider.c tb303_large_assets.h tb303_mirror.c tb303_knob.h volt.c \
     tb303_clock.c tb303_drums.c tb303_sh101.c tb303_sh101_tab.h tb303_pad.c tb303_fx.c tb303_live.c tb303_radio.c tb303_zone.h tb303_agc.h tb303_drum_pat.h tb303_drum_samples.h "$t/firmware/src/"
done
cp tb303_drum_samples_fm1.h ../fm1/firmware/src/   # v2.2 robot room: the kit with its PCM16 sounds lossless (tools/fm1_kit.py); both boards use it
cp tb303_drum_samples_fm1.h ../smk37/firmware/src/
cp tb303_robot.h tb303_robot.c tb303_robot_data.h ../fm1/firmware/src/    # v2.2 robot DJ (both boards; -DTB_ROBOT=0 builds without it)
cp tb303_robot.h tb303_robot.c tb303_robot_data.h ../smk37/firmware/src/
