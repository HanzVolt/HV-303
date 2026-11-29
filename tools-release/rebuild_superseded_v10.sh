#!/bin/sh
# Reassemble superseded/release-1.0-3030 from the reconstructed v1.0 sources built in /tmp/v10 (local files only).
set -e
cd "$(dirname "$0")/.."
S=superseded/release-1.0-3030; D=20261126; R=/tmp/v10
mkdir -p $S/fm1 $S/smk37 $S/logs
cp $R/fm1/build/volt.fwsc $S/fm1/TB303-FM1-3030-$D.fwsc
cp $R/fm1/build/volt.bin $R/fm1/build/volt.dis $S/fm1/
cp $R/smk37/build/volt-smk37-elite.fwsc $S/smk37/TB303-SMK37-Elite-3030-$D.fwsc
cp $R/smk37/build/volt.bin $R/smk37/build/volt.dis $S/smk37/
(cd fm1 && python3 ds-tools/ref_score_tb303.py ../$S/fm1/volt.dis) > $S/logs/score-fm1.txt
(cd smk37 && python3 ds-tools/ref_score_tb303.py ../$S/smk37/volt.dis) > $S/logs/score-smk37.txt
python3 tools-release/make_flash_page_tb303.py fm1 $S/fm1/TB303-FM1-3030-$D.fwsc $S/fm1/volt.bin $S/fm1/TB303-Flash-FM1-3030-$D.html FM-1_3030 1.0-3030 "26 Nov 2026" > $S/logs/page-fm1.txt
python3 tools-release/make_flash_page_tb303.py smk37 $S/smk37/TB303-SMK37-Elite-3030-$D.fwsc $S/smk37/volt.bin $S/smk37/TB303-Flash-SMK37-Elite-3030-$D.html "SMK-37 Elite_3030" 1.0-3030 "26 Nov 2026" > $S/logs/page-smk37.txt
cp release/REPORT.md $S/REPORT.md
(cd $S && sha256sum fm1/*.fwsc fm1/volt.bin fm1/*.html smk37/*.fwsc smk37/volt.bin smk37/*.html > SHA256SUMS && cat SHA256SUMS)
grep -h SCORE $S/logs/score-*
