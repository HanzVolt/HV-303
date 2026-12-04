/* SPDX-License-Identifier: GPL-3.0-only */
/* TB-303 circuit model: one voice, fixed point (pi32v2 has no FPU), ORIGINAL and DEVILFISH.
 * Source of truth: TB303_circuit_reference.md (section numbers in [brackets]); coefficients come from
 * gen_tb303_tables.py, which holds every component value and every modelling CHOICE.
 *
 * Signal chain per sample (all inside tb303_render, the scored path):
 *   pitch CV (DAC, C35 slide RC) -> expo converter (1 V/oct, A = 2.75 V = 110 Hz) -> saw core (rising ramp, reset
 *   band-limited by polyBLEP) -> Q8 square shaper (or the saw) -> ladder input level (R62/R70) x overdrive ->
 *   Q12 input pair (tanh) -> 4-pole diode ladder (TS1 core, C18 = 0.545 C), 2x oversampled, diagonal-implicit
 *   Gauss-Seidel -> C25/C27 output coupling (15.9 Hz) -> resonance return through C14/C15 (10 Hz) and VR4 ->
 *   BA662 VCA (VEG + accent path R119/C36 + sweep) -> output coupling caps (bass loss) -> DF muffler -> out.
 *   Cutoff = expo(pot + env mod (MEG x VR5, with the SN p.8 base-lowering) + accent sweep wiper via 100k)
 *   [+ DF linear tracking]. No key tracking in ORIGINAL.
 * Units: CV volts Q16; MEG/VEG Q24 (1.0 = peak); sweep node volts Q16; ladder Q20 (1.0 = 2 VT); g Q24. */
#ifndef TB303_DSP_C
#define TB303_DSP_C
#include <stdint.h>
#include "tb303_tables.h"
#include "tb303_agc.h"

#define TB_ONE (1 << 24)

/* ---- knob block (main loop writes; 0..127 like the prior firmware's pots) ---- */
enum { TBK_CUTOFF, TBK_RESO, TBK_ENVMOD, TBK_DECAY, TBK_ACCENT, TBK_TUNE, TBK_WAVE, TBK_VOLUME,
       TBK_DF_DRIVE, TBK_DF_TRACK, TBK_DF_SOFTATK, TBK_DF_SLIDE, TBK_DF_NDECAY, TBK_DF_ADECAY, TBK_DF_VEGDECAY,
       TBK_DF_MUFFLER, TBK_DF_SWEEP, TBK_DF_ACCSW, TBK_MODEL, TBK_BASS, TBK_N };   /* v1.4: TBK_BASS (resonance bass comp) */
/* DF switch values: MUFFLER 0 off / 1 soft / 2 hard; SWEEP 0 fast / 1 normal / 2 slow;
 * ACCSW (DFM p.17): 2 = sweep on, normal res; 1 = sweep on, high res; 0 = sweep off, high res. MODEL 0 ORIG / 1 DF */

typedef struct {
    int32_t oct_base;       /* cutoff pot + env-mod base lowering, octaves Q16 re 500 Hz ring */
    int32_t env_oct;        /* octaves Q16 for MEG = 1.0 */
    int32_t sw_oct;         /* octaves Q16 per wiper volt (0: sweep off) */
    int32_t k_q8;           /* resonance feedback (VR4 gang 1) */
    int32_t in_gain;        /* osc Q15 -> ladder Q20, x256 (incl. DF overdrive) */
    int32_t trk;            /* DF tracking: g per volt, x256 (0 in ORIGINAL) */
    int32_t kd_norm, kd_acc;/* MEG decay coefficients, Q24 */
    int32_t vs_scale;       /* accent pot: MEG(Q24) -> accent wiper (Q24) x accpot */
    int32_t sw_aon, sw_aoff, sw_vth, sw_won, sw_woff;   /* sweep network (res position, C13 value) */
    int32_t veg_kd, veg_sus, veg_att, veg_att_acc, veg_delay;
    int32_t slide_k;        /* C35 RC per sample, Q24 */
    int32_t cv_off;         /* tuning + expo constant, Q16 */
    int32_t out_hp;         /* output coupling caps */
    int32_t out_gain;       /* VOLUME, Q14 (v1.2; 16384 = VOLUME 127) */
    int32_t agc;            /* v2.2 auto-gain target, Q14 (16384 = 0 dB) from TB_AGC (CUTOFF, RESO, model, DRIVE) */
    int32_t muf_lim;        /* DF muffler clip level (Q20) above the 150 Hz split */
    int32_t bass_g, bass_k; /* v1.4 BASS: parallel bass gain Q16 (0 = off, bit-exact v1.3), its LP coefficient Q24 */
    uint8_t wave, df, muffler, pad;
} tb_coef_t;

