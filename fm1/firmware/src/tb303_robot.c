/* SPDX-License-Identifier: GPL-3.0-only */
/* HV-303 v2.2 robot DJ: RADIO's screen on the SMK-37 Elite and the FM-1 (TB_ROBOT, default on; the header names the board). While RADIO plays, the whole
 * screen is Hans's picture of the robot DJ, from its own pixels (tools/gen_robot.py -> tb303_robot_data.h): v2.2.4, the arms move as whole
 * pose frames drawn from his picture (crossfaded, held in time with the music) to the knobs RADIO is turning (the live values: their caps
 * turn too), both hands drum the step keys on fills, a fist pump opens a drop, the head bops on the
 * beat, the stage lights and the crowd move with it, and the text is ours (SMK-37, SYNC, BPM, the pattern, RADIO's track, CUTOFF;
 * messages in the footer). At rest (no motion, no lights) every pixel outside the text is his picture's.
 * The screen is 15 strips of 240 x 16 painted into four slots of the canvas (cv_px); only strips whose inputs changed are composed and
 * only the rows that changed are sent. Two stages a strip:
 *   1 the plate: QOI-565 decode of the background plus the light effects. Core 1 does this in the audio interrupt's shadow
 *     (rb_c1_job, after the drums and pad when there are any) while core 0 renders the 303; it stops at the next row once core 0 is
 *     done (rb_c0_done) or after RB_C1_CAP, so the interrupt never waits on it longer than a row. Whatever core 1 has not done, core 0
 *     does in the main loop (rb_base_rows, the fallback; one core, or core 1 held: all of it).
 *   2 core 0, main loop: the crowd, knob caps, the arms' pose (sprites, crossfaded), the head, eyes and text, then the DMA
 *     (lcd_blit), composing the next strip while the last one goes out on the SPI.
 * Sharing: core 1 runs only inside the audio interrupt, which waits for it before it returns, so it never runs at the same time as
 * the main loop; a slot core 0 has started (own0) or that is not RB_BASE is never touched by core 1. No audio state is read or written. */
