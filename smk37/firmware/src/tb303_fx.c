/* SPDX-License-Identifier: GPL-3.0-only
 * HV-303 v2.0: the 303 EQ (10 bands), a tempo-synced delay (303 only) and a small mono reverb (303 send + pad send).
 * Included by tb303_drums.c just before tb_mix (core 0, after the pads and drums are rendered). Nothing here runs in
 * tb303_render, so the 590 score does not move. Written fresh for HV-303. Ideas, no code, from classic acid mixing
 * (dotted-1/8 delay, a short plate on a send) and from GPL-3.0 FM-1 firmwares (OberVave: note list, MIX at 0, tone in
 * the feedback, tail keep-alive). The EQ follows the FORMEQ10 design (FORM 1.3, HanzVolt, GPL-3.0): ISO octave
 * centres, one-octave TPT state-variable bells, first-order shelves at the ends, Q14 coefficients, 32-bit only.
 *
 * Signal flow (Hans, t98u / t109u), per sample in tb_mix:
 *   303 voice -> EQ (10 bands) -> duck / gate -> delay (MIX) -> + reverb( post-delay 303 x 303 SEND + ducked pad x PAD SEND )
 *   + ducked pad (dry, no delay) + drums (dry, no FX) -> the soft limiter.
 * Defaults: every EQ band 0 dB (the EQ does not run), delay MIX 0, both reverb sends 0. Once any tail has died the
 * output is v1.9's, bit for bit (tb_mix takes its old early-out). fs = 44100 (platform.c FS). */
#ifndef TB303_FX_C
#define TB303_FX_C

typedef struct {
    uint8_t time, fb, mix, tone;                /* DELAY: note value, feedback, wet mix, high-pass in the feedback */
    uint8_t size, decay, s303, spad;            /* REVERB: size, decay, 303 send, pad send (the pad has no delay) */
    uint8_t eq[10];                             /* 303 EQ: 0..24 = -12..+12 dB (12 = 0 dB), 31 Hz .. 16 kHz */
    uint8_t eq_on, comp;                        /* EQ ON (1) / bypass (0, the bands are kept); v2.2 COMP: the 303 compressor OFF / ON (a spare byte before: 0, so old saves sound as they did) */
} tbfx_set_t;
static tbfx_set_t tbfx_set;
static volatile uint8_t tbfx_dirty;             /* the UI moved a setting: core 0 recomputes at the next block */

/* ---- delay: 1/16 1/8T 1/8 1/8. 1/4 1/4. 1/2, in thirds of a 16th (tbc_step_q8 = a 16th in samples, Q8) */
enum { TB_DD_16, TB_DD_8T, TB_DD_8, TB_DD_8D, TB_DD_4, TB_DD_4D, TB_DD_2, TB_DD_N };
static const char *const TB_DD_NAME[TB_DD_N] = {"1/16", "1/8T", "1/8", "1/8.", "1/4", "1/4.", "1/2"};
static const uint8_t TB_DD_T3[TB_DD_N] = {3, 4, 6, 9, 12, 18, 24};
#define TB_DLY_MAX 79000u                       /* 1.79 s (int16, .pool): 1/4. fits down to 40 BPM... see the manual */
#define TB_RV_MAX 12000u                        /* 4 combs + 2 allpasses at SIZE 2x: 10,864 samples */
static const uint16_t TB_RV_BASE[6] = {1116, 1188, 1277, 1356, 556, 441};   /* Freeverb-style lengths (44.1 kHz) */
static int16_t tbfx_dly[TB_DLY_MAX] __attribute__((section(".pool")));
static int16_t tbfx_rv[TB_RV_MAX] __attribute__((section(".pool")));
static struct {
    uint32_t dw, dlen, dcur, dlive, rlive;      /* delay write, target / current length, the delay / reverb running */
    uint32_t dq, rq;                            /* samples in a row their output has been quiet (|x| <= 3) */
    int32_t dhp, dlp, mix, fb, tonek;           /* the feedback filters and the delay's coefficients */
    int32_t dec, damp, s303, spad;              /* reverb coefficients */
    uint32_t len[6], off[6], w[6];              /* reverb lines: 4 combs then 2 allpasses */
    int32_t clp[4];
    uint8_t lay;                                /* the SIZE the lines are laid out for, + 1 (0: not yet) */
} tbf;

