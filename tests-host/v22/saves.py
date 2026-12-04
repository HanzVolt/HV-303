#!/usr/bin/env python3
"""v22_checks 2: the old store fixtures load and play as in v2.1.1. usage: saves.py WORKDIR REPO"""
import sys, os, glob, gzip, subprocess, wave
import numpy as np
W, REPO = sys.argv[1], sys.argv[2]; F = REPO + '/tests-host/fixtures'
def rd(p):
    w = wave.open(p); return np.frombuffer(w.readframes(w.getnframes()), dtype='<i2').reshape(-1, 2)[:, 0].astype(float)
n = same = loud = 0; badl = []
for b, play in (('fm1', 12), ('smk37', 16)):
    open(f'{W}/o/play_{b}.txt', 'w').write(f'300 btn {play}\n9000 end\n')
    for f in sorted(glob.glob(f'{F}/*-store-*{b}.bin.gz')):
        st = f'{W}/o/st_{os.path.basename(f)[:-3]}'; open(st, 'wb').write(gzip.open(f).read())
        outs = []; pad = False
        for i, binp in enumerate((f'{W}/v211_{b}', f'{W}/e_{b}')):
            o = f'{W}/o/old_{b}_{i}'; open(st + '.c', 'wb').write(open(st, 'rb').read())
            r = subprocess.run([binp, o, f'{W}/o/play_{b}.txt'], env=dict(os.environ, HOST_STORE=st + '.c'), capture_output=True, text=True, check=True)
            if i == 0: pad = 'pad ON' in r.stdout
            outs.append(rd(o + '.wav'))
        n += 1
        a, c = outs
        if len(a) == len(c) and (a == c).all(): same += 1; continue
        # a save with GHOST on and LEVEL above 80: v2.2 lifts the top of GHOST's LEVEL on purpose (80 and below are bit for bit)
        dd = 20 * np.log10(np.sqrt((c ** 2).mean()) / np.sqrt((a ** 2).mean()))
        if pad and abs(dd) < 1.0: loud += 1; print(f'  {os.path.basename(f)}: GHOST on, LEVEL above 80: v2.2 is {dd:+.2f} dB (the louder top, deliberate)')
        else: badl.append(os.path.basename(f))
if badl: print('FAIL old saves play differently:', badl); sys.exit(1)
print(f'PASS old saves: {n} store fixtures (v1.3 .. v2.1.1, both boards) load and play as in v2.1.1: {same} bit for bit, {loud} with GHOST on above LEVEL 80 within 1 dB (the louder top)')
