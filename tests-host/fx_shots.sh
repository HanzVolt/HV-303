#!/bin/sh
# v2.0 FX / EQ page pictures from the firmware's own draw code (host board model), LARGE skin, 3x nearest, both boards:
# DELAY (OFF, then MIX up = on), REVERB (OFF, then 303 SEND up), 303 EQ 1/3 (flat = OFF, then bands moved), 2/3, 3/3.
# v2.2: FX = DELAY 1/5 (first page), REVERB 2/5, 303 EQ 3/5, 4/5, 5/5 (the DEVILFISH pages moved to HOME).
# Out: renders/fx/<board>-*.png and (FM-1) docs/manual-img/large-delay.png etc. Nothing leaves the box.
set -e
cd "$(dirname "$0")"
OUT=${FX_SHOTS:-$(cd "$(dirname "$0")/.." && pwd)/renders/fx}; M=../docs/manual-img; W=/tmp/fxshots; mkdir -p $OUT $W; rm -f $W/*
for b in fm1 smk37; do
  D=""; [ $b = smk37 ] && D="-DBOARD_SMK37=1"
  cc -O2 -w -DDINGHY_HOST -DAPP_VER=\"2.2.5-3030\" $D -I../$b/firmware/hal -I../$b/firmware/src -I../$b/firmware/gen -o $W/h_$b ../$b/firmware/src/volt.c
  FX=2; PLAY=12; ENC=0; K1=2; K2=3; K3=4; K4=5
  [ $b = smk37 ] && { FX=14; PLAY=16; ENC=1; K1=4; K2=5; K3=6; K4=7; }
  printf "100 btn $FX\n1000 shot\n1100 enc $K3 30\n1200 enc $K2 6\n1800 shot\n" > $W/s_$b.txt
  printf "1900 enc $ENC 1\n2500 shot\n2600 enc $K3 25\n2700 enc $K4 12\n3300 shot\n" >> $W/s_$b.txt
  printf "3400 enc $ENC 1\n4000 shot\n4100 enc $K1 4\n4200 enc $K2 -3\n4300 enc $K3 2\n4400 enc $K4 -2\n5000 shot\n" >> $W/s_$b.txt
  printf "5100 enc $ENC 1\n5200 enc $K1 1\n5300 enc $K2 -3\n5400 enc $K3 2\n5500 enc $K4 3\n6100 shot\n" >> $W/s_$b.txt
  printf "6200 enc $ENC 1\n6300 enc $K1 2\n6400 enc $K2 4\n7000 shot\n7100 end\n" >> $W/s_$b.txt
  rm -f $W/st.bin; HOST_STORE=$W/st.bin TB_SKIN=1 $W/h_$b $W/x_$b $W/s_$b.txt > $W/x_$b.log
  for p in "1000 delay-off" "1800 delay" "2500 reverb-off" "3300 reverb" "4000 eq1-off" "5000 eq1" "6100 eq2" "7000 eq3"; do
    set -- $p
    python3 -c "
from PIL import Image; import sys; i = Image.open(sys.argv[1]); i.resize((i.width * 3, i.height * 3), Image.NEAREST).save(sys.argv[2])" $W/x_$b-$1.ppm $OUT/$b-large-$2.png
    [ $b = fm1 ] && cp $OUT/$b-large-$2.png $M/large-$2.png
  done
  grep "fx cfg" $W/x_$b.log | sed "s/^/$b /"
done
ls -la $OUT