#include "tb303_robot_data.h"
#define RB_SPX (240u * RB_SH)
#define RB_NSLOT 4u
#if CV_MAX < 4u * 240u * 16u
#error "tb303_robot.c: the canvas is smaller than four 240 x 16 strips"
#endif
#define RB_SLOT(k) (&cv_px[(uint32_t)(k) * RB_SPX])
#define RB_C1_CAP (24000u * 3u / 2u)            /* core 1's slice: at most 1.5 ms (TIMER4 24 MHz), even if core 0 is slower */
#define RB_MAXB 3u                              /* strips sent a pass (each ~6.4 ms on the 12 MHz SPI; LARGE sends 2 x 12.8 ms) */
#define RB_MAXC 6u                              /* strips composed a pass */
#define RB_FRAME_MS 33u                         /* at most 30 frames a second */
#define RB_BAR __asm__ volatile("" ::: "memory")
typedef struct { uint8_t on, k, ph; uint16_t ap, ac, red, lamp; } rb_fx_t;   /* lights: beat phase Q8; amplitudes, gains Q8 */
typedef struct { const uint8_t *p; uint16_t idx[64]; uint16_t prev; uint8_t run, rows; volatile uint8_t st, own0; int8_t s; rb_fx_t fx; } rb_slot_t;
enum { RB_FREE, RB_BASE, RB_OK, RB_DMA };
static rb_slot_t rb_sl[RB_NSLOT] V22_BSS;
static inline uint32_t rb_sw(uint32_t v) { return ((v >> 8) | (v << 8)) & 0xFFFFu; }
static int32_t rb_sin8(int32_t a)               /* a: 256 a turn; Q7 */
{
    int32_t q = (a >> 6) & 3, i = a & 63;
    int32_t v = (q & 1) ? rb_sin[64 - i] : rb_sin[i];
    return q & 2 ? -v : v;
}
#define rb_cos8(a) rb_sin8((a) + 64)
static inline uint32_t rb_cl(int32_t v, int32_t hi) { return (uint32_t)(v < 0 ? 0 : v > hi ? hi : v); }
/* ------------------------------------------------------------------ stage 1: the plate (core 1, or core 0's fallback) */
static void rb_q_row(rb_slot_t *s, uint16_t *o)    /* one row of the strip's QOI-565 stream (logical 565) */
{
    const uint8_t *p = s->p;
    uint32_t v = s->prev, run = s->run, n = 240u;
    while (n--) {
        uint32_t b0;
        if (run) { run--; *o++ = (uint16_t)v; continue; }
        b0 = *p++;
        if (b0 == 0xFEu) { v = (uint32_t)p[0] << 8 | p[1]; p += 2; }
        else switch (b0 >> 6) {
        case 0: v = s->idx[b0]; break;
        case 1: { int32_t r = (int32_t)(v >> 11), g = (int32_t)(v >> 5) & 63, b = (int32_t)v & 31;
            v = (uint32_t)((r + (int32_t)((b0 >> 4) & 3u) - 2) & 31) << 11 | (uint32_t)((g + (int32_t)((b0 >> 2) & 3u) - 2) & 63) << 5 | (uint32_t)((b + (int32_t)(b0 & 3u) - 2) & 31);
            break; }
        case 2: { uint32_t b1 = *p++; int32_t dg = (int32_t)(b0 & 63u) - 32, h = dg >> 1, r = (int32_t)(v >> 11), g = (int32_t)(v >> 5) & 63, b = (int32_t)v & 31;
            v = (uint32_t)((r + h + (int32_t)(b1 >> 4) - 8) & 31) << 11 | (uint32_t)((g + dg) & 63) << 5 | (uint32_t)((b + h + (int32_t)(b1 & 15u) - 8) & 31);
            break; }
        default: run = b0 & 63u; *o++ = (uint16_t)v; continue;
        }
        s->idx[((v >> 11) * 3u + ((v >> 5) & 63u) * 5u + (v & 31u) * 7u) & 63u] = (uint16_t)v;
        *o++ = (uint16_t)v;
    }
    s->p = p; s->prev = (uint16_t)v; s->run = (uint8_t)run;
}
static void rb_light_row(uint16_t *row, uint32_t y, const rb_fx_t *f)   /* the haze, the beams and the lamps on their own pixels */
{
    const uint8_t *r = &rb_cls[rb_cls_off[y]], *e = &rb_cls[rb_cls_off[y + 1u]];
    uint32_t x = 0, i;
    for (; r < e; r += 2) {
        uint32_t n = r[0], c = r[1];
        if (c >= 1u && c <= 3u)
            for (i = x; i < x + n; i++) {
                uint32_t v = row[i];
                int32_t R = (int32_t)(v >> 11), G = (int32_t)(v >> 5) & 63, B = (int32_t)v & 31, g;
                if (c == 1u) {                  /* purple haze: a wave across the sky on the beat (twice a beat in a drop), the hue swings */
                    g = 256 + (((int32_t)f->ap * rb_cos8((int32_t)f->ph * f->k - (int32_t)((i * 927u + y * 695u) >> 8))) >> 7);
                    R = (((R * g) >> 8) * (int32_t)f->red) >> 8;
                } else if (c == 2u) g = 256 + (((int32_t)f->ac * rb_cos8((int32_t)f->ph - (int32_t)((i * 745u) >> 8))) >> 7), R = (R * g) >> 8;   /* cyan beams */
                else g = f->lamp, R = (R * g) >> 8;   /* the lamps flash on the beat */
                G = (G * g) >> 8; B = (B * g) >> 8;
                row[i] = (uint16_t)(rb_cl(R, 31) << 11 | rb_cl(G, 63) << 5 | rb_cl(B, 31));
            }
        x += n;
    }
}
/* rows of slot k's strip until it is done (1 = stopped early: core 1's time is up) */
static int rb_base_rows(rb_slot_t *s, uint32_t k, int c1, uint32_t t0, uint32_t *lim)
{
    while (s->rows < RB_SH) {
        uint16_t *row = RB_SLOT(k) + (uint32_t)s->rows * 240u;
        uint32_t y = (uint32_t)s->s * RB_SH + s->rows, i;
        if (lim && !*lim) return 1;
        rb_q_row(s, row);
        if (s->fx.on && ((RB_FX_STRIPS >> s->s) & 1u)) rb_light_row(row, y, &s->fx);
        for (i = 0; i < 240u; i++) row[i] = (uint16_t)rb_sw(row[i]);
        s->rows++;
        if (lim) (*lim)--;
#ifndef DINGHY_HOST
        if (c1 && (rb_c0_done || fm1_c1_ticks() - t0 > RB_C1_CAP)) return s->rows < RB_SH;
#else
        (void)c1; (void)t0;
#endif
    }
    RB_BAR;
    s->st = RB_OK;
    return 0;
}
static void rb_base_run(int c1, uint32_t t0, uint32_t *lim)   /* the queued strips in screen order (core 1's slice) */
{
    for (;;) {
        uint32_t k, best = RB_NSLOT;
        for (k = 0; k < RB_NSLOT; k++)
            if (rb_sl[k].st == RB_BASE && !rb_sl[k].own0 && (best == RB_NSLOT || rb_sl[k].s < rb_sl[best].s)) best = k;
        if (best == RB_NSLOT) { rb_c1_want = 0; return; }
        if (rb_base_rows(&rb_sl[best], best, c1, t0, lim)) return;
    }
}
#ifndef DINGHY_HOST
static void rb_c1_job(uint32_t n)               /* core 1 (the audio ISR's job): the drums and pad first, as always, then plate rows */
{
    uint32_t t0 = fm1_c1_ticks();
    if (rb_c1_work) tbd_job(n);
    if (rb_c1_want && !rb_c0_done) rb_base_run(1, t0, 0);
}
#else
static uint32_t rb_c1_rows = 6, rb_c1_did, rb_c0_did;   /* host: core 1's rows a block (RB_C1_ROWS), rows done by each core */
static void rb_c1_job(uint32_t n) { (void)n; }
static void rb_c1_host(void) { uint32_t l = rb_c1_rows, l0 = l; if (rb_c1_want) rb_base_run(1, 0, &l); rb_c1_did += l0 - l; }
#endif
/* ------------------------------------------------------------------ the animation (core 0, main loop) */
/* v2.2.4 pose frames (Hans's approved frames drawn from his picture: tools/robot_pose_import.py, robot_pose_build.py): the arms move as
 * whole poses, never as parts. A pose is a sprite of only the pixels it changes (outside it: his picture); a move is a short crossfade from
 * one whole pose to the next (eased; ~1/6 s, a fill's hops ~1/12 s), started on a 16th, and a pose is held at least two beats (a fill or a
 * drop's fist goes at once). What RADIO turns picks the pose (the knob it moves most against its usual movement: CUTOFF, RESONANCE, ENV MOD,
 * the lower row, both hands for the left-hand knobs; a CUTOFF turn alternates its two grips each two beats), a fill drums the step keys
 * (three key poses on the 8ths), a drop's first bar is a fist pump (right and left in turn), the 303 resting is the idle pose; else his own
 * pose (home). The head bops on the beat as before; the body and the arms keep still (they are his picture's pixels in the plate). */
