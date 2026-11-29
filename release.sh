#!/bin/sh
# Rebuild both boards (separate images), score, run all host checks and renders, package, derive and check flash pages.
# Nothing is flashed and nothing leaves the box.
set -e
cd "$(dirname "$0")"
R=release; D=$(date +%Y%m%d); DT=$(date "+%-d %b %Y")
export TB303_VER=1.9-3030
V=v1.9
FM1_ID=FM-1_3030; SMK_ID="SMK-37 Elite_3030"
rm -rf $R/fm1 $R/smk37 $R/logs; mkdir -p $R/fm1 $R/smk37 $R/logs renders/dsp
TB303_ID=$FM1_ID ./score.sh fm1 > $R/logs/build-fm1.txt 2>&1
TB303_ID="$SMK_ID" ./score.sh smk37 > $R/logs/build-smk37.txt 2>&1
cp fm1/build/volt.fwsc $R/fm1/TB303-FM1-3030-$V-$D.fwsc; cp fm1/build/volt.bin fm1/build/volt.dis fm1/build/flash_account.txt $R/fm1/ 2>/dev/null || true
cp smk37/build/volt-smk37-elite.fwsc $R/smk37/TB303-SMK37-Elite-3030-$V-$D.fwsc; cp smk37/build/volt.bin smk37/build/volt.dis $R/smk37/
(cd fm1 && python3 tools/measure_flash.py build/volt.fwsc build/volt.bin > /dev/null && cp build/flash_account.txt ../$R/fm1/)
(cd smk37 && python3 tools/measure_flash.py build/volt-smk37-elite.fwsc build/volt.bin > /dev/null && cp build/flash_account.txt ../$R/smk37/)
(cd fm1 && python3 ds-tools/ref_score_tb303.py ../$R/fm1/volt.dis) > $R/logs/score-fm1.txt
(cd smk37 && python3 ds-tools/ref_score_tb303.py ../$R/smk37/volt.dis) > $R/logs/score-smk37.txt
gcc -O2 -Wall -std=c11 -o /tmp/test_tb303 common/host/test_tb303.c -lm
/tmp/test_tb303 renders/dsp > renders/dsp/test_tb303.log
gcc -O2 -Wall -Wno-unused-function -std=c11 -DOTA_IDENTITY='"FM-1_3030"' -I fm1/firmware/src -o /tmp/test_mirror_fm1 common/host/test_mirror.c
gcc -O2 -Wall -Wno-unused-function -std=c11 -DBOARD_SMK37=1 -DOTA_IDENTITY='"SMK-37 Elite_3030"' -I smk37/firmware/src -o /tmp/test_mirror_smk37 common/host/test_mirror.c
(/tmp/test_mirror_fm1; /tmp/test_mirror_smk37) > $R/logs/test-mirror.txt
tests-host/mirror.sh > $R/logs/mirror.txt
gcc -O2 -Wall -std=c11 -o /tmp/test_knob common/host/test_knob.c
/tmp/test_knob > $R/logs/test-knob.txt
tests-host/run.sh > $R/logs/host-app.txt
tests-host/gui.sh > $R/logs/gui-shots.txt
(cd common && gcc -O2 -Wall -Wno-unused-function -std=c11 -o /tmp/test_clock host/test_clock.c -lm && /tmp/test_clock) > $R/logs/test-clock.txt
python3 tools/import_drums.py --wav /workspace/tb303-research/drum-samples --map tools/drum_kit_map.txt --room-from both --reserve 1536 --reserve-smk37 7168 --check --out /tmp/tbd_check.h > $R/logs/drum-samples-budget.txt
cmp /tmp/tbd_check.h common/tb303_drum_samples.h   # the shipped kit is the one the map makes
# (v1.7: FM-1 reserve 4,096 B, SMK-37 7,168 B. v1.8: Hans set the FM-1 reserve to 1,536 B so EVOLVE fits with the
#  v1.5 kit kept byte for byte; the SMK-37 reserve stays 7,168 B.)
tests-host/v14_checks.sh > $R/logs/v14-checks.txt
tests-host/v15_checks.sh > $R/logs/v15-checks.txt
tests-host/v16_checks.sh > $R/logs/v16-checks.txt     # v1.6: the LARGE skin, DISPLAY, the skin in the save, fit, sound unchanged
tests-host/v17_checks.sh > $R/logs/v17-checks.txt     # v1.7: pad OFF by default, old saves, ON/OFF save, audio, GENERATE / LOCK, shots
tests-host/v18_checks.sh > $R/logs/v18-checks.txt     # v1.8: EVOLVE off by default, v4->v5, undo, pattern-end, bit-identical, 3/3 shots
tests-host/v19_checks.sh > $R/logs/v19-checks.txt     # v1.9 SCENES: pad OFF identical, v5/v4 -> v6 mapping, v6 round trip, RIFF follows the notes / EVOLVE / ACID GEN, PAD LINK, STOP
tests-host/manual_shots.sh > $R/logs/manual-shots.txt  # v1.9: the manual's screen pictures, including EVOLVE 3/3
python3 tools-release/make_flash_page_tb303.py fm1 $R/fm1/TB303-FM1-3030-$V-$D.fwsc $R/fm1/volt.bin $R/fm1/TB303-Flash-FM1-3030-$V-$D.html "$FM1_ID" $TB303_VER "$DT" > $R/logs/page-fm1.txt
python3 tools-release/make_flash_page_tb303.py smk37 $R/smk37/TB303-SMK37-Elite-3030-$V-$D.fwsc $R/smk37/volt.bin $R/smk37/TB303-Flash-SMK37-Elite-3030-$V-$D.html "$SMK_ID" $TB303_VER "$DT" > $R/logs/page-smk37.txt
for b in fm1/TB303-Flash-FM1-3030-$V-$D smk37/TB303-Flash-SMK37-Elite-3030-$V-$D; do
  timeout 120 node fm1/ds-tools/headless-check.mjs $PWD/$R/$b.html > $R/logs/headless-$(basename $b).json
