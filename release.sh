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
export TB303_VER=2.2.14-3030
TB303_VER_SMK=2.2.12-3030; VS=v2.2.12   # v2.2.13 and v2.2.14 are FM-1 only (KEYS 303 / 101; RADIO's 101 tiers): the SMK-37 Elite is built as v2.2.12, byte for byte the v2.2.12 image (the tiers need ~2.2 KB, the SMK has 132 B over its 4,096 B window margin)
V=v2.2.14   # (v2.2.14 FM-1: RADIO's 101 in three tiers a song (QUIET / SUPPORT / FEATURED, never FEATURED twice in a row), the genre's main movement, FEATURED windows that hand back on the drop with the 303 a little back, half-time and triplet runs) (v2.2.13 FM-1: OCT+ then OCT- = KEYS 303 / 101, the keys and MIDI notes play the HV-101 live) (v2.2.12: RADIO MIX's 4th knob is 101 LEVEL in place of KICK DRIVE (RADIO's kick stays AUTO); v2.2.11: RADIO writes and plays an HV-101 part in every song; the SMK font data packed 1 bit a pixel as the FM-1's; the LARGE fonts as one 2-bit stream a glyph (-2,187 B, the same pixels); the loader-window gates below. v2.2.10: the SH-101 pages as a dark slider panel with the real panel names and the HV-101 wordmark, FM-1 font data packed 1 bit a pixel (-6,128 B, text pixels identical); v2.2.9: the SH-101 voice, off by default; v2.2.8: RADIO MIX, FX in RADIO; v2.2.7: RADIO drum mix; v2.2.6: the SETUP plate shows the whole version, v2.2.7-3030, when it fits (tb_title ladder); file names carry the version and the date)
FM1_ID=FM-1_3030; SMK_ID="SMK-37 Elite_3030"
case "$(cd $R 2>/dev/null && pwd -P)" in /workspace/hv303-v2/*) echo "refusing to write into the v2.0 tree"; exit 1;; esac   # (v2.1 / v2.1.1: this worktree's own release/ only)
rm -rf $R/fm1 $R/smk37 $R/logs; mkdir -p $R/fm1 $R/smk37 $R/logs renders/dsp
TB303_ID=$FM1_ID ./score.sh fm1 > $R/logs/build-fm1.txt 2>&1
TB303_ID="$SMK_ID" TB303_VER=$TB303_VER_SMK ./score.sh smk37 > $R/logs/build-smk37.txt 2>&1
# durable copies (build/ can be emptied on a box refresh)
mkdir -p images/fm1 images/smk37
cp -a fm1/build/volt.bin fm1/build/volt.fwsc fm1/build/volt.dis fm1/build/flash_account.txt images/fm1/ 2>/dev/null || true
cp -a smk37/build/volt.bin smk37/build/volt-smk37-elite.fwsc smk37/build/volt.dis smk37/build/flash_account.txt images/smk37/ 2>/dev/null || true
cp fm1/build/volt.fwsc $R/fm1/TB303-FM1-3030-$V-$D.fwsc; cp fm1/build/volt.bin fm1/build/volt.dis fm1/build/flash_account.txt $R/fm1/ 2>/dev/null || true
cp smk37/build/volt-smk37-elite.fwsc $R/smk37/TB303-SMK37-Elite-3030-$VS-$D.fwsc; cp smk37/build/volt.bin smk37/build/volt.dis $R/smk37/
(cd fm1 && python3 tools/measure_flash.py build/volt.fwsc build/volt.bin > /dev/null && cp build/flash_account.txt ../$R/fm1/)
(cd smk37 && python3 tools/measure_flash.py build/volt-smk37-elite.fwsc build/volt.bin > /dev/null && cp build/flash_account.txt ../$R/smk37/)
# v2.1: the reserves checked on the images themselves (import_drums --check alone could report FITS by shrinking the kit)
F=$(stat -c %s $R/fm1/volt.bin); S=$(stat -c %s $R/smk37/volt.bin)
grep -q 'APP_SLOT     0x8dfbc (581564)' $R/fm1/flash_account.txt
[ $((F + 1024)) -le 581564 ] && [ $((S + 7168)) -le 619520 ]
echo "reserve FM-1 $((581564 - F)) B (>= 1024), SMK-37 Elite $((619520 - S)) B (>= 7168)" > $R/logs/reserve.txt
# v2.2.11 (Hans, Dec 7 2026): every limit from each board's own loader code. The update loader (<board>/firmware/loader/ldr_core.c, LDR_APP_LO /
# LDR_APP_HI) writes ONLY flash [0x4000, 0x93000) on both boards; app.bin starts at 0x4120, so the window holds 585,440 B of app. At least 4,096 B
# must stay free under it on BOTH boards (app <= 581,344 B). (The SMK slot of 619,520 B above is the package layout, not what the loader writes.)
# Each board separately: the size against the window and the loader simulated on the package bytes (every byte of volt.bin read back) ...
python3 tools-release/loader_window_check.py fm1 $R/fm1/volt.bin $R/fm1/TB303-FM1-3030-$V-$D.fwsc 4096 > $R/logs/window-fm1.txt
python3 tools-release/loader_window_check.py smk37 $R/smk37/volt.bin $R/smk37/TB303-SMK37-Elite-3030-$VS-$D.fwsc 4096 > $R/logs/window-smk37.txt
# ... and the whole flash simulated with the board's real ota.c (step 1) and ldr_core.c (step 2), from the v2.2.8 release on the device, with the power
# cut before and half way through every flash operation (tools-release/flash_powercut_sim.py): every case must end in the whole new app or the old one.
OLD228=${OLD228:-/workspace/hv303-recovery/vt/hv303-rel228/pub}; OLDB228=${OLDB228:-/workspace/hv303-recovery/vt/hv303-melody/rel228}
python3 tools-release/flash_powercut_sim.py fm1 $R/fm1/TB303-FM1-3030-$V-$D.fwsc $R/fm1/volt.bin $OLD228/TB303-FM1-3030-v2.2.8-20261206.fwsc $OLDB228/fm1/volt.bin > $R/logs/powercut-fm1.txt
python3 tools-release/flash_powercut_sim.py smk37 $R/smk37/TB303-SMK37-Elite-3030-$VS-$D.fwsc $R/smk37/volt.bin $OLD228/TB303-SMK37-Elite-3030-v2.2.8-20261206.fwsc $OLDB228/smk37/volt.bin > $R/logs/powercut-smk37.txt
WF=$(( $(sed -n 's/^#define LDR_APP_HI \(0x[0-9a-fA-F]*\)u.*/\1/p' fm1/firmware/loader/ldr_core.c) - $(sed -n 's/^#define LDR_APP_LO \(0x[0-9a-fA-F]*\)u.*/\1/p' fm1/firmware/loader/ldr_core.c) - 0x120 ))
WS=$(( $(sed -n 's/^#define LDR_APP_HI \(0x[0-9a-fA-F]*\)u.*/\1/p' smk37/firmware/loader/ldr_core.c) - $(sed -n 's/^#define LDR_APP_LO \(0x[0-9a-fA-F]*\)u.*/\1/p' smk37/firmware/loader/ldr_core.c) - 0x120 ))
[ $((F + 4096)) -le $WF ] && [ $((S + 4096)) -le $WS ]
echo "window (ldr_core.c) FM-1 $WF B: $F used, $((WF - F)) B free (>= 4096); SMK-37 Elite $WS B: $S used, $((WS - S)) B free (>= 4096); since v2.2.10: FM-1 $((F - 576872)) B, SMK-37 Elite $((S - 587788)) B; since v2.2.12: FM-1 $((F - 576840)) B, SMK-37 Elite $((S - 581212)) B" >> $R/logs/reserve.txt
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
python3 tools-release/make_flash_page_tb303.py smk37 $R/smk37/TB303-SMK37-Elite-3030-$VS-$D.fwsc $R/smk37/volt.bin $R/smk37/TB303-Flash-SMK37-Elite-3030-$VS-$D.html "$SMK_ID" $TB303_VER_SMK "$DT" > $R/logs/page-smk37.txt
# v2.1: the streamlined page (TCM-18's v2.0 template, copied into this tree and given the v2.1 text) is derived from the standard page
python3 tools-release/make_flash_page_streamlined.py fm1 $R/fm1/TB303-Flash-FM1-3030-$V-$D.html $R/fm1/HV-303-Flash-FM1-3030-$V.html > $R/logs/page-streamlined-fm1.txt
python3 tools-release/make_flash_page_streamlined.py smk37 $R/smk37/TB303-Flash-SMK37-Elite-3030-$VS-$D.html $R/smk37/HV-303-Flash-SMK37-Elite-3030-$VS.html > $R/logs/page-streamlined-smk37.txt
for b in fm1/TB303-Flash-FM1-3030-$V-$D smk37/TB303-Flash-SMK37-Elite-3030-$VS-$D fm1/HV-303-Flash-FM1-3030-$V smk37/HV-303-Flash-SMK37-Elite-3030-$VS; do
  timeout 120 node fm1/ds-tools/headless-check.mjs $PWD/$R/$b.html > $R/logs/headless-$(basename $b).json
