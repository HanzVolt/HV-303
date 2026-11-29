/* SPDX-License-Identifier: GPL-3.0-only */
/* HV-303 pad / chord synth (v1.7). Renders on core 1 after drums_mix, mixed on core 0.
 * 6 oscillators (2 detuned saws or PWM squares per chord tone), shared 1-pole LP, LFO to
 * cutoff and detune. GENERATE makes a new timbre; LOCK keeps the sound while notes follow
 * the 303 / ACID GEN key. MODE: PAD, STAB, STRUM, ARP. FOLLOW includes a 4-bar progression.
 * 32-bit arithmetic only (core 1). Default OFF: the 303 + drums path is unchanged. */
#include <stdint.h>

enum { TBP_CH_AUTO, TBP_CH_5TH, TBP_CH_MIN, TBP_CH_MAJ, TBP_CH_SUS2, TBP_CH_SUS4, TBP_CH_MIN7, TBP_CH_7TH, TBP_CH_N };
enum { TBP_FOL_NOTE, TBP_FOL_8TH, TBP_FOL_QTR, TBP_FOL_BAR, TBP_FOL_HOLD, TBP_FOL_PROG, TBP_FOL_N };
enum { TBP_LOCK_OFF, TBP_LOCK_SOUND, TBP_LOCK_ALL, TBP_LOCK_N };
enum { TBP_WV_SAW, TBP_WV_PWM, TBP_WV_MIX, TBP_WV_N };
enum { TBP_MD_PAD, TBP_MD_STAB, TBP_MD_STRUM, TBP_MD_ARP, TBP_MD_N };

typedef struct {
    uint8_t on, level, chord, follow, tone, lfo_rate, lfo_depth, lock, wave, mode;
    uint8_t detune, pwm, atk, dec;   /* generated timbre (0..127) */
    uint32_t seed;
} tbp_set_t;

#define TBP_BSS __attribute__((section(".bss.tbp")))
static tbp_set_t tbp_set TBP_BSS;
static int32_t tbp_bus[256] TBP_BSS;

typedef struct {
    uint32_t ph[6], inc[6], lfo_ph, lfo_inc, env, env_t, kenv, k0, pwm0;
    int32_t lp, g, lfo_depth, detune_d;
    uint32_t delay[3];               /* strum: samples until each tone starts */
    uint8_t wave, mode, arp, alive;
} tbp_st_t;
static tbp_st_t tbpv TBP_BSS;

/* last chosen chord (MIDI notes of the 3 tones) and follow state */
static uint8_t tbp_midi[3] TBP_BSS, tbp_have TBP_BSS, tbp_bar TBP_BSS;
static int32_t tbp_root_cv TBP_BSS;

#define TBP_NSMARK 16u
static uint16_t tbp_moff[TBP_NSMARK] TBP_BSS;
static uint8_t tbp_mstep[TBP_NSMARK], tbp_nm TBP_BSS;

static const uint32_t TBP_INC4[12] = {          /* MIDI 60..71, 2^32 * f / 44100 */
    25480119u, 26995246u, 28600467u, 30301139u, 32102938u, 34011878u,
    36034330u, 38177043u, 40447168u, 42852281u, 45400411u, 48100060u
};
/* i, bVII, bVI, bVII — a 4-bar minor/acid loop, chromatic offsets from the key root */
static const int8_t TBP_PROG[4] = {0, 10, 8, 10};

static uint32_t tbp_inc_of(int note)
{
    int oct = 0;
    if (note < 0) note = 0;
    if (note > 96) note = 96;
    while (note < 60) { note += 12; oct--; }
    while (note >= 72) { note -= 12; oct++; }
    if (oct >= 0) return TBP_INC4[note - 60] << oct;
    return TBP_INC4[note - 60] >> -oct;
}

static int tbp_pc_of_cv(int32_t cv)
{
    /* low C = 2.0 V = 2 octaves in Q16; 12 semitones / volt */
    int32_t s = (int32_t)(((int64_t)(cv - TB_CV_LOWC_Q16) * 12) / 65536);
    s %= 12;
    if (s < 0) s += 12;
    return (int)s;
}

