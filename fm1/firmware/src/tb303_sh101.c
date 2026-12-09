/* SPDX-License-Identifier: GPL-3.0-only */
/* HV-303 SH-101 voice (v2.2.9): a second playable voice next to the 303, modelled from the Roland SH-101 circuit.
 * Sources (full list, page numbers and every CHOICE: docs/SH101.md): Roland SH-101 Service Notes, first edition, Nov 1 1982 (SN; synthfool.com),
 * the SH-101 Owner's Manual (OM). Signal path per sample (t101_mix):
 *   CEM3340 VCO (SN p.2, p.7: IC13) -> rising saw, pulse (width 50 % .. min from a comparator: MANUAL, LFO triangle or ENV), polyBLEP band-limited;
 *   SUB OSC: the CD4013 dual D flip-flop (SN p.7: IC17) divides the VCO by 2 and 4, three modes (-1 oct square, -2 oct square, -2 oct 25 % pulse = Q1 AND Q2);
 *   NOISE: transistor noise source through IC12a with R86 220 k // C32 240 p (one pole at 3.0 kHz);
 *   SOURCE MIXER: four level sliders (pulse, saw, sub, noise) summed into the VCF;
 *   IR3109 VCF (SN p.7: IC14; four OTA + buffer stages, 24 dB/oct low pass): four zero-delay (TPT) one-poles, each stage a soft-saturating OTA, cutoff
 *   10 Hz .. 20 kHz from exp(CUTOFF + ENV x depth + KYBD x key CV + MOD), resonance feedback to self-oscillation limited by the D30 / D31 clip, and the
 *   SH-101's output-level compensation (the resonance adds to the VCA drive, not to the filter input);
 *   BA662 VCA (SN p.7: IC15): the ENV or the GATE;
 *   ENV: A, D, S, R (exponential segments, SN p.1 time ranges); GATE / GATE+TRIG / LFO trigger modes (OM p.29);
 *   LFO / CLK: triangle, square, random (S/H), noise, 0.1 .. 30 Hz; portamento OFF / ON / AUTO, 0 .. 5 s (OM p.31).
 * The lane: its own generated step line (rests, ties = the SH-101's LEGATO, 8 / 16 / 32 steps; or an arpeggio UP / DOWN / UP-DOWN over a chord of the 303's scale),
 * one seed per 303 pattern slot, clocked by the 303's 16ths (OM p.33-35: one clock per step, a tie holds the gate).
 * CORES: t101_mix runs on core 1 (tbd_job, after the drums and the pad) into t101_bus; tb_mix adds it. The plan (t101_step, t101_begin / t101_end) runs on core 0 like the
 * drums'. OFF (the default) = not run, not mixed: the output is v2.2.8's, bit for bit. v2.2.11: in RADIO the show plays its own 101 part (tb303_radio.c, t1r_*:
 * t101_rad set, a per-song patch over the user's settings, which are kept in t101_usr and put back at the stop; never saved). -DTBR_101=0: v2.2.10's RADIO.
 * 32-bit integers (64-bit products only inside t101_mix, as tb303_render); 32-bit divides only, at control rate. */
#include "tb303_sh101_tab.h"

enum { T101_ON, T101_LEVEL, T101_MODE, T101_RANGE, T101_DENS, T101_TIES, T101_LEN, T101_OCT, T101_GLEN, T101_CHORD,
       T101_PULSE, T101_SAW, T101_SUB, T101_NOISE, T101_PW, T101_PWSRC, T101_SUBM, T101_TUNE,
       T101_CUT, T101_RES, T101_ENVD, T101_KYB, T101_A, T101_D, T101_S, T101_R,
       T101_GATE, T101_VCA, T101_LFOR, T101_LFOW, T101_VMOD, T101_FMOD, T101_PORT, T101_PORTM, T101_NP };
