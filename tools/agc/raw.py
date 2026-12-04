"""raw.py: the RAW (no auto-gain) 303 loudness (BS.1770 LUFS of the TAP303 tap) at every table node.
nodes: model 0 ORIGINAL; DEVILFISH at DRIVE 25/50/75/100/127; CUTOFF 0/32/64/96/127; RESO 0/4/10/20/40/63/100/127"""
import json, sys
from concurrent.futures import ThreadPoolExecutor
import measure as m
board = sys.argv[1] if len(sys.argv) > 1 else 'fm1'
M = [(0, 25), (1, 25), (1, 45), (1, 65), (1, 85), (1, 105), (1, 127)]
C = (0, 32, 64, 96, 127); R = (0, 4, 10, 20, 40, 63, 80, 100, 127)
def one(a):
    k, (mi, (df, d)), c, r = a
    tag = f'r{board}{mi}_{c}_{r}'
    x = m.run(board, tag, f'0={c},1={r},18={df},8={d}')
    return (mi, c, r), x
jobs = [(0, (mi, M[mi]), c, r) for mi in range(7) for c in C for r in R]
with ThreadPoolExecutor(8) as ex: res = list(ex.map(one, jobs))
out = {f'{k[0]} {k[1]} {k[2]}': {kk: float(v) for kk, v in x.items()} for k, x in res}
json.dump(out, open(f'raw_{board}.json', 'w'), indent=0)
print(len(out))
