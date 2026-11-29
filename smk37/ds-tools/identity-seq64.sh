#!/bin/sh
# Seq64 (22 Nov 2026): the Drum-Step parent tree vs the Seq64 tree, the same host harnesses built the same way:
# render_presets (63 WAVs + report; SMK and the tree's FM-1 build), shot_nav (FM-1 build), shot_pages, shot_padrec (SMK).
set -e
P=/tmp/hubshots/smkparent/tree     # (a /tmp copy of the Drum-Step parent, rebuilt bit-exact; the parent folder is not touched)
N=/workspace/scratch/polivoks-seq64-smk37-20261122/tree
W=/tmp/seq64_smk_ident
rm -rf $W; mkdir -p $W
for side in parent new; do
    T=$P; [ $side = new ] && T=$N
    O=$W/$side; mkdir -p $O/rp $O/pages $O/run/build/nav-shots
    F="-std=c11 -O2 -w -I$T/firmware/src -I$T/firmware/board_fm1 -I$T/firmware/board_smk37 -I$T/firmware/hal -I$T/firmware/gen -I$T/host"
    cc $F -DBOARD_SMK37=1 $T/host/render_presets.c -lm -o $O/render_presets
    $O/render_presets $O/rp > $O/rp/report.tsv
    mkdir -p $O/rp-fm1
    cc $F $T/host/render_presets.c -lm -o $O/render_presets_fm1      # (the tree's FM-1 build: not a deliverable)
    $O/render_presets_fm1 $O/rp-fm1 > $O/rp-fm1/report.tsv
    cc $F $T/host/shot_nav.c -lm -o $O/shot_nav                       # (FM-1 build: shot_nav has no SMK feed)
    (cd $O/run && $O/shot_nav > /dev/null 2>&1 || true)
    cc $F -DBOARD_SMK37=1 -DSMK_SPEC_HOST_FEED $T/host/shot_pages.c -lm -o $O/shot_pages
    $O/shot_pages $O/pages > /dev/null 2>&1
    cc $F -DBOARD_SMK37=1 -DSMK_SPEC_HOST_FEED $T/host/shot_padrec.c -lm -o $O/shot_padrec
    $O/shot_padrec $O/pages/padrec.ppm > /dev/null 2>&1
done
for d in rp rp-fm1 run/build/nav-shots pages; do
    n=$(ls $W/parent/$d | wc -l); m=$(ls $W/new/$d | wc -l)
    if diff -rq $W/parent/$d $W/new/$d > /dev/null; then r=IDENTICAL; else r=DIFFER; fi
    echo "$d: parent $n files, new $m files: $r"
done
diff -rq $W/parent/pages $W/new/pages || true
