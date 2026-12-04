#!/usr/bin/env python3
"""v2.2 FM-1 robot room: the FM-1's own kit header, tb303_drum_samples_fm1.h, made from the shared kit
(common/tb303_drum_samples.h) by storing its 16-bit PCM sounds LOSSLESSLY (TBD_FMT_LL). Decoded, every sound is the
shared kit's sound sample for sample (checked here, and on the host build's audio), so the drums sound exactly the same.
The IMA ADPCM sounds are copied unchanged.

TBD_FMT_LL: blocks of 16 samples. One header byte: bits 0-4 W (0..20, the residual width), bits 5-6 O (the fixed
predictor order 0..3: 0, x1, 2x1-x2, 3x1-3x2+x3; the history runs on across blocks, zeros before the start), then
16 residuals of W bits, two's complement, packed LSB first (2W bytes, so every block starts on a byte). Three zero
bytes pad the end (the decoder reads 4 bytes at a time). A sound is stored LL only when that is smaller than PCM16.
usage: fm1_kit.py [--in common/tb303_drum_samples.h] [--out common/tb303_drum_samples_fm1.h] [--min-save BYTES]"""
import re, sys, argparse, os
import numpy as np
B = 16
def pred(x1, x2, x3, o):
    return 0 if o == 0 else x1 if o == 1 else 2 * x1 - x2 if o == 2 else 3 * x1 - 3 * x2 + x3
def width(r):
    lo, hi = int(r.min()), int(r.max())
    if lo == 0 and hi == 0: return 0
    w = 1
    while not (-(1 << (w - 1)) <= lo and hi <= (1 << (w - 1)) - 1): w += 1
    return w
def encode(x):
    x = np.asarray(x, np.int64); n = len(x); nb = (n + B - 1) // B
    xp = np.concatenate((np.zeros(3, np.int64), x, np.zeros(nb * B - n, np.int64)))   # (the pad: zero samples)
    R = {}
    for o in range(4):
        c = xp[3:]; a = xp[2:-1]; b = xp[1:-2]; d = xp[0:-3]
        R[o] = c - (0 if o == 0 else a if o == 1 else 2 * a - b if o == 2 else 3 * a - 3 * b + d)
    out = bytearray()
    for k in range(nb):
        best = None
        for o in range(4):
            r = R[o][k * B:(k + 1) * B]; w = width(r)
            if best is None or w < best[0]: best = (w, o, r)
        w, o, r = best
        assert w <= 31
        out.append(w | (o << 5))
        acc = 0
        for j, v in enumerate(r): acc |= (int(v) & ((1 << w) - 1)) << (j * w)
        out += acc.to_bytes(2 * w, 'little')
    return bytes(out) + b'\0\0\0'
def decode(d, n):                                 # the firmware's tbd_ll_block, in Python
    out = []; p = 0; x1 = x2 = x3 = 0
    while len(out) < n:
        h = d[p]; p += 1; w = h & 31; o = h >> 5; bit = 0
        for j in range(B):
            u = int.from_bytes(d[p + (bit >> 3): p + (bit >> 3) + 4], 'little')
            r = 0
            if w:
                r = (u >> (bit & 7)) & ((1 << w) - 1)
                if r >> (w - 1): r -= 1 << w
            x = pred(x1, x2, x3, o) + r; x3, x2, x1 = x2, x1, x; out.append(x); bit += w
        p += 2 * w
    return out[:n]
def main():
    ap = argparse.ArgumentParser()
    here = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "common")
    ap.add_argument("--in", dest="inp", default=os.path.join(here, "tb303_drum_samples.h"))
    ap.add_argument("--out", default=os.path.join(here, "tb303_drum_samples_fm1.h"))
    ap.add_argument("--min-save", type=int, default=1)
    a = ap.parse_args()
    src = open(a.inp).read()
    total = 0; rep = []
    def sub(m):
        nonlocal total
        num, n, name, rest, body = m.group(1), int(m.group(2)), m.group(3), m.group(4), m.group(5)
        x = [int(v) for v in re.findall(r'-?\d+', body)]
        assert len(x) == n
        e = encode(x)
        if len(e) + a.min_save > 2 * n:
            total += 2 * n; rep.append((name, 2 * n, 2 * n, "PCM16")); return m.group(0)
        assert decode(e, n) == x, name
        total += len(e); rep.append((name, 2 * n, len(e), "LL"))
        lines = ",\n".join("    " + ", ".join("0x%02X" % b for b in e[i:i + 24]) for i in range(0, len(e), 24))
        return (f'static const uint8_t TBD_SD_{num}[{len(e)}] __attribute__((section(".rodata.TBD_SD_{num}"))) = {{   '
                f'/* {name}: LOSSLESS (TBD_FMT_LL, = the shared kit\'s PCM16), from {rest} */\n{lines}\n}};')
    out = re.sub(r'static const int16_t TBD_SD_(\d+)\[(\d+)\][^{]*\{\s*/\* (\S+): PCM16, from ([^\n]*?) \*/\n(.*?)\n\};', sub, src, flags=re.S)
    for m in re.finditer(r'static const uint8_t TBD_SD_(\d+)\[(\d+)\][^\n]*/\* (\S+): IMA ADPCM', out):
        total += int(m.group(2)); rep.append((m.group(3), int(m.group(2)), int(m.group(2)), "ADPCM (unchanged)"))
    ll = {r[0] for r in rep if r[3] == "LL"}
    def tab(m):
        return m.group(0).replace("TBD_FMT_PCM16", "TBD_FMT_LL") if m.group(1) in ll else m.group(0)
    out = re.sub(r'\{\(const uint8_t \*\)TBD_SD_\d+, \d+u, \d+, TBD_FMT_\w+, "([^"]+)"\}', tab, out)
    out = re.sub(r'#define TBD_SMP_BYTES \d+u', f'#define TBD_SMP_BYTES {total}u', out)
    out = out.replace("#define TBD_FMT_PCM16 1u\n", "#define TBD_FMT_PCM16 1u\n#define TBD_FMT_LL 2u\n")
    out = out.replace("#ifndef TB303_DRUM_SAMPLES_H\n#define TB303_DRUM_SAMPLES_H\n",
        "#ifndef TB303_DRUM_SAMPLES_H\n#define TB303_DRUM_SAMPLES_H\n/* v2.2 FM-1: GENERATED from tb303_drum_samples.h by tools/fm1_kit.py: the same sounds, the PCM16 ones stored\n * losslessly (TBD_FMT_LL, see fm1_kit.py); decoded they are the shared kit's samples exactly. */\n", 1)
    open(a.out, "w").write(out)
    old = sum(r[1] for r in rep)
    for r in rep: print(f"{r[0]:9s} {r[1]:7d} -> {r[2]:7d}  {r[3]}")
    print(f"kit {old} -> {total} B, {old - total} B smaller, every LL sound decodes to the shared kit's samples exactly")
main()