/* ---- EQ: tan(pi f / fs) Q14 for 31 62 125 250 500 1k 2k 4k 8k 16k; A = 10^(dB/40) Q14 for -12..+12 dB */
static const uint16_t TBEQ_A[25] = {8211, 8698, 9213, 9759, 10338, 10950, 11599, 12286, 13014, 13785, 14602, 15467,
                                    16384, 17355, 18383, 19472, 20626, 21848, 23143, 24514, 25967, 27506, 29135, 30862, 32690};
static const uint16_t TBEQ_G[10] = {36, 72, 146, 292, 584, 1169, 2350, 4799, 10499, 35631};
#define TBEQ_K0 11585                           /* 1/Q, Q = sqrt 2 (one octave), Q14 */
#define TBEQ_SH 5                               /* inside the EQ the 303 is << 5 (+-2^21), clamped to +-2^27 between bands */
#define TBEQ_LIM ((1 << 27) - 1)
#define TBEQ_MUL(c, s) ((int32_t)(((int64_t)(c) * (s)) >> 14))   /* one 32x32->64 multiply on pi32v2 */
static struct { int32_t g, rpg, gh, m1, s1, s2; } tbeq_b[10];
static uint32_t tbeq_on;                         /* bit k: band k live (0: the EQ does not run) */
static int32_t tbeq_x[256];                      /* the block, internal scale */

#ifdef DINGHY_HOST
static void tbfx_clamp(void);
static void tbfx_cfg(const char *tag)            /* (host tests: the 20 setting bytes) */
{
    const uint8_t *b = &tbfx_set.time; uint32_t i;
    printf("fx cfg %s:", tag);
    for (i = 0; i < sizeof tbfx_set; i++) printf(" %u", (unsigned)b[i]);
    printf("\n");
}
static void tbfx_host_env(void)                  /* TB_FX="time fb mix tone size decay s303 spad eq0..eq9 eq_on" (any prefix) */
{
    const char *e = getenv("TB_FX"); uint8_t *b = &tbfx_set.time; unsigned i = 0, v; int n;
    while (e && i < 19u && sscanf(e, "%u%n", &v, &n) == 1) { b[i++] = (uint8_t)v; e += n; }
    if (i) { tbfx_clamp(); tbfx_cfg("env"); }
}
#endif
#define TBFX_TZ(v) (((v) + (((v) >> 31) & 32767)) >> 15)   /* >> 15 toward zero: the recursive parts die to 0, no DC limit cycle */
#define TBFX_TZ14(v) (((v) + (((v) >> 31) & 16383)) >> 14)
/* (all 32-bit in tbfx_apply: it sits inline in tb_mix next to 16-bit line loads, and felucca-bsp reports inline
 *  32x32->64 multiplies mixed with 16-bit loads as a pi32v2 hazard. The EQ's 64-bit multiplies are in tbeq_run, a
 *  noinline function with 32-bit loads only, as that report advises.) */
static int32_t tbfx_sat18(int32_t v) { return v > 262143 ? 262143 : v < -262143 ? -262143 : v; }
static int32_t tbfx_sat16(int32_t v) { return v > 32767 ? 32767 : v < -32767 ? -32767 : v; }

