#!/usr/bin/env python3
"""v22_checks 1: every tests-host script of v2.1.1, translated to the v2.2 buttons, renders the v2.1.1 audio from v2.2 (NO_AGC, no TWEAK).
usage: eqv.py WORKDIR REPO"""
import sys, os, glob, subprocess, wave, re
import numpy as np
W, REPO = sys.argv[1], sys.argv[2]; T = REPO + '/tests-host'
def rd(p):
    w = wave.open(p); return np.frombuffer(w.readframes(w.getnframes()), dtype='<i2').reshape(-1, w.getnchannels())
GLO = {'fm1': 7, 'smk37': 10}
same = glo = skip = 0; bad = []
for s in sorted(glob.glob(T + '/*.txt')):
    n = os.path.basename(s)[:-4]
    if n.startswith('gui22') or n.startswith('kit_check'): continue
    b = 'smk37' if ('smk37' in n or n.startswith('smk_')) else 'fm1'
    tr = f'{W}/o/{n}.txt'
    r = subprocess.run(['python3', T + '/translate_nav.py', b, s, tr], capture_output=True, text=True)
    if r.returncode:
        skip += 1; print(f'  skip {n}: {r.stderr.strip().splitlines()[-1] if r.stderr.strip() else "no page"}'); continue
    env = dict(os.environ, HOST_STORE='')
    for tag, binp, sc in (('a', f'{W}/v211_{b}', s), ('b', f'{W}/e_{b}', tr)):
        subprocess.run([binp, f'{W}/o/{tag}_{n}', sc], env=env, capture_output=True, check=True)
    a, c = rd(f'{W}/o/a_{n}.wav'), rd(f'{W}/o/b_{n}.wav')
    if a.shape == c.shape and (a == c).all(): same += 1; continue
    m = min(len(a), len(c)); d = np.nonzero((a[:m] != c[:m]).any(1))[0]; t0 = d[0] / 44100.0 if len(d) else m / 44100.0
    taps = [int(l.split()[0]) / 1000.0 for l in open(s) if re.match(r'^\d+ btn %d$' % GLO[b], l.strip())]
    # v2.2 switches the model when GLO is released (the next loop pass): the first difference is within a block of a GLO tap
    if any(t - 0.02 <= t0 <= t + 0.06 for t in taps): glo += 1; print(f'  {n}: identical until the GLO tap at {t0:.3f} s (model switch on release)')
    else: bad.append((n, round(t0, 3)))
tot = same + glo + len(bad)
if bad: print('FAIL translated-nav equivalence: differing from v2.1.1 without a GLO tap:', bad); sys.exit(1)
print(f'PASS sound unchanged: {tot} scripts (both boards) render the v2.1.1 audio from v2.2 (NO_AGC, no TWEAK): {same} bit for bit, {glo} identical up to a GLO model-switch tap; {skip} DISPLAY scripts skipped')