/* ---- voice state (ISR only, except the event calls between render chunks, same context) ---- */
typedef struct {
    uint32_t ph;
    int32_t cv, cvt, cvx;     /* CV Q16; cvx: the C35 node in Q24 (no truncation stall in the slide) */
    int32_t meg, mtgt, mk, kd;      /* MEG: follows mtgt at rate mk (charge pulse, then decay) */
    int32_t veg, vtgt, vk, vstep;   /* VEG: veg += vstep + (vtgt - veg) * vk: linear and exponential segments */
    uint32_t meg_n, veg_n;          /* samples to the next envelope event (0: none); events run between chunks */
    int32_t vatt;                   /* this note's attack step */
    int32_t vst;                    /* VEG segment: 0 off, 1 delay, 2 attack, 3 decay/sustain, 4 hold, 5 fall, 6 DF release */
    int32_t acc_lp, vc;
    int32_t v0, v1, v2, v3, hpa, hpb, rc0, rc1, rc3;
    int32_t ohp1, ohp2, mlp;
    int32_t blp;                    /* v1.4 BASS: one-pole LP of the clamped ladder input (Q20) */
    int32_t bg;                     /* v1.5: the BASS gain in use (Q16), ramped to bass_g (~5.8 ms one-pole, ends exact) */
    uint8_t gate, accent, slide, pad;
} tb_voice_t;

static tb_coef_t tb_coef_buf[2];
static volatile uint32_t tb_coef_idx;
static tb_voice_t tbv;
static int32_t tba_s = 16384, tba_e = -1;   /* v2.2 auto-gain: the smoothed gain (Q14) and the effective output gain in use (Q14, -1 = take the first target) */
static uint8_t tb_bass_on = 1;          /* v1.5 BASS ON/OFF (FX 3/3 SEL): OFF = gain 0 = the BASS 0 sound; the knob keeps its amount */

static const int32_t *const TB_SW_TAB[5] = {TB_SW_AON, TB_SW_AOFF, TB_SW_VTH, TB_SW_WON, TB_SW_WOFF};

/* knobs -> coefficients (main loop; integer only, 32-bit divides only: no 64-bit libcalls are linked) */
/* v2.2 auto-gain: the level match from TB_AGC (tb303_agc.h, derived from the measured loudness grid, tools/agc), bilinear in dB over
 * CUTOFF x RESO and linear in dB over the DF drive (nodes 25/45/65/85/105/127); drive below 25 uses the drive-25 plane (turning it down is quieter).
 * 32-bit integer only (no 64-bit divide). Returns the gain Q14. */
