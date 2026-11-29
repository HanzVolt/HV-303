#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""TB-303 circuit model: component values -> fixed-point coefficient tables (tb303_tables.h).

Every number below cites /workspace/tb303-research/TB303_circuit_reference.md (section in brackets).
CHOICE = an explicit modelling choice for an item the reference marks UNVERIFIED (listed in MODELING-CHOICES.md).
Run: python3 gen_tb303_tables.py > tb303_tables.h   (deterministic; no float in the firmware)
"""
import math

FS = 44100.0            # platform.c FS
OS = 2                  # ladder oversampling (CHOICE: 2x, for the input-pair tanh and resonance near Nyquist)
FSO = FS * OS
N = 128                 # knob positions 0..127 (prior firmware's 0-127 pot convention)
Q24 = 1 << 24

def k1(tau):            # one-pole per-sample coefficient 1-exp(-1/(tau*fs)), Q24
    return int(round((1 - math.exp(-1.0 / (tau * FS))) * Q24))

def k1o(tau):           # same at the oversampled ladder rate
    return int(round((1 - math.exp(-1.0 / (tau * FSO))) * Q24))

def rA(p):              # audio (A) taper: 10 % resistance at mid rotation (CHOICE: standard A-law approximation)
    k = 2 * math.log(9)
    return (math.exp(k * p) - 1) / (math.exp(k) - 1)

def pos(i): return i / (N - 1)

LN10 = math.log(10)
out = []
def arr(name, vals, typ="int32_t"):
    out.append(f"static const {typ} {name}[{len(vals)}] = {{")
    for i in range(0, len(vals), 8):
        out.append("    " + ", ".join(str(v) for v in vals[i:i + 8]) + ",")
    out.append("};")
def const(name, v, note=""):
    out.append(f"#define {name} {v}" + (f"   /* {note} */" if note else ""))

# ---------------- MEG [4.1]: VR6 ENV DECAY 1M(A) as a variable resistor; to 10 %: MIN 200 ms, MAX 2.5 s (SN p.5)
# T10(p) = 0.2 + 2.3 * rA(p) (the pot's resistance adds to the minimum path; CHOICE: A-taper law above)
arr("TB_MEG_KD_STOCK", [k1((0.2 + 2.3 * rA(pos(i))) / LN10) for i in range(N)])
const("TB_MEG_KD_ACCENT_STOCK", k1(0.2 / LN10), "accent: decay forced to the minimum, ~200 ms to 10 % [6.2.1]")
# MEG attack [4.1]: charge via D37 + R152 100R into C62 1uF (tau 0.1 ms) for the trigger pulse from
# C54 0.047uF x R148 10k (0.47 ms; INFERRED pulse length -> CHOICE: 21 samples)
const("TB_MEG_KATT", k1(100 * 1e-6), "tau = R152 100R x C62 1uF")
const("TB_MEG_ATT_N", int(round(0.047e-6 * 10e3 * FS)), "C54 0.047uF x R148 10k pulse, samples")
# Devil Fish [12]: Normal Decay and Accent Decay pots, each 30 ms - 3 s (CHOICE: exponential law across the pot)
arr("TB_MEG_KD_DF", [k1(0.03 * 100 ** pos(i) / LN10) for i in range(N)])

# ---------------- VEG [4.2]: R123 1.5M x C42 1uF = 1.5 s (DERIVED); 4 ms delay, 3 ms attack; gate off: 8 ms + 8 ms linear (DFM p.4/p.6)
const("TB_VEG_KD_STOCK", k1(1.5), "R123 1.5M x C42 1uF")
const("TB_VEG_DELAY_N", int(round(0.004 * FS)), "4 ms measured delay (DFM p.4)")
const("TB_VEG_ATT_STEP", int(round(Q24 / (0.003 * FS))), "3 ms attack (DFM p.4); CHOICE: linear rise")
const("TB_VEG_HOLD_N", int(round(0.008 * FS)), "8 ms of normal volume after gate-off (DFM p.6)")
const("TB_VEG_FALL_K", int(round(Q24 / (0.008 * FS))), "then 8 ms linear fall (DFM p.6)")
# DF [12]: Decay pot drives the VEG. First half 16 ms -> 3 s (CHOICE: exponential), second half: 3 s decay towards a
# final level from silence to full (infinite sustain at the end)
vk, vs = [], []
for i in range(N):
    p = pos(i)
    if p <= 0.5:
        vk.append(k1(0.016 * (3 / 0.016) ** (p / 0.5) / LN10)); vs.append(0)
    else:
        vk.append(k1(3.0 / LN10)); vs.append(int(round((p - 0.5) / 0.5 * Q24)))
arr("TB_VEG_KD_DF", vk); arr("TB_VEG_SUS_DF", vs)
# DF Soft Attack 0.3 - 30 ms on non-accented notes (DFM p.4) (CHOICE: exponential pot law, linear rise)
arr("TB_VEG_ATT_DF", [int(round(Q24 / (0.0003 * 100 ** pos(i) * FS))) for i in range(N)])
const("TB_VEG_ATT_DF_ACCENT", int(round(Q24 / (0.0003 * FS))), "accented notes: the fast end, 0.3 ms (CHOICE)")
const("TB_VEG_KREL_DF", k1(0.004), "DF note end: log decay from gate-off (DFM p.6); CHOICE tau 4 ms")

# ---------------- SLIDE [7]: C35 0.22uF charged through the DAC's 100k: tau 22 ms (DERIVED), ~60 ms audible (DFM p.16)
const("TB_SLIDE_K_STOCK", k1(100e3 * 0.22e-6), "100k x 0.22uF")
# DF: Slide Time pot 0-500k in series with the 100k DAC plus 3.3k (DFM p.16); CHOICE: linear pot
arr("TB_SLIDE_K_DF", [k1((103.3e3 + 500e3 * pos(i)) * 0.22e-6) for i in range(N)])

# ---------------- ACCENT -> VCA [5][6.1]: R119 47k x C36 0.033uF = 1.55 ms
const("TB_ACC_K", k1(47e3 * 0.033e-6), "R119 47k x C36 33nF")

# ---------------- ACCENT SWEEP network [6.1]: source = MEG x accent pot -> D24 -> R46 47k -> VR4 2nd gang (50k B,
# conflict resolved to 50k) -> C13 1uF; wiper -> 100k mixing resistor to the cutoff summing node.
# CHOICE: summing node as a virtual ground (load not traced); D24 ideal with 0.6 V drop.
# Sweep speed (DF [12]): Normal = C13 1uF (stock). Fast / Slow part values UNVERIFIED -> CHOICE 0.22uF / 3.3uF.
R46, POT, RMIX = 47e3, 50e3, 100e3
CAPS = [0.22e-6, 1.0e-6, 3.3e-6]      # FAST, NORMAL, SLOW
names = ["AON", "AOFF", "VTH", "WON", "WOFF"]
tabs = {n: [] for n in names}
for C in CAPS:
    for i in range(N):
        r = pos(i)                          # resonance knob = wiper position (CCW = diode/47k end, CW = C13 end)
        R1 = R46 + r * POT
        R2 = max((1 - r) * POT, 50.0)       # (wiper resistance floor)
        R3 = RMIX
        Rp = R1 * R3 / (R1 + R3)
        Rth = R2 + Rp
        tabs["AON"].append(k1(Rth * C))
        tabs["AOFF"].append(k1((R2 + R3) * C))
        tabs["VTH"].append(int(round(R3 / (R1 + R3) * Q24)))
        tabs["WON"].append(int(round(Rp / Rth * Q24)))
        tabs["WOFF"].append(int(round(R3 / (R2 + R3) * Q24)))
for n in names:
    arr("TB_SW_" + n, tabs[n])
const("TB_DIODE_V", int(round(0.6 * 65536)), "D24 drop, volts Q16 (CHOICE ideal diode 0.6 V)")
const("TB_MEG_PEAK_V", int(round(4.7 * 65536)), "MEG peak: 5.333 V rail minus a diode (CHOICE), volts Q16")

# ---------------- VCF cutoff [3]: ring 500 Hz at CUTOFF centre, ENV MOD min (SN p.7 cal: 2 ms period),
# max ring ~2.5 kHz (DERIVED from DFM p.6) -> +2.32 oct; CHOICE: symmetric -2.32 oct (100 Hz), linear in octaves.
# DF: max ~5 kHz, range extended both ways (DFM p.6) -> CHOICE 50 Hz .. 5 kHz.
const("TB_CUT_REF_HZ", 478, "TM3 FREQ trim: puts the SN p.7 calibration ring at 2.0 ms (500 Hz) in this model")
const("TB_CUT_SPAN_STOCK_Q16", int(round(2 * math.log2(2500 / 500) * 65536)), "-2.32..+2.32 octaves")
const("TB_CUT_LO_DF_Q16", int(round(math.log2(50 / 500) * 65536)))
const("TB_CUT_SPAN_DF_Q16", int(round(math.log2(5000 / 50) * 65536)))
# Env mod [3.2]: VR5 50k(A) with R61 10k at the CCW end -> wiper fraction (10k + 50k rA)/60k (min 1/6, never zero).
# DF: R61 shorted (zero possible) and ~3x range (RW-M 100k parallel to R63 220k) -> 3 rA(p).
# CHOICE: full MEG at stock max = 4 octaves; lowering of the base cutoff (SN p.8 "gimmick") = half the excursion,
# measured from the stock minimum so that the SN calibration point stays at 500 Hz.
ENV_OCT = 4.0
arr("TB_ENV_FRAC_STOCK", [int(round((10e3 + 50e3 * rA(pos(i))) / 60e3 * 65536)) for i in range(N)])
arr("TB_ENV_FRAC_DF", [int(round(3 * rA(pos(i)) * 65536)) for i in range(N)])
const("TB_ENV_OCT_Q16", int(round(ENV_OCT * 65536)))
const("TB_ENV_MINFRAC_Q16", int(round(65536 / 6)))
# Accent sweep into the cutoff via 100k vs the env-mod wiper via R63 220k: 2.2x octaves per volt
const("TB_SW_OCT_PER_V_Q16", int(round(ENV_OCT / 4.7 * 220e3 / 100e3 * 65536)), "octaves per wiper volt")

# Ladder [3]: TS1 core (verified: reproduces s^4+6.727s^3+14.142s^2+9.514s+1 for C1=C/2) with C18/C = 0.018/0.033.
# Ring (phase -180 deg) at w = 1.631 G; linear oscillation threshold k = 30.4 (on v4).
R1RATIO = 0.033 / 0.018
const("TB_LAD_R1_Q16", int(round(R1RATIO * 65536)), "C/C18 = 0.033/0.018")
# g (Q24, per oversampled step) = 2 pi f / 1.631 / FSO
const("TB_G_PER_HZ_Q24", int(round(2 * math.pi / 1.631 / FSO * Q24)), "g per Hz of ring frequency, Q24")
const("TB_G_MAX", int(round(0.75 * Q24)), "cap: ring ~17 kHz at 2x")
const("TB_G_MIN", int(round(2 * math.pi * 20 / 1.631 / FSO * Q24)), "floor: ring 20 Hz")
const("TB_KOSC_Q8", int(round(30.4 * 256)), "linear threshold of the core")
# Coupling caps [3.2] (TS2: extra poles ~10 Hz, 2nd low peak): output diff amp inputs C25/C27 0.1uF with R113/R114
# 100k (15.9 Hz) and the C14/C15 1uF resonance coupling into VR4 (CHOICE: 10 Hz, the TS2 cluster).
const("TB_HPA_K", k1o(100e3 * 0.1e-6), "15.9 Hz at the ladder rate")
const("TB_HPB_K", k1o(1 / (2 * math.pi * 10)), "10 Hz at the ladder rate")
# Ladder input level [3.1]: R62 220k into R70 2.2k (INFERRED) -> saw 6.5 Vpp (3.25 V peak) x 0.0099 / (2 VT 52 mV)
const("TB_IN_GAIN_Q8", int(round(3.25 * 2.2e3 / 222.2e3 / 0.052 * (1 << 20) / 32768 * 256)), "osc Q15 -> ladder Q20, x256")
# DF overdrive [12]: none .. normal .. 66.6x. CHOICE: 0..1 linear over the first 20 % (DFM stock setting "2"), then
# exponential to 66.6x
arr("TB_DRIVE_DF_Q8", [int(round(((pos(i) / 0.2) if pos(i) < 0.2 else 66.6 ** ((pos(i) - 0.2) / 0.8)) * 256)) for i in range(N)])
# DF tracking [12]: linear Hz per volt, max 2.7 kHz/V, zero near C (2 V). g per (volt Q16) per knob unit:
const("TB_TRK_G_PER_V_Q8", int(round(2700 * 2 * math.pi / 1.631 / FSO * Q24 / 65536 * 256)), "g(Q24) per volt(Q16) at full, x256")

# ---------------- output [5]: bass loss 32 Hz -5 dB (DFM p.6). CHOICE: two equal 1-poles fitted to that figure
# (28.2 Hz each); DF bass mod (C20/C21 x10, RW-M): -1 dB at 32 Hz -> 11.2 Hz each.
def hp_fit(db):
    g = 10 ** (db / 2 / 20); return 32 * math.sqrt(1 / g ** 2 - 1)
f_st, f_df = hp_fit(-5), hp_fit(-1)
const("TB_OUT_HP_STOCK", k1(1 / (2 * math.pi * f_st)), f"{f_st:.1f} Hz")
const("TB_OUT_HP_DF", k1(1 / (2 * math.pi * f_df)), f"{f_df:.1f} Hz")
# DF muffler [12] UNVERIFIED circuit -> CHOICE: split at 150 Hz (bass unaffected), soft (1) / harder buzz (2) clip of the top
const("TB_MUF_SPLIT_K", k1(1 / (2 * math.pi * 150)))
const("TB_MUF_LIM_SOFT", int(0.45 * 2 ** 20), "muffler 1: clip level, Q20 (~ -7 dB under a full ring)")
const("TB_MUF_LIM_HARD", int(0.22 * 2 ** 20), "muffler 2: clip level, Q20 (harder: the buzz)")

# VCA [5]: CHOICES (UNVERIFIED scaling): accent path weight 1.0 x VEG full scale; sweep wiper -> VCA 0.3 per 2.79 V
const("TB_W_ACC_Q16", 65536)
const("TB_W_SW_Q16", int(round(0.3 / 2.79 * 65536)), "per wiper volt")

# Pitch [2.2]: A key 2.75 V = 110 Hz, 1 V/oct. phase inc = 2^(V - 2.75 + log2(110 * 2^32 / FS))
const("TB_CV_OFF_Q16", int(round((math.log2(110 * 2 ** 32 / FS) - 2.75) * 65536)))
const("TB_CV_LOWC_Q16", 2 * 65536, "low C key = 2.0 V (DERIVED)")
const("TB_TUNE_SPAN_Q16", int(round(2 * 700 / 1200 * 65536)), "VR2 TUNING: +-700 cents")
# Square shaper [2.1] Q8 + C10/C11: level 5..8 V (3 Vpp) vs saw 6.5 Vpp; duty and edge UNVERIFIED -> CHOICE:
# AC-coupled threshold at the saw mean (50 %), soft switching over +-8 % of the ramp
const("TB_SQ_GAIN_Q8", int(round(1.5 / 0.16 * 256)))
const("TB_SQ_LEVEL_Q15", int(round(3.0 / 6.5 * 32768)))

# Ladder per-g terms, tabulated (129 points + 1 over g = 0..0.75, linear interpolation, error < 1e-4): the three
# diagonal-implicit Gauss-Seidel reciprocals 1/(1+g r1), 1/(1+2g), 1/(1+3g) and the threshold compensation of this
# discretisation, 1 + 2.1 g + 0.9 g^2 (fitted, design/proto2.c). Replaces three divides and a polynomial per sample.
LADT = []
for i in range(130):              # (one past 0.75: the interpolation reads i + 1)
    g = 0.75 * i / 128
    LADT += [int(round(Q24 / (1 + g * R1RATIO))), int(round(Q24 / (1 + 2 * g))), int(round(Q24 / (1 + 3 * g))),
             int(round(Q24 * (1 + 2.1 * g + 0.9 * g * g)))]
arr("TB_LADT", LADT)
const("TB_LADT_POS_K", int(round(128 / 0.75 / 256 * 65536)), "g Q24 -> table position Q16: (g * K) >> 16")


# v1.4 BASS (resonance bass compensation; NOT a 303 circuit: an added feature, bass-comp-and-drums-plan.md A.3 option 3).
# A one-pole LP of the clamped ladder input, added to the ladder output before the VCA. Gain = BASS/127 x Gc[cutoff] x Gr[res],
# LP corner tracking the cutoff knob. Knots measured by tb303-research/bassdrum-work/law2.py (law2.out), linear in between.
def lin(knots, i):
    ks = sorted(knots)
    for a, b in zip(ks, ks[1:]):
        if a <= i <= b:
            return knots[a] + (knots[b] - knots[a]) * (i - a) / (b - a)
    return knots[ks[-1]]
BH = {0: 25, 32: 45, 64: 80, 96: 120, 127: 150}
arr("TB_BASS_K", [int(round((1 - math.exp(-2 * math.pi * lin(BH, i) / FS)) * Q24)) for i in range(128)])
GC = [{0: 20103, 32: 36460, 64: 50231, 96: 58286, 127: 58677},     # ORIGINAL
      {0: 7677, 32: 32799, 64: 55552, 96: 57554, 127: 54454},      # DEVILFISH, normal resonance
      {0: 10435, 32: 34117, 64: 56652, 96: 58482, 127: 55137}]     # DEVILFISH, high resonance (ACC SW 0/1)
arr("TB_BASS_GC", [int(round(lin(g, i))) for g in GC for i in range(128)])
GR = {0: 0, 16: 0.75, 32: 0.88, 64: 0.95, 96: 0.985, 127: 1.0}       # 1 - passband ratio, normalised to res 127
arr("TB_BASS_GR", [int(round(65536 * lin(GR, i))) for i in range(128)])

print("/* generated by gen_tb303_tables.py: do not edit */")
print("#pragma once")
print("#include <stdint.h>")
print("\n".join(out))