/* the defaults: EQ flat (every band 0 dB, EQ ON), delay dotted 1/8 with MIX 0 (OFF), reverb a short room with both sends 0 */
static const tbfx_set_t TBFX_DEF = {TB_DD_8D, 50, 0, 70, 48, 56, 0, 0, {12, 12, 12, 12, 12, 12, 12, 12, 12, 12}, 1, 0};   /* (COMP OFF by default: LIVE sounds as v2.2 did until Hans says otherwise) */
__attribute__((noinline, minsize)) static void tbfx_defaults(void) { tbfx_set = TBFX_DEF; tbfx_dirty = 1; }
__attribute__((minsize)) static void tbfx_clamp(void)   /* a loaded record: anything out of range back to its default */
{
    uint8_t *p = &tbfx_set.time;
    uint32_t i;
    if (tbfx_set.time >= TB_DD_N) tbfx_set.time = TB_DD_8D;
    for (i = 1; i < 8u; i++) if (p[i] > 127u) p[i] = 0;
    for (i = 0; i < 10u; i++) if (tbfx_set.eq[i] > 24u) tbfx_set.eq[i] = 12;
    tbfx_set.eq_on = tbfx_set.eq_on != 0; tbfx_set.comp = tbfx_set.comp != 0;
    tbfx_dirty = 1;
}
__attribute__((noinline, minsize)) static int tbeq_live(void) { uint32_t i; if (tbfx_set.eq_on) for (i = 0; i < 10u; i++) if (tbfx_set.eq[i] != 12u) return 1; return 0; }

/* core 0, at the top of tb_mix, only when the UI moved something: every coefficient from the settings */
__attribute__((noinline, minsize)) static void tbfx_prep(void)
{
    uint32_t i, used = 0, sc;
    int32_t t, d;
    tbfx_dirty = 0;
    tbf.mix = (tbfx_set.mix * 180) >> 7;                          /* wet up to 0.70 of the dry */
    tbf.fb = tbfx_set.fb * 250;                                   /* Q15, up to 0.97 */
    t = tbfx_set.tone; tbf.tonek = 30 + ((t * t * 2) / 5);        /* one-pole HP in the feedback, ~6 Hz .. ~1.4 kHz */
    tbf.s303 = tbfx_set.s303 * 258; tbf.spad = tbfx_set.spad * 258;   /* Q15 */
    d = tbfx_set.decay;
    tbf.dec = 20000 + ((d * d * 11000) >> 14);                   /* comb feedback ~0.61 .. 0.94 */
    tbf.damp = 32767 - ((d * d * 13) >> 4);                       /* longer = darker: damping LP 1.0 .. 0.6 (Freeverb's range) */
    if (tbf.lay != tbfx_set.size + 1u) {                          /* SIZE: the lines 0.5x .. 2x, from silence */
        tbf.lay = (uint8_t)(tbfx_set.size + 1u);
        sc = 64u + (tbfx_set.size * 192u) / 127u;
        for (i = 0; i < 6u; i++) { tbf.off[i] = used; tbf.len[i] = (TB_RV_BASE[i] * sc) >> 7; tbf.w[i] = 0; used += tbf.len[i]; }
        memset(tbfx_rv, 0, sizeof tbfx_rv); memset(tbf.clp, 0, sizeof tbf.clp);
    }
    used = tbeq_on; tbeq_on = 0;                                  /* (used: the bands live before this change) */
    for (i = 0; i < 10u; i++) {                                   /* the EQ (FORMEQ10's numbers) */
        int32_t db = tbfx_set.eq_on ? (int32_t)tbfx_set.eq[i] - 12 : 0, a, ia, kk, g = TBEQ_G[i];
        if (!db || !((used >> i) & 1u)) tbeq_b[i].s1 = tbeq_b[i].s2 = 0;   /* a band that starts runs from silence; a live one keeps its state (no click) */
        if (!db) continue;
        tbeq_on |= 1u << i;
        a = TBEQ_A[db + 12];
        tbeq_b[i].g = g;
        if (i == 0u || i == 9u) {                                 /* first-order shelf: y = x + (G - 1) lp (or hp), G = A^2 */
            g = (g * (i ? a : TBEQ_A[12 - db])) >> 14;           /* corner at fc / A (low) or fc x A (high): +-6 dB at fc */
            tbeq_b[i].m1 = ((a * a) >> 14) - 16384;
            tbeq_b[i].gh = (int32_t)(((uint32_t)g << 14) / (uint32_t)(16384 + g));
            continue;
        }
        ia = TBEQ_A[12 - db];
        kk = (TBEQ_K0 * ia) >> 14;                                /* k = k0 / A */
        tbeq_b[i].rpg = kk + g;
        tbeq_b[i].m1 = (TBEQ_K0 * (a - ia)) >> 14;                /* k0 (A - 1/A): +dB at the centre */
        tbeq_b[i].gh = (int32_t)(((uint32_t)g << 14) / (uint32_t)(16384 + (((g >> 2) * ((kk + g) >> 2)) >> 10)));
    }
}
/* the 303 (out[2i]) through the live bands, in place: right after the voice, before duck / gate and the effects */
__attribute__((noinline)) static void tbeq_run(int32_t *out, uint32_t n)
{
    uint32_t i, k;
    int32_t *x = tbeq_x;
    for (i = 0; i < n; i++) { int32_t v = out[2u * i]; x[i] = (v > 0xFFFFF ? 0xFFFFF : v < -0xFFFFF ? -0xFFFFF : v) * (1 << TBEQ_SH); }
    for (k = 0; k < 10u; k++) {
        int32_t g, rpg, gh, m1, s1, s2;
        if (!((tbeq_on >> k) & 1u)) continue;
        g = tbeq_b[k].g; rpg = tbeq_b[k].rpg; gh = tbeq_b[k].gh; m1 = tbeq_b[k].m1; s1 = tbeq_b[k].s1; s2 = tbeq_b[k].s2;
        for (i = 0; i < n; i++) {
            int32_t v = x[i], y;
            if (k == 0u || k == 9u) {                             /* TPT one-pole: lp; the high shelf uses v - lp */
                int32_t t = TBEQ_MUL(gh, v - s1), lp = s1 + t;
                s1 = lp + t;
                y = v + TBEQ_MUL(m1, k ? v - lp : lp);
            } else {                                              /* TPT SVF bell: y = x + m1 bp */
                int32_t t = TBEQ_MUL(gh, v - TBEQ_MUL(rpg, s1) - s2), bp = s1 + t, gb = TBEQ_MUL(g, bp);
                s1 = bp + t; s2 += gb + gb;
                y = v + TBEQ_MUL(m1, bp);
            }
            x[i] = y > TBEQ_LIM ? TBEQ_LIM : y < -TBEQ_LIM ? -TBEQ_LIM : y;
        }
        tbeq_b[k].s1 = s1; tbeq_b[k].s2 = s2;
    }
    for (i = 0; i < n; i++) out[2u * i] = (x[i] + (1 << (TBEQ_SH - 1))) >> TBEQ_SH;
}
/* once a block (core 0): the coefficients if the UI moved something, the tails' keep-alive, the delay length from
 * the tempo (internal or MIDI clock). A tail that starts again starts from silence (no old audio in the lines). */