static uint32_t tb_exp2f_(uint32_t f);
__attribute__((minsize)) static int32_t tba_gain(int df, int cut, int res, int drv)
{
    static const uint8_t X[5] = {0, 32, 64, 96, 127}, Y[9] = {0, 4, 10, 20, 40, 63, 80, 100, 127};
    int i = cut >= 96 ? 3 : cut >> 5, j = 0, m = 0, k;
    int32_t fx, fy, f = 0, d4[2], e, q;
    while (j < 7 && res >= Y[j + 1]) j++;
    fx = ((cut - X[i]) << 8) / (X[i + 1] - X[i]);
    fy = ((res - Y[j]) << 8) / (Y[j + 1] - Y[j]);
    if (df) {
        if (drv > 25) { k = (drv - 25) / 20; if (k > 4) k = 4; f = ((drv - 25 - k * 20) << 8) / (k == 4 ? 22 : 20); m = 1 + k; }
        else m = 1;
    }
    for (k = 0; k < 2; k++, m++) {
        const int8_t (*P)[9] = TB_AGC[m < 7 ? m : 6];
        int32_t a = P[i][j] * 256 + (P[i + 1][j] - P[i][j]) * fx;
        int32_t b = P[i][j + 1] * 256 + (P[i + 1][j + 1] - P[i][j + 1]) * fx;
        d4[k] = a + (((b - a) * fy) >> 8);                       /* dB x 4 x 256 */
        if (!df || f == 0) { d4[1] = d4[0]; break; }
    }
    q = ((d4[0] + (((d4[1] - d4[0]) * f) >> 8)) * 21770) >> 11;  /* octaves Q16: dB x 1024 / 6.0206 (x 10.629) */
    e = q >> 16;
    f = (int32_t)tb_exp2f_((uint32_t)q & 0xFFFFu);
    return e >= 0 ? (f << e) >> 2 : (f >> -e) >> 2;              /* Q16 -> Q14 */
}
__attribute__((minsize)) static void tb_coef_make(const uint8_t *kn, tb_coef_t *c)
{
    int df = kn[TBK_MODEL] != 0;
    int32_t p, envf, acc = kn[TBK_ACCENT], res = kn[TBK_RESO];
    int sweep_on = 1, hires = 0, spd = 1;
    if (df) {
        sweep_on = kn[TBK_DF_ACCSW] != 0;
        hires = kn[TBK_DF_ACCSW] != 2;
        spd = kn[TBK_DF_SWEEP] > 2 ? 1 : kn[TBK_DF_SWEEP];
    }
    c->df = (uint8_t)df;
    /* cutoff pot: linear in octaves (CHOICE) */
    if (df) c->oct_base = TB_CUT_LO_DF_Q16 + (int32_t)TB_CUT_SPAN_DF_Q16 * kn[TBK_CUTOFF] / 127;
    else c->oct_base = -TB_CUT_SPAN_STOCK_Q16 / 2 + (int32_t)TB_CUT_SPAN_STOCK_Q16 * kn[TBK_CUTOFF] / 127;
    envf = df ? TB_ENV_FRAC_DF[kn[TBK_ENVMOD]] : TB_ENV_FRAC_STOCK[kn[TBK_ENVMOD]];
    c->env_oct = (int32_t)(((int64_t)envf * TB_ENV_OCT_Q16) >> 16);
    /* SN p.8: more env mod lowers the base cutoff (half the excursion, from the stock minimum) */
    c->oct_base -= (int32_t)(((int64_t)(envf - TB_ENV_MINFRAC_Q16) * TB_ENV_OCT_Q16) >> 17);
    c->sw_oct = sweep_on ? TB_SW_OCT_PER_V_Q16 : 0;
    c->k_q8 = (int32_t)TB_KOSC_Q8 * res * (hires ? 2 : 1) / 127;
    p = df ? TB_DRIVE_DF_Q8[kn[TBK_DF_DRIVE]] : 256;
    c->in_gain = (int32_t)(((int64_t)TB_IN_GAIN_Q8 * p) >> 8);
    c->trk = df ? (int32_t)TB_TRK_G_PER_V_Q8 * kn[TBK_DF_TRACK] / 127 : 0;
    if (df) {
        c->kd_norm = TB_MEG_KD_DF[kn[TBK_DF_NDECAY]];
        c->kd_acc = TB_MEG_KD_DF[kn[TBK_DF_ADECAY]];
        c->veg_kd = TB_VEG_KD_DF[kn[TBK_DECAY]];      /* DF: the Decay knob drives the VEG */
        c->veg_sus = TB_VEG_SUS_DF[kn[TBK_DECAY]];
        c->veg_att = TB_VEG_ATT_DF[kn[TBK_DF_SOFTATK]];
        c->veg_att_acc = TB_VEG_ATT_DF_ACCENT;
        c->veg_delay = 0;                             /* note start within 0.5 ms */
        c->slide_k = TB_SLIDE_K_DF[kn[TBK_DF_SLIDE]];
        c->out_hp = TB_OUT_HP_DF;
        c->muffler = kn[TBK_DF_MUFFLER] > 2 ? 2 : kn[TBK_DF_MUFFLER];
    } else {
        c->kd_norm = TB_MEG_KD_STOCK[kn[TBK_DECAY]];
        c->kd_acc = TB_MEG_KD_ACCENT_STOCK;
        c->veg_kd = TB_VEG_KD_STOCK;
        c->veg_sus = 0;
        c->veg_att = TB_VEG_ATT_STEP;
        c->veg_att_acc = TB_VEG_ATT_STEP;
        c->veg_delay = TB_VEG_DELAY_N;
        c->slide_k = TB_SLIDE_K_STOCK;
        c->out_hp = TB_OUT_HP_STOCK;
        c->muffler = 0;
    }
    c->vs_scale = (int32_t)((uint32_t)TB_ONE * (uint32_t)acc / 127u);
    c->sw_aon = TB_SW_TAB[0][spd * 128 + res];
    c->sw_aoff = TB_SW_TAB[1][spd * 128 + res];
    c->sw_vth = TB_SW_TAB[2][spd * 128 + res];
    c->sw_won = TB_SW_TAB[3][spd * 128 + res];
    c->sw_woff = TB_SW_TAB[4][spd * 128 + res];
    c->cv_off = TB_CV_OFF_Q16 + (int32_t)TB_TUNE_SPAN_Q16 * (kn[TBK_TUNE] - 64) / 128;
    c->out_gain = (int32_t)(kn[TBK_VOLUME]) * 16384 / 127;          /* v1.2: x4 (+12 dB) over v1.1's 4096 */
#ifndef TB_NO_AGC                                                      /* host tests: -DTB_NO_AGC = the v2.1 level, to prove nothing else in the sound changed */
    c->agc = tba_gain(df, kn[TBK_CUTOFF], res, kn[TBK_DF_DRIVE]);
#else
    c->agc = 16384;
#endif
    c->wave = kn[TBK_WAVE] != 0;
    {   /* v1.4 BASS (an added feature, not the 303 circuit): g = BASS/127 x Gc[cutoff] x Gr[res], tables in gen_tb303_tables.py */
        int m = !df ? 0 : hires ? 2 : 1;
        int32_t g = (int32_t)(((int64_t)TB_BASS_GC[m * 128 + kn[TBK_CUTOFF]] * TB_BASS_GR[res]) >> 16);
        c->bass_g = tb_bass_on ? g * kn[TBK_BASS] / 127 : 0;
        c->bass_k = TB_BASS_K[kn[TBK_CUTOFF]];
    }
    c->muf_lim = c->muffler == 1 ? TB_MUF_LIM_SOFT : c->muffler == 2 ? TB_MUF_LIM_HARD : 0x7FFFFFFF;
}
__attribute__((minsize)) static void tb_coef_publish(const uint8_t *kn)
{
    uint32_t nx = tb_coef_idx ^ 1u;
    tb_coef_make(kn, &tb_coef_buf[nx]);
    tb_coef_idx = nx;                       /* one aligned store: the ISR takes the new set at its next chunk */
}

