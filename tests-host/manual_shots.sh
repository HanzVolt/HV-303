#!/bin/sh
# v1.9 manual pictures (docs/manual-img/) from the firmware's own draw code on the host board model (FM-1), 3x nearest:
# CLASSIC (TB_SKIN=0): home-panel, devilfish-panel, ext-panel (HV-303 lettering); LARGE (TB_SKIN=1):
# large-home, large-devilfish, large-display, large-ext, and EVOLVE 3/3 (now with PAD LINK) (large-evolve-off, large-evolve-on, large-evolve-auto8).
# v2.1: the GHOST pages come from v21_checks.sh (renders/ghost/, run it first): ghost-*.png (FM-1) and ghost-smk-5/6 (SMK-37 Elite).
set -e
cd "$(dirname "$0")"
M=../docs/manual-img; W=/tmp/mshots; mkdir -p $W; rm -f $W/*
cc -O2 -w -DDINGHY_HOST -DAPP_VER=\"2.1.1-3030\" -I../fm1/firmware/hal -I../fm1/firmware/src -I../fm1/firmware/gen -o $W/h ../fm1/firmware/src/volt.c
printf '400 shot\n600 btn 7\n2400 shot\n2500 btn 2\n2600 btn 12\n3400 shot\n3500 btn 12\n3600 btn 2\n3700 btn 2\n3800 btn 7\n3900 btn 5\n4000 btn 5\n4100 btn 5\n5800 shot\n5900 end\n' > $W/s.txt
TB_SKIN=0 $W/h $W/c $W/s.txt > /dev/null; TB_SKIN=1 $W/h $W/l $W/s.txt > /dev/null
TB_SKIN=0 $W/h $W/ce cubase_clock.txt > /dev/null; TB_SKIN=1 $W/h $W/le cubase_clock.txt > /dev/null
# ACID GEN 3/3 EVOLVE: ARP, SELECT, SELECT, shot OFF; K1 +1, shot ON; K3 +2, shot AUTO 8
printf '100 btn 10
200 enc 0 1
300 enc 0 1
800 shot
900 enc 2 1
1600 shot
1700 enc 4 2
2400 shot
2500 end
' > $W/e.txt
TB_SKIN=1 $W/h $W/e $W/e.txt > /dev/null
x3() { python3 -c "
from PIL import Image; import sys; Image.open(sys.argv[1]).resize((720, 720), Image.NEAREST).save(sys.argv[2])" "$1" "$2"; }
x3 $W/c-400.ppm $M/home-panel.png; x3 $W/c-3400.ppm $M/devilfish-panel.png; x3 $W/ce-3000.ppm $M/ext-panel.png
x3 $W/l-400.ppm $M/large-home.png; x3 $W/l-2400.ppm $M/large-devilfish.png; x3 $W/l-5800.ppm $M/large-display.png
x3 $W/l-3400.ppm $M/large-devilfish-1.png; x3 $W/le-3000.ppm $M/large-ext.png
G=../renders/ghost; rm -f $M/large-pad1-off.png $M/large-pad1-on.png $M/large-pad2.png $M/large-pad3.png
for n in ghost1-off ghost1-on ghost2 ghost3 ghost4 ghost2-frozen; do cp $G/fm1-large-$n@3x.png $M/$n.png; done
cp $G/smk37-large-ghost5@3x.png $M/ghost-smk-5.png; cp $G/smk37-large-ghost6@3x.png $M/ghost-smk-6.png
x3 $W/e-800.ppm $M/large-evolve-off.png; x3 $W/e-1600.ppm $M/large-evolve-on.png; x3 $W/e-2400.ppm $M/large-evolve-auto8.png
ls -la $M