#define RB_HOME 0xFFu
static struct {
    uint8_t on, pg, sec, cnt_ok, ui;
    uint8_t cur, from, to, want, kn, fist, drop;  /* the pose shown (settled), the move's ends, what the music wants, its knob, the next fist, the drop seen */
    uint16_t cnt, st;
    uint32_t t16, d16, tl, yield, fill_t, since, t0, dur;
    int32_t lvl, fa[RB_NK], sa[RB_NK];
    uint8_t kv[RB_NK];
} rba V22_BSS;
typedef struct {
    int8_t tdx, hdy;
    uint8_t moved, glow, kon, ph;
    uint16_t ja;
    uint8_t pa, pb;                             /* the poses drawn (RB_HOME: his pixels) */
    uint16_t mix;                               /* pb's share, Q8 (0: pa alone) */
    rb_fx_t fx;
    uint8_t kv[RB_NK];
    char t[7][20];
} rb_pose_t;
static rb_pose_t rbp V22_BSS;
#ifdef DINGHY_HOST
static int rb_host_rest = -1;                   /* host: RB_REST=1 holds the robot at rest, no lights (the identity check) */
static int rb_host_pose = -1;                   /* host: RB_POSE=n holds pose n, no lights (the sprite check) */
#endif
static int32_t rb_rnd8(int32_t q8) { return (q8 + 128) >> 8; }
static int32_t rb_kval(uint32_t k, int32_t *lo, int32_t *hi)
{
    const tb_param_t *pp = tbr_pp(rb_knob[k].lane);
    *lo = pp->lo; *hi = pp->hi;
    return param_get(pp->id);
}
static int rb_quick(uint32_t p) { return p == RB_PO_KEYS1 || p == RB_PO_KEYS2 || p == RB_PO_KEYS3 || p == RB_PO_FIST_R || p == RB_PO_FIST_L; }
static void rb_16th(void)                       /* a new 16th: the knobs' activity, the pose the music wants; a move starts here */
{
    static const uint8_t KS[4] = {RB_PO_KEYS1, RB_PO_KEYS2, RB_PO_KEYS1, RB_PO_KEYS3};
    uint32_t k, want = RB_HOME, kn = 0xFF, now = fm1_ms, beats2 = rba.d16 * 8u, drop = tbr.sec == TBR_DROP && tbr.bar == tbr.sbar;
    int32_t best = 307;                         /* 1.2 x its usual movement */
    for (k = 0; k < RB_NK; k++) {
        int32_t lo, hi, v = rb_kval(k, &lo, &hi), d = v - (int32_t)rba.kv[k], ad = (d < 0 ? -d : d) * 256;
        if (rba.cnt_ok) {
            rba.fa[k] += (ad - rba.fa[k]) >> 2;                       /* the last ~4 16ths */
            rba.sa[k] += (ad - rba.sa[k]) >> 7;                       /* the long run (every knob gets its turn) */
        }
        rba.kv[k] = (uint8_t)v;
    }
    for (k = 0; k < RB_NK; k++) {
        int32_t s = rba.sa[k] < 77 ? 77 : rba.sa[k], a = rba.fa[k] * 256 / s;
        if (a >= best) { best = a; want = rb_kpose[k]; kn = k; }
    }
    if (want == RB_PO_CUTOFF && ((rba.st >> 3) & 1u)) want = RB_PO_CUTOFF2;   /* turning CUTOFF: the two grips, two beats each */
    if (tbr.mute303 || (tbl_mute & 8u)) { want = RB_PO_IDLE; kn = 0xFF; }   /* the 303 resting (RADIO's last half bar before a drop, or muted): hands back, at once */
    if (drop && !rba.drop) rba.fist ^= 1u;      /* a new drop: the other fist */
    rba.drop = (uint8_t)drop;
    if (drop && (rba.st & 15u) < 12u) { want = rba.fist ? RB_PO_FIST_L : RB_PO_FIST_R; kn = 0xFF; }   /* the drop's first bar: the fist, down on its last beat */
    if ((int32_t)(rba.fill_t - now) > 0) { want = KS[(rba.st >> 1) & 3u]; kn = 0xFF; }   /* a fill: the hands drum the step keys on the 8ths */
    if (want != rba.want && (now - rba.since >= beats2 || rb_quick(want) || rb_quick(rba.want) || want == RB_PO_IDLE)) { rba.want = (uint8_t)want; rba.kn = (uint8_t)kn; }
    if (rba.to == rba.cur && rba.want != rba.cur) {   /* (a move runs to its end first: the next one starts on a later 16th) */
        rba.from = rba.cur; rba.to = rba.want; rba.t0 = now; rba.since = now;
        rba.dur = rb_quick(rba.to) && rb_quick(rba.from) ? 80u : rb_quick(rba.to) || rb_quick(rba.from) ? 120u : 170u;
    }
}
static void rb_anim(void)
{
    uint32_t now = fm1_ms, bpm = sk_bpm(), run = tbs.running, n;
    int32_t ph16, ph, A, env, amp, sec = tbr.sec, prog, w;
    if (bpm < 40u) bpm = 40u;
    rba.d16 = 15000u / bpm;
    {   /* a fill: the show's roll, or (v2.2.3 HOUSE) the planned fill of this bar from its first 16th (read only: the sound is not touched) */
        uint32_t f = tbd_rf_now(tbd.bar), st = (uint32_t)(uint16_t)(tbd.cnt - 1u) & 15u;
        if (tbr.fill || (run && f && st >= ((TBD_RF[f - 1u][6] >> 8) & 15u))) rba.fill_t = now + rba.d16 * 2u;   /* (the keys an 8th past it) */
    }
    if (run && (uint16_t)tbd.cnt != rba.cnt) {  /* the 16th's start: predicted from the last one, eased toward when it was seen */
        uint32_t pred = rba.t16 + rba.d16;
        int32_t e = (int32_t)(now - pred);
        rba.t16 = (rba.cnt_ok && (uint16_t)(rba.cnt + 1u) == (uint16_t)tbd.cnt && e > -(int32_t)rba.d16 / 2 && e < (int32_t)rba.d16 / 2) ? pred + (uint32_t)(e / 4) : now;
        rba.cnt = (uint16_t)tbd.cnt; rba.st = (uint16_t)(tbd.cnt - 1u);
        rb_16th();
        rba.cnt_ok = 1;
    } else if (!run && rba.to == rba.cur && rba.cur != RB_HOME) {   /* stopped: home */
        rba.want = RB_HOME; rba.from = rba.cur; rba.to = RB_HOME; rba.t0 = now; rba.since = now; rba.dur = 170u;
    }
    w = run ? 256 : 0;                          /* the lights and the bop come in and go out over ~0.6 s */
    n = now - rba.tl > 200u ? 200u : now - rba.tl;
    for (; n >= 4u; n -= 4u, rba.tl += 4u) rba.lvl += rba.lvl < w ? 2 : rba.lvl > w ? -2 : 0;
    if (now - rba.tl > 200u) rba.tl = now;
#ifdef DINGHY_HOST
    if (rb_host_rest > 0 || rb_host_pose >= 0) {
        rba.lvl = 0; rba.cur = rba.from = rba.to = rba.want = (uint8_t)(rb_host_pose >= 0 ? (uint32_t)rb_host_pose : RB_HOME);
    }
#endif
    ph16 = run ? (int32_t)((now - rba.t16) * 256u / rba.d16) : 0;
    if (ph16 > 255) ph16 = 255;
    ph = (((int32_t)(rba.st & 3u) * 256 + ph16) >> 2) & 255;
    /* the bop: the head dips 1-2 px on every beat and comes back within ~half a beat; a sway in drops */
    prog = tbr.slen ? (int32_t)(tbr.bar - tbr.sbar) * 256 / tbr.slen : 0;
    A = sec == TBR_INTRO ? 230 : sec == TBR_BUILD ? 256 + (154 * prog >> 8) : sec == TBR_DROP ? 512 : sec == TBR_BREAK ? 128 : 205;
    A = (A * (192 + (64 * (int32_t)(tbr.energy > 127 ? 127 : tbr.energy)) / 127)) >> 8;
    A = (A * rba.lvl) >> 8;
    env = ph < 141 ? rb_sin8(ph * 128 / 141) : 0;   /* sin(pi min(ph / 0.55, 1)) ^ 2 */
    env = (env * env) >> 6;                     /* Q8 */
    rbp.hdy = (int8_t)rb_rnd8(A * env >> 8);
    rbp.tdx = (int8_t)(sec == TBR_DROP ? rb_rnd8((154 * rb_sin8(((int32_t)(rba.st >> 2) & 1) * 128 + ph / 2) >> 7) * rba.lvl >> 8) : 0);
    /* the lights */
    amp = sec == TBR_DROP ? 141 : sec == TBR_BUILD ? 77 : 46;
    amp = (amp * rba.lvl) >> 8;
    {
        int32_t pulse = 256 - ph, hue = 128 + rb_sin8((int32_t)((rba.st >> 2) & 7u) * 32);
        pulse = (pulse * pulse) >> 8; pulse = (pulse * pulse) >> 8;   /* ~ exp(-5 ph) */
        rbp.fx.on = (uint8_t)(rba.lvl > 0); rbp.fx.k = (uint8_t)(sec == TBR_DROP ? 2 : 1); rbp.fx.ph = (uint8_t)ph;
        rbp.fx.ap = (uint16_t)amp; rbp.fx.ac = (uint16_t)(amp * 205 >> 8);
        rbp.fx.red = (uint16_t)(256 - ((90 * hue >> 8) * rba.lvl >> 8));
        rbp.fx.lamp = (uint16_t)(256 + (((210 + (115 * pulse >> 8)) - 256) * rba.lvl >> 8));
        rbp.glow = (uint8_t)(pulse * rba.lvl >> 8 > 255 ? 255 : pulse * rba.lvl >> 8);
        if (!rbp.fx.on) { rbp.fx.ph = 0; rbp.fx.k = 0; rbp.fx.red = 256; rbp.fx.lamp = 256; }
    }
    rbp.ja = (uint16_t)(((sec == TBR_DROP ? 666 : sec == TBR_BUILD ? 230 : 0) * rba.lvl) >> 8);   /* the crowd's jump: 2.6 px in a drop, 0.9 in a build (Q8) */
    rbp.ph = (uint8_t)ph;
}
static void rb_pose(void)
{
    uint32_t k, now = fm1_ms;
    int32_t lo, hi;
    rbp.moved = 0;
    if (rbp.tdx || rbp.hdy) rbp.moved |= 1u << RB_P_HEAD;
    if (rba.to != rba.cur) {                    /* a move: the crossfade, smoothstep (Q8) */
        uint32_t u = now - rba.t0, e;
        if (u >= rba.dur) { rba.cur = rba.to; rbp.pa = rbp.pb = rba.cur; rbp.mix = 0; }
        else {
            e = u * 256u / rba.dur; e = e * e * (768u - 2u * e) >> 16;
            rbp.pa = rba.from; rbp.pb = rba.to; rbp.mix = (uint16_t)(e ? e : 1u);
        }
    } else { rbp.pa = rbp.pb = rba.cur; rbp.mix = 0; }
    rbp.kon = (uint8_t)(rba.lvl >= 128);
    for (k = 0; k < RB_NK; k++) {
        int32_t v = rb_kval(k, &lo, &hi);
        rbp.kv[k] = (uint8_t)(hi > lo ? rb_cl((v - lo) * 255 / (hi - lo), 255) : 0);
    }
#ifdef DINGHY_HOST
    { static int lg = -1; if (lg < 0) lg = getenv("RB_LOG") != 0;
      if (lg) fprintf(stderr, "robot pose %u %d %d %d %d %d %d %d %d\n", (unsigned)now, rbp.pa == RB_HOME ? -1 : rbp.pa, rbp.pb == RB_HOME ? -1 : rbp.pb, rbp.mix,
                      rba.want == RB_HOME ? -1 : rba.want, rba.kn == 0xFF ? -1 : rba.kn, (int)(rba.d16), (int)rba.st, (int)tbs.running); }   /* (host, RB_LOG=1: for v22/robot.py f) */
#endif
}
/* ------------------------------------------------------------------ the text (the picture's 5x7 at 1.45 x 1.66, bold, area-sampled) */
#define RB_U 10000                              /* positions in 1/10000 px: the font's metrics are exact there */
#define RB_FS 14500
#define RB_FSY 16600
#define RB_FBX 7975
#define RB_FBY 9130
#define RB_GAP 13500
static const int32_t RB_TX[7][3] = {{50000, 39000, 0}, {50000, 214000, 0}, {2365000, 39000, 1}, {27500, 2206000, 0}, {392500, 2206000, 0}, {912500, 2206000, 0}, {2360000, 2206000, 1}};
static int32_t rb_r4(int32_t v) { int32_t q = v / 2500, r = v % 2500; if (r * 2 > 2500 || (r * 2 == 2500 && (q & 1))) q++; return q; }   /* round(4 v), half to even */
static const uint8_t *rb_glyph(uint32_t c) { if (c >= 'a' && c <= 'z') c -= 32u; if (c < 32u || c > 90u) c = 32u; return &rb_font[(c - 32u) * 8u]; }
static int32_t rb_adv(uint32_t c) { const uint8_t *g = rb_glyph(c); return (g[7] ? g[7] : 5) * RB_FS + RB_FBX + RB_GAP; }
static void rb_text(uint16_t *sl, int32_t ya, const char *s, int32_t x, int32_t y, int right, uint32_t col)
{
    int32_t ix, iy, ox, oy, gx, yy;
    uint32_t cr = (col >> 16) & 255u, cg = (col >> 8) & 255u, cb = col & 255u;
    if (right) { const char *q = s; int32_t w = -RB_GAP; while (*q) w += rb_adv((uint8_t)*q++); x -= w; }
    ix = x / RB_U; iy = y / RB_U; ox = x - ix * RB_U; oy = y - iy * RB_U;
    if (iy >= ya + RB_SH || iy + 16 <= ya) return;
    for (gx = ox; *s; gx += rb_adv((uint8_t)*s++)) {
        const uint8_t *g = rb_glyph((uint8_t)*s);
        int32_t w = g[7] ? g[7] : 5, base = rb_r4(gx) & ~3, px0 = ix + base / 4;
        for (yy = ya; yy < ya + RB_SH; yy++) {
            uint32_t cnt[12] = {0}, q, r, c;
            int32_t p;
            if (yy < iy || yy >= iy + 16) continue;
            for (q = 0; q < 4u; q++) {
                int32_t j = (yy - iy) * 4 + (int32_t)q, a, b;
                uint8_t m[48];                  /* the 1/4 px columns this 1/4 px row covers (a union: the bold cells overlap) */
                for (a = 0; a < 48; a++) m[a] = 0;
                for (r = 0; r < 7u; r++)
                    if (g[r] && j >= rb_r4(oy + (int32_t)r * RB_FSY) && j < rb_r4(oy + (int32_t)(r + 1u) * RB_FSY + RB_FBY))
                        for (c = 0; c < (uint32_t)w; c++)
                            if ((g[r] >> (w - 1 - (int32_t)c)) & 1u)
                                for (a = rb_r4(gx + (int32_t)c * RB_FS) - base, b = rb_r4(gx + (int32_t)(c + 1u) * RB_FS + RB_FBX) - base; a < b && a < 48; a++) m[a] = 1;
                for (a = 0; a < 48; a++) cnt[a >> 2] += m[a];
            }
            for (p = 0; p < 12; p++) {
                uint32_t a = cnt[p], v, R, G, B;
                int32_t xx = px0 + p;
                uint16_t *d;
                if (!a || xx < 0 || xx >= 240) continue;
                d = &sl[(yy - ya) * 240 + xx]; v = rb_sw(*d);
                R = (v >> 11) & 31u; G = (v >> 5) & 63u; B = v & 31u;
                R = (R << 3) | (R >> 2); G = (G << 2) | (G >> 4); B = (B << 3) | (B >> 2);
                R = (R * (16u - a) + cr * a) >> 4; G = (G * (16u - a) + cg * a) >> 4; B = (B * (16u - a) + cb * a) >> 4;
                *d = (uint16_t)rb_sw((R >> 3) << 11 | (G >> 2) << 5 | (B >> 3));
            }
        }
    }
}
static void rb_texts(void)                      /* our text, in the picture's places */
{
    char *t;
    uint32_t i;
    for (i = 0; i < 7u; i++) rbp.t[i][0] = 0;
    s_cpy(rbp.t[0], BOARD_SMK37 ? "SMK-37" : "FM-1");
    s_cpy(rbp.t[1], sk_ext() ? "SYNC: EXT" : "SYNC: INT");
    {
        uint32_t b10 = sk_ext() ? tbc_bpm_x10() : (uint32_t)tb_bpm * 10u;
        t = rbp.t[2]; s_cpy(t, "BPM: "); u2s(t + s_len(t), (int)(b10 / 10u)); s_cat(t, "."); u2s(t + s_len(t), (int)(b10 % 10u));
    }
    if (ui_msg) { for (i = 0; i < 19u && ui_msg[i]; i++) rbp.t[3][i] = ui_msg[i]; rbp.t[3][i] = 0; return; }   /* (messages: the footer) */
    t = rbp.t[3];
    if (tbr.glock) { s_cpy(t, "GEN: "); s_cat(t, TBR_GNAME[tbr.glock - 1u]); }   /* v2.2.6: yellow when locked; AUTO keeps PTN: so it does not overlap P15 */
    else s_cpy(t, "PTN:");
    t = rbp.t[4]; s_cpy(t, "P"); u2s(t + 1, (int)tbs.cur_pat + 1);
    t = rbp.t[5]; s_cpy(t, "TRK: "); if (tbr.track < 10u) s_cat(t, "0"); u2s(t + s_len(t), (int)tbr.track);
    t = rbp.t[6]; s_cpy(t, "FILT: "); u2s(t + s_len(t), (int)kn[TBK_CUTOFF]);
#ifdef DINGHY_HOST
    if (rb_host_rest > 0) fprintf(stderr, "robot text %u|%s|%s|%s|%s|%s|%s|%s\n", (unsigned)fm1_ms, rbp.t[0], rbp.t[1], rbp.t[2], rbp.t[3], rbp.t[4], rbp.t[5], rbp.t[6]);
#endif
}
/* ------------------------------------------------------------------ stage 2: compose a strip (core 0) */
static void rb_paste(uint16_t *sl, int32_t ya, uint32_t k, int32_t dx, int32_t dy)   /* a part moved by whole pixels */
{
    const rb_part_t *P = &rb_part[k];
    int32_t y, y0 = P->y + dy, y1 = y0 + P->h;
    if (y0 < ya) y0 = ya;
    if (y1 > ya + RB_SH) y1 = ya + RB_SH;
    for (y = y0; y < y1; y++) {
        uint32_t r = P->r0 + (uint32_t)(y - dy - P->y), n;
        const uint8_t *sp = &rb_span[rb_prow[r]];
        const uint16_t *px = &rb_pix[rb_ppx[r]];
        uint16_t *d = sl + (y - ya) * 240;
        int32_t x = P->x + dx;
        for (n = *sp++; n; n--, sp += 2) {
            int32_t l = sp[1], i;
            x += sp[0];
            for (i = 0; i < l; i++) if ((uint32_t)(x + i) < 240u) d[x + i] = px[i];
            px += l; x += l;
        }
    }
}
/* the pose sprites (tools/gen_robot.py 8): one row of sprite S into o[0 .. w - 1] (0: his picture), the next row's ops returned */
static const uint8_t *rb_spr_row(const uint8_t *d, uint32_t w, uint8_t *o)
{
    uint32_t x = 0;
    while (x < w) {
        uint32_t b0 = *d++, n;
        if (b0 < 0x40u) { n = b0 + 1u; while (n-- && x < w) o[x++] = 0; }
        else if (b0 < 0x80u) { n = (b0 & 63u) + 1u; while (n-- && x < w) o[x++] = *d++; }
        else { uint8_t c = *d++; n = (b0 & 127u) + 1u; while (n-- && x < w) o[x++] = c; }
    }
    return d;
}
static const uint8_t *rb_spr_at(const rb_spr_t *S, int32_t y, uint8_t *o)   /* row y's ops (y inside S), decoding from its strip's first row */
{
    int32_t s0 = S->y / (int32_t)RB_SH, s = y / (int32_t)RB_SH, r = s == s0 ? S->y : s * (int32_t)RB_SH;
    const uint8_t *d = &rb_spd[rb_sso[S->s0 + (uint32_t)(s - s0)]];
    for (; r < y; r++) d = rb_spr_row(d, S->w, o);
    return d;
}
static uint8_t rb_ia[240], rb_ib[240];
static uint32_t rb_blend(uint32_t a, uint32_t b, uint32_t m)   /* two swapped 565 pixels, b's share m (Q8) */
{
    uint32_t va = rb_sw(a), vb = rb_sw(b), n = 256u - m;
    uint32_t r = (((va >> 11) & 31u) * n + ((vb >> 11) & 31u) * m + 128u) >> 8, g = (((va >> 5) & 63u) * n + ((vb >> 5) & 63u) * m + 128u) >> 8, bl = ((va & 31u) * n + (vb & 31u) * m + 128u) >> 8;
    return rb_sw(r << 11 | g << 5 | bl);
}
/* the arms: pose pa, or the crossfade pa -> pb (both whole poses; outside a sprite the pose is his picture, i.e. what is under it) */
static void rb_arms(uint16_t *sl, int32_t ya)
{
    const rb_spr_t *S[2] = {0, 0};
    const uint8_t *d[2] = {0, 0};
    uint8_t *o[2] = {rb_ia, rb_ib};
    uint32_t m = rbp.mix, j;
    int32_t y, y0 = ya + RB_SH, y1 = ya, x0 = 240, x1 = 0;
    if (rbp.pa != RB_HOME) S[0] = &rb_spr[rbp.pa];
    if (m && rbp.pb != RB_HOME) S[1] = &rb_spr[rbp.pb];
    for (j = 0; j < 2u; j++) {
        int32_t a, b;
        if (!S[j]) continue;
        a = S[j]->y > ya ? S[j]->y : ya; b = S[j]->y + S[j]->h < ya + RB_SH ? S[j]->y + S[j]->h : ya + RB_SH;
        if (a >= b) { S[j] = 0; continue; }
        if (a < y0) y0 = a;
        if (b > y1) y1 = b;
        if (S[j]->x < x0) x0 = S[j]->x;
        if (S[j]->x + S[j]->w > x1) x1 = S[j]->x + S[j]->w;
        d[j] = rb_spr_at(S[j], a, o[j]);
    }
    if (!S[0] && !S[1]) return;
    for (y = y0; y < y1; y++) {
        uint16_t *row = sl + (y - ya) * 240;
        int32_t x, in[2];
        for (j = 0; j < 2u; j++) {
            in[j] = S[j] && y >= S[j]->y && y < S[j]->y + S[j]->h;
            if (in[j]) d[j] = rb_spr_row(d[j], S[j]->w, o[j]);
        }
        for (x = x0; x < x1; x++) {
            uint32_t u = row[x], ca = u, cb = u, i;
            if (in[0] && x >= S[0]->x && x < S[0]->x + S[0]->w && (i = rb_ia[x - S[0]->x]) != 0u) ca = rb_pal[i - 1u];
            if (!m) { row[x] = (uint16_t)ca; continue; }
            if (in[1] && x >= S[1]->x && x < S[1]->x + S[1]->w && (i = rb_ib[x - S[1]->x]) != 0u) cb = rb_pal[i - 1u];
            row[x] = (uint16_t)(ca == cb ? ca : rb_blend(ca, cb, m));
        }
    }
}
static uint32_t rb_cls_at(uint32_t x, uint32_t y)
{
    const uint8_t *r = &rb_cls[rb_cls_off[y]];
    uint32_t a = 0;
    for (;; r += 2) { if (x < a + r[0]) return r[1]; a += r[0]; }
}
static void rb_crowd(uint16_t *sl, int32_t ya, const uint16_t *nx)   /* the crowd jumps (its pixels move up by d, the column's own) */
{
    uint32_t x;
    int32_t y;
    for (x = 150; x < 240u; x++) {
        int32_t y1 = rb_crowd_y1[x - 150u], d, a = (int32_t)rbp.ph + (int32_t)((x * 256u) / 37u);
        d = ((int32_t)rbp.ja * rb_jump[(a & 255) >> 2] + 32768) >> 16;   /* round(ja x sin^1.5) */
        if (d <= 0 || ya > y1) continue;
        for (y = ya; y < ya + RB_SH && y <= y1; y++) {
            int32_t ys = y + d > y1 ? y1 : y + d;
            if (rb_cls_at(x, (uint32_t)y) != 4u || rb_cls_at(x, (uint32_t)ys) != 4u) continue;
            if (ys < ya + RB_SH) sl[(y - ya) * 240 + (int32_t)x] = sl[(ys - ya) * 240 + (int32_t)x];
            else if (nx) sl[(y - ya) * 240 + (int32_t)x] = nx[(ys - ya - RB_SH) * 240 + (int32_t)x];
        }
    }
}
static void rb_px8(uint16_t *d, int32_t mr, int32_t mg, int32_t mb, int32_t add_r, int32_t add_g, int32_t add_b)   /* x m/256 + add, in 8 bit */
{
    uint32_t v = rb_sw(*d), R = (v >> 11) & 31u, G = (v >> 5) & 63u, B = v & 31u;
    int32_t r8 = (int32_t)((R << 3) | (R >> 2)), g8 = (int32_t)((G << 2) | (G >> 4)), b8 = (int32_t)((B << 3) | (B >> 2));
    r8 = (r8 * mr >> 8) + add_r; g8 = (g8 * mg >> 8) + add_g; b8 = (b8 * mb >> 8) + add_b;
    *d = (uint16_t)rb_sw(rb_cl(r8, 255) >> 3 << 11 | rb_cl(g8, 255) >> 2 << 5 | rb_cl(b8, 255) >> 3);
}
static void rb_compose(uint16_t *sl, uint32_t s, const uint16_t *nx)
{
    int32_t ya = (int32_t)(s * RB_SH), y;
    uint32_t i;
    if (rbp.ja && ((RB_CROWD_STRIPS >> s) & 1u)) rb_crowd(sl, ya, nx);
    for (y = ya; y < ya + RB_SH; y++)           /* his pixels round the parts at rest (the plate's inpaint round the moved ones) */
        for (i = rb_ring_row[y]; i < rb_ring_row[y + 1]; i++)
            if (!(rb_ring_adj[i] & rbp.moved)) sl[(y - ya) * 240 + rb_ring_x[i]] = rb_ring_c[i];
    if (rbp.kon && ya < 190 && ya + RB_SH > 135)   /* the knob caps: an indicator at the knob's live value (-135..+135 deg) */
        for (i = 0; i < RB_NK; i++) {
            const rb_knob_t *kb = &rb_knob[i];
            int32_t a = -96 + (int32_t)rbp.kv[i] * 192 / 255 - 64, t, ca = rb_cos8(a), sa = rb_sin8(a);
            for (t = 0; t < 4; t++) {           /* r x (0.25 .. 0.95) along it; the cap is seen from above: y x 0.6 */
                int32_t f = 64 + t * 60, py, px = kb->x2 * 128 + (ca * kb->r4 * f >> 9);   /* Q8 */
                py = (kb->y2 * 128 - kb->r4 * 22 + ((sa * kb->r4 * f >> 9) * 154 >> 8));   /* ty = y - 0.35 r */
                px = rb_rnd8(px); py = rb_rnd8(py);
                if (py >= ya && py < ya + RB_SH && (uint32_t)px < 240u) sl[(py - ya) * 240 + px] = (uint16_t)rb_sw(0xEF9Fu);   /* (236, 240, 250) */
            }
        }
    rb_arms(sl, ya);
    rb_paste(sl, ya, RB_P_HEAD, rbp.tdx, rbp.hdy);
    if (rbp.glow && ya <= RB_EYE_Y1 + 3 && ya + RB_SH > RB_EYE_Y0 - 3)   /* the eyes glow on the beat (with the head) */
        for (i = 0; i < RB_NEYE; i++) {
            int32_t x = rb_eye[i * 4u] + rbp.tdx, yy = rb_eye[i * 4u + 1u] + rbp.hdy, a = rb_eye[i * 4u + 2u] * rbp.glow, m = rb_eye[i * 4u + 3u] ? 256 + (90 * rbp.glow >> 8) : 256;
            if (yy >= ya && yy < ya + RB_SH && (uint32_t)x < 240u) rb_px8(&sl[(yy - ya) * 240 + x], m, m, m, a * 90 >> 14, a * 200 >> 14, a * 255 >> 14);
        }
    if (ya < 40 || ya + RB_SH > 216)
        for (i = 0; i < 7u; i++) if (rbp.t[i][0]) rb_text(sl, ya, rbp.t[i], RB_TX[i][0], RB_TX[i][1], RB_TX[i][2], (i == 4u || (i == 3u && tbr.glock)) ? 0xF0F09Cu : 0xC3E8FCu);
}
/* ------------------------------------------------------------------ the frame: which strips, the slots, the SPI */
static struct {
    uint8_t q[RB_NS], qk[RB_NS], nq, ci, qb, dma, gen;
    uint16_t full;
    uint32_t sig[RB_NS], qs[RB_NS], rh[240], fr_t, frames, sent, rows;
} rb V22_BSS;
static uint32_t rb_mix(uint32_t h, uint32_t v) { h = (h ^ (v & 0xFFFFu)) * 16777619u; return (h ^ (v >> 16)) * 16777619u; }
static uint32_t rb_sig(uint32_t s)              /* everything strip s shows that can change */
{
    int32_t ya = (int32_t)(s * RB_SH), yb = ya + RB_SH;
    uint32_t h = rb_mix(2166136261u, rb.gen), k;
    const char *t;
    if ((RB_FX_STRIPS >> s) & 1u) h = rb_mix(rb_mix(rb_mix(h, rbp.fx.on | rbp.fx.k << 8 | (uint32_t)rbp.fx.ph << 16), rbp.fx.ap | (uint32_t)rbp.fx.ac << 16), rbp.fx.red | (uint32_t)rbp.fx.lamp << 16);
    if ((RB_CROWD_STRIPS >> s) & 1u) h = rb_mix(h, rbp.ja | (uint32_t)rbp.ph << 8);
    for (k = 0; k < RB_NP; k++)
        if (rb_part[k].y - 4 < yb && rb_part[k].y + rb_part[k].h + 4 > ya) { h = rb_mix(h, (uint32_t)(uint8_t)rbp.tdx | (uint32_t)(uint8_t)rbp.hdy << 8 | (uint32_t)rbp.moved << 16 | (uint32_t)rbp.glow << 24); break; }
    for (k = 0; k < 2u; k++) {                  /* the poses on it */
        uint32_t p = k ? rbp.pb : rbp.pa;
        if (p != RB_HOME && rb_spr[p].y < yb && rb_spr[p].y + rb_spr[p].h > ya) { h = rb_mix(h, rbp.pa | (uint32_t)rbp.pb << 8 | (uint32_t)rbp.mix << 16); break; }
    }
    if (ya < 190 && yb > 125) { h = rb_mix(h, rbp.kon); for (k = 0; k < RB_NK; k++) h = rb_mix(h, rbp.kv[k]); }
    if (ya < 40 || yb > 216) for (k = 0; k < 7u; k++) for (t = rbp.t[k]; ; t++) { h = rb_mix(h, (uint8_t)*t); if (!*t) break; }
    return h;
}
static void rb_new_frame(void)
{
    uint32_t s;
    rb_anim(); rb_pose(); rb_texts();
    rb.nq = rb.ci = rb.qb = 0;
    for (s = 0; s < RB_NS; s++) {
        uint32_t g = rb_sig(s);
        if (g != rb.sig[s] || ((rb.full >> s) & 1u)) { rb.q[rb.nq] = (uint8_t)s; rb.qs[rb.nq] = g; rb.nq++; }
    }
    rb.fr_t = fm1_ms; rb.frames++;
}
static void rb_feed(void)                       /* free slots to the next strips (two ahead of the one composed) */
{
    while (rb.qb < rb.nq && rb.qb < rb.ci + 3u) {
        uint32_t k, i;
        rb_slot_t *S;
        for (k = 0; k < RB_NSLOT && rb_sl[k].st != RB_FREE; k++) {}
        if (k == RB_NSLOT) return;
        S = &rb_sl[k];
        S->s = (int8_t)rb.q[rb.qb]; S->p = &rb_plate[rb_plate_off[rb.q[rb.qb]]];
        for (i = 0; i < 64u; i++) S->idx[i] = 0;
        S->prev = 0; S->run = 0; S->rows = 0; S->own0 = 0; S->fx = rbp.fx;
        RB_BAR;
        S->st = RB_BASE;                        /* (last: core 1 sees a whole job or none) */
        rb.qk[rb.qb++] = (uint8_t)k;
        rb_c1_want = 1;
    }
}
static void rb_finish(uint32_t k)               /* core 0: the rows core 1 has not done */
{
    rb_slot_t *S = &rb_sl[k];
    if (S->st != RB_BASE) return;
    S->own0 = 1;
    RB_BAR;
#ifdef DINGHY_HOST
    rb_c0_did += RB_SH - S->rows;
#endif
    rb_base_rows(S, k, 0, 0, 0);
}
static uint32_t rb_strip(void)                  /* compose the next strip and send the rows that changed: 1 = sent */
{
    uint32_t i = rb.ci, s = rb.q[i], k = rb.qk[i], r, y0 = RB_SH, y1 = 0;
    uint16_t *sl = RB_SLOT(k);
    const uint16_t *nx = 0;
    rb_finish(k);
    if (rbp.ja && ((RB_CROWD_STRIPS >> s) & 1u) && i + 1u < rb.qb && rb.q[i + 1u] == s + 1u) { rb_finish(rb.qk[i + 1u]); nx = RB_SLOT(rb.qk[i + 1u]); }
    rb_compose(sl, s, nx);
    for (r = 0; r < RB_SH; r++) {
        uint32_t h = 2166136261u, x;
        const uint16_t *p = sl + r * 240u;
        for (x = 0; x < 240u; x++) h = (h ^ p[x]) * 16777619u;
        if (h != rb.rh[s * RB_SH + r] || ((rb.full >> s) & 1u)) { rb.rh[s * RB_SH + r] = h; if (r < y0) y0 = r; y1 = r; }
    }
    rb.sig[s] = rb.qs[i]; rb.full &= (uint16_t)~(1u << s); rb.ci++;
    if (y0 > y1) { rb_sl[k].st = RB_FREE; return 0; }
#ifdef RB_HOST_SPI_WAIT
    RB_HOST_SPI_WAIT();                         /* host: the bus model (the device waits in lcd_blit's lcd_sync) */
#endif
    lcd_blit(0, s * RB_SH + y0, 240, y1 - y0 + 1u, sl + y0 * 240u);   /* (waits for the last strip's transfer, then starts this one) */
    if (rb.dma < RB_NSLOT) rb_sl[rb.dma].st = RB_FREE;
    rb_sl[k].st = RB_DMA; rb.dma = (uint8_t)k;
    rb.sent++; rb.rows += y1 - y0 + 1u;
    return 1;
}
#ifdef DINGHY_HOST
static void rb_host_report(void)
{
    fprintf(stderr, "robot: %u frames, %u strips sent (%u rows), plate rows by core 1 %u, by core 0 %u\n", (unsigned)rb.frames, (unsigned)rb.sent, (unsigned)rb.rows, (unsigned)rb_c1_did, (unsigned)rb_c0_did);
}
#endif
static void rb_enter(void)
{
    uint32_t k;
#ifdef DINGHY_HOST
    if (rb_host_rest < 0) {
        rb_host_rest = getenv("RB_REST") != 0;
        rb_host_pose = getenv("RB_POSE") ? atoi(getenv("RB_POSE")) : -1;
        if (getenv("RB_C1_ROWS")) rb_c1_rows = (uint32_t)atoi(getenv("RB_C1_ROWS"));
        atexit(rb_host_report);
    }
#endif
    lcd_sync();                                 /* (LARGE's last strip may still be reading the canvas) */
    for (k = 0; k < RB_NSLOT; k++) { rb_sl[k].st = RB_FREE; rb_sl[k].own0 = 0; }
    rb.dma = 0xFF; rb.nq = rb.ci = rb.qb = 0; rb.full = 0x7FFF; rb.gen++;
    rba.cur = rba.from = rba.to = rba.want = RB_HOME; rba.kn = 0xFF; rba.since = rba.t0 = fm1_ms; rba.dur = 1; rba.drop = 0;   /* his own pose */
    rba.lvl = 0; rba.tl = fm1_ms; rba.cnt_ok = 0; rba.fill_t = fm1_ms;
    rba.on = 1;
}
static void rb_leave(void)
{
    uint32_t k;
    rb_c1_want = 0;                             /* (core 1 is idle whenever the main loop runs: nothing of it is in flight) */
    for (k = 0; k < RB_NSLOT; k++) rb_sl[k].st = RB_FREE;
    lcd_sync();
    lg_valid = 0;                               /* LARGE repaints all of it */
    rba.on = 0;
}
static int rb_draw(void)
{
    uint32_t b = 0, c = 0;
    if (ui_page != rba.pg || ui_sec != rba.sec) { rba.pg = ui_page; rba.sec = ui_sec; rba.yield = fm1_ms + 4000u; }   /* the user's page: LARGE for 4 s */
    if (!tbrv.on || tbr_mix || (int32_t)(rba.yield - fm1_ms) > 0) { if (rba.on) rb_leave(); return 0; }   /* (v2.2.8: RADIO MIX is a LARGE page) */
    if (!rba.on) rb_enter();
    while (b < RB_MAXB && c < RB_MAXC) {
        if (rb.ci >= rb.nq) {
            if (rb.frames && fm1_ms - rb.fr_t < RB_FRAME_MS) break;
            rb_new_frame();
            if (!rb.nq) break;
        }
        rb_feed();
        b += rb_strip(); c++;
    }
    return 1;
}