static int tbp_scale_has(uint8_t scale, uint8_t interval)
{
    const uint8_t *sc = TB_SCALES[scale < TBS_N ? scale : 0];
    uint32_t i, n = sc[0];
    for (i = 0; i < n; i++) if (sc[1u + i] == interval) return 1;
    return 0;
}

/* three chord tones as scale-aware intervals above the root pitch class, then MIDI in C4.. */
static void tbp_intervals(uint8_t ch, uint8_t scale, int8_t *iv)
{
    int third = tbp_scale_has(scale, 4) && !tbp_scale_has(scale, 3) ? 4 : 3;   /* all current scales are minor */
    iv[0] = 0;
    iv[1] = 3;
    iv[2] = 7;
    switch (ch) {
    case TBP_CH_5TH:  iv[1] = 7; iv[2] = 12; break;
    case TBP_CH_MIN:  iv[1] = 3; break;
    case TBP_CH_MAJ:  iv[1] = 4; break;
    case TBP_CH_SUS2: iv[1] = 2; break;
    case TBP_CH_SUS4: iv[1] = 5; break;
    case TBP_CH_MIN7: iv[1] = 3; iv[2] = 10; break;
    case TBP_CH_7TH:  iv[1] = 4; iv[2] = 10; break;
    default:          iv[1] = (int8_t)third; iv[2] = 7; break;   /* AUTO */
    }
}

static void tbp_apply_incs(void)
{
    uint32_t i, base, det, d;
    det = 4u + ((uint32_t)tbp_set.detune * 24u) / 127u;         /* ~4..28 cents-ish as a ratio shift */
    for (i = 0; i < 3u; i++) {
        base = tbp_inc_of((int)tbp_midi[i]);
        d = base >> (16 - (det > 15u ? 15u : det));
        if (d == 0u) d = 1u;
        tbpv.inc[i * 2u] = base;
        tbpv.inc[i * 2u + 1u] = base + d;
    }
}

static void tbp_set_chord(int root_pc, int retrig)
{
    int8_t iv[3];
    uint32_t i;
    int pc, mid;
    tbp_intervals(tbp_set.chord, tb_gen.scale, iv);
    for (i = 0; i < 3u; i++) {
        pc = root_pc + iv[i];
        mid = 60 + (pc % 12);                     /* C4 and up, one octave above a mid 303 */
        if (pc >= 12) mid += 12;
        tbp_midi[i] = (uint8_t)mid;
    }
    tbp_apply_incs();
    tbp_have = 1;
    if (!retrig) return;
    tbpv.env_t = 32767u;
    if (tbp_set.mode == TBP_MD_STAB) tbpv.env = 32767u;
    else if (tbpv.env < 1024u) tbpv.env = 1024u;  /* fade in if silent */
    if (tbp_set.mode == TBP_MD_STRUM) {
        tbpv.delay[0] = 0;
        tbpv.delay[1] = 264u;                     /* ~6 ms */
        tbpv.delay[2] = 528u;                     /* ~12 ms */
    } else {
        tbpv.delay[0] = tbpv.delay[1] = tbpv.delay[2] = 0;
    }
    if (tbp_set.mode == TBP_MD_ARP) tbpv.arp = 0;
}

static void tbp_follow_root(int pc, int retrig)
{
    if (tbp_set.lock == TBP_LOCK_ALL && tbp_have) return;
    tbp_set_chord(pc, retrig);
}

static void tbp_defaults(void)
{
    memset(&tbp_set, 0, sizeof tbp_set);
    tbp_set.on = 0;
    tbp_set.level = 80;
    tbp_set.chord = TBP_CH_AUTO;
    tbp_set.follow = TBP_FOL_BAR;
    tbp_set.tone = 40;
    tbp_set.lfo_rate = 30;
    tbp_set.lfo_depth = 25;
    tbp_set.lock = TBP_LOCK_OFF;
    tbp_set.wave = TBP_WV_SAW;
    tbp_set.mode = TBP_MD_PAD;
    tbp_set.detune = 24;
    tbp_set.pwm = 64;
    tbp_set.atk = 40;
    tbp_set.dec = 80;
    tbp_set.seed = 0x303u;
    tbp_have = 0;
    tbp_bar = 0;
    memset(&tbpv, 0, sizeof tbpv);
}

