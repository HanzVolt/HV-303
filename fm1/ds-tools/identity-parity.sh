#!/bin/sh
# Parity (23 Nov 2026): the Hub parent tree vs the Parity tree (full build, and all five features off), the same host
# harnesses built the same way: render_presets (63 WAVs + table), shot_nav, shot_xtra, shot_seq64, drum_trace, seq_trace.
set -e
P=/workspace/scratch/polivoks-hub-fm1-20261122           # (read only: compiled from, never written)
N=/workspace/scratch/polivoks-parity-fm1-20261123
W=/tmp/parity_fm1_ident
OFF="-DPOLI_PADREC=0 -DPOLI_ARP=0 -DPOLI_EGPLOT=0 -DPOLI_SPECTRUM=0 -DPOLI_VALREPAINT=0"
rm -rf $W; mkdir -p $W
for side in hub full off; do
    T=$N; D=""
    [ $side = hub ] && T=$P
    [ $side = off ] && D="$OFF"
    O=$W/$side; mkdir -p $O/rp $O/run/build/nav-shots $O/xtra $O/seq64
    F="-std=c11 -O2 -w $D -I$T/firmware/src -I$T/firmware/hal -I$T/firmware/gen -I$T/host"
    cc $F $T/host/render_presets.c -lm -o $O/render_presets
    $O/render_presets $O/rp > $O/rp/report.tsv
    cc $F $T/host/shot_nav.c -lm -o $O/shot_nav
    (cd $O/run && $O/shot_nav > /dev/null 2>&1 || true)
    cc $F $T/host/shot_xtra.c -lm -o $O/shot_xtra
    $O/shot_xtra $O/xtra > /dev/null 2>&1 || true
    cc $F $T/host/shot_seq64.c -lm -o $O/shot_seq64
    $O/shot_seq64 $O/seq64 > /dev/null 2>&1 || true
    cc $F $T/ds-tools/drum_trace.c -lm -o $O/drum_trace
    $O/drum_trace > $O/drum_trace.txt
    cc $F $T/ds-tools/seq_trace.c -lm -o $O/seq_trace
    $O/seq_trace > $O/seq_trace.txt
done
for s in full off; do
    echo "== hub vs $s"
    for d in rp run/build/nav-shots xtra seq64; do
        n=$(ls $W/hub/$d | wc -l); m=$(ls $W/$s/$d | wc -l)
        if diff -rq $W/hub/$d $W/$s/$d > /dev/null; then r=IDENTICAL; else r="DIFFER: $(diff -rq $W/hub/$d $W/$s/$d | wc -l) file(s)"; fi
        echo "  $d: hub $n files, $s $m files: $r"
    done
    for t in drum_trace seq_trace; do
        a=$(sha256sum < $W/hub/$t.txt | cut -c1-16); b=$(sha256sum < $W/$s/$t.txt | cut -c1-16)
        echo "  $t: hub $a ($(wc -l < $W/hub/$t.txt) lines)  $s $b ($(wc -l < $W/$s/$t.txt) lines)  $([ $a = $b ] && echo IDENTICAL || echo DIFFER)"
    done
done
