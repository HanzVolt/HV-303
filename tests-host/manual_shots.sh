#!/bin/sh
# v2.2 manual pictures (docs/manual-img/) from the firmware's own draw code on the host board model, LARGE skin (the only one), 3x nearest.
# gui.sh (renders/gui/) gives the page shots, fx_shots.sh the DELAY / REVERB / 303 EQ ones (it writes its FM-1 pictures into manual-img itself),
# the Cubase script (translated to the v2.2 navigation) the EXT picture; the drum-pages sheet (v1.4) is kept as it is.
set -e
cd "$(dirname "$0")"
M=../docs/manual-img; G=../renders/gui
./gui.sh > /dev/null
./fx_shots.sh > /dev/null
cp $G/fm1-home-3x.png $M/large-home.png
cp $G/fm1-devilfish-home-3x.png $M/large-devilfish.png
cp $G/fm1-devilfish-3-playing-3x.png $M/large-devilfish-1.png
cp $G/fm1-edit-notes-3x.png $M/step-edit.png
cp $G/fm1-evolve-3-3x.png $M/large-evolve-off.png; cp $G/fm1-evolve-3-on-3x.png $M/large-evolve-on.png; cp $G/fm1-evolve-3-auto8-3x.png $M/large-evolve-auto8.png
cp $G/fm1-ghost-1-off-3x.png $M/ghost1-off.png; cp $G/fm1-ghost-1-on-3x.png $M/ghost1-on.png; cp $G/fm1-ghost-2-3x.png $M/ghost2.png
cp $G/fm1-ghost-2-frozen-3x.png $M/ghost2-frozen.png; cp $G/fm1-ghost-3-3x.png $M/ghost3.png; cp $G/fm1-ghost-4-3x.png $M/ghost4.png
cp $G/smk37-ghost-5-3x.png $M/ghost-smk-5.png; cp $G/smk37-ghost-6-3x.png $M/ghost-smk-6.png
cp $G/fm1-live-a-3x.png $M/live-a.png; cp $G/fm1-live-b-3x.png $M/live-b.png; cp $G/fm1-radio-3x.png $M/radio.png
python3 - <<'PY'
from PIL import Image
a = Image.open('../renders/gui/fm1-devilfish-5-bass-3x.png').resize((480, 480), Image.NEAREST)
b = Image.open('../renders/gui/fm1-devilfish-5-bass-off-3x.png').resize((480, 480), Image.NEAREST)
s = Image.new('RGB', (960, 480)); s.paste(a, (0, 0)); s.paste(b, (480, 0)); s.save('../docs/manual-img/bass-onoff.png')
PY
W=/tmp/mshots; mkdir -p $W; rm -f $W/*
cc -O2 -w -DDINGHY_HOST -DAPP_VER=\"2.2.5-3030\" -I../fm1/firmware/hal -I../fm1/firmware/src -I../fm1/firmware/gen -o $W/h ../fm1/firmware/src/volt.c
python3 translate_nav.py fm1 cubase_clock.txt $W/ce.txt
rm -f $W/st.bin; HOST_STORE=$W/st.bin $W/h $W/ce $W/ce.txt > /dev/null
python3 -c "
from PIL import Image; Image.open('$W/ce-3000.ppm').resize((720, 720), Image.NEAREST).save('$M/large-ext.png')"
rm -f $M/home-panel.png $M/devilfish-panel.png $M/ext-panel.png $M/large-display.png $M/bass-page.png
ls $M | wc -l