static const uint8_t T101_LO[T101_NP]  = {0, 0, 0, 0, 0, 0, 0, 1, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
static const uint8_t T101_HI[T101_NP]  = {1, 127, 3, 3, 100, 100, 2, 3, 100, 1, 127, 127, 127, 127, 127, 2, 2, 127, 127, 127, 127, 127, 127, 127, 127, 127, 2, 1, 127, 3, 127, 127, 127, 2};
static const uint8_t T101_DEF[T101_NP] = {0, 48,  0, 1, 75,  20,  1, 2, 60,  0,   0,   110, 90,  0,   30,  0, 0, 64,  52,  45,  70,  127, 0,   30,  0,   20,  1, 0, 60,  0, 0,   0,   40,  2};
static uint8_t t101_p[T101_NP];
static uint16_t t101_seed[16];
static uint8_t t101_dirty;                      /* a setting changed since the boot / the last SAVE (blob 3) */
#ifndef TBR_101
#define TBR_101 1                               /* v2.2.11: RADIO plays a 101 part (0: v2.2.10's RADIO, the 101 silent in it) */
#endif
#if TBR_101
static uint8_t t101_rad;                        /* v2.2.11: RADIO owns the voice (its lane is t1r's 2-bar line, indexed by the drum clock) */
static uint8_t t101_usr[T101_NP];               /* the user's settings while RADIO plays (put back at the stop; a SAVE stores these) */
#define T101_MUTE (tb_comp_force && !t101_rad)
#else
#define T101_MUTE tb_comp_force
#endif
#define T101_CTL 8u                             /* control rate: every 8 samples (5.5 kHz): the LFO, the portamento, the pitch, the cutoff */
static const uint8_t T101_LENS[3] = {8, 16, 32};
/* the lane: 32 steps, 0 = rest, else (tie << 7) | (1 + octave * 8 + scale degree); two copies, the main loop writes the idle one and flips */
static uint8_t t101_lane[2][32];
static volatile uint8_t t101_li, t101_llen = 16;
static uint32_t t101_sig;
static volatile uint8_t t101_run;               /* core 0 -> core 1: this block renders the voice (declared in tb303_drums.c too) */
static int32_t t101_bus[256];
#ifdef DINGHY_HOST
#define T101_LOG(...) do { static FILE *l; static int o; if (!o) { o = 1; if (getenv("T101_LOG")) l = fopen(getenv("T101_LOG"), "w"); } if (l) { fprintf(l, __VA_ARGS__); fputc('\n', l); fflush(l); } } while (0)
#else
#define T101_LOG(...) ((void)0)
#endif
#if TBR_TIER
static uint8_t t101_tr[2];                      /* v2.2.14 RADIO: each bar half's triplet run (0 none, 1 8T, 2 16T, 3 the 8T roll: kick, bass, bass), written by t1r with the lane half (never the half that plays) */
#ifdef DINGHY_HOST
#define T1T_LOG(...) do { static FILE *l; static int o; if (!o) { o = 1; if (getenv("T101_TLOG")) l = fopen(getenv("T101_TLOG"), "w"); } if (l) { fprintf(l, __VA_ARGS__); fputc('\n', l); fflush(l); } } while (0)
#else
#define T1T_LOG(...) ((void)0)
#endif
#endif

/* ---------------------------------------------------------------- the voice (core 1) */
typedef struct {
    uint32_t ph, lph, inc, rng, thr;            /* VCO phase / increment / pulse threshold; LFO phase; noise */
    int32_t cv, cvt, cvf, cvx;                      /* key CV (Q16 octaves re C3) now / target; the pitch fed to the VCO */
    int32_t env, vca, lfo, lsh, nlp;            /* ENV Q24; VCA gain Q24; LFO Q15; its S/H; noise low pass */
    int32_t s1, s2, s3, s4;                     /* the four OTA-C stages (Q20) */
    int32_t G, G4, c1, c2, c3, c4, kq, inv16, kcomp;   /* filter, refreshed at control rate */
    uint8_t q, es, gate, ctl, glide;            /* sub divider 0..3; ENV state 0 idle 1 attack 2 decay 3 release; gate; control phase */
} t101_v_t;
static t101_v_t t101v;
typedef struct { int32_t off; uint8_t kind, trig, glide; int8_t note; } t101_ev_t;
enum { T101_E_ON = 1, T101_E_OFF, T101_E_PITCH };
static t101_ev_t t101_ev[8];
static uint32_t t101_nev;
#ifndef TB_KEYS101
#define TB_KEYS101 0                            /* (tb303_app.c sets it: 1 on the FM-1 from v2.2.13; the SMK-37 Elite and test_sh101 build without it) */
#endif
#if TB_KEYS101
/* v2.2.13 FM-1: the keys (and MIDI notes) play the 101 (OCT+ then OCT-, tb303_app.c). Main loop -> audio as the 303's live ring (tb_live_put):
 * kind 1 = a key (leg: another key was held = legato), 0 = the last key up. t101_begin takes them at the block start (core 0); t101_lv = a key
 * holds the voice: the voice runs (t101_active) whatever 101 ON says, playing or stopped, and the 101's own line rests until the key goes up. */
typedef struct { uint8_t kind, leg; int8_t note, pad; } t101_lq_t;
#define T101_LQ 16u
static t101_lq_t t101_lq[T101_LQ];
static volatile uint32_t t101_lq_w, t101_lq_r;
static uint8_t t101_lv;
__attribute__((minsize)) static void t101_live_put(uint8_t kind, int note, int leg)
{
    t101_lq_t *q = &t101_lq[t101_lq_w % T101_LQ];
    if (t101_lq_w - t101_lq_r >= T101_LQ) return;
    q->kind = kind; q->note = (int8_t)note; q->leg = (uint8_t)(leg != 0);
    RING_PUBLISH();
    t101_lq_w = t101_lq_w + 1u;
}
#endif

static inline __attribute__((always_inline)) int32_t t101_m24(int32_t a, int32_t b) { return (int32_t)(((int64_t)a * b) >> 24); }
/* polyBLEP correction at an edge, Q15 (x H/2): p = phase past the edge (mod 2^32). Post-edge sample: 2x - x^2 - 1; the sample before: x'^2 */
static inline __attribute__((always_inline)) int32_t t101_blep(uint32_t p, uint32_t inc)
{
    uint32_t x;
    int32_t xx;
    if (p < inc) { x = (p >> 11) << 15; x /= (inc >> 11) | 1u; xx = (int32_t)(((int32_t)x * (int32_t)x) >> 15); return (int32_t)(x + x) - xx - 32768; }
    if (p > (uint32_t)-(int32_t)inc) { x = ((p + inc) >> 11) << 15; x /= (inc >> 11) | 1u; return (int32_t)(((int32_t)x * (int32_t)x) >> 15); }
    return 0;
}
static inline int32_t t101_sf(uint32_t q, uint32_t mode)   /* the sub oscillator's level for divider state q */
{
    q &= 3u;
    return (mode == 0u ? (q & 1u) : mode == 1u ? (q >> 1) : (q == 3u)) ? 32768 : -32768;
}
static void t101_env_go(t101_v_t *v) { v->es = 1; }
static int32_t t101_pitch_q16(int note) { return (int32_t)(((int32_t)note * 65536) / 12); }
static void t101_apply(t101_v_t *v, const t101_ev_t *e)
{
    if (e->kind == T101_E_OFF) { v->gate = 0; if (v->es) v->es = 3; return; }
    v->cvt = t101_pitch_q16(e->note);
    if (!e->glide || !t101_p[T101_PORT]) { v->cv = v->cvt; v->cvx = v->cvt << 8; }
    if (e->kind == T101_E_ON) v->gate = 1;
    if (e->trig) t101_env_go(v);
    if (e->kind == T101_E_ON && (t101_p[T101_GATE] == 2u || t101_p[T101_MODE])) v->lph = 0;   /* SN p.3 step 13: the clock restarts on a key in LFO gate mode / arpeggio */
}
/* control rate: LFO, portamento, pitch, pulse width, the filter's cutoff and feedback */
static void t101_ctl(t101_v_t *v)
{
    const uint8_t *p = t101_p;
    uint32_t lp = v->lph, f;
    int32_t lfo, pos, i, g0, g1, e16, pw16, kyb;
    uint32_t depth;
    v->lph += T101_LFO[p[T101_LFOR]];
    if (v->lph < lp) {                          /* a clock edge: the S/H takes a value, LFO gate mode retriggers */
        v->rng ^= v->rng << 13; v->rng ^= v->rng >> 17; v->rng ^= v->rng << 5;
        v->lsh = (int32_t)(v->rng >> 16) - 32768;
        if (p[T101_GATE] == 2u && v->gate) t101_env_go(v);
    }
    f = v->lph >> 16;
    switch (p[T101_LFOW]) {
    case 0: lfo = (int32_t)((f < 32768u ? f : 65535u - f) * 2u) - 32768; break;
    case 1: lfo = f < 32768u ? 32767 : -32768; break;
    case 2: lfo = v->lsh; break;
    default: v->rng ^= v->rng << 13; v->rng ^= v->rng >> 17; v->rng ^= v->rng << 5; lfo = (int32_t)(v->rng >> 16) - 32768; break;
    }
    v->lfo = lfo;
    { int32_t d = (v->cvt << 8) - v->cvx;       /* portamento: an RC lag on the key CV (Q24 octaves inside, so a small step is not lost) */
      v->cvx += (int32_t)(((int64_t)d * T101_PK[p[T101_PORT]]) >> 24); if (d < 2048 && d > -2048) v->cvx = v->cvt << 8; v->cv = v->cvx >> 8; }
    /* VCO pitch: key CV + RANGE octave + TUNE (+-50 cent) + MOD (LFO / noise / S&H, +-1 octave at 127: CHOICE) */
    v->cvf = v->cv + ((int32_t)p[T101_RANGE] - 1) * 65536 + ((((int32_t)p[T101_TUNE] - 64) * 2731) >> 6)
             + ((lfo * (int32_t)p[T101_VMOD] * 129) >> 13);
    { int32_t o = v->cvf, fr, ex; int sh;
      sh = o >> 16; fr = o & 0xFFFF; ex = (int32_t)tb_exp2f((uint32_t)fr);
      v->inc = sh >= 0 ? ((uint32_t)(((uint64_t)T101_INC_C3 * (uint32_t)ex) >> 16) << sh) : ((uint32_t)(((uint64_t)T101_INC_C3 * (uint32_t)ex) >> 16) >> -sh); }
    /* pulse width: 50 % .. 5 % (CHOICE for the minimum, SN p.1 says "50 % ~ min"): MANUAL = the slider, LFO / ENV = its depth */
    depth = (uint32_t)p[T101_PW] * 15218388u;
    pw16 = p[T101_PWSRC] == 0u ? 65536 : p[T101_PWSRC] == 1u ? (lfo + 32768) : (v->env >> 8);
    v->thr = 0x80000000u - (uint32_t)(((uint64_t)depth * (uint32_t)pw16) >> 16);
    /* cutoff: octaves above 10 Hz (Q16) = CUTOFF (linear in octaves: the slider goes straight into the exponential converter) + ENV x depth (CHOICE: 9.9 oct at 127)
       + KYBD x (key CV + 2.0 V; SN p.3: lowest F = 1.417 V) + MOD (CHOICE: +-4 oct at 127) */
    e16 = v->env >> 8;
    kyb = (((v->cv + 131072) * (int32_t)p[T101_KYB]) / 127);
    pos = (int32_t)(((int32_t)p[T101_CUT] * 718930) / 127) + ((e16 * (int32_t)p[T101_ENVD] * 10) >> 7) + kyb + ((lfo * (int32_t)p[T101_FMOD] * 129) >> 11);
    pos = (pos + 21093) * 8;                    /* node index (1/8 octave from 8 Hz), Q16 */
    if (pos < 0) pos = 0;
    i = pos >> 16;
    if (i >= T101_GN - 1) { g0 = g1 = (int32_t)T101_G[T101_GN - 1]; i = 0; pos = 0; }
    else { g0 = (int32_t)T101_G[i]; g1 = (int32_t)T101_G[i + 1]; }
    { int32_t G = g0 + (int32_t)(((int64_t)(g1 - g0) * (pos & 0xFFFF)) >> 16), G2, G3, omg = (1 << 24) - G, den;
      G2 = t101_m24(G, G); G3 = t101_m24(G2, G); v->G = G; v->G4 = t101_m24(G3, G);
      v->c4 = omg; v->c3 = t101_m24(G, omg); v->c2 = t101_m24(G2, omg); v->c1 = t101_m24(G3, omg);
      v->kq = (int32_t)p[T101_RES] * 541627;    /* 0 .. 4.1 (the loop gain at 4.0 is the self-oscillation point of four equal poles) */
      den = (1 << 24) + t101_m24(v->kq, v->G4);
      v->inv16 = (int32_t)(0x7FFFFFFFu / (uint32_t)(den >> 9));
      v->kcomp = v->kq >> 3; }
}
static inline __attribute__((always_inline)) int32_t t101_sat(int32_t d) { return tb_tanh20(d >> 1) << 1; }   /* an OTA stage: soft limit at +-2 (Q20: 1.0 = a full-scale saw) */
__attribute__((noinline)) static void t101_mix(int32_t *bus, uint32_t n)
{
    t101_v_t s = t101v;
    const uint8_t *p = t101_p;
    uint32_t i, ei = 0;
    int32_t gp = (int32_t)p[T101_PULSE] * 256 / 127, gs = (int32_t)p[T101_SAW] * 256 / 127, gb = (int32_t)p[T101_SUB] * 256 / 127, gn = (int32_t)p[T101_NOISE] * 256 / 127;
    int32_t lvl = (int32_t)p[T101_LEVEL] * 256 / 127;
    uint32_t subm = p[T101_SUBM], vcag = p[T101_VCA];
    int32_t ka = (int32_t)T101_KA[p[T101_A]], kd = (int32_t)T101_KD[p[T101_D]], kr = (int32_t)T101_KD[p[T101_R]], sus = (int32_t)(((uint32_t)p[T101_S] << 24) / 127u);
    for (i = 0; i < n; i++) {
        uint32_t pp, p0, p1;
        int32_t saw, pul, sub, noi, b0, b1, x, S, u0, u, fb, y, a, o, k;
        while (ei < t101_nev && t101_ev[ei].off <= (int32_t)i) t101_apply(&s, &t101_ev[ei++]);
        if (s.ctl == 0) t101_ctl(&s);
        s.ctl = (uint8_t)((s.ctl + 1u) & (T101_CTL - 1u));
        /* ENV (SN p.1 times; OM p.28 curve: the attack charges past the peak, decay and release are exponential) */
        switch (s.es) {
        case 1: s.env += t101_m24(0x1800000 - s.env, ka); if (s.env >= (1 << 24)) { s.env = 1 << 24; s.es = 2; } break;
        case 2: s.env += t101_m24(sus - s.env, kd); if (sus < 4096 && s.env < 4096) { s.env = 0; s.es = 0; } break;
        case 3: s.env -= t101_m24(s.env, kr) + 1; if (s.env < 4096) { s.env = 0; s.es = 0; } break;
        default: break;
        }
        if (vcag) { int32_t tg = s.gate ? (1 << 24) : 0; s.vca += (tg - s.vca) >> 6; } else s.vca = s.env;
        /* VCO: rising saw, pulse (comparator), sub (CD4013); band-limited at the edges */
        pp = s.ph; s.ph += s.inc;
        if (s.ph < pp) s.q = (uint8_t)((s.q + 1u) & 3u);
        p0 = s.ph; p1 = s.ph - s.thr;
        b0 = t101_blep(p0, s.inc); b1 = t101_blep(p1, s.inc);
        saw = (int32_t)(s.ph >> 16) - 32768 - b0;
        pul = (s.ph < s.thr ? 32768 : -32768) - ((int32_t)(s.thr >> 16) - 32768) + b0 - b1;
        sub = t101_sf(s.q, subm) + (subm == 2u ? 16384 : 0);                    /* (AC coupled: the 25 % pulse's mean removed) */
        if (p0 < s.inc) sub += ((t101_sf(s.q, subm) - t101_sf(s.q - 1u, subm)) / 2 * b0) >> 15;
        else if (b0) sub += ((t101_sf(s.q + 1u, subm) - t101_sf(s.q, subm)) / 2 * b0) >> 15;
        s.rng ^= s.rng << 13; s.rng ^= s.rng >> 17; s.rng ^= s.rng << 5;
        s.nlp += (int32_t)(((int64_t)(((int32_t)s.rng >> 16) - s.nlp) * T101_NOISE_K) >> 24);
        noi = s.nlp * 3;
        x = (saw * gs + pul * gp + sub * gb + noi * gn) >> 3;                   /* Q20, the four sliders summed */
        /* IR3109: zero-delay four-pole with the feedback loop solved (resonance, D30 / D31 clip) */
        S = (int32_t)(((int64_t)s.c1 * s.s1 + (int64_t)s.c2 * s.s2 + (int64_t)s.c3 * s.s3 + (int64_t)s.c4 * s.s4) >> 24);
        u0 = (int32_t)(((int64_t)(x - t101_m24(s.kq, S)) * s.inv16) >> 16);
        fb = tb_tanh20(t101_m24(s.kq, t101_m24(s.G4, u0) + S));
        u = x - fb;
        { int32_t v;
          v = t101_m24(s.G, t101_sat(u - s.s1)); y = v + s.s1; s.s1 = y + v; u = y;
          v = t101_m24(s.G, t101_sat(u - s.s2)); y = v + s.s2; s.s2 = y + v; u = y;
          v = t101_m24(s.G, t101_sat(u - s.s3)); y = v + s.s3; s.s3 = y + v; u = y;
          v = t101_m24(s.G, t101_sat(u - s.s4)); y = v + s.s4; s.s4 = y + v; u = y; }
        y = u + t101_m24(u, s.kcomp);                                           /* the resonance adds to the output level (CHOICE: +3.5 dB at self-oscillation) */
        a = s.vca; if (a < 0) a = 0;
        o = (int32_t)(((int64_t)y * a) >> 29);                                  /* Q20 x Q24 -> Q15 */
        o = (int32_t)(((int64_t)o * lvl) >> 8);
        k = 32767; bus[i] = o > k ? k : o < -k ? -k : o;
    }
    t101v = s;
}
/* ---------------------------------------------------------------- the lane (main loop) */
static uint32_t t101_slot(void) { return (uint32_t)(tbs.running ? tbs.cur_pat : tb_bank.cur) & 15u; }
static uint32_t t101_signature(void)
{
    uint32_t h = t101_seed[t101_slot()] * 2654435761u, i;
    static const uint8_t K[] = {T101_MODE, T101_DENS, T101_TIES, T101_LEN, T101_OCT, T101_CHORD};
    h ^= (uint32_t)tb_gen.scale * 40503u;
    for (i = 0; i < sizeof K; i++) h = (h ^ t101_p[K[i]]) * 16777619u;
    return h | 1u;
}
static uint32_t t101_rnd(uint32_t *x) { uint32_t y = *x; y ^= y << 13; y ^= y >> 17; y ^= y << 5; return *x = y ? y : 0x101u; }
__attribute__((minsize)) static void t101_gen(void)
{
    uint8_t *L = t101_lane[t101_li ^ 1u];
    const uint8_t *sc = TB_SCALES[tb_gen.scale < TBS_N ? tb_gen.scale : 0];
    uint32_t n = sc[0], len = T101_LENS[t101_p[T101_LEN] % 3u], oc = t101_p[T101_OCT], top = n * oc - 1u, i, r;
    uint32_t x = (uint32_t)t101_seed[t101_slot()] * 2654435761u + 0x1010101u;
    int32_t e = 0;
    uint8_t ch[4];
    (void)t101_rnd(&x);
    memset(L, 0, 32);
    for (i = 0; i < len; i++) {
        uint32_t d, step_e;
        if (t101_p[T101_MODE] == 0u) {         /* SEQ: a random walk over the scale, the beats lean to the root */
            static const int8_t DL[8] = {-2, -1, 0, 0, 1, 1, 2, 0};
            r = t101_rnd(&x);
            d = r >> 8;
            e += DL[d & 7u];
            if ((d >> 3) % 9u == 0u) e += (d >> 8 & 1u) ? (int32_t)n : -(int32_t)n;
            if (e < 0) e = 0;
            if ((uint32_t)e > top) e = (int32_t)top;
            if ((i & 3u) == 0u && ((d >> 4) % 5u) < 2u) e = (int32_t)(((uint32_t)e / n) * n);   /* on the beat: the octave's root */
            step_e = (uint32_t)e;
        } else {                               /* ARP: the chord's tones in the pattern's order; MOVE changes the chord root each 16 steps */
            static const uint8_t ORD[3][6] = {{0, 1, 2, 3, 0, 1}, {3, 2, 1, 0, 3, 2}, {0, 1, 2, 3, 2, 1}};
            static const uint8_t PER[3] = {4, 4, 6};
            static const uint8_t ROOTS[4] = {0, 3, 4, 5};
            uint32_t m = t101_p[T101_MODE] - 1u, blk = i >> 4, root = 0, per = PER[m % 3u];
            (void)t101_rnd(&x);
            if (t101_p[T101_CHORD]) { uint32_t h = (uint32_t)t101_seed[t101_slot()] * 40503u + blk * 2246822519u; h ^= h >> 15; root = ROOTS[(h >> 3) & 3u] % n; }
            ch[0] = (uint8_t)root; ch[1] = (uint8_t)(root + 2u); ch[2] = (uint8_t)(root + 4u); ch[3] = (uint8_t)(root + n);
            step_e = ch[ORD[m % 3u][i % per]];
            if (step_e > top) step_e = top;
        }
        if (i && (t101_rnd(&x) >> 4) % 100u >= t101_p[T101_DENS]) continue;       /* a rest */
        L[i] = (uint8_t)(1u + (step_e / n) * 8u + step_e % n);
        if (i && L[i - 1u] && ((t101_rnd(&x) >> 4) % 100u) < t101_p[T101_TIES]) L[i] |= 0x80u;   /* a tie: the SH-101's LEGATO (the gate holds) */
    }
    t101_llen = (uint8_t)len;
    t101_li ^= 1u;
    t101_sig = t101_signature();
    T101_LOG("lane len %u:", (unsigned)len); { uint32_t k; for (k = 0; k < len; k++) T101_LOG(" %02x", L[k]); }
}
/* ---------------------------------------------------------------- the plan (core 0, with the 303's step clock) */
static struct { uint32_t cnt; uint8_t sgate; } t101s;
static void t101_push(int32_t off, uint8_t kind, int note, uint8_t trig, uint8_t glide)
{
    t101_ev_t *e;
#if TBR_TIER
    if (t101_nev >= 8u) { T1T_LOG("drop %u", (unsigned)tbd.cnt); return; }   /* (host: tests-host/v22/tier101.py counts these: none) */
#else
    if (t101_nev >= 8u) return;
#endif
    e = &t101_ev[t101_nev++];
    e->off = off; e->kind = kind; e->note = (int8_t)note; e->trig = trig; e->glide = glide;
}
static void t101_begin(void)
{
#if TB_KEYS101
    while (t101_lq_r != t101_lq_w) {
        const t101_lq_t *q = &t101_lq[t101_lq_r % T101_LQ];
        if (q->kind) {
            if (!t101_lv) { t101_nev = 0; t101s.sgate = 0; }   /* the key takes the voice: the line's carried-over events go, its next note starts fresh */
            if (q->leg && t101_lv) t101_push(0, T101_E_PITCH, q->note, t101_p[T101_GATE] == 1u, t101_p[T101_PORTM] != 0u);   /* legato, as the line's ties: GATE TRIG retriggers, AUTO glides */
            else t101_push(0, T101_E_ON, q->note, 1, t101_p[T101_PORTM] == 1u);
            t101_lv = 1;
        } else if (t101_lv) { t101_push(0, T101_E_OFF, 0, 0, 0); t101_lv = 0; }
        t101_lq_r = t101_lq_r + 1u;
    }
#endif
    if (t101s.sgate && (!tbs.running || !t101_p[T101_ON] || T101_MUTE)) { t101_push(0, T101_E_OFF, 0, 0, 0); t101s.sgate = 0; }
}
static void t101_start(void) { t101s.cnt = 0; }
static void t101_spp(uint32_t steps) { t101s.cnt = steps; }
static void t101_step(uint32_t off)
{
    uint32_t c = t101s.cnt++, len = t101_llen, s, nxt;
    const uint8_t *L = t101_lane[t101_li];
    uint8_t d, tie;
    int note;
    if (!t101_p[T101_ON] || T101_MUTE || !len) return;
#if TB_KEYS101
    if (t101_lv) return;                        /* v2.2.13: a held key has the voice; the line keeps its place (cnt) and comes back at its next note */
#endif
    s = c % len;
#if TBR_101
    if (t101_rad) { s = (tbd.cnt - 1u) & 31u; len = 32u; }   /* (RADIO: the bar's half of the 2-bar line, from the drum clock: bar-aligned whenever RADIO started) */
#endif
#if TBR_TIER
    if (t101_rad && t101_tr[s >> 4]) {                  /* v2.2.14: a triplet bar: the beat's note on the triplet grid, by sample offset from this 16th (8T meets the 16ths each beat, 16T each 8th: back on the grid at the bar line) */
        static const uint8_t ON[3][4] = {{1, 2, 4, 0}, {5, 2, 5, 2}, {0, 2, 4, 0}};   /* onsets in this 16th at 0 / 4 / 8 twelfths (bits 0 1 2): 8T, 16T, the roll */
        uint32_t tr = t101_tr[s >> 4], m = ON[(tr - 1u) % 3u][s & 3u], b = s & ~3u, k, ql = tbc_step_q8() >> 8, gl = ql * (tr == 2u ? 8u : 16u) / 12u * t101_p[T101_GLEN] / 100u;
        if (t101s.sgate) { t101_push((int32_t)off, T101_E_OFF, 0, 0, 0); t101s.sgate = 0; }   /* (a tie into the run ends here) */
        for (k = 0, d = 0; k < 4u && !d; k++) d = L[b + k];
        if (!d || !m) return;
        { const uint8_t *sc = TB_SCALES[tb_gen.scale < TBS_N ? tb_gen.scale : 0]; uint32_t dd = (uint32_t)(d & 0x7Fu) - 1u;
          note = (int)(((int)tb_gen.root + tb_bank.transpose + 120) % 12) + sc[1u + (dd & 7u) % sc[0]] + 12 * (int)(dd >> 3); }
        for (k = 0; k < 3u; k++) if (m >> k & 1u) {
            int32_t o = (int32_t)off + (int32_t)(ql * 4u * k / 12u);
            T1T_LOG("t %u %d %u %u %u", (unsigned)tbd.cnt - 1u, note, (unsigned)k * 4u, (unsigned)tr, (unsigned)tb_gen.root);
            t101_push(o, T101_E_ON, note, 1, t101_p[T101_PORTM] == 1u);
            t101_push(o + (int32_t)gl, T101_E_OFF, 0, 0, 0);
        }
        return;
    }
#endif
    d = L[s];
    if (!d) return;
    tie = (uint8_t)((d >> 7) && t101s.sgate);
    { const uint8_t *sc = TB_SCALES[tb_gen.scale < TBS_N ? tb_gen.scale : 0]; uint32_t dd = (uint32_t)(d & 0x7Fu) - 1u;
      note = (int)(((int)tb_gen.root + tb_bank.transpose + 120) % 12) + sc[1u + (dd & 7u) % sc[0]] + 12 * (int)(dd >> 3); }
#if TBR_101
    T101_LOG("n %u %d %u %u %d %u %u", (unsigned)tbd.cnt - 1u, note, (unsigned)tb_gen.root, (unsigned)tb_gen.scale, (int)tb_bank.transpose, (unsigned)tie, (unsigned)t101_p[T101_RANGE]);   /* (host: every 101 note, tests-host/v22/radio101.py) */
#endif
    if (tie) t101_push((int32_t)off, T101_E_PITCH, note, t101_p[T101_GATE] == 1u, t101_p[T101_PORTM] != 0u);   /* legato: the gate holds; GATE+TRIG still triggers */
    else t101_push((int32_t)off, T101_E_ON, note, 1, t101_p[T101_PORTM] == 1u);
    t101s.sgate = 1;
    nxt = L[(s + 1u) % len];
    if (!(nxt && (nxt & 0x80u))) {
        uint32_t ql = tbc_step_q8() >> 8;
        t101_push((int32_t)off + (int32_t)(ql * t101_p[T101_GLEN] / 100u), T101_E_OFF, 0, 0, 0);
        t101s.sgate = 0;
    }
}
static int t101_active(void)
{
    uint32_t tail = t101v.es != 0 || t101v.vca > 4096;
#if TB_KEYS101
    tail |= t101_lv;                            /* v2.2.13: a held key runs the voice (101 ON or not, playing or stopped) */
#endif
    return (t101_p[T101_ON] && !T101_MUTE && tbs.running) || tail;
}
static void t101_end(uint32_t n)
{
    uint32_t i, k = 0;
    for (i = 0; i < t101_nev; i++) if (t101_ev[i].off >= (int32_t)n) { t101_ev[k] = t101_ev[i]; t101_ev[k].off -= (int32_t)n; k++; }
    t101_nev = k;
}
/* ---------------------------------------------------------------- settings, text, save */
__attribute__((minsize)) static void t101_defaults(void)
{
    uint32_t i;
    for (i = 0; i < T101_NP; i++) t101_p[i] = T101_DEF[i];
    for (i = 0; i < 16u; i++) t101_seed[i] = (uint16_t)(0x1010u + i * 7919u);
    t101_dirty = 0; t101_sig = 0;
}
static int t101_pget(uint32_t i) { return i < T101_NP ? t101_p[i] : 0; }
static void t101_pset(uint32_t i, int v)
{
    if (i >= T101_NP) return;
    if (v < T101_LO[i]) v = T101_LO[i];
    if (v > T101_HI[i]) v = T101_HI[i];
    t101_p[i] = (uint8_t)v; t101_dirty = 1;
}
static void t101_seed_roll(void) { uint32_t s = t101_slot(); t101_seed[s] = (uint16_t)(tbp_hash(t101_seed[s], 0x101u) >> 8); t101_dirty = 1; t101_sig = 0; }
static void t101_service(void)                  /* main loop: the lane follows the seed, the scale and its settings (also at the 303's pattern change) */
{
#if TBR_101
    if (t101_rad) return;                       /* (RADIO writes its own line) */
#endif
    if (t101_p[T101_ON] || t101_sig == 0u) if (t101_signature() != t101_sig) t101_gen();
}
static const char *t101_text(uint32_t i, int v)
{
    static const char *const MODE[4] = {"SEQ", "ARP UP", "ARP DOWN", "ARP UP-DN"}, *const RNG[4] = {"16 FT", "8 FT", "4 FT", "2 FT"},
        *const SUB[3] = {"-1 OCT", "-2 OCT", "-2 OCT 25%"}, *const PWS[3] = {"MANUAL", "LFO", "ENV"}, *const GAT[3] = {"GATE", "GATE TRIG", "LFO"},
        *const WAV[4] = {"TRI", "SQUARE", "RANDOM", "NOISE"}, *const POR[3] = {"OFF", "ON", "AUTO"}, *const LEN[3] = {"8 STEPS", "16 STEPS", "32 STEPS"};
    switch (i) {
    case T101_ON: return v ? "ON" : "OFF";
    case T101_MODE: return MODE[v & 3];
    case T101_RANGE: return RNG[v & 3];
    case T101_SUBM: return SUB[v % 3];
    case T101_PWSRC: return PWS[v % 3];
    case T101_GATE: return GAT[v % 3];
    case T101_VCA: return v ? "GATE" : "ENV";
    case T101_LFOW: return WAV[v & 3];
    case T101_PORTM: return POR[v % 3];
    case T101_LEN: return LEN[v % 3];
    case T101_CHORD: return v ? "MOVE" : "HOME";
    default: return "";
    }
}
typedef struct { uint32_t ver; uint8_t p[T101_NP]; uint16_t seed[16]; } t101_save_t;
#define T101_VER 0x31303101u                    /* "101" + 1 */

/* settings <-> blob 3 (kept apart from the main save, ver 9, so a rollback to v2.2.8 keeps every saved 303 / drum / pad setting; blob 3 is not used by P-Vox (blobs 0, 5, 6, 7) or by any HV-303 build (blob 2)) */
__attribute__((minsize)) static void t101_pack(t101_save_t *d)
{
    memset(d, 0, sizeof *d);
    d->ver = T101_VER;
#if TBR_101
    memcpy(d->p, t101_rad ? t101_usr : t101_p, T101_NP);   /* (never RADIO's patch) */
#else
    memcpy(d->p, t101_p, T101_NP);
#endif
    memcpy(d->seed, t101_seed, sizeof d->seed);
}
__attribute__((minsize)) static int t101_unpack(const t101_save_t *d)   /* 0 = taken (every value clamped to its range) */
{
    uint32_t i;
    if (d->ver != T101_VER) return -1;
    for (i = 0; i < T101_NP; i++) t101_p[i] = d->p[i] < T101_LO[i] ? T101_LO[i] : d->p[i] > T101_HI[i] ? T101_HI[i] : d->p[i];
    memcpy(t101_seed, d->seed, sizeof t101_seed);
    t101_p[T101_ON] = 0;                        /* (CHOICE: the voice always boots OFF, like the GHOST pad's first boot; its other settings stay) */
    t101_dirty = 0; t101_sig = 0;
    return 0;
}
#ifdef DINGHY_HOST
static void t101_cfg(const char *tag)            /* host tests: the 101 settings as one line (tests-host/v22/sh101.py) */
{
    printf("sh101 cfg %s: on %u level %u mode %u range %u cut %u res %u env %u port %u a %u d %u s %u r %u seed0 %04x\n", tag, t101_p[T101_ON], t101_p[T101_LEVEL], t101_p[T101_MODE], t101_p[T101_RANGE],
           t101_p[T101_CUT], t101_p[T101_RES], t101_p[T101_ENVD], t101_p[T101_PORT], t101_p[T101_A], t101_p[T101_D], t101_p[T101_S], t101_p[T101_R], (unsigned)t101_seed[0]);
}
#endif