static void tbfx_block(uint32_t n)
{
    if (tbfx_dirty) tbfx_prep();
    if (tbf.mix) { if (!tbf.dlive) { memset(tbfx_dly, 0, sizeof tbfx_dly); tbf.dcur = 0; tbf.dhp = tbf.dlp = 0; } tbf.dlive = 1; tbf.dq = 0; }
    else if (tbf.dq > TB_DLY_MAX) tbf.dlive = 0;      /* MIX 0: the repeats ring out, then it stops (quiet for a whole line) */
    if (tbf.s303 | tbf.spad) { if (!tbf.rlive) { memset(tbfx_rv, 0, sizeof tbfx_rv); memset(tbf.clp, 0, sizeof tbf.clp); } tbf.rlive = 1; tbf.rq = 0; }
    else if (tbf.rq > 6000u) tbf.rlive = 0;            /* both sends 0: the tail rings out, then it stops */
    (void)n;
    if (tbf.dlive) {
        uint32_t q = tbc_step_q8() * TB_DD_T3[tbfx_set.time % TB_DD_N] / 768u;   /* (40 BPM 1/2: 4.2M x 24 < 2^32) */
        tbf.dlen = q < 64u ? 64u : q > TB_DLY_MAX - 1u ? TB_DLY_MAX - 1u : q;
        if (!tbf.dcur) tbf.dcur = tbf.dlen;
    }
}
static inline int32_t tbfx_line(uint32_t k, int32_t in, int32_t *dout)   /* one reverb line: read, write in, step */
{
    uint32_t w = tbf.w[k];
    int32_t d = tbfx_rv[tbf.off[k] + w];
    tbfx_rv[tbf.off[k] + w] = (int16_t)tbfx_sat16(in);
    if (++w >= tbf.len[k]) w = 0;
    tbf.w[k] = w;
    return *dout = d;
}
/* one sample. o: the 303 after EQ / duck / gate (in: dry, out: dry + delay + reverb); p: the ducked pad (dry, added by
 * the caller). Drums never come here. */