/* ---- events (sequencer / live play; called in the audio context between render chunks) ---- */
static int32_t tb_mul24c(int32_t a, int32_t b) { return (int32_t)(((int64_t)a * b) >> 24); }
/* VEG segments [4.2] (stock: 4 ms delay, 3 ms linear attack, R123/C42 1.5 s decay; gate-off: 8 ms hold, 8 ms fall;
   DF: attack from the soft-attack pot, decay/sustain from the Decay knob, log release) */
static void tb_veg_seg(int seg)
{
    const tb_coef_t *c = &tb_coef_buf[tb_coef_idx];
    tbv.vst = seg; tbv.vstep = 0; tbv.vk = 0; tbv.vtgt = 0; tbv.veg_n = 0;
    switch (seg) {
    case 0: tbv.veg = 0; break;
    case 1: tbv.veg_n = (uint32_t)c->veg_delay; break;
    case 2: tbv.vstep = tbv.vatt > 0 ? tbv.vatt : TB_VEG_ATT_STEP;
            tbv.veg_n = (uint32_t)(TB_ONE - tbv.veg) / (uint32_t)tbv.vstep;
            if (tbv.veg < TB_ONE && tbv.veg_n) break;
            /* fall through: already at the top */
    case 3: tbv.vst = 3; tbv.veg = TB_ONE; tbv.vstep = 0; tbv.vtgt = c->veg_sus; tbv.vk = c->veg_kd; break;
    case 4: tbv.veg_n = TB_VEG_HOLD_N; break;
    case 5: tbv.vstep = -(tb_mul24c(tbv.veg, TB_VEG_FALL_K) + 1);
            tbv.veg_n = (uint32_t)tbv.veg / (uint32_t)-tbv.vstep;
            if (!tbv.veg_n) { tbv.vst = 0; tbv.veg = 0; tbv.vstep = 0; }
            break;
    case 6: tbv.vk = TB_VEG_KREL_DF; break;
    }
}

