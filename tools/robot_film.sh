#!/bin/sh
# v2.2 robot: a device-accurate film of RADIO on the SMK-37 Elite or the FM-1 (BOARD=fm1; default smk37) (preview only; nothing here goes into a build).
# The SMK-37 host build of this tree with the screen's SPI bus modelled (tools/robot_host_spi.py: 12 MHz, 16 bits a pixel, a strip's
# pixels land when its DMA ends, the main loop waits for the bus as lcd_blit does), core 1 taking RB_C1_ROWS plate rows a block,
# filmed at 30 fps from the panel's own pixels, with the build's own audio.  usage: robot_film.sh OUT.mp4 [END_MS] [START_MS]
set -e
BD=${BOARD:-smk37}; OUT=$1; END=${2:-75000}; SS=${3:-0}
R=$(cd "$(dirname "$0")/.." && pwd); T=$(mktemp -d /tmp/rbfilm.XXXX)
"$R/common/sync.sh" > /dev/null
cp -r "$R/$BD/firmware" "$R/$BD/tests" "$T/"
python3 "$R/tools/robot_host_spi.py" "$T/tests/host.c"
cc -O2 -w -DDINGHY_HOST -DAPP_VER=\"2.2.5-3030\" $([ $BD = smk37 ] && echo -DBOARD_SMK37=1) -I$T/firmware/hal -I$T/firmware/src -I$T/firmware/gen -o $T/smk $T/firmware/src/volt.c -lm
if [ $BD = fm1 ]; then K="12 7 0 1"; else K="16 10 4 5"; fi; set -- $K
printf "300 btn $1\n2000 btndown $2\n2600 btnup $2\n3000 btn $3\n3200 btn $4\n$END end\n" > $T/show.txt
HOST_STORE= RB_C1_ROWS=${RB_C1_ROWS:-6} RADIO_LOG=$T/radio.log RV_PIPE=$T/film.mkv $T/smk $T/f $T/show.txt 30 2>&1 | tee $T/all.log | grep -E "^(SPI|robot):" | tee $T/stats.txt
ffmpeg -loglevel error -y -ss $(awk "BEGIN{print $SS/1000}") -i $T/film.mkv -ss $(awk "BEGIN{print $SS/1000}") -i $T/f.wav -vf "scale=720:720:flags=neighbor" -c:v libx264 -pix_fmt yuv420p -crf 16 -c:a aac -b:a 192k -shortest "$OUT"
cp $T/stats.txt "${OUT%.mp4}-stats.txt"; cp $T/radio.log "${OUT%.mp4}-radio.log"
echo "film: $OUT ($T)"