static void tbp_publish(void)
{
    /* map knobs to renderer coeffs (control rate) */
    uint32_t rate = 2000u + (uint32_t)tbp_set.lfo_rate * 400u;    /* slow..moderate LFO */
    tbpv.lfo_inc = rate;
    tbpv.lfo_depth = (int32_t)tbp_set.lfo_depth * 80;
    tbpv.k0 = 200u + (uint32_t)tbp_set.tone * 80u;
    tbpv.pwm0 = 16384u + (uint32_t)tbp_set.pwm * 256u;
    tbpv.detune_d = 50 + (int32_t)tbp_set.detune;
    tbpv.g = (int32_t)((tbp_set.level * tbp_set.level * 24576) / 16129);   /* Q15, squared, a bit under 0 dB */
    tbpv.wave = tbp_set.wave;
    tbpv.mode = tbp_set.mode;
    if (tbp_set.mode == TBP_MD_STAB)
        tbpv.kenv = 64000u - (uint32_t)tbp_set.dec * 80u;        /* faster decay */
    else
        tbpv.kenv = 16u + (uint32_t)tbp_set.atk;
    if (tbp_have) tbp_apply_incs();
}

static void tbp_generate(void)
{
    uint32_t x = tbp_set.seed ? tbp_set.seed : 0x303u;
    if (tbp_set.lock != TBP_LOCK_OFF) return;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    tbp_set.wave = (uint8_t)(x % TBP_WV_N);
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    tbp_set.detune = (uint8_t)(8u + (x % 48u));
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    tbp_set.tone = (uint8_t)(16u + (x % 80u));
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    tbp_set.lfo_rate = (uint8_t)(8u + (x % 80u));
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    tbp_set.lfo_depth = (uint8_t)(x % 70u);
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    tbp_set.pwm = (uint8_t)(32u + (x % 64u));
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    tbp_set.atk = (uint8_t)(10u + (x % 80u));
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    tbp_set.dec = (uint8_t)(20u + (x % 90u));
    tbp_set.seed = x ? x : 0x303u;
    tbp_publish();
}

static int tbp_active(void)
{
    return tbp_set.on && (tbs.running || tbpv.env > 32u || tbpv.env_t > 32u);
}

static void tbp_begin(void) { tbp_nm = 0; }

static void tbp_mark_step(uint32_t off, uint8_t step)
{
    if (!tbp_set.on || tbp_nm >= TBP_NSMARK) return;
    tbp_moff[tbp_nm] = (uint16_t)off;
    tbp_mstep[tbp_nm] = step;
    tbp_nm++;
}

static uint8_t tbp_step_at(uint16_t off)
{
    uint32_t i;
    uint8_t s = 0;
    for (i = 0; i < tbp_nm; i++) if (tbp_moff[i] <= off) s = tbp_mstep[i];
    return s;
}

static int tbp_should_change(uint8_t follow, uint8_t step, int is_note)
{
    if (follow == TBP_FOL_HOLD || follow == TBP_FOL_PROG) return 0;
    if (follow == TBP_FOL_NOTE) return is_note;
    if (follow == TBP_FOL_8TH) return (step & 1u) == 0u && is_note;
    if (follow == TBP_FOL_QTR) return (step & 3u) == 0u && is_note;
    return step == 0u && is_note;               /* BAR */
}

