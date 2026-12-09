#!/bin/sh
# Rebuild both boards (separate images), score, run all host checks and renders, package, derive and check flash pages.
# Nothing is flashed and nothing leaves the box.
set -e
cd "$(dirname "$0")"
# Throwaway test/render temps may be redirected (official v22: TMPDIR=/var/tmp/hv303-v22c).
# Source, logs, images and the release/ package stay in this tree.
mkdir -p logs images
: "${TMPDIR:=$PWD/tmp-work}"
: "${V22C_DIR:=$PWD/tmp-work/v22c}"
mkdir -p "$TMPDIR" "$V22C_DIR"
export TMPDIR V22C_DIR
R=release; D=$(TZ=America/New_York date +%Y%m%d); DT=$(TZ=America/New_York date "+%-d %b %Y")
export TB303_VER=2.2.10-3030
V=v2.2.10   # (v2.2.10: the SH-101 pages as a dark slider panel with the real panel names and the HV-101 wordmark, FM-1 font data packed 1 bit a pixel (-6,128 B, text pixels identical); v2.2.9: the SH-101 voice, off by default; v2.2.8: RADIO MIX, FX in RADIO; v2.2.7: RADIO drum mix; v2.2.6: the SETUP plate shows the whole version, v2.2.7-3030, when it fits (tb_title ladder); file names carry the version and the date)
FM1_ID=FM-1_3030; SMK_ID="SMK-37 Elite_3030"
case "$(cd $R 2>/dev/null && pwd -P)" in /workspace/hv303-v2/*) echo "refusing to write into the v2.0 tree"; exit 1;; esac   # (v2.1 / v2.1.1: this worktree's own release/ only)
rm -rf $R/fm1 $R/smk37 $R/logs; mkdir -p $R/fm1 $R/smk37 $R/logs renders/dsp
TB303_ID=$FM1_ID ./score.sh fm1 > $R/logs/build-fm1.txt 2>&1
TB303_ID="$SMK_ID" ./score.sh smk37 > $R/logs/build-smk37.txt 2>&1
# durable copies (build/ can be emptied on a box refresh)
mkdir -p images/fm1 images/smk37
cp -a fm1/build/volt.bin fm1/build/volt.fwsc fm1/build/volt.dis fm1/build/flash_account.txt images/fm1/ 2>/dev/null || true
cp -a smk37/build/volt.bin smk37/build/volt-smk37-elite.fwsc smk37/build/volt.dis smk37/build/flash_account.txt images/smk37/ 2>/dev/null || true
cp fm1/build/volt.fwsc $R/fm1/TB303-FM1-3030-$V-$D.fwsc; cp fm1/build/volt.bin fm1/build/volt.dis fm1/build/flash_account.txt $R/fm1/ 2>/dev/null || true
cp smk37/build/volt-smk37-elite.fwsc $R/smk37/TB303-SMK37-Elite-3030-$V-$D.fwsc; cp smk37/build/volt.bin smk37/build/volt.dis $R/smk37/
(cd fm1 && python3 tools/measure_flash.py build/volt.fwsc build/volt.bin > /dev/null && cp build/flash_account.txt ../$R/fm1/)
(cd smk37 && python3 tools/measure_flash.py build/volt-smk37-elite.fwsc build/volt.bin > /dev/null && cp build/flash_account.txt ../$R/smk37/)
# v2.1: the reserves checked on the images themselves (import_drums --check alone could report FITS by shrinking the kit)
F=$(stat -c %s $R/fm1/volt.bin); S=$(stat -c %s $R/smk37/volt.bin)
grep -q 'APP_SLOT     0x8dfbc (581564)' $R/fm1/flash_account.txt
[ $((F + 1024)) -le 581564 ] && [ $((S + 7168)) -le 619520 ]
echo "reserve FM-1 $((581564 - F)) B (>= 1024), SMK-37 Elite $((619520 - S)) B (>= 7168)" > $R/logs/reserve.txt
(cd fm1 && python3 ds-tools/ref_score_tb303.py ../$R/fm1/volt.dis) > $R/logs/score-fm1.txt
(cd smk37 && python3 ds-tools/ref_score_tb303.py ../$R/smk37/volt.dis) > $R/logs/score-smk37.txt
gcc -O2 -Wall -std=c11 -o $TMPDIR/test_tb303 common/host/test_tb303.c -lm
$TMPDIR/test_tb303 renders/dsp > renders/dsp/test_tb303.log
gcc -O2 -Wall -Wno-unused-function -std=c11 -DOTA_IDENTITY='"FM-1_3030"' -I fm1/firmware/src -o $TMPDIR/test_mirror_fm1 common/host/test_mirror.c
gcc -O2 -Wall -Wno-unused-function -std=c11 -DBOARD_SMK37=1 -DOTA_IDENTITY='"SMK-37 Elite_3030"' -I smk37/firmware/src -o $TMPDIR/test_mirror_smk37 common/host/test_mirror.c
($TMPDIR/test_mirror_fm1; $TMPDIR/test_mirror_smk37) > $R/logs/test-mirror.txt
tests-host/mirror.sh > $R/logs/mirror.txt
gcc -O2 -Wall -std=c11 -o $TMPDIR/test_knob common/host/test_knob.c
$TMPDIR/test_knob > $R/logs/test-knob.txt
(cd common && gcc -O2 -Wall -Wno-unused-function -Wno-attributes -std=gnu11 -o $TMPDIR/test_sh101 host/test_sh101.c -lm && $TMPDIR/test_sh101) > $R/logs/test-sh101.txt   # v2.2.9: the SH-101 voice alone (pitch, aliasing, ladder, ADSR, tails, lane, save)
tests-host/run.sh > $R/logs/host-app.txt
tests-host/gui.sh > $R/logs/gui-shots.txt
python3 tests-host/pages225.py > $R/logs/pages225.txt   # v2.2.5: every page of both boards (new names, hints) + sheets
(cd common && gcc -O2 -Wall -Wno-unused-function -std=c11 -o $TMPDIR/test_clock host/test_clock.c -lm && $TMPDIR/test_clock) > $R/logs/test-clock.txt
python3 tools/import_drums.py --wav /workspace/tb303-research/drum-samples --map tools/drum_kit_map.txt --room-from both --reserve 1024 --reserve-smk37 7168 --check --out $TMPDIR/tbd_check.h > $R/logs/drum-samples-budget.txt
# (v2.2.5: this cmp is retired as a gate. Since v2.2 both boards build the lossless kit (tb303_drum_samples_fm1.h, 296,939 B), so the budget tool, which sizes the kit from the
#  last build's map, now proposes a smaller ADPCM mix than the shared header; the kit files are unchanged byte for byte (git diff) and fm1_kit_check below proves every sound decodes exactly.)
cmp $TMPDIR/tbd_check.h common/tb303_drum_samples.h > $R/logs/kit-cmp-note.txt 2>&1 || echo "NOTE: the budget tool's proposal differs from the shipped kit (expected since v2.2: both boards store the kit losslessly); kit headers unchanged: $(git diff --stat -- common/tb303_drum_samples.h common/tb303_drum_samples_fm1.h | wc -l) changed lines" >> $R/logs/kit-cmp-note.txt
FM1KIT_DIR=$TMPDIR/fm1kit tools/fm1_kit_check.sh > $R/logs/fm1-kit.txt   # v2.2 FM-1: its kit is the shared one stored losslessly (every sound decodes exactly)
# (v1.7: FM-1 reserve 4,096 B, SMK-37 7,168 B. v1.8: Hans set the FM-1 reserve to 1,536 B so EVOLVE fits with the
#  v1.5 kit kept byte for byte; the SMK-37 reserve stays 7,168 B. v2.1: Hans lowered the FM-1 reserve to 1,024 B for GHOST.)
gcc -O2 -Wall -Wno-unused-function -std=gnu11 -Dtb_comp_force=0 -o $TMPDIR/test_fx common/host/test_fx.c -lm && $TMPDIR/test_fx > $R/logs/test-fx.txt   # v2.0: the EQ / delay / reverb DSP
gcc -O1 -fsanitize=undefined -fno-sanitize-recover=all -w -I. -Dtb_comp_force=0 -o $TMPDIR/fx_stress common/host/test_fx_stress.c && $TMPDIR/fx_stress > $R/logs/test-fx-stress.txt   # v2.0: full-scale, extreme knobs, UBSan (no signed overflow)
tests-host/v22_checks.sh > $R/logs/v22-checks.txt      # v2.2: sound = v2.1.1 (translated navigation, NO_AGC / no TWEAK), old saves, auto-gain numbers, PAD DUCK, LIVE, RADIO (full show, hand-back), titles and fit
# (v14..v18, v20 and v21 checks are retired: they drove the v1.x-v2.1 navigation and the CLASSIC skin; v22_checks.sh redoes their jobs against v2.1.1)
tests-host/v211_checks.sh > $R/logs/v211-checks.txt    # v2.1.1: the tone after accented notes is gone: idle zeros, a constant line after STOP (no FX, strong FX), the old drain still shows it, no-accent audio unchanged
gcc -O2 -Wall -Wno-unused-function -Wno-attributes -std=gnu11 -I common -o $TMPDIR/test_tail common/host/test_tail.c -lm && $TMPDIR/test_tail > $R/logs/test-tail.txt                                   # v2.1.1: 120 random-knob trials: nothing sounds 15 s after STOP
gcc -O2 -Wall -Wno-unused-function -Wno-attributes -std=gnu11 -DTB_LEGACY_ACC_DRAIN=1 -I common -o $TMPDIR/test_tail_legacy common/host/test_tail.c -lm && $TMPDIR/test_tail_legacy >> $R/logs/test-tail.txt   # (the old drain must be found: the test can see the tone)
tests-host/fx_shots.sh > $R/logs/fx-shots.txt          # v2.0: DELAY / REVERB / EQ pictures (LARGE, 3x) for both boards + the manual
tests-host/manual_shots.sh > $R/logs/manual-shots.txt  # v1.9: the manual's screen pictures, including EVOLVE 3/3 (v2.1: + the GHOST pages from v21_checks.sh)
python3 tools-release/make_flash_page_tb303.py fm1 $R/fm1/TB303-FM1-3030-$V-$D.fwsc $R/fm1/volt.bin $R/fm1/TB303-Flash-FM1-3030-$V-$D.html "$FM1_ID" $TB303_VER "$DT" > $R/logs/page-fm1.txt
python3 tools-release/make_flash_page_tb303.py smk37 $R/smk37/TB303-SMK37-Elite-3030-$V-$D.fwsc $R/smk37/volt.bin $R/smk37/TB303-Flash-SMK37-Elite-3030-$V-$D.html "$SMK_ID" $TB303_VER "$DT" > $R/logs/page-smk37.txt
# v2.1: the streamlined page (TCM-18's v2.0 template, copied into this tree and given the v2.1 text) is derived from the standard page
python3 tools-release/make_flash_page_streamlined.py fm1 $R/fm1/TB303-Flash-FM1-3030-$V-$D.html $R/fm1/HV-303-Flash-FM1-3030-$V.html > $R/logs/page-streamlined-fm1.txt
python3 tools-release/make_flash_page_streamlined.py smk37 $R/smk37/TB303-Flash-SMK37-Elite-3030-$V-$D.html $R/smk37/HV-303-Flash-SMK37-Elite-3030-$V.html > $R/logs/page-streamlined-smk37.txt
for b in fm1/TB303-Flash-FM1-3030-$V-$D smk37/TB303-Flash-SMK37-Elite-3030-$V-$D fm1/HV-303-Flash-FM1-3030-$V smk37/HV-303-Flash-SMK37-Elite-3030-$V; do
  timeout 120 node fm1/ds-tools/headless-check.mjs $PWD/$R/$b.html > $R/logs/headless-$(basename $b).json
done
HV_RELEASE=$PWD/$R HV_V=$V HV_D=$D timeout 600 python3 tools-release/verify_flash_pages.py > $R/logs/flashpage-flow-mock.txt 2>&1   # offline: a mock device, nothing real is touched
# the manual (docs/MANUAL.md -> PDF; the builder names it from TB303_VER)
rm -f $R/TB303-3030-v${TB303_VER%%-*}-Manual.pdf; python3 tools-release/build_manual.py > /dev/null; test -s $R/TB303-3030-v${TB303_VER%%-*}-Manual.pdf
cp docs/CONTROLS.md fm1/docs/; cp docs/CONTROLS.md smk37/docs/
(cd $R && sha256sum fm1/*.fwsc fm1/volt.bin fm1/*.html smk37/*.fwsc smk37/volt.bin smk37/*.html TB303-3030-v${TB303_VER%%-*}-Manual.pdf > SHA256SUMS)
cat $R/logs/score-fm1.txt $R/logs/score-smk37.txt | grep -E "SCORE|DRUM LINE|PAD LINE"
grep -E "PASS,|FAIL" renders/dsp/test_tb303.log | tail -3
grep -h simsum $R/logs/headless-*.json
grep -E "PASS|FAIL" $R/logs/test-mirror.txt $R/logs/mirror.txt $R/logs/test-knob.txt | tail -8
grep -E "PASS,|FAIL" $R/logs/test-clock.txt | tail -2
grep -E "^sh101|FAIL" $R/logs/test-sh101.txt
grep -E "FITS|OVER" $R/logs/drum-samples-budget.txt
grep -E "ALL PASS|FAIL" $R/logs/fm1-kit.txt
grep -E "^(PASS|FAIL)|ALL PASS" $R/logs/v22-checks.txt; grep -E "ALL PASS|FAIL" $R/logs/v211-checks.txt $R/logs/test-fx.txt; grep -E "PASS|FAIL" $R/logs/test-tail.txt
cat $R/logs/reserve.txt; grep -E "simulations passed" $R/logs/flashpage-flow-mock.txt
cat $R/SHA256SUMS