static void tb_voice_reset(void)
{
    tb_voice_t z = {0};
    tbv = z;
    tbv.cv = tbv.cvt = TB_CV_LOWC_Q16;
    tbv.cvx = TB_CV_LOWC_Q16 << 8;
    tbv.rc0 = tbv.rc1 = tbv.rc3 = TB_ONE;
}
/* a NOTE step. slid: the previous note had SLIDE and the gate is still high -> no retrigger, glide [7.2] */
static void tb_note(int32_t cv, int accent, int slid)
{
    const tb_coef_t *c = &tb_coef_buf[tb_coef_idx];
    tbv.cvt = cv;
    tbv.accent = (uint8_t)(accent != 0);    /* CHOICE [7.4]: the accent latch follows every NOTE step */
    if (slid && tbv.gate) {
        tbv.slide = 1;                      /* C35 via 100k for the whole slid-to note */
        return;
    }
    tbv.slide = 0;
    tbv.cv = cv;                            /* IC11B drives C35 directly: instant step */
    tbv.cvx = cv << 8;
    tbv.gate = 1;
    tbv.kd = accent ? c->kd_acc : c->kd_norm;
    tbv.mtgt = TB_ONE; tbv.mk = TB_MEG_KATT; tbv.meg_n = TB_MEG_ATT_N;      /* MEG retrigger: the charge pulse */
    tbv.vatt = (accent && c->df) ? c->veg_att_acc : c->veg_att;
    tb_veg_seg(c->veg_delay ? 1 : 2);                                       /* VEG: delay (stock 4 ms), attack */
}
static void tb_gate_off(void)
{
    const tb_coef_t *c = &tb_coef_buf[tb_coef_idx];
    if (!tbv.gate) return;
    tbv.gate = 0;
    tb_veg_seg(c->df ? 6 : 4);              /* DF: log decay at once; stock: 8 ms hold, then the 8 ms fall */
}
/* envelope events: the end of the MEG charge pulse and the VEG segment ends, sample-exact between render chunks */
static uint32_t tb_voice_until(uint32_t n)
{
    if (tbv.meg_n && tbv.meg_n < n) n = tbv.meg_n;
    if (tbv.veg_n && tbv.veg_n < n) n = tbv.veg_n;
    return n;
}
static void tb_voice_advance(uint32_t ran)
{
    if (tbv.meg_n) {
        tbv.meg_n -= ran;
        if (!tbv.meg_n) { tbv.mtgt = 0; tbv.mk = tbv.kd; }               /* pulse over: exponential decay */
    }
    if (tbv.veg_n) {
        tbv.veg_n -= ran;
        if (!tbv.veg_n) tb_veg_seg(tbv.vst == 1 ? 2 : tbv.vst == 2 ? 3 : tbv.vst == 4 ? 5 : 0);
    }
}