done
# the manual (docs/MANUAL.md -> PDF; the builder names it from TB303_VER)
rm -f $R/TB303-3030-$V-Manual.pdf; python3 /workspace/manual-build/build_manual.py > /dev/null; test -s $R/TB303-3030-$V-Manual.pdf
cp docs/CONTROLS.md fm1/docs/; cp docs/CONTROLS.md smk37/docs/
(cd $R && sha256sum fm1/*.fwsc fm1/volt.bin fm1/*.html smk37/*.fwsc smk37/volt.bin smk37/*.html TB303-3030-$V-Manual.pdf > SHA256SUMS)
cat $R/logs/score-fm1.txt $R/logs/score-smk37.txt | grep -E "SCORE|DRUM LINE|PAD LINE"
grep -E "PASS,|FAIL" renders/dsp/test_tb303.log | tail -3
grep -h simsum $R/logs/headless-*.json
grep -E "PASS|FAIL" $R/logs/test-mirror.txt $R/logs/mirror.txt $R/logs/test-knob.txt | tail -8
grep -E "PASS,|FAIL" $R/logs/test-clock.txt | tail -2
grep -E "FITS|OVER" $R/logs/drum-samples-budget.txt
grep -E "^(PASS|FAIL)|ALL PASS" $R/logs/v14-checks.txt
grep -E "^(PASS|FAIL)|ALL PASS" $R/logs/v15-checks.txt
grep -E "^(PASS|FAIL)|ALL PASS" $R/logs/v16-checks.txt
grep -E "^(PASS|FAIL)|ALL PASS" $R/logs/v17-checks.txt
grep -E "^(PASS|FAIL)|ALL PASS" $R/logs/v18-checks.txt
grep -E "^(PASS|FAIL)|ALL PASS" $R/logs/v19-checks.txt
cat $R/SHA256SUMS