done
HV_RELEASE=$PWD/$R HV_V=$V HV_VS=$VS HV_D=$D timeout 600 python3 tools-release/verify_flash_pages.py > $R/logs/flashpage-flow-mock.txt 2>&1   # offline: a mock device, nothing real is touched
# v2.2.11: each page refuses an image past the window itself (an offline simulation that keeps FLASH disabled, and the click, before MIDI permission).
# The four pages must pass it. Negative controls, packed as build.py packs (tools-release/make_oversize_control.py, never published): the SMK-37 Elite
# image + 8,192 B (past the window) and the FM-1 image + (its margin - 4,096 + 128) B (inside the window and its app slot, 3,968 B to spare, under the 4,096 B): both pages must refuse, and both gates above too.
# (v2.2.14: was a fixed 4,700 B, which no longer fits the FM-1 app slot since v2.2.13; computed from the image, and checked to stay inside the slot.)
FX=$((WF - F - 4096 + 128)); [ $((F + FX)) -le 581564 ]
python3 tools-release/make_oversize_control.py smk37 $R/smk37/volt.bin smk37/build/loader/ota.bin 8192 "$SMK_ID" $TMPDIR/control-smk.fwsc $TMPDIR/control-smk.bin > $R/logs/controls.txt
python3 tools-release/make_oversize_control.py fm1 $R/fm1/volt.bin fm1/build/loader/ota.bin $FX "$FM1_ID" $TMPDIR/control-fm1.fwsc $TMPDIR/control-fm1.bin >> $R/logs/controls.txt
if python3 tools-release/loader_window_check.py smk37 $TMPDIR/control-smk.bin $TMPDIR/control-smk.fwsc 4096 >> $R/logs/controls.txt; then echo "FAIL: a negative control passed: loader_window_check.py smk37"; exit 1; fi
if python3 tools-release/loader_window_check.py fm1 $TMPDIR/control-fm1.bin $TMPDIR/control-fm1.fwsc 4096 >> $R/logs/controls.txt; then echo "FAIL: a negative control passed: loader_window_check.py fm1"; exit 1; fi
if python3 tools-release/flash_powercut_sim.py smk37 $TMPDIR/control-smk.fwsc $TMPDIR/control-smk.bin $OLD228/TB303-SMK37-Elite-3030-v2.2.8-20261206.fwsc $OLDB228/smk37/volt.bin quick >> $R/logs/controls.txt; then echo "FAIL: a negative control passed: flash_powercut_sim.py smk37"; exit 1; fi
python3 tools-release/make_flash_page_tb303.py smk37 $TMPDIR/control-smk.fwsc $TMPDIR/control-smk.bin $TMPDIR/control-smk.html "$SMK_ID" $TB303_VER_SMK "$DT" > $R/logs/page-control-smk.txt
python3 tools-release/make_flash_page_tb303.py fm1 $TMPDIR/control-fm1.fwsc $TMPDIR/control-fm1.bin $TMPDIR/control-fm1.html "$FM1_ID" $TB303_VER "$DT" > $R/logs/page-control-fm1.txt
timeout 300 python3 tools-release/verify_window_guard.py $PWD/$R/fm1/TB303-Flash-FM1-3030-$V-$D.html $PWD/$R/smk37/TB303-Flash-SMK37-Elite-3030-$VS-$D.html $PWD/$R/fm1/HV-303-Flash-FM1-3030-$V.html $PWD/$R/smk37/HV-303-Flash-SMK37-Elite-3030-$VS.html $TMPDIR/control-smk.html $TMPDIR/control-fm1.html > $R/logs/window-guard.txt
python3 - $R/logs/window-guard.txt <<'PYEOF'
import json, sys
L = [json.loads(l) for l in open(sys.argv[1])]
assert len(L) == 6
for r in L[:4]: assert r['window_sim'] and r['window_sim'][0].startswith('PASS') and r['windowCheck']['ok'] and r['flash_enabled_after_sims'] and r['midi_permission_asked'] == 1 and not r['page_errors'], r
for c in L[4:]: assert c['window_sim'][0].startswith('FAIL') and not c['windowCheck']['ok'] and not c['flash_enabled_after_sims'] and 'Refused' in c['forced_click_status'] and c['midi_permission_asked'] == 0, c
print('window guard: 4 pages PASS (margins', [r['windowCheck']['margin'] for r in L[:4]], 'B); controls refused before MIDI permission (margins', [c['windowCheck']['margin'] for c in L[4:]], 'B)')
PYEOF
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
grep -hE "PASS|FAIL" $R/logs/window-fm1.txt $R/logs/window-smk37.txt; grep -h RESULT $R/logs/powercut-fm1.txt $R/logs/powercut-smk37.txt; tail -1 $R/logs/window-guard.txt
cat $R/SHA256SUMS
