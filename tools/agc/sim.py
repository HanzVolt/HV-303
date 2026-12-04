import json, numpy as np, itertools
raw = json.load(open('rawfine.json'))
D = [None, 25, 35, 45, 55, 65, 75, 85, 95, 105, 115, 127]; C = list(range(0, 128, 8)) + [127]; R = [0, 2, 4, 7, 10, 15, 20, 30, 40, 50, 63, 80, 100, 118, 127]
def L(d, c, r): return raw[f'{d} {c} {r}']
DA = ([25, 50, 75, 100, 127], [0, 1.2, 2.4, 3.2, 3.7])
def drv(d): return 0.0 if d is None else float(np.interp(d, *DA))
def tgt(d, c, r, lowmax=3.0):
    base = -14.14 + 3 * c / 127
    low = min(lowmax * (20 - r) / 20, max(0.0, L(d, c, r) - L(d, c, 20))) if r < 20 else 0.0
    t = base + drv(d) + low
    return t
def gain(d, c, r, lowmax=3.0):
    t = tgt(d, c, r, lowmax); g = t - L(d, c, r)
    if r >= 100 and c <= 32: g = 0.0 if L(d, c, r) <= t + 0.5 else g
    return max(-24, min(12, g))
def build(cn, rn, dn, lowmax=3.0):
    return {(d, c, r): gain(d, c, r, lowmax) for d in dn for c in cn for r in rn}
def interp(tab, cn, rn, dn, d, c, r):
    # drive: d None -> ORIGINAL plane; else DF, drive below dn[0] uses dn[0]
    def plane(dd):
        i = max(k for k in range(len(cn) - 1) if cn[k] <= c) if c < cn[-1] else len(cn) - 2
        j = max(k for k in range(len(rn) - 1) if rn[k] <= r) if r < rn[-1] else len(rn) - 2
        fx = (c - cn[i]) / (cn[i + 1] - cn[i]); fy = (r - rn[j]) / (rn[j + 1] - rn[j])
        v = lambda ii, jj: tab[(dd, cn[ii], rn[jj])]
        a = v(i, j) * (1 - fx) + v(i + 1, j) * fx; b = v(i, j + 1) * (1 - fx) + v(i + 1, j + 1) * fx
        return a * (1 - fy) + b * fy
    if d is None: return plane(None)
    ds = dn[1:]
    if d <= ds[0]: return plane(ds[0])
    k = max(q for q in range(len(ds) - 1) if ds[q] <= d) if d < ds[-1] else len(ds) - 2
    f = (d - ds[k]) / (ds[k + 1] - ds[k]); return plane(ds[k]) * (1 - f) + plane(ds[k + 1]) * f
def evalcfg(cn, rn, dn, lowmax=3.0):
    tab = build(cn, rn, dn, lowmax); err = []
    for d in D:
        for c in C:
            for r in R:
                if d is not None and d < 25: continue
                err.append(interp(tab, cn, rn, dn, d, c, r) - gain(d, c, r, lowmax))
    e = np.abs(err); return e.max(), np.percentile(e, 90), np.median(e), len(dn) * len(cn) * len(rn) - 0
if __name__ == '__main__':
    RN = [0, 4, 10, 20, 40, 63, 100, 127]
    for name, cn, rn, dn in [
        ('current 5c x 8r x 6d', [0, 32, 64, 96, 127], RN, [None, 25, 50, 75, 100, 127]),
        ('9c x 8r x 6d', [0, 16, 32, 48, 64, 80, 96, 112, 127], RN, [None, 25, 50, 75, 100, 127]),
        ('5c x 8r x 9d', [0, 32, 64, 96, 127], RN, [None, 25, 35, 45, 55, 65, 85, 105, 127][:1] + [25, 45, 65, 85, 105, 127] + [None][:0]),
        ('7c x 8r x 8d', [0, 24, 48, 72, 96, 112, 127], RN, [None, 25, 45, 65, 85, 105, 127]),
        ('9c x 8r x 8d', [0, 16, 32, 48, 64, 80, 96, 112, 127], RN, [None, 25, 45, 65, 85, 105, 127]),
        ('5c x 9r x 7d', [0, 32, 64, 96, 127], [0, 4, 10, 20, 40, 63, 80, 100, 127], [None, 25, 45, 65, 85, 105, 127]),
    ]:
        print(name, '%.2f %.2f %.2f nodes %d' % evalcfg(cn, rn, dn))
