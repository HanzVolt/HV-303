#!/usr/bin/env python3
"""v22_checks 6: RADIO (full show with the TWEAK moves, hand-back, TWEAK off). usage: radio.py WORKDIR REPO"""
import sys, os, re, subprocess, numpy as np
W = sys.argv[1]
ok = True
def chk(c, msg):
    global ok
    print(('PASS ' if c else 'FAIL ') + msg); ok = ok and bool(c)
BT = {'fm1': dict(GLO=7, OD=0, OU=1, PLAY=12, K1=2, K2=3, SAVE=9), 'smk37': dict(GLO=10, OD=4, OU=5, PLAY=16, K1=4, K2=5, SAVE=11)}
def run(b, binp, tag, ev, env=None):
    sc = f'{W}/o/{tag}.txt'; open(sc, 'w').write('\n'.join(f'{t} {e}' for t, e in sorted(ev, key=lambda x: x[0])) + '\n')
    e = dict(os.environ, HOST_STORE='', RADIO_LOG=f'{W}/o/{tag}.log'); e.update(env or {})
    return subprocess.run([f'{W}/{binp}_{b}', f'{W}/o/{tag}', sc], env=e, capture_output=True, text=True, check=True).stdout
def start(c): return [(300, f'btn {c["PLAY"]}'), (2000, f'btndown {c["GLO"]}'), (2600, f'btnup {c["GLO"]}'), (3000, f'btn {c["OD"]}'), (3200, f'btn {c["OU"]}')]
for b, c in BT.items():
    ev = start(c) + [(120000 + 50 * i, f'enc {c["K1"]} 3') for i in range(5)] + [(418000, f'btn {c["OD"]}'), (418200, f'btn {c["OU"]}'), (420000, f'btn {c["PLAY"]}'), (423000, 'end')]
    out = run(b, 't', f'show_{b}', ev)
    chk('user patterns INTACT' in out, f'{b} RADIO show (418 s, then stopped): the user patterns are put back INTACT')
    S, E = [], []
    for l in open(f'{W}/o/show_{b}.log'):
        v = l.split()
        if v[0] == 'S': S.append([float(q) for q in v[1:]])
        elif v[0] == 'E': E.append(' '.join(v[3:]))
    S = np.array(S); sec, res, xs, ceil_ = S[:, 3], S[:, 12 + 9], S[:, -2], S[:, -4]
    nex = sum(1 for e in E if e.startswith('XS'))
    ht = next((int(l.split()[1]) for l in open(f'{W}/o/show_{b}.log') if l.startswith('E ') and 'HAND BACK' in l), None)
    drops = [res[i] for i in range(1, len(S)) if sec[i] == 2 and sec[i - 1] == 1 and (ht is None or S[i, 0] < ht)]
    chk(res[xs == 0].max() <= 70, f'{b} RADIO: RESONANCE outside excursions at most {res[xs == 0].max():.0f} (limit 70; sustained ceiling {ceil_.max():.0f})')
    chk(len(drops) >= 3 and max(drops) <= 59, f'{b} RADIO: RESONANCE on the {len(drops)} drop downbeats at most {max(drops):.0f} (limit 59; BUILD to DROP after HAND BACK ignored)')
    chk(nex >= 6, f'{b} RADIO: {nex} excursions in the show (at least 6)')
    cnt = {k: sum(1 for e in E if e.startswith(k)) for k in ('ACCENTS', 'TWIST', 'DECAY', 'SNAP')}
    chk(all(v > 0 for v in cnt.values()), f'{b} RADIO TWEAK events in the show: {cnt}')
    # stopped: the music plays on, a RESONANCE the user turns during the hand-back stays (RADIO would cap it at 63)
    ev = start(c) + [(60000, f'btn {c["OD"]}'), (60200, f'btn {c["OU"]}')] + [(60300 + 40 * i, f'enc {c["K2"]} 40') for i in range(5)] + [(90000, f'btn {c["SAVE"]}'), (90600, f'btn {c["SAVE"]}'), (95000, f'btn {c["PLAY"]}'), (97000, 'end')]
    out = run(b, 't', f'hand_{b}', ev)
    m = re.findall(r'save knobs: CUTOFF (\d+) RESONANCE (\d+)', out)
    chk(m and int(m[-1][1]) == 127 and 'user patterns INTACT' in out, f'{b} RADIO stop: the RESONANCE turned to 127 during the hand-back stays ({m[-1][1] if m else "?"}), patterns INTACT')
    # the show without the TWEAK still runs
    out = run(b, 't0', f'show0_{b}', start(c) + [(88000, f'btn {c["OD"]}'), (88200, f'btn {c["OU"]}'), (89500, f'btn {c["PLAY"]}'), (91000, 'end')])
    chk('user patterns INTACT' in out, f'{b} RADIO built with -DTBR_TWEAK=0 runs 90 s, patterns INTACT')
sys.exit(0 if ok else 1)