#define TB_LIM_K 24575   /* output limiter knee, Q15 (-2.5 dBFS) */
#define TB_LIM_R 8192    /* knee half-width: K + R = 32767, 4R = 2^15 */
/* v1.2 output soft limiter (v1.4: applied to the 303 + drum sum in app_audio, no longer inside tb303_render): linear (bit-exact) up to TB_LIM_K (-2.5 dBFS);
   above it a quadratic knee y = x - (x-K)^2/(4R) that meets 32767 with zero slope at K + 2R (+1.9 dBFS in), so
   the curve is C1-smooth (no corner); past that the output holds +-32767. No wrap, no hard corner. */
static inline __attribute__((always_inline)) int32_t tb_limit(int32_t o)
{
    int32_t a = o < 0 ? -o : o;
    if (a > TB_LIM_K) {
        if (a >= TB_LIM_K + 2 * TB_LIM_R) a = 32767;
        else a -= ((a - TB_LIM_K) * (a - TB_LIM_K)) >> 15;              /* 4R = 32768 */
        o = o < 0 ? -a : a;
    }
    return o;
}
static inline __attribute__((always_inline)) int32_t tb_mul24(int32_t a, int32_t b) { return (int32_t)(((int64_t)a * b) >> 24); }
/* input pair: tanh approximated by x - 4x^3/27 on |x| <= 1.5 (slope 1 at 0, 1.0 at the clamp), x Q20 */
static inline __attribute__((always_inline)) int32_t tb_tanh20(int32_t x)
{
    int32_t x2, x3;
    if (x > 1572864) x = 1572864;
    if (x < -1572864) x = -1572864;
    x2 = (int32_t)(((int64_t)x * x) >> 20);
    x3 = (int32_t)(((int64_t)x2 * x) >> 20);
    return x - (int32_t)(((int64_t)x3 * 2427) >> 14);
}
/* 2^f for f in [0,1) Q16 -> Q16 [65536, 131072); cubic, max error ~1e-4 (0.17 cent) */
static inline __attribute__((always_inline)) uint32_t tb_exp2f(uint32_t f)
{
    uint32_t y = (5120u * f) >> 16;
    y = ((14830u + y) * f) >> 16;
    y = (uint32_t)(((uint64_t)(45588u + y) * f) >> 16);
    return 65536u + y;
}
static uint32_t tb_exp2f_(uint32_t f) { return tb_exp2f(f); }