static void tbp_plan(uint32_t n)
{
    uint32_t i;
    (void)n;
    if (!tbp_set.on) return;
    tbp_publish();
    if (tbp_set.lock == TBP_LOCK_ALL && tbp_have) return;
    /* progression: a new bar (step 0) moves to the next degree of the key */
    for (i = 0; i < tbp_nm; i++) {
        if (tbp_mstep[i] == 0u && tbp_set.follow == TBP_FOL_PROG) {
            int pc = ((int)tb_gen.root + TBP_PROG[tbp_bar & 3u]) % 12;
            tbp_bar = (uint8_t)((tbp_bar + 1u) & 3u);
            tbp_follow_root(pc, 1);
        }
    }
    for (i = 0; i < tb_nev; i++) {
        const tb_ev_t *e = &tb_ev[i];
        uint8_t st;
        int pc;
        if (e->kind != TBE_NOTE) continue;
        st = tbp_step_at(e->off);
        pc = tbp_pc_of_cv(e->cv);
        tbp_root_cv = e->cv;
        if (tbp_set.follow == TBP_FOL_PROG) continue;
        if (!tbp_have || tbp_should_change(tbp_set.follow, st, 1))
            tbp_follow_root(pc, 1);
    }
    /* ARP: walk the chord on every 16th (each marked step) */
    if (tbp_set.mode == TBP_MD_ARP && tbp_have && tbs.running) {
        for (i = 0; i < tbp_nm; i++) {
            uint32_t a = (uint32_t)tbpv.arp % 3u, k;
            int mid = (int)tbp_midi[a];
            uint32_t base = tbp_inc_of(mid), d = base >> 10;
            for (k = 0; k < 6u; k++) tbpv.inc[k] = 0;
            tbpv.inc[0] = base;
            tbpv.inc[1] = base + (d ? d : 1u);
            tbpv.env = 32767u;
            tbpv.env_t = 32767u;
            tbpv.arp = (uint8_t)(tbpv.arp + 1u);
        }
    }
    if (!tbp_have) tbp_follow_root((int)(tb_gen.root % 12u), 0);
}

static inline int32_t tbp_saw(uint32_t ph) { return (int32_t)(ph >> 16) - 32768; }
static inline int32_t tbp_pwm(uint32_t ph, uint32_t w)
{
    return ((ph >> 16) < w) ? 32767 : -32767;
}
static inline int32_t tbp_tri(uint32_t ph)
{
    int32_t s = (int32_t)(ph >> 16) - 32768;
    return (ph & 0x80000000u) ? (int32_t)(32767 - (int32_t)(ph >> 16)) : s;
}
static inline int32_t tbp_lp1(int32_t y, int32_t x, uint32_t k)
{
    return y + (int32_t)(((x - y) * (int32_t)k) >> 15);
}

