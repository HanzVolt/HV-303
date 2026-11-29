#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""TB-303 v1.4 drum lane: WAV -> IMA ADPCM (mono, 44.1 kHz, 4 bit) -> C table (common/tb303_drum_samples.h), with a
flash-budget check per device. Ground-up code (the IMA ADPCM algorithm is the public IMA / DVI one; no code copied).

  import_drums.py --synth                       the PLACEHOLDER kit: 12 sounds synthesized here (808 / 909-STYLE,
                                                not samples of any machine, not Hans's samples)
  import_drums.py --wav DIR [--map map.txt]     Hans's WAVs: every *.wav in DIR (sorted), or a map (v1.4, '|' fields,
                                                '#' comments):
                                                  S | LANE | NAME | file.wav [| ADPCM|PCM16|AUTO]   a sound (LANE: its
                                                     home lane, KICK SNARE CLAP C-HAT O-HAT RIDE TOM PERC; NAME <= 8 chars)
                                                  D | GENRE | LANE | NAME   the lane's AUTO sound in that genre
                                                     (GENRE ACID HOUSE TECHNO TRANCE; a lane without a D line: its first S)
                                                  options after the file: ADPCM / PCM16 / AUTO, TRIM=seconds (cut
                                                  there with a 20 ms fade, after the -60 dB trim)
  --check                                       only report the budget (no header written)
  --room-from fm1|smk37|both (default both)     the budget the AUTO formats are fitted to (the smaller device's)

Formats (v1.4): ADPCM (4 bit, the default) or PCM16 (16 bit, 4x the bytes; the drum voice plays both). AUTO sounds start
as ADPCM; then, while the kit still fits the smaller device's room, the AUTO sound with the lowest ADPCM SNR is made
PCM16: first the sounds under 30 dB ADPCM SNR, worst first (hats, cymbals, snares, claps: noise-like sounds code worst
in IMA ADPCM), then the kicks, smallest first, then the rest.

Each sound: to mono (mean of the channels), resampled to 44.1 kHz (linear) if needed, DC removed, the tail below
-60 dBFS trimmed (with a 5 ms fade), normalised to -1 dBFS peak, then IMA ADPCM. The encoder picks the start step index
that best fits the first 64 samples (a kick's first cycle is not smeared by the usual index-0 start).
Budget (per device): the app slot minus the image without samples minus a reserve (--reserve, default 32 KB) must hold the samples
(fm1/build and smk37/build: volt.bin's size, flash_account.txt's slot and volt.map's sample symbols: the last build)."""
import argparse, math, os, re, struct, sys, wave

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "common", "tb303_drum_samples.h")
FS = 44100
LANES = ["KICK", "SNARE", "CLAP", "C-HAT", "O-HAT", "RIDE", "TOM", "PERC"]
STEP = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97,
        107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
        876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871,
        5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623,
        27086, 29794, 32767]
IDX = [-1, -1, -1, -1, 2, 4, 6, 8]
RESERVE = 32 * 1024


def ima_decode_one(code, pred, idx):
    st = STEP[idx]
    d = st >> 3
    if code & 4: d += st
    if code & 2: d += st >> 1
    if code & 1: d += st >> 2
    pred = pred - d if code & 8 else pred + d
    pred = max(-32768, min(32767, pred))
    idx = max(0, min(88, idx + IDX[code & 7]))
    return pred, idx


def ima_encode(x, idx0):
    pred, idx, codes, err = 0, idx0, [], 0.0
    for s in x:
        st = STEP[idx]
        diff = s - pred
        code = 0
        if diff < 0: code = 8; diff = -diff
        if diff >= st: code |= 4; diff -= st
        if diff >= st >> 1: code |= 2; diff -= st >> 1
        if diff >= st >> 2: code |= 1
        pred, idx = ima_decode_one(code, pred, idx)
        err += (s - pred) ** 2
        codes.append(code)
    return codes, err


def best_idx0(x):
    head = x[:64]
    return min(range(0, 89, 2), key=lambda i: ima_encode(head, i)[1])


def to_bytes(codes):
    if len(codes) & 1: codes = codes + [0]
    return bytes(codes[i] | codes[i + 1] << 4 for i in range(0, len(codes), 2))   # low nibble first


def prep(x, rate):
    if rate != FS:
        n = int(len(x) * FS / rate)
        x = [x[min(int(i * rate / FS), len(x) - 1)] * (1 - (i * rate / FS) % 1) +
             x[min(int(i * rate / FS) + 1, len(x) - 1)] * ((i * rate / FS) % 1) for i in range(n)]
    m = sum(x) / max(1, len(x))
    x = [v - m for v in x]
    pk = max(1e-9, max(abs(v) for v in x))
    thr = pk * 10 ** (-60 / 20)
    end = len(x)
    while end > 1 and abs(x[end - 1]) < thr: end -= 1
    x = x[:min(len(x), end + 64)]
    f = min(len(x), int(0.005 * FS))
    for i in range(f): x[len(x) - f + i] *= 1 - i / f
    g = 32767 * 10 ** (-1 / 20) / pk
    return [int(round(max(-32768, min(32767, v * g)))) for v in x]


def read_wav(p):
    with wave.open(p) as w:
        ch, sw, rate, n = w.getnchannels(), w.getsampwidth(), w.getframerate(), w.getnframes()
        raw = w.readframes(n)
    if sw == 1: v = [(b - 128) / 128 for b in raw]
    elif sw == 2: v = [s / 32768 for s in struct.unpack("<%dh" % (len(raw) // 2), raw)]
    elif sw == 3: v = [int.from_bytes(raw[i:i + 3], "little", signed=True) / 8388608 for i in range(0, len(raw), 3)]
    elif sw == 4: v = [s / 2147483648 for s in struct.unpack("<%di" % (len(raw) // 4), raw)]
    else: raise SystemExit(f"{p}: {sw * 8}-bit not supported")
    return [sum(v[i:i + ch]) / ch for i in range(0, len(v), ch)], rate


# ---- the PLACEHOLDER kit (synthesized here: 808 / 909-STYLE recipes, our own; not samples of any machine)
class Rng:
    def __init__(self, s): self.s = s
    def n(self):
        self.s = (self.s * 1103515245 + 12345) & 0x7FFFFFFF
        return self.s / 0x3FFFFFFF - 1.0


def env(t, tau): return math.exp(-t / tau)


def hp1(x, fc):
    a = 1 / (1 + 2 * math.pi * fc / FS); y, px, out = 0.0, 0.0, []
    for v in x: y = a * (y + v - px); px = v; out.append(y)
    return out


def bp(x, fc, q):
    w = 2 * math.pi * fc / FS; al = math.sin(w) / (2 * q)
    b0, b2, a0, a1, a2 = al, -al, 1 + al, -2 * math.cos(w), 1 - al
    x1 = x2 = y1 = y2 = 0.0; out = []
    for v in x:
        y = (b0 * v + b2 * x2 - a1 * y1 - a2 * y2) / a0
        x2, x1, y2, y1 = x1, v, y1, y; out.append(y)
    return out


def synth_kit():
    r = Rng(303)
    def sec(s): return int(s * FS)
    def kick(f0, f1, tp, ta, dur, click):
        ph, o = 0.0, []
        for i in range(sec(dur)):
            t = i / FS; f = f1 + (f0 - f1) * env(t, tp); ph += 2 * math.pi * f / FS
            o.append(math.sin(ph) * env(t, ta) + (click * r.n() * env(t, 0.0015) if click else 0))
        return o
    def metal(freqs, dur, tau, fc):
        o = []
        for i in range(sec(dur)):
            t = i / FS
            o.append(sum(1 if (t * f) % 1 < 0.5 else -1 for f in freqs) / len(freqs) * env(t, tau))
        return hp1(bp(o, fc, 0.9), 6000)
    def snare(ft, tt, tn, dur, nf):
        ph, o = 0.0, []
        for i in range(sec(dur)):
            t = i / FS; ph += 2 * math.pi * ft * (1 + 0.5 * env(t, 0.01)) / FS
            o.append(0.55 * math.sin(ph) * env(t, tt))
        nz = hp1([r.n() * env(i / FS, tn) for i in range(sec(dur))], nf)
        return [a + 0.6 * b for a, b in zip(o, nz)]
    def clap(dur):
        o = []
        for i in range(sec(dur)):
            t = i / FS
            a = sum(env(t - k * 0.011, 0.004) for k in range(3) if t >= k * 0.011) + 0.7 * (env(t - 0.033, 0.09) if t >= 0.033 else 0)
            o.append(r.n() * a)
        return bp(o, 1100, 1.2)
    def tom(f0, dur):
        ph, o = 0.0, []
        for i in range(sec(dur)):
            t = i / FS; ph += 2 * math.pi * f0 * (1 + 0.6 * env(t, 0.03)) / FS
            o.append(math.sin(ph) * env(t, 0.16) + 0.08 * r.n() * env(t, 0.01))
        return o
    def cowbell(dur):
        o = []
        for i in range(sec(dur)):
            t = i / FS
            o.append(((1 if (t * 540) % 1 < .5 else -1) + (1 if (t * 800) % 1 < .5 else -1)) * (0.6 * env(t, 0.015) + 0.4 * env(t, 0.12)))
        return bp(o, 800, 2.5)
    def rim(dur):
        ph, o = 0.0, []
        for i in range(sec(dur)):
            t = i / FS; ph += 2 * math.pi * 1700 / FS
            o.append(math.sin(ph) * env(t, 0.008) + 0.5 * r.n() * env(t, 0.003))
        return bp(o, 2000, 1.5)
    M808 = [205.3, 304.4, 369.6, 522.7, 540, 800]
    return [
        ("KICK808", "KICK", kick(150, 48, 0.035, 0.35, 0.9, 0.0)),
        ("KICK909", "KICK", kick(230, 52, 0.018, 0.16, 0.45, 0.35)),
        ("SNARE909", "SNARE", snare(185, 0.06, 0.12, 0.3, 1500)),
        ("SNARE808", "SNARE", snare(165, 0.09, 0.07, 0.3, 3000)),
        ("CLAP", "CLAP", clap(0.35)),
        ("C-HAT", "C-HAT", metal(M808, 0.09, 0.022, 9000)),
        ("O-HAT", "O-HAT", metal(M808, 0.5, 0.16, 9000)),
        ("RIDE", "RIDE", metal([310, 456, 620, 810, 1100, 1470], 1.0, 0.45, 7000)),
        ("TOM", "TOM", tom(110, 0.6)),
        ("RIM", "PERC", rim(0.06)),
        ("COWBELL", "-", cowbell(0.4)),
        ("TOM HI", "-", tom(190, 0.45)),
    ]


def map_size(board):
    acc = os.path.join(ROOT, board, "build", "flash_account.txt")
    if not os.path.exists(acc): return None
    t = open(acc).read()
    used = int(re.search(r"USED app image.*?(\d+) B", t).group(1))
    slot = int(re.search(r"SLOT capacity\s+(\d+) B", t).group(1))
    vb = os.path.join(ROOT, board, "build", "volt.bin")    # the image as last built (flash_account.txt is only as new
    if os.path.exists(vb): used = os.path.getsize(vb)        # as the last measure_flash run; the slot size is fixed)
    cur = 0
    mp = os.path.join(ROOT, board, "build", "volt.map")
    if os.path.exists(mp):    # the samples already in that image (their rodata symbols)
        for m in re.finditer(r"^\s*\.rodata\.TBD_SD_\d+\s+0x[0-9a-f]+\s+0x([0-9a-f]+)", open(mp).read(), re.M):
            cur += int(m.group(1), 16)
    return slot, used, cur


GENRES = ["ACID", "HOUSE", "TECHNO", "TRANCE"]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--synth", action="store_true")
    ap.add_argument("--wav")
    ap.add_argument("--map")
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--out", help="write the header here instead of common/tb303_drum_samples.h (with --check: only if it fits)")
    ap.add_argument("--room-from", default="both", choices=["fm1", "smk37", "both"])
    ap.add_argument("--reserve", type=int, default=32 * 1024,
                    help="flash kept free besides the samples (default 32 KB). v1.8: the release check uses 1536 B on the FM-1 "
                         "(v1.7 was 4096 B) and 7168 B on the SMK-37, so the v1.5 kit is kept as it is.")
    ap.add_argument("--reserve-fm1", type=int, default=None, help="override --reserve for the FM-1")
    ap.add_argument("--reserve-smk37", type=int, default=None, help="override --reserve for the SMK-37 (7168 B, unchanged since v1.7)")
    a = ap.parse_args()
    defs = {}                                   # (genre, lane) -> sound name
    srcs, trims = {}, {}
    if a.synth:
        snds = [(n, l, prep(x, FS), "ADPCM") for n, l, x in synth_kit()]
        label = "PLACEHOLDER kit (synthesized by tools/import_drums.py --synth; 808/909-STYLE recipes, not samples of any machine, not Hans's samples)"
    elif a.wav:
        items = []
        if a.map:
            for ln in open(a.map):
                ln = ln.split("#", 1)[0].strip() if not ln.lstrip().startswith("#") else ""
                if not ln: continue
                f = [x.strip() for x in ln.split("|")]
                if f[0] == "S":
                    assert f[1] in LANES or f[1] == "-", ln
                    assert len(f[2]) <= 8, f"{f[2]}: names are 8 characters at most (the SOUND cell shows AUTO + the name)"
                    opt = " ".join(f[4:]).upper().split()
                    fm = next((o for o in opt if o in ("AUTO", "ADPCM", "PCM16")), "AUTO")
                    tr = next((float(o[5:]) for o in opt if o.startswith("TRIM=")), None)
                    items.append((f[2], f[1], os.path.join(a.wav, f[3]), fm, tr))
                elif f[0] == "D":
                    assert f[1] in GENRES and f[2] in LANES, ln
                    defs[(f[1], f[2])] = f[3]
                else: raise SystemExit(f"map: {ln}")
        else:
            for i, f in enumerate(sorted(x for x in os.listdir(a.wav) if x.lower().endswith(".wav"))):
                items.append((os.path.splitext(f)[0].upper()[:8], LANES[i] if i < 8 else "-", os.path.join(a.wav, f), "AUTO", None))
        snds = []
        for n, l, p, fm, tr in items:
            x, rate = read_wav(p)
            y = prep(x, rate)
            if tr is not None and len(y) > int(tr * FS):   # TRIM=s: cut there, with a 20 ms fade-out
                y = y[:int(tr * FS)]; fl = int(0.020 * FS)
                for i in range(fl): y[len(y) - fl + i] = int(round(y[len(y) - fl + i] * (1 - i / fl)))
                trims[n.upper()] = tr
            snds.append((n.upper(), l, y, fm))
            srcs[n.upper()] = os.path.basename(p)
        assert len({s[0] for s in snds}) == len(snds), "sound names must be unique"
        label = f"Hans's samples from {a.wav}"
    else:
        ap.error("--synth or --wav")
    enc = []
    for n, l, x, fm in snds:
        i0 = best_idx0(x)
        codes, err = ima_encode(x, i0)
        snr = 10 * math.log10(sum(v * v for v in x) / max(1e-9, err))
        enc.append(dict(n=n, l=l, ns=len(x), i0=i0, adpcm=to_bytes(codes), pcm=struct.pack("<%dh" % len(x), *x), snr=snr, req=fm,
                        fmt="PCM16" if fm == "PCM16" else "ADPCM"))
    def size(e): return len(e["pcm"]) if e["fmt"] == "PCM16" else len(e["adpcm"])
    def reserve_of(board):
        if board == "fm1" and a.reserve_fm1 is not None: return a.reserve_fm1
        if board == "smk37" and a.reserve_smk37 is not None: return a.reserve_smk37
        return a.reserve
    rooms = {}
    for board in ("fm1", "smk37"):
        r = map_size(board)
        if r: rooms[board] = r
    fit_to = [b for b in rooms if a.room_from in ("both", b)]
    room_min = min((rooms[b][0] - (rooms[b][1] - rooms[b][2]) - reserve_of(b)) for b in fit_to) if fit_to else None
    if room_min is not None:                    # AUTO: PCM16 for the worst-coded sounds while the kit fits
        auto_names = set(defs.values())
        def prio(e):                            # the badly coded first (SNR < 30 dB, worst first), then the kicks
            if e["snr"] < 30: return (0, e["snr"])   # (Hans: "keep the kick 16-bit if it fits": the genres' AUTO kicks
            if e["l"] == "KICK": return (1, e["n"] not in auto_names, len(e["pcm"]))   # first), then the rest
            return (2, e["snr"])
        for e in sorted((e for e in enc if e["req"] == "AUTO"), key=prio):
            extra = len(e["pcm"]) - len(e["adpcm"])
            if sum(size(x) for x in enc) + extra <= room_min: e["fmt"] = "PCM16"
    total = sum(size(e) for e in enc)
    print(f"{label}\n{len(enc)} sounds, {sum(e['ns'] for e in enc) / FS:.2f} s, {total} B ({total / 1024:.1f} KB); "
          f"all-ADPCM would be {sum(len(e['adpcm']) for e in enc)} B, all-PCM16 {sum(len(e['pcm']) for e in enc)} B")
    for e in enc:
        if e["n"] in trims: print(f"  ({e['n']}: TRIM at {trims[e['n']]:.3f} s with a 20 ms fade)")
        print(f"  {e['n']:9s} lane {e['l']:6s} {e['ns'] / FS * 1000:7.1f} ms  {e['fmt']:5s} {size(e):6d} B  (ADPCM {len(e['adpcm']):6d} B, "
              f"SNR {e['snr']:5.1f} dB; PCM16 {len(e['pcm']):6d} B)  {srcs.get(e['n'], '')}")
    ok = True
    for board in ("fm1", "smk37"):
        if board not in rooms:
            print(f"  {board}: no build/flash_account.txt yet: budget not checked"); continue
        slot, used, cur = rooms[board]
        res = reserve_of(board)
        room = slot - (used - cur) - res
        fits = total <= room
        ok &= fits
        print(f"  {board}: slot {slot} B, image {used} B (samples in it {cur} B), room for samples {room} B "
              f"({res} B reserve kept): {'FITS' if fits else 'DOES NOT FIT'} ({total} B, {100 * total / max(1, room):.1f} %)")
    names = [e["n"] for e in enc]
    gsm = []
    for g in GENRES:
        row = []
        for ln in LANES:
            nm = defs.get((g, ln))
            if nm is not None:
                assert nm in names, f"D {g} {ln}: no sound {nm}"; row.append(names.index(nm))
            else: row.append(next((i for i, e in enumerate(enc) if e["l"] == ln), 0))
        gsm.append(row)
    for g, row in zip(GENRES, gsm): print(f"  AUTO {g:6s}: " + ", ".join(f"{ln} {names[k]}" for ln, k in zip(LANES, row)))
    if a.check and (not ok or not a.out):
        return 0 if ok else 1
    lane_def = gsm[0]
    out = a.out or OUT
    with open(out, "w") as f:
        f.write("/* SPDX-License-Identifier: GPL-3.0-only */\n/* GENERATED by tools/import_drums.py: the drum lane's sounds, mono 44.1 kHz, IMA ADPCM 4 bit (low nibble\n")
        f.write(f" * first) or 16-bit PCM, and its tables. {label}. */\n")
        f.write("#ifndef TB303_DRUM_SAMPLES_H\n#define TB303_DRUM_SAMPLES_H\n#include <stdint.h>\n")
        f.write(f"#define TBD_PLACEHOLDER {1 if a.synth else 0}\n#define TBD_NSMP {len(enc)}u\n#define TBD_SMP_BYTES {total}u\n")
        f.write("#define TBD_FMT_ADPCM 0u\n#define TBD_FMT_PCM16 1u\n")
        f.write("static const int16_t TBD_IMA_STEP[89] = {" + ", ".join(map(str, STEP)) + "};\n")
        f.write("static const int8_t TBD_IMA_IDX[8] = {-1, -1, -1, -1, 2, 4, 6, 8};\n")
        for k, e in enumerate(enc):
            src = f", from {srcs[e['n']]}" if e["n"] in srcs else ""
            if e["fmt"] == "PCM16":             # (aligned for the int16 reads; decimal: the build's address check)
                w = struct.unpack("<%dh" % e["ns"], e["pcm"])
                f.write(f"static const int16_t TBD_SD_{k}[{len(w)}] __attribute__((section(\".rodata.TBD_SD_{k}\"), aligned(4))) = {{   /* {e['n']}: PCM16{src} */\n")
                for j in range(0, len(w), 16):
                    f.write("    " + ", ".join(str(v) for v in w[j:j + 16]) + ",\n")
            else:
                b = e["adpcm"]
                f.write(f"static const uint8_t TBD_SD_{k}[{len(b)}] __attribute__((section(\".rodata.TBD_SD_{k}\"))) = {{   /* {e['n']}: IMA ADPCM{src} */\n")
                for j in range(0, len(b), 24):
                    f.write("    " + ", ".join(f"0x{v:02X}" for v in b[j:j + 24]) + ",\n")
            f.write("};\n")
        f.write("typedef struct { const uint8_t *d; uint32_t n; uint8_t idx0, fmt; char name[14]; } tbd_smp_t;\n")
        f.write(f"static const tbd_smp_t TBD_SMP[TBD_NSMP] = {{\n")
        for k, e in enumerate(enc):
            f.write(f"    {{(const uint8_t *)TBD_SD_{k}, {e['ns']}u, {e['i0']}, TBD_FMT_{e['fmt']}, \"{e['n']}\"}},\n")
        f.write("};\n")
        f.write("static const uint8_t TBD_LANE_SMP[8] = {" + ", ".join(map(str, lane_def)) + "};   /* (ACID's AUTO sounds) */\n")
        f.write("/* SOUND AUTO: the sound per genre (ACID HOUSE TECHNO TRANCE) and lane (KICK SNARE CLAP C-HAT O-HAT RIDE TOM PERC) */\n")
        f.write("static const uint8_t TBD_GENRE_SMP[4][8] = {" + ", ".join("{" + ", ".join(map(str, r)) + "}" for r in gsm) + "};\n")
        # playback rate Q16 for -24..+24 semitones; the decay: the gain's factor per 32 samples (Q16), DECAY 0..126 =
        # a time constant of 15 ms .. 3 s (exponential), 127 = the natural tail (no envelope)
        f.write("static const uint32_t TBD_RATE[49] = {" + ", ".join(str(int(round(65536 * 2 ** ((s - 24) / 12)))) for s in range(49)) + "};\n")
        ks = []
        for d in range(128):
            if d == 127: ks.append(65536); continue
            tau = 0.015 * (3.0 / 0.015) ** (d / 126)
            ks.append(int(round(65536 * math.exp(-32 / (tau * FS)))))
        f.write("static const uint32_t TBD_DECAY_K[128] = {" + ", ".join(map(str, ks)) + "};\n#endif\n")
    print(f"wrote {out}")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