__attribute__((noinline)) void tb303_render(int32_t *out, uint32_t n)
{
    const tb_coef_t *c = &tb_coef_buf[tb_coef_idx];
    tb_voice_t s = tbv;
    uint32_t i;
    /* v2.2 auto-gain: the target (c->agc) is smoothed by a block-rate one-pole (tau 15 ms = 662 samples), folded into the VOLUME gain and ramped
     * across the block: one add per sample, no extra multiply (the product with VOLUME is taken once per block) */
    int32_t ge, gd = 0, gt;
    {
        uint32_t kk = n * 65536u / 662u;
        if (kk > 65536u) kk = 65536u;
        tba_s += (int32_t)(((int64_t)(c->agc - tba_s) * (int32_t)kk) >> 16);
        gt = (int32_t)(((int64_t)c->out_gain * tba_s) >> 14);
        ge = tba_e < 0 ? gt : tba_e;
        if (n) gd = (gt - ge) / (int32_t)n;
    }
    for (i = 0; i < n; i++) {
        int32_t vs, vsv, vw, oct, g, osc, x, y, ya, fb, u, t, ctl, o, kq, sum;
        uint32_t inc, oi;
        /* MEG [4.1] and VEG [4.2]: the segment rates are set by the envelope events (tb_voice_advance) */
        s.meg += tb_mul24(s.mtgt - s.meg, s.mk);
        s.veg += s.vstep + tb_mul24(s.vtgt - s.veg, s.vk);
        /* accent [6]: MEG through the IC12 switch and VR7 -> VCA (R119/C36) and -> D24/R46/VR4/C13 sweep */
        vs = s.accent ? tb_mul24(s.meg, c->vs_scale) : 0;
        s.acc_lp += tb_mul24(vs - s.acc_lp, TB_ACC_K);
        vsv = tb_mul24(vs, TB_MEG_PEAK_V) - TB_DIODE_V;          /* volts after the diode */
        vw = tb_mul24(s.vc, c->sw_woff);                          /* wiper with D24 off */
        if (vsv > vw) {                                           /* D24 conducts: C13 charges, never discharges back */
            int32_t vth = tb_mul24(vsv, c->sw_vth);
            s.vc += tb_mul24(vth - s.vc, c->sw_aon);
            vw = vth + tb_mul24(s.vc - vth, c->sw_won);
        } else {
            int32_t dv = tb_mul24(s.vc, c->sw_aoff);              /* C13 drains through the pot and the 100k */
#ifdef TB_LEGACY_ACC_DRAIN                                    /* host tests only: the v1.8 .. v2.1 drain, to prove that nothing else in the sound changed */
            s.vc -= dv;
#else
            s.vc -= dv ? dv : s.vc > 0;                           /* v2.1.1: the last steps drain too (dv rounds to 0 below ~4880: vc stuck, the wiper kept the VCA ~0.7 % open and the oscillator leaked: a faint tone after STOP) */
#endif
        }
        /* cutoff [3.2]: expo of pot + env mod + sweep; DF adds linear tracking */
        oct = c->oct_base + (int32_t)(((int64_t)s.meg * c->env_oct) >> 24) + (int32_t)(((int64_t)vw * c->sw_oct) >> 16);
        if (oct > 6 * 65536) oct = 6 * 65536;
        if (oct < -6 * 65536) oct = -6 * 65536;
        oi = (uint32_t)(oct + 16 * 65536);                         /* 2^(oct+16): Q16 mantissa, exponent 10..22 */
        g = (int32_t)(((uint64_t)tb_exp2f(oi & 0xFFFFu) * (TB_G_PER_HZ_Q24 * TB_CUT_REF_HZ)) >> (32 - (oi >> 16)));
        g += (int32_t)(((int64_t)(s.cv - TB_CV_LOWC_Q16) * c->trk) >> 8);
        if (g > TB_G_MAX) g = TB_G_MAX;
        if (g < TB_G_MIN) g = TB_G_MIN;
        /* pitch [2][7]: C35 slide RC, then the expo converter */
        if (s.slide) { s.cvx += tb_mul24((s.cvt << 8) - s.cvx, c->slide_k); s.cv = s.cvx >> 8; }
        else { s.cv = s.cvt; s.cvx = s.cvt << 8; }
        oi = (uint32_t)(s.cv + c->cv_off);
        inc = tb_exp2f(oi & 0xFFFFu) << ((oi >> 16) - 16u);
        s.ph += inc;
        /* saw core: rising ramp (SN sketch), the reset band-limited (polyBLEP) */
        osc = (int32_t)(s.ph >> 16) - 32768;
        {
            uint32_t w = s.ph < inc ? s.ph : s.ph + inc;
            if (w < inc) {
                uint32_t rinv = 0x80000000u / (inc >> 8);
                int32_t tq = (int32_t)(((uint64_t)w * rinv) >> 24);   /* Q15 */
                if (s.ph < inc) { tq = 32768 - tq; osc += (tq * tq) >> 15; }
                else osc -= (tq * tq) >> 15;
            }
        }
        if (c->wave) {   /* Q8 shaper: AC-coupled at the saw mean, soft switching, 3 Vpp vs 6.5 Vpp */
            int32_t q = (osc * TB_SQ_GAIN_Q8) >> 8;
            q = tb_tanh20(q << 5) >> 5;
            osc = (q * TB_SQ_LEVEL_Q15) >> 15;
        }
        x = (int32_t)(((int64_t)osc * c->in_gain) >> 8);
        /* ladder: diagonal-implicit Gauss-Seidel needs 1/(1+g r1), 1/(1+2g), 1/(1+3g) (Q24; 32-bit divides, Q16 exact) */
        {
            int32_t g1 = (int32_t)(((int64_t)g * TB_LAD_R1_Q16) >> 16);
            uint32_t pq = (uint32_t)(((uint64_t)(uint32_t)g * TB_LADT_POS_K) >> 16), fq = (pq & 0xFFFFu) >> 8;
            const int32_t *L = &TB_LADT[(pq >> 16) * 4u];
            s.rc0 = L[0] + (((L[4] - L[0]) * (int32_t)fq) >> 8);
            s.rc1 = L[1] + (((L[5] - L[1]) * (int32_t)fq) >> 8);
            s.rc3 = L[2] + (((L[6] - L[2]) * (int32_t)fq) >> 8);
            kq = (int32_t)(((int64_t)c->k_q8 * (L[3] + (((L[7] - L[3]) * (int32_t)fq) >> 8))) >> 24);
            sum = 0;
#define TB_LADDER_STEP()                                                                    \
            ya = 2 * s.v3 - s.hpa; s.hpa += tb_mul24(ya, TB_HPA_K);                          \
            fb = ya - s.hpb; s.hpb += tb_mul24(fb, TB_HPB_K);                                \
            u = x - (int32_t)(((int64_t)kq * fb) >> 8);                                       \
            t = tb_tanh20(u);                                                                \
            s.v0 = tb_mul24(s.v0 + tb_mul24(g1, t + s.v1), s.rc0);                           \
            s.v1 = tb_mul24(s.v1 + tb_mul24(g, s.v0 + s.v2), s.rc1);                          \
            s.v2 = tb_mul24(s.v2 + tb_mul24(g, s.v1 + s.v3), s.rc1);                          \
            s.v3 = tb_mul24(s.v3 + tb_mul24(g, s.v2), s.rc3);                                 \
            sum += ya;
            TB_LADDER_STEP()
            TB_LADDER_STEP()
#undef TB_LADDER_STEP
        }
        y = sum >> 1;                                                 /* filter out (Q20), 2-tap decimation */
        {   /* v1.4 BASS: the bass the resonance feedback takes out, put back in parallel before the VCA (bass_g 0: adds 0) */
            int32_t xc = x > 1572864 ? 1572864 : x < -1572864 ? -1572864 : x;   /* clamped like the input pair */
            s.blp += tb_mul24(xc - s.blp, c->bass_k);
            int32_t bd = c->bass_g - s.bg;                            /* v1.5: no click on ON/OFF or a knob jump */
            if (bd) s.bg += bd > 0 ? (bd + 255) >> 8 : bd >> 8;      /* (rounds toward the target: reaches it exactly) */
            y += (int32_t)(((int64_t)s.blp * s.bg) >> 16);
        }
        /* BA662 VCA [5]: VEG + accent path + sweep wiper (CHOICE weights) */
        ctl = s.veg + (int32_t)(((int64_t)s.acc_lp * TB_W_ACC_Q16) >> 16) + (int32_t)((((int64_t)vw * TB_W_SW_Q16) >> 16) << 8);
        o = (int32_t)(((int64_t)y * ctl) >> 24);
        /* output coupling caps (bass loss) */
        o -= s.ohp1; s.ohp1 += tb_mul24(o, c->out_hp);
        o -= s.ohp2; s.ohp2 += tb_mul24(o, c->out_hp);
        {   /* DF muffler (CHOICE, circuit UNVERIFIED): the part above ~150 Hz is clipped at a mode level, the bass
               passes ("two types of muted clipping", DFM p.5/p.19): 1 = gentle (high level), 2 = hard (low level, the
               square-wave buzz); off: the level is out of reach and o passes unchanged */
            int32_t hi;
            s.mlp += tb_mul24(o - s.mlp, TB_MUF_SPLIT_K);
            hi = o - s.mlp;
            if (hi > c->muf_lim) hi = c->muf_lim;
            if (hi < -c->muf_lim) hi = -c->muf_lim;
            o = s.mlp + hi;
        }
        o = (int32_t)(((int64_t)o * ge) >> 16);                       /* Q20 x Q14 -> Q15: +18 dB (v1.2: +12 dB over v1.1); ge = VOLUME x auto-gain */
        ge += gd;
        /* v1.4: the v1.2 soft limiter (tb_limit) moved to the mix, after the drum bus is added (tb303_app.c app_audio) */
        out[2 * i] = o;
        out[2 * i + 1] = o;
    }
    tbv = s;
    tba_e = gt;
}
#endif