/* one sample loop, 6 osc, LFO -> cutoff + detune, optional PWM. Called from tbd_job on core 1. */
__attribute__((noinline)) static void tbp_mix(int32_t *bus, uint32_t n)
{
    uint32_t i, e, ph0, ph1, ph2, ph3, ph4, ph5;
    uint32_t inc0, inc1, inc2, inc3, inc4, inc5, lfo_ph, lfo_inc, k0, pwm0, env, env_t, kenv;
    int32_t lp, g, depth, ddep, d1;
    uint32_t del0, del1, del2;
    uint8_t wave, mode;

    if (!tbp_set.on) return;
    ph0 = tbpv.ph[0]; ph1 = tbpv.ph[1]; ph2 = tbpv.ph[2];
    ph3 = tbpv.ph[3]; ph4 = tbpv.ph[4]; ph5 = tbpv.ph[5];
    inc0 = tbpv.inc[0]; inc1 = tbpv.inc[1]; inc2 = tbpv.inc[2];
    inc3 = tbpv.inc[3]; inc4 = tbpv.inc[4]; inc5 = tbpv.inc[5];
    lfo_ph = tbpv.lfo_ph; lfo_inc = tbpv.lfo_inc; k0 = tbpv.k0; pwm0 = tbpv.pwm0;
    env = tbpv.env; env_t = tbpv.env_t; kenv = tbpv.kenv;
    lp = tbpv.lp; g = tbpv.g; depth = tbpv.lfo_depth; ddep = tbpv.detune_d;
    del0 = tbpv.delay[0]; del1 = tbpv.delay[1]; del2 = tbpv.delay[2];
    wave = tbpv.wave; mode = tbpv.mode;
    e = 0;
    for (i = 0; i < n; i++) bus[i] = 0;
    for (i = 0; i < n; i++) {
        int32_t lfo, k, x, o, s0, s1, s2, s3, s4, s5;
        uint32_t w;
        lfo_ph += lfo_inc;
        lfo = tbp_tri(lfo_ph);
        k = (int32_t)k0 + ((lfo * depth) >> 15);
        if (k < 64) k = 64;
        if (k > 20000) k = 20000;
        d1 = (lfo * ddep) >> 15;
        ph0 += inc0; ph1 += inc1 + (uint32_t)d1;
        ph2 += inc2; ph3 += inc3 + (uint32_t)d1;
        ph4 += inc4; ph5 += inc5 + (uint32_t)d1;
        w = pwm0;
        if (wave != TBP_WV_SAW) {
            int32_t ww = (int32_t)pwm0 + ((lfo * depth) >> 14);
            if (ww < 4096) ww = 4096;
            if (ww > 61440) ww = 61440;
            w = (uint32_t)ww;
        }
        if (wave == TBP_WV_PWM) {
            s0 = tbp_pwm(ph0, w); s1 = tbp_pwm(ph1, w);
            s2 = tbp_pwm(ph2, w); s3 = tbp_pwm(ph3, w);
            s4 = tbp_pwm(ph4, w); s5 = tbp_pwm(ph5, w);
        } else if (wave == TBP_WV_MIX) {
            s0 = tbp_saw(ph0); s1 = tbp_pwm(ph1, w);
            s2 = tbp_saw(ph2); s3 = tbp_pwm(ph3, w);
            s4 = tbp_saw(ph4); s5 = tbp_pwm(ph5, w);
        } else {
            s0 = tbp_saw(ph0); s1 = tbp_saw(ph1);
            s2 = tbp_saw(ph2); s3 = tbp_saw(ph3);
            s4 = tbp_saw(ph4); s5 = tbp_saw(ph5);
        }
        if (del0) { del0--; s0 = s1 = 0; }
        if (del1) { del1--; s2 = s3 = 0; }
        if (del2) { del2--; s4 = s5 = 0; }
        x = (s0 + s1 + s2 + s3 + s4 + s5) >> 3;
        lp = tbp_lp1(lp, x, (uint32_t)k);
        if (mode == TBP_MD_STAB) {
            env = (env * kenv) >> 16;
        } else if (((++e) & 31u) == 0u) {
            int32_t ed = (int32_t)env_t - (int32_t)env;
            env = (uint32_t)((int32_t)env + ((ed * (int32_t)kenv) >> 16));
        }
        o = (lp * g) >> 15;
        o = (o * (int32_t)env) >> 15;
        bus[i] = o;
    }
    tbpv.ph[0] = ph0; tbpv.ph[1] = ph1; tbpv.ph[2] = ph2;
    tbpv.ph[3] = ph3; tbpv.ph[4] = ph4; tbpv.ph[5] = ph5;
    tbpv.lfo_ph = lfo_ph; tbpv.lp = lp; tbpv.env = env;
    tbpv.delay[0] = del0; tbpv.delay[1] = del1; tbpv.delay[2] = del2;
    tbpv.alive = (uint8_t)(env > 32u || env_t > 32u);
}

static void tbp_clamp_set(void)
{
    if (tbp_set.chord >= TBP_CH_N) tbp_set.chord = TBP_CH_AUTO;
    if (tbp_set.follow >= TBP_FOL_N) tbp_set.follow = TBP_FOL_BAR;
    if (tbp_set.lock >= TBP_LOCK_N) tbp_set.lock = TBP_LOCK_OFF;
    if (tbp_set.wave >= TBP_WV_N) tbp_set.wave = TBP_WV_SAW;
    if (tbp_set.mode >= TBP_MD_N) tbp_set.mode = TBP_MD_PAD;
    tbp_set.on &= 1u;
}