/* noinline: tb_mix keeps v1.9.1's inline 64-bit duck multiply; the 16-bit line loads stay out of that function
 * (felucca-bsp's reported pi32v2 hazard is the two mixed in one place). One call per sample while an effect runs. */
#define TBR_PD_LEN 1102u                          /* v2.2.7 25 ms pre-delay on the pad send (int16, p >> 2) */
static int16_t tbr_pdb[TBR_PD_LEN]; static uint32_t tbr_pdw; static int32_t tbr_plp;
__attribute__((noinline)) static void tbfx_apply(int32_t *o, int32_t p)
{
    int32_t dry = *o, y, s = 0, in, d, k;
    uint32_t r;
    if (tbf.dlive) {                                              /* the delay: 303 only */
        if (tbf.dcur != tbf.dlen) tbf.dcur += tbf.dcur < tbf.dlen ? 1u : -1u;   /* time changes glide (tape-like) */
        r = tbf.dw + TB_DLY_MAX - tbf.dcur; if (r >= TB_DLY_MAX) r -= TB_DLY_MAX;
        y = tbfx_dly[r];
        tbf.dhp += TBFX_TZ((y - tbf.dhp) * tbf.tonek);            /* TONE: high-pass in the feedback */
        tbf.dlp += TBFX_TZ14((y - tbf.dhp - tbf.dlp) * 11500);    /* and a fixed, mild low-pass (tape-dark; 11500/2^14 keeps the product in 32 bits) */
        tbfx_dly[tbf.dw] = (int16_t)tbfx_sat16(dry + TBFX_TZ(tbf.dlp * tbf.fb));
        if (++tbf.dw >= TB_DLY_MAX) tbf.dw = 0;
        dry += (tbf.dlp * tbf.mix) >> 8;                          /* every repeat (the first too) through TONE */
        tbf.dq = (uint32_t)(tbf.dlp + 3) <= 6u ? tbf.dq + 1u : 0u;
    }
    if (tbf.rlive) {                                              /* the reverb: post-delay 303 x SEND + pad x SEND */
        if (tb_comp_force) { int32_t pq = tbr_pdb[tbr_pdw]; tbr_pdb[tbr_pdw] = (int16_t)(tbfx_sat18(p) >> 2); if (++tbr_pdw >= TBR_PD_LEN) tbr_pdw = 0;
          tbr_plp += ((pq - tbr_plp) * 9800) >> 15; p = tbr_plp << 2; }                   /* v2.2.7 RADIO: the pad send, pre-delayed and darkened (normal play: as v2.2.6) */
        in = (tbfx_sat18(dry) * (tbf.s303 >> 4) + tbfx_sat18(p) * (tbf.spad >> 4)) >> 13;   /* -12 dB into the tank (32-bit: |x| < 2^18, send < 2^11) */
        for (k = 0; k < 4; k++) {
            tbf.clp[k] += TBFX_TZ((tbfx_rv[tbf.off[k] + tbf.w[k]] - tbf.clp[k]) * tbf.damp);
            s += tbfx_line((uint32_t)k, in + TBFX_TZ(tbf.clp[k] * tbf.dec), &d);
        }
        s /= 2;
        for (k = 4; k < 6; k++) { tbfx_line((uint32_t)k, s - tbfx_rv[tbf.off[k] + tbf.w[k]] / 2, &d); s = d + (s - d / 2) / 2; }
        dry += s;
        tbf.rq = (uint32_t)(s + 3) <= 6u ? tbf.rq + 1u : 0u;
    }
    *o = dry;
}
#endif
