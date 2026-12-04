import os, sys, json
from concurrent.futures import ThreadPoolExecutor
import measure as m
B2 = '/workspace/hv303-v22-work/bin/ag2_'; B0 = '/workspace/hv303-v22-work/bin/ag0_'
def R(which, board, tag, kn, env=None):
    return m.run(board, f'{tag}{which}', kn, env, binp=B2 if which else B0)
board = sys.argv[1] if len(sys.argv) > 1 else 'fm1'
out = {}
# 1 grid
cells = [(df, r, c) for df in (0, 1) for r in (0, 20, 40, 63, 100, 118, 127) for c in (0, 16, 32, 64, 96, 127)]
def g(a):
    df, r, c = a; kn = f'0={c},1={r},18={df}'; t = f'g{df}_{r}_{c}_'
    return a, (R(0, board, t, kn), R(1, board, t, kn))
with ThreadPoolExecutor(6) as ex: gr = list(ex.map(g, cells))
out['grid'] = {f'{a[0]} {a[1]} {a[2]}': {'before': b, 'after': af} for a, (b, af) in gr}
# 2 drive sweep at several cells
D = list(range(0, 128, 8)) + [25, 127]
dcells = [(40, 100), (64, 40), (127, 0), (0, 127), (96, 63), (32, 20), (127, 20), (64, 0)]
def d(a):
    (c, r), dv = a; kn = f'0={c},1={r},18=1,8={dv}'; t = f'd{c}_{r}_{dv}_'
    return a, (R(0, board, t, kn), R(1, board, t, kn))
with ThreadPoolExecutor(6) as ex: dr = list(ex.map(d, [(x, dv) for x in dcells for dv in D]))
out['drive'] = {f'{a[0][0]} {a[0][1]} {a[1]}': {'before': b, 'after': af} for a, (b, af) in dr}
# 3 RESO 0 / RESO 20 at every 8th cutoff, both models
C = list(range(0, 128, 8)) + [127]
def s(a):
    df, r, c = a; kn = f'0={c},1={r},18={df}'; t = f's{df}_{r}_{c}_'
    return a, (R(0, board, t, kn), R(1, board, t, kn))
with ThreadPoolExecutor(6) as ex: sr = list(ex.map(s, [(df, r, c) for df in (0, 1) for r in (0, 4, 10, 20) for c in C]))
out['reso0'] = {f'{a[0]} {a[1]} {a[2]}': {'before': b, 'after': af} for a, (b, af) in sr}
json.dump(out, open(f'meas_{board}.json', 'w'))
print('ok')
