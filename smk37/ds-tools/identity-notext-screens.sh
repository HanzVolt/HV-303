#!/bin/sh
# NoText (23 Nov 2026): drum trace, seq traces, shot_seq64 (all + seq), shot_drumstep: Seq64 parent tree vs NoText tree.
set -e
P=/workspace/scratch/polivoks-seq64-smk37-20261122/tree     # (read only)
N=/workspace/scratch/polivoks-notext-smk37-20261123/tree
D=/workspace/scratch/polivoks-notext-smk37-20261123/ds-tools
W=/tmp/notext_smk_screens
rm -rf $W; mkdir -p $W
for side in parent new; do
    T=$P; [ $side = new ] && T=$N
    O=$W/$side; mkdir -p $O/all $O/seq $O/ds
    F="-std=c11 -O2 -w -DBOARD_SMK37=1 -DSMK_SPEC_HOST_FEED -I$T/firmware/src -I$T/firmware/board_fm1 -I$T/firmware/board_smk37 -I$T/firmware/hal -I$T/firmware/gen -I$T/host"
    cc $F $D/drum_trace.c -lm -o $O/drum_trace && $O/drum_trace > $O/drum.txt
    cc $F $D/seq_trace.c -lm -o $O/seq_trace && $O/seq_trace > $O/seq.txt
    cc $F $D/seq_trace_smk.c -lm -o $O/seq_trace_smk && $O/seq_trace_smk > $O/seq_smk.txt
    cc $F $T/host/shot_seq64.c -lm -o $O/shot_seq64
    $O/shot_seq64 all $O/all > /dev/null 2>&1; $O/shot_seq64 seq $O/seq > /dev/null 2>&1
    cc $F $T/host/shot_drumstep.c -lm -o $O/shot_drumstep && $O/shot_drumstep $O/ds > /dev/null 2>&1
done
for t in drum seq seq_smk; do
    a=$(sha256sum < $W/parent/$t.txt | cut -c1-16); b=$(sha256sum < $W/new/$t.txt | cut -c1-16)
    echo "$t trace: $(wc -l < $W/new/$t.txt) lines, parent $a, new $b: $( [ $a = $b ] && echo IDENTICAL || echo DIFFER)"
done
python3 - $W <<'PY'
import sys,os
W=sys.argv[1]
def rd(p):
    d=open(p,'rb').read(); parts=d.split(b'\n',3); w,h=map(int,parts[1].split()); return w,h,parts[3]
for sub in ('all','seq','ds'):
    names=sorted(os.listdir(f'{W}/new/{sub}')); same=0
    for n in names:
        w,h,a=rd(f'{W}/parent/{sub}/{n}'); _,_,b=rd(f'{W}/new/{sub}/{n}')
        px=[(i//3)%w for i in range(0,len(a),3) if a[i:i+3]!=b[i:i+3]]
        if not px: same+=1; continue
        ys=[(i//3)//w for i in range(0,len(a),3) if a[i:i+3]!=b[i:i+3]]
        print(f'  {sub}/{n} DIFFERS ({len(px)} px, box ({min(px)},{min(ys)})-({max(px)},{max(ys)}))')
    print(f'{sub}: {same}/{len(names)} frames identical')
PY
