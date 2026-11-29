#!/usr/bin/env python3
"""v1.4 kit check: the host render of kit_check_<genre>.txt (8 lanes auditioned, the 303 silent) against the sounds stored
in tb303_drum_samples.h (PCM16 as stored, ADPCM decoded here): each hit must be the stored sound x a gain (corr > 0.9999).
usage: kit_check.py OUT.wav GENRE(0..3) [HEADER]"""
import sys, re, wave, os
import numpy as np
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "tools")); import import_drums as I
wav, g = sys.argv[1], int(sys.argv[2])
hp = sys.argv[3] if len(sys.argv) > 3 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "common", "tb303_drum_samples.h")
h = open(hp).read()
w = wave.open(wav); x = np.frombuffer(w.readframes(w.getnframes()), np.int16).reshape(-1, w.getnchannels())[:, 0].astype(float)
smp = re.findall(r'\{\(const uint8_t \*\)TBD_SD_(\d+), (\d+)u, (\d+), TBD_FMT_(\w+), "([^"]+)"\}', h)
gs = re.search(r'TBD_GENRE_SMP\[4\]\[8\] = \{(.*)\};', h).group(1)
row = [int(v) for v in re.findall(r'\{([^}]*)\}', gs)[g].split(',')]
def stored(k):
    num, n, i0, fmt, name = smp[k]
    body = re.search(r'TBD_SD_%s\[\d+\][^{]*\{\s*/\*[^*]*\*/([^}]*)\}' % num, h).group(1)
    if fmt == "PCM16": return np.array([int(v) for v in re.findall(r'-?\d+', body)], float)
    b = [int(v, 16) for v in re.findall(r'0x([0-9A-F]{2})', body)]; p, ix, out = 0, int(i0), []
    for j in range(int(n)):
        c = b[j >> 1] >> 4 if j & 1 else b[j >> 1] & 15
        p, ix = I.ima_decode_one(c, p, ix); out.append(p)
    return np.array(out, float)
nz = np.nonzero(np.abs(x) > 0)[0]
lanes = ["KICK", "SNARE", "CLAP", "C-HAT", "O-HAT", "RIDE", "TOM", "PERC"]
ok = True
t = nz[0] - 200                                  # the first hit; the next ones 1.5 s apart
for l in range(8):
    k = row[l]; s = stored(k); seg = x[t + int(1.5 * 44100 * l): t + int(1.5 * 44100 * l) + len(s) + 400]
    best = max(range(0, 400), key=lambda o: np.dot(s[:len(seg) - o], seg[o:o + len(s)]) if len(seg) - o > 0 else -1)
    y = seg[best:best + len(s)]; m = min(len(s), len(y))
    c = np.dot(s[:m], y[:m]) / np.sqrt(np.dot(s[:m], s[:m]) * np.dot(y[:m], y[:m]))
    gn = np.dot(s[:m], y[:m]) / np.dot(s[:m], s[:m]); r = y[:m] - gn * s[:m]
    res = 20 * np.log10(np.sqrt((r ** 2).mean()) / np.sqrt((y[:m] ** 2).mean()))
    good = c > 0.9999; ok &= good
    print(f"{'PASS' if good else 'FAIL'} kit {['ACID', 'HOUSE', 'TECHNO', 'TRANCE'][g]} {lanes[l]:6s} AUTO {smp[k][4]:8s} {smp[k][3]:5s}: "
          f"output = stored x {gn:.4f}, corr {c:.6f}, residual {res:.1f} dB (the int16 rounding at that level)")
sys.exit(0 if ok else 1)
