/* SPDX-License-Identifier: GPL-3.0-only */
/* TB-303 v1.4: the drum lane. 8 lanes (KICK SNARE CLAP C-HAT O-HAT RIDE TOM PERC), one IMA ADPCM voice each, played
 * from the 303's own step events (tb303_seq.c TB_SEQ_STEP_HOOK: sample-exact, the same clock as the 303, internal or
 * MIDI clock), rendered on core 1 while core 0 renders the 303 (fm1_cpu1_run / fm1_cpu1_wait; one-core fallback).
 * Ground-up code. The controls follow P-Vox's drum track (pvox-manuals-v1.1 work tree, poli_xtra.c, GPL-3.0, same
 * author's project): DRUMS, DRUM DRIFT, GROOVE, GENERATE, DRUM FX, PERFORM, DRUM STEP, plus DRUM LANE; the genres are
 * only ACID / HOUSE / TECHNO / TRANCE (Hans, t26u), their patterns and probability tables from the cited sources
 * (tb303_drum_pat.h, tb303-research/drum-genre-research.md). The sounds: tb303_drum_samples.h (tools/import_drums.py;
 * this build: Hans's 808 / 909 samples, tools/drum_kit_map.txt; Hans Volt's own recordings).
 *
 * Ownership: tbd_set (the knobs) and the user patterns are the main loop's; the ISR reads them. tbd (the playing copy,
 * the hit queue, the counters) is the audio interrupt's; the voices are core 1's during its job, else core 0's.
 * A pattern: per lane 16 x 2 bits, 0 off, 1 ghost, 2 hit, 3 accent (step s in bits 2s, 2s + 1). */
#ifndef TB303_DRUMS_C
#define TB303_DRUMS_C
#include <stdint.h>
#include "tb303_drum_pat.h"
#include "tb303_drum_samples.h"

enum { TBD_KICK, TBD_SNARE, TBD_CLAP, TBD_CH, TBD_OH, TBD_RIDE, TBD_TOM, TBD_PERC, TBD_NL };
#define TBD_NPAT (1u + TBD_NGENRE * TBD_NFAC)  /* PATTERN 0 = USER (the 303 pattern's own), 1..48 the genre packs */
typedef struct { uint32_t v[TBD_NL]; } tbd_pat_t;
typedef struct { uint32_t c[TBD_NL]; } tbd_ch_t;   /* chance per step: 0 = 100 %, 1 = 75, 2 = 50, 3 = 25 (P-Vox's) */
typedef struct { uint8_t level, smp, decay; int8_t tune; } tbd_lane_t;
typedef struct {
    uint8_t on, pat, level, decay; int8_t tune;  /* DRUMS: on (SEL), PATTERN, LEVEL (bus), DECAY (64 = as set), TUNE */
    uint8_t drift, change, every, mutate, pool;  /* DRUM DRIFT: on (SEL), CHANGE OFF NEXT RANDOM GEN, EVERY PAT 4..64,
                                                    MUTATE OFF SHIFT MORPH, POOL 1-2..1-12 / ALL */
    uint8_t swing, busy, fill;                   /* GROOVE: SWING 50..75, HAT BUSY OFF HALF ASIS 8THS 16THS, FILL */
    uint8_t style, dens, surprise, lock;         /* GENERATE: STYLE AUTO ACID HOUSE TECHNO TRANCE, DENSITY, SURPRISE, LOCK */
    uint8_t drive, duck, gate;                   /* DRUM FX: DRIVE, DUCK (the 303 under the kick), GATE OFF 1/16 1/8 */
    uint8_t perf, onplay, pad;                   /* PERFORM keys armed; ONPLAY (not saved, as P-Vox) */
    tbd_lane_t lane[TBD_NL];                     /* DRUM LANE */
    uint8_t lst[TBD_NL];                         /* PERFORM: 0 PLAY, 1 MUTE, 2 SOLO */
} tbd_set_t;
enum { TBD_FILL_OFF, TBD_FILL_ROLL, TBD_FILL_TOMS, TBD_FILL_AUTO };
static tbd_set_t tbd_set;
static tbd_pat_t tbd_user[16];                   /* one per 303 pattern (TB_NPAT) */
static tbd_ch_t tbd_uch[16];
static uint8_t tbd_ustyle[16];                   /* the genre a USER pattern came from (0..3) */

/* ---- 2-bit cells */
static inline uint32_t tbd_cell(uint32_t w, uint32_t s) { return (w >> (2u * s)) & 3u; }
static inline uint32_t tbd_put(uint32_t w, uint32_t s, uint32_t v) { return (w & ~(3u << (2u * s))) | (v & 3u) << (2u * s); }

/* ---- the audio interrupt's state */
#define TBD_HQ 48u
typedef struct { int32_t off; uint8_t lane, vel; int8_t semi; uint8_t pad; } tbd_hit_t;
static struct {
    tbd_pat_t wp; tbd_ch_t wch;                  /* the playing copy (the Drift, fills and HAT BUSY act on it) */
    uint16_t wsrc; uint8_t wgen, wgenre;         /* loaded from (pattern 1..48, or 100 + the 303 pattern); ONPLAY / GEN */
    volatile uint8_t reload;                     /* main loop: load the programmed pattern from the next beat */
    uint32_t cnt, bar, rng;                      /* the 303 steps since PLAY; the bar; the drums' own random numbers */
    uint8_t pos, last303, brk, brk_req, fill_on, fill_kind, crash_next, chg_cnt, smute;
    volatile uint8_t fill_hold;                  /* main loop: FILL held (REC on DRUMS / PERFORM, the FILL key) */
    tbd_hit_t hq[TBD_HQ]; uint32_t nh;           /* pending hits (off: samples from this half's start), sorted */
    int32_t st_off[8]; uint8_t st_par[8], nst;   /* the steps that start in this half (the GATE) */
    uint32_t steps, hits, changes, mutations, fills, surprises, gens, drops;
} tbd;
#define TBD_AQ 8u                                /* main loop -> ISR: auditions / live hits */
static volatile uint32_t tbd_aw, tbd_ar;
static uint8_t tbd_aq[TBD_AQ][2];
static void tbd_audition(uint32_t lane, uint32_t vel)
{
    if (tbd_aw - tbd_ar >= TBD_AQ) return;
    tbd_aq[tbd_aw % TBD_AQ][0] = (uint8_t)lane; tbd_aq[tbd_aw % TBD_AQ][1] = (uint8_t)vel;
    RING_PUBLISH();
    tbd_aw = tbd_aw + 1u;
}
__attribute__((noinline)) static uint32_t tbd_rnd(void) { tbd.rng = tbd.rng * 1664525u + 1013904223u; return tbd.rng >> 8; }   /* 24 bits */
__attribute__((noinline, minsize)) static uint32_t tbd_rndn(uint32_t n) { return n ? tbd_rnd() % n : 0u; }

/* ---- patterns */
__attribute__((noinline)) static int tbd_genre_of(uint32_t pat) { return pat ? (int)((pat - 1u) / TBD_NFAC) : -1; }
__attribute__((noinline)) static uint32_t tbd_src_want(void) { return tbd_set.pat ? tbd_set.pat : 100u + (tbs.cur_pat & 15u); }
__attribute__((minsize)) static void tbd_fac_get(uint32_t pat, tbd_pat_t *p)
{
    uint32_t l;
    for (l = 0; l < TBD_NL; l++) p->v[l] = TBD_FAC[pat - 1u].v[l];
}
__attribute__((minsize)) static void tbd_load_wp(void)
{
    uint32_t s = tbd_src_want();
    if (s >= 100u) { tbd.wp = tbd_user[s - 100u]; tbd.wch = tbd_uch[s - 100u]; tbd.wgenre = tbd_ustyle[s - 100u] & 3u; }
    else { tbd_fac_get(s, &tbd.wp); memset(&tbd.wch, 0, sizeof tbd.wch); tbd.wgenre = (uint8_t)tbd_genre_of(s); }
    tbd.wsrc = (uint16_t)s; tbd.wgen = 0; tbd.reload = 0;
}
/* the generator (GENERATE, Drift GEN, ONPLAY): per lane and step the genre's hit share from its sources (TBD_PROB)
 * scaled by DENSITY (SPARSE x0.5 .. FULL x1.5; the steps every source hits stay), then accent / ghost by their shares;
 * the open hat clears the closed hat on its step; trance gets no ghost snares (drum-genre-research.md section 4) */
__attribute__((minsize)) static void tbd_generate(tbd_pat_t *d, int g)
{
    static const uint16_t SC[5] = {128, 192, 256, 320, 384};
    uint32_t l, s, sc = SC[tbd_set.dens % 5u];
    for (l = 0; l < TBD_NL; l++) {
        uint32_t w = 0;
        for (s = 0; s < 16u; s++) {
            uint32_t p0 = TBD_PROB[g][l][s], p = p0 == 255u ? 256u : p0 * sc >> 8, v;
            if (!p0 || (tbd_rnd() & 255u) >= p) continue;
            v = tbd_rndn(p0);
            v = v < TBD_PACC[g][l][s] ? 3u : v < (uint32_t)TBD_PACC[g][l][s] + TBD_PGHOST[g][l][s] ? 1u : 2u;
            if (v == 1u && g == 3 && l == TBD_SNARE) v = 2u;
            w = tbd_put(w, s, v);
        }
        d->v[l] = w;
    }
    for (s = 0; s < 16u; s++) if (tbd_cell(d->v[TBD_OH], s)) d->v[TBD_CH] = tbd_put(d->v[TBD_CH], s, 0);
}
__attribute__((noinline)) static int tbd_style(void)
{
    int s = tbd_set.style;                       /* 0 AUTO: the playing pattern's genre */
    return s ? s - 1 : tbd.wgenre & 3;
}
/* the Drift's pool: POOL 0..10 = the first 2..12 of the playing genre's pack, 11 = ALL 48 */
static void tbd_change(void)
{
    uint32_t lo, hi, c = tbd_set.pat, n;
    int g = c ? tbd_genre_of(c) : tbd_style();
    if (tbd_set.pool >= 11u) { lo = 1; hi = TBD_NPAT - 1u; }
    else { lo = 1u + (uint32_t)g * TBD_NFAC; hi = lo + 1u + tbd_set.pool; }
    if (tbd_set.change == 1u) n = (c >= lo && c < hi) ? c + 1u : lo;                  /* NEXT */
    else { n = lo + tbd_rndn(hi - lo); if (n >= c && c >= lo && c <= hi) n++; if (n > hi) n = lo; }   /* RANDOM: not the same */
    tbd_set.pat = (uint8_t)n;
    tbd.changes++;
}
/* MUTATE (P-Vox's rules on these 8 lanes): SHIFT moves a hit one step (closed hat, snare/ghost, open hat to another
 * off-beat, tom / perc); MORPH may also add or take one. Kick and clap never; the backbeat snares (steps 5, 9, 13)
 * never move */
#define TBD_PROT 0x1110u
static int tbd_mv(uint32_t l, int st, int to)
{
    uint32_t w = tbd.wp.v[l], v;
    if (st < 0 || to < 0 || to > 15 || tbd_cell(w, (uint32_t)to)) return 0;
    v = tbd_cell(w, (uint32_t)st);
    tbd.wp.v[l] = tbd_put(tbd_put(w, (uint32_t)st, 0), (uint32_t)to, v);
    return 1;
}
__attribute__((noinline)) static uint32_t tbd_mask(uint32_t w) { uint32_t m = 0, s; for (s = 0; s < 16u; s++) if (tbd_cell(w, s)) m |= 1u << s; return m; }
__attribute__((minsize)) static int tbd_pick(uint32_t m)
{
    uint32_t n = 0, s, k;
    for (s = 0; s < 16u; s++) n += (m >> s) & 1u;
    if (!n) return -1;
    k = tbd_rndn(n);
    for (s = 0; s < 16u; s++) if ((m >> s) & 1u) { if (!k) return (int)s; k--; }
    return -1;
}
static int tbd_mut_once(int morph)
{
    static const uint8_t PICK[10] = {TBD_CH, TBD_CH, TBD_CH, TBD_CH, TBD_SNARE, TBD_SNARE, TBD_SNARE, TBD_OH, TBD_TOM, TBD_PERC};
    uint32_t l = PICK[tbd_rndn(10)], op = morph ? tbd_rndn(3) : 0u, m = tbd_mask(tbd.wp.v[l]);
    int st, d = (tbd_rnd() & 1u) ? 1 : -1;
    if (op == 1u) {                              /* add: a ghost snare, else a hit */
        uint32_t free = 0xFFFFu & ~m & ~(l == TBD_SNARE ? TBD_PROT | tbd_mask(tbd.wp.v[TBD_CLAP]) : 0u);
        if (l == TBD_CH) free &= ~tbd_mask(tbd.wp.v[TBD_OH]);
        if (l == TBD_OH) free &= 0x4444u;
        st = tbd_pick(free);
        if (st < 0) return 0;
        tbd.wp.v[l] = tbd_put(tbd.wp.v[l], (uint32_t)st, l == TBD_SNARE && tbd.wgenre != 3u ? 1u : 2u);
        if (l == TBD_OH) tbd.wp.v[TBD_CH] = tbd_put(tbd.wp.v[TBD_CH], (uint32_t)st, 0);
        return 1;
    }
    st = tbd_pick(m & (l == TBD_SNARE ? ~TBD_PROT : 0xFFFFu));
    if (st < 0) return 0;
    if (op == 2u) { tbd.wp.v[l] = tbd_put(tbd.wp.v[l], (uint32_t)st, 0); return 1; }
    if (l == TBD_OH) {                           /* an open hat moves to another off-beat 8th */
        int to = tbd_pick(0x4444u & ~m);
        if (to < 0) return 0;
        tbd.wp.v[TBD_CH] = tbd_put(tbd.wp.v[TBD_CH], (uint32_t)to, 0);
        return tbd_mv(l, st, to);
    }
    if (l == TBD_CH && ((tbd_mask(tbd.wp.v[TBD_OH]) >> ((st + d) & 15)) & 1u)) return 0;
    return tbd_mv(l, st, st + d);
}
/* SURPRISE: one of the sourced variations (drum-genre-research.md section 4.5): a kick turnaround on 15/16 (AT-CHI),
 * a doubled open hat (AT-BEL), a lane muted for a bar (AT-BEL), a tom moved (AT-THU) */
__attribute__((noinline)) static void tbd_surprise(void)
{
    uint32_t k = tbd_rndn(4);
    tbd.surprises++;
    if (k == 0u) { tbd.wp.v[TBD_KICK] = tbd_put(tbd.wp.v[TBD_KICK], 14, 2); tbd.wp.v[TBD_KICK] = tbd_put(tbd.wp.v[TBD_KICK], 15, 1); }
    else if (k == 1u) {
        int st = tbd_pick(tbd_mask(tbd.wp.v[TBD_OH]));
        if (st >= 1) tbd.wp.v[TBD_OH] = tbd_put(tbd.wp.v[TBD_OH], (uint32_t)st - 1u, 1);
    } else if (k == 2u) tbd.smute = (uint8_t)(1u + tbd_rndn(TBD_NL - 1u));   /* (not the kick) */
    else {
        int st = tbd_pick(tbd_mask(tbd.wp.v[TBD_TOM]));
        if (st >= 0) (void)tbd_mv(TBD_TOM, st, st + ((tbd_rnd() & 1u) ? 2 : -2));
        else tbd.wp.v[TBD_TOM] = tbd_put(tbd.wp.v[TBD_TOM], 14, 2);
    }
}
__attribute__((noinline)) static void tbd_moment(void)
{
    uint32_t i;
    if (tbd_set.lock) return;
    if (tbd_set.change == 3u) { tbd_generate(&tbd.wp, tbd_style()); memset(&tbd.wch, 0, sizeof tbd.wch); tbd.wgen = 1; tbd.gens++; tbd.changes++; tbd.crash_next = 1; }
    else if (tbd_set.change) { tbd_change(); tbd_load_wp(); tbd.crash_next = 1; }
    if (tbd_set.mutate) for (i = 0; i < 2u; i++) if (tbd_mut_once(tbd_set.mutate == 2u)) tbd.mutations++;
    if (tbd_set.surprise && tbd_rndn(127) < tbd_set.surprise) tbd_surprise();
}
static uint32_t tbd_every(void) { return tbd_set.every ? 4u << (tbd_set.every - 1u) : 0u; }   /* 0 = PAT (the 303 pattern changes) */
__attribute__((noinline)) static void tbd_bar_start(uint32_t bar)
{
    uint32_t N = tbd_every();
    int was = tbd.brk, moment = 0, fill = 0;
    tbd.bar = bar; tbd.crash_next = 0; tbd.smute = 0;
    if (tbd.brk >= 2u) tbd.brk = (uint8_t)(tbd.brk >= 5u ? 0u : tbd.brk + 1u);   /* BUILD 1..4, then the drop */
    if (tbd.brk_req == 1u && tbd.brk == 0u) tbd.brk = 1;
    else if (tbd.brk_req == 2u && tbd.brk == 1u) tbd.brk = 2;
    else if (tbd.brk_req == 3u) tbd.brk = 0;
    tbd.brk_req = 0;
    if (was && !tbd.brk) tbd.crash_next = 1;     /* the drop lands on a ride accent (no crash lane: CHOICE) */
    if (tbd_set.drift && !tbd.brk && !was) {
        if (!N) {
            if (tbd.chg_cnt == 2u) { fill = 1; tbd.chg_cnt = 1; }
            else if (tbd.chg_cnt == 1u) { moment = 1; tbd.chg_cnt = 0; }
        } else {
            if (bar > 0u && bar % N == 0u) moment = 1;
            if (bar % N == N - 1u) fill = 1;
        }
    }
    if (moment) tbd_moment();
    tbd.fill_on = 0;
    if (fill && tbd_set.change && tbd_set.fill && !tbd_set.lock) { tbd.fill_on = 1; tbd.fill_kind = tbd_set.fill; tbd.fills++; }
}
/* the velocities at step st: the playing copy, then BREAK / BUILD, the fills, HAT BUSY, the drop's accent */
__attribute__((noinline)) static void tbd_step_vel(uint32_t st, uint8_t *v, int8_t *semi)
{
    uint32_t l, b = 1u << st;
    for (l = 0; l < TBD_NL; l++) { v[l] = (uint8_t)tbd_cell(tbd.wp.v[l], st); semi[l] = 0; }
    if (tbd.brk == 1u) { memset(v, 0, TBD_NL); return; }            /* BREAK: the drums drop out */
    if (tbd.brk >= 2u) {                         /* BUILD 1..4: no kick, the hats come in, the snare roll speeds up */
        static const uint16_t BS[4] = {0x0000, 0x0000, 0x5555, 0xFFFF}, BG[4] = {0x1111, 0x5555, 0xAAAA, 0x0000},
                              BH[4] = {0x4444, 0x5555, 0xFFFF, 0xFFFF};
        uint32_t k = tbd.brk - 2u;
        memset(v, 0, TBD_NL);
        v[TBD_SNARE] = BS[k] & b ? 2u : BG[k] & b ? 1u : 0u;
        v[TBD_CH] = BH[k] & b ? 2u : 0u;
        return;
    }
    if (tbd.fill_hold || (tbd.fill_on && st >= 8u)) {
        uint32_t kind = tbd.fill_hold ? TBD_FILL_ROLL : tbd.fill_kind;
        if (kind == TBD_FILL_AUTO) kind = 10u + tbd.wgenre;
        switch (kind) {
        case TBD_FILL_ROLL:                      /* P-Vox ROLL: kick and clap stay, snare + closed hat every 16th, rising */
            for (l = 0; l < TBD_NL; l++) if (l != TBD_KICK && l != TBD_CLAP) v[l] = 0;
            v[TBD_SNARE] = (uint8_t)(st < 11u ? 1u : st < 14u ? 2u : 3u); v[TBD_CH] = 2;
            break;
        case TBD_FILL_TOMS:                      /* P-Vox TOMS: snare 9 11 13, ghosts 10 12, hats 9-13, toms 14 15 16 */
            for (l = 1; l < TBD_NL; l++) v[l] = 0;
            v[TBD_SNARE] = (0x1500u & b) ? 2u : (0x0A00u & b) ? 1u : 0u;
            v[TBD_CH] = (0x1F00u & b) ? 2u : 0u;
            if (st >= 13u) { v[TBD_TOM] = st == 15u ? 3u : 2u; semi[TBD_TOM] = (int8_t)(st == 13u ? 7 : st == 14u ? 3 : 0); }
            break;
        case 10u:                                /* ACID: a clap roll at the end of the bar (SONAA) */
            if (st >= 12u) v[TBD_CLAP] = (uint8_t)(st < 14u ? 2u : 3u);
            break;
        case 11u:                                /* HOUSE: a 16th snare roll (MR-4x4) */
            v[TBD_SNARE] = 2;
            break;
        case 12u:                                /* TECHNO: a tom on the last off-beats and a double hit (AT-THU / AT-BEL) */
            if (st == 10u || st == 14u || st == 15u) { v[TBD_TOM] = st == 14u ? 3u : 2u; semi[TBD_TOM] = (int8_t)(st == 10u ? 5 : 0); }
            break;
        default:                                 /* TRANCE: a snare roll building in velocity (WP-TRANCE, AT-ROLL) */
            v[TBD_SNARE] = (uint8_t)(st < 10u ? 1u : st < 14u ? 2u : 3u);
            break;
        }
        return;
    }
    if (st == 0u && tbd.crash_next) v[TBD_RIDE] = 3;
    switch (tbd_set.busy) {                      /* HAT BUSY: thin out or fill in the closed hat (2 = as it is) */
    case 0: v[TBD_CH] = 0; break;
    case 1: if (st & 1u) v[TBD_CH] = 0; break;
    case 3: if (!v[TBD_OH] && !(st & 1u) && !v[TBD_CH]) v[TBD_CH] = 2; break;
    case 4: if (!v[TBD_OH] && !v[TBD_CH]) v[TBD_CH] = (uint8_t)((st & 1u) ? 1u : 2u); break;
    default: break;
    }
}
/* the chance of the programmed hits (USER: its 2-bit chance; factory: the source's percentages) */
static void tbd_chance(uint32_t st, uint8_t *v)
{
    uint32_t l, i;
    if (tbd.brk || tbd.wgen || tbd.fill_hold || (tbd.fill_on && st >= 8u)) return;
    if (tbd.wsrc >= 100u) {
        for (l = 0; l < TBD_NL; l++) {
            uint32_t c = tbd_cell(tbd.wch.c[l], st);
            if (c && v[l] && tbd_cell(tbd.wp.v[l], st) && tbd_rndn(4) >= 4u - c) v[l] = 0;
        }
    } else
        for (i = 0; i < TBD_NCHANCE; i++)
            if (TBD_FAC_CHANCE[i].pat + 1u == tbd.wsrc && TBD_FAC_CHANCE[i].step == st && v[TBD_FAC_CHANCE[i].lane] &&
                tbd_rndn(100) >= TBD_FAC_CHANCE[i].pct) v[TBD_FAC_CHANCE[i].lane] = 0;
}
static uint32_t tbd_audible(void)
{
    uint32_t solo = 0, mute = 0, l;
    for (l = 0; l < TBD_NL; l++) { if (tbd_set.lst[l] == 2u) solo |= 1u << l; if (tbd_set.lst[l] == 1u) mute |= 1u << l; }
    if (tbd.smute) mute |= 1u << tbd.smute;
    return solo ? solo : ~mute & 0xFFu;
}
static void tbd_hit_put(int32_t off, uint32_t lane, uint32_t vel, int32_t semi)
{
    uint32_t i;
    if (tbd.nh >= TBD_HQ) { tbd.drops++; return; }
    for (i = tbd.nh; i > 0u && tbd.hq[i - 1u].off > off; i--) tbd.hq[i] = tbd.hq[i - 1u];
    tbd.hq[i].off = off; tbd.hq[i].lane = (uint8_t)lane; tbd.hq[i].vel = (uint8_t)vel; tbd.hq[i].semi = (int8_t)semi;
    tbd.nh++;
}
/* one 303 step event at sample offset off of this half (TB_SEQ_STEP_HOOK: core 0, the audio interrupt's plan) */
static void tbd_step(uint32_t off)
{
    uint32_t st = tbd.cnt & 15u, l, aud;
    uint8_t v[TBD_NL];
    int8_t semi[TBD_NL];
    if (tbs.cur_pat != tbd.last303) {            /* the 303 pattern changed: USER follows it; EVERY = PAT counts it */
        tbd.last303 = tbs.cur_pat;
        if (!tbd_set.pat) tbd.reload = 1;
        if (tbd_set.drift && !tbd_every() && !tbd.chg_cnt && !tbd_set.lock) tbd.chg_cnt = 2;
    }
    if (st == 0u) tbd_bar_start(tbd.cnt >> 4);
    if ((st & 3u) == 0u && (tbd.reload || (!tbd.wgen && tbd.wsrc != tbd_src_want()))) tbd_load_wp();   /* on the beat */
    tbd.pos = (uint8_t)st; tbd.cnt++; tbd.steps++;
    if (tbd.nst < 8u) { tbd.st_off[tbd.nst] = (int32_t)off; tbd.st_par[tbd.nst] = (uint8_t)(st & 1u); tbd.nst++; }
    if (!tbd_set.on) return;
    tbd_step_vel(st, v, semi);
    tbd_chance(st, v);
    aud = tbd_audible();
    for (l = 0; l < TBD_NL; l++) {
        int32_t o = (int32_t)off;
        if (!v[l] || !((aud >> l) & 1u)) continue;
        if ((st & 1u) && l != TBD_KICK && tbd_set.swing > 50u && !tb_bank.pat[tbs.cur_pat & 15u].trip)
            o += (int32_t)(((tbc_step_q8() >> 8) * (uint32_t)(tbd_set.swing - 50u)) / 50u);   /* swing: the even 16ths, not the kick */
        tbd_hit_put(o, l, v[l], semi[l]);
        tbd.hits++;
    }
}
static void tbd_start(void)                      /* TB_SEQ_START_HOOK: PLAY (or MIDI Start) */
{
    tbd.cnt = 0; tbd.brk = tbd.brk_req = 0; tbd.fill_on = 0; tbd.chg_cnt = 0; tbd.smute = 0;
    tbd.last303 = tbs.cur_pat;
    tbd_load_wp();
    if (tbd_set.onplay && !tbd_set.lock) { tbd_generate(&tbd.wp, tbd_style()); memset(&tbd.wch, 0, sizeof tbd.wch); tbd.wgen = 1; tbd.gens++; }
}
static void tbd_spp(uint32_t steps) { tbd.cnt = steps; }   /* TB_SEQ_SPP_HOOK: the song position (303 steps) */

/* ---- voices (core 1 during the job) */
typedef struct {
    const uint8_t *d; uint32_t n, ip, frac, rate, env, k, cnt;   /* env Q15 (32768 = 1) */
    int32_t s0, s1, pred, idx, g, gq;
    uint8_t on, choke, lane, pcm;                /* pcm: the sound is 16-bit PCM (TBD_FMT_PCM16), else IMA ADPCM */
} tbd_voice_t;
static tbd_voice_t tbd_v[TBD_NL];
static int32_t tbd_bus[256];
static volatile uint32_t tbd_c1_ticks, tbd_c1_max;   /* core 1's job time (24 MHz ticks), for the CPU readout */
#define TBD_GHOST_Q15 8257                       /* velocity levels: ghost 32, hit 72, accent 127 of 127 (CHOICE) */
static const int32_t TBD_VEL_Q15[4] = {0, 8257, 18577, 32767};
static inline int32_t tbd_sq15(uint32_t lv) { return (int32_t)((lv * lv * 32767u) / 16129u); }   /* 0..127 -> Q15, squared */
/* v1.4: a lane's SOUND 0 = AUTO (the genre's default: TBD_GENRE_SMP, from tools/import_drums.py's map; the genre is
 * STYLE, or with STYLE AUTO the playing pattern's, or stopped the programmed PATTERN's), 1..TBD_NSMP = that sound */
__attribute__((minsize)) static uint32_t tbd_lane_smp(uint32_t lane)
{
    uint32_t s = tbd_set.lane[lane & 7u].smp;
    if (s == 0u || s > TBD_NSMP) {
        int g = tbd_set.style ? tbd_set.style - 1 : tbs.running ? tbd.wgenre           /* playing: the playing pattern's */
              : tbd_set.pat ? tbd_genre_of(tbd_set.pat) : tbd_ustyle[tbs.cur_pat & 15u];  /* stopped: the programmed one's */
        return TBD_GENRE_SMP[g & 3][lane & 7u];
    }
    return s - 1u;
}
__attribute__((noinline)) static void tbd_voice_start(const tbd_hit_t *h)
{
    tbd_voice_t *v = &tbd_v[h->lane];
    const tbd_lane_t *L = &tbd_set.lane[h->lane];
    const tbd_smp_t *S = &TBD_SMP[tbd_lane_smp(h->lane)];
    int32_t semi = (int32_t)L->tune + tbd_set.tune + h->semi, dec = (int32_t)L->decay + (int32_t)tbd_set.decay - 64;
    if (semi < -24) semi = -24;
    if (semi > 24) semi = 24;
    if (dec < 0) dec = 0;
    if (dec > 127 || L->decay == 127u) dec = 127;
    v->d = S->d; v->n = S->n; v->ip = 0; v->frac = 0; v->rate = TBD_RATE[semi + 24];
    v->pred = 0; v->idx = S->idx0; v->s0 = 0; v->s1 = 0; v->pcm = S->fmt;
    v->env = 32768u; v->k = TBD_DECAY_K[dec]; v->choke = 0; v->cnt = 0;
    v->g = (TBD_VEL_Q15[h->vel & 3u] * tbd_sq15(L->level)) >> 15;     /* (32-bit only: this runs on core 1) */
    v->g = (v->g * tbd_sq15(tbd_set.level)) >> 15;
    v->gq = v->g;
    v->on = 1; v->lane = h->lane;
    if (h->lane == TBD_CH && tbd_v[TBD_OH].on) { tbd_v[TBD_OH].choke = 1; tbd_v[TBD_OH].k = 45875u; }   /* the closed hat cuts the open one (2 ms) */
}
static inline __attribute__((always_inline)) int32_t tbd_dec(tbd_voice_t *v)
{
    uint32_t b, code, st;
    int32_t d;
    if (v->ip >= v->n) { v->ip++; return 0; }
    if (v->pcm) return ((const int16_t *)(const void *)v->d)[v->ip++];   /* v1.4: 16-bit PCM sounds */
    b = v->d[v->ip >> 1];
    code = (v->ip & 1u) ? b >> 4 : b & 15u;
    v->ip++;
    st = (uint32_t)TBD_IMA_STEP[v->idx];
    d = (int32_t)(st >> 3);
    if (code & 4u) d += (int32_t)st;
    if (code & 2u) d += (int32_t)(st >> 1);
    if (code & 1u) d += (int32_t)(st >> 2);
    v->pred += (code & 8u) ? -d : d;
    if (v->pred > 32767) v->pred = 32767;
    if (v->pred < -32768) v->pred = -32768;
    v->idx += TBD_IMA_IDX[code & 7u];
    if (v->idx < 0) v->idx = 0;
    if (v->idx > 88) v->idx = 88;
    return v->pred;
}
__attribute__((noinline)) static void tbd_voice_run(tbd_voice_t *v, int32_t *bus, uint32_t n)
{
    uint32_t i, frac = v->frac, rate = v->rate, cnt = v->cnt;
    int32_t s0 = v->s0, s1 = v->s1, gq = v->gq;
    for (i = 0; i < n; i++) {
        int32_t x;
        frac += rate;
        while (frac >= 65536u) { frac -= 65536u; s0 = s1; s1 = tbd_dec(v); }
        x = s0 + (((s1 - s0) * (int32_t)(frac >> 1)) >> 15);
        bus[i] += (x * gq) >> 15;
        if (((++cnt) & 31u) == 0u || v->choke) {     /* the envelope every 32 samples (the choke: every sample) */
            if (v->k != 65536u) { v->env = (v->env * v->k) >> 16; gq = (v->g * (int32_t)v->env) >> 15; }
            if (v->env < 32u || v->ip > v->n + 2u) { v->on = 0; break; }
        }
    }
    v->frac = frac; v->cnt = cnt; v->s0 = s0; v->s1 = s1; v->gq = gq;
}
/* the whole drum bus for one half: the voices, hit by hit at their offsets, then DRIVE. Runs on core 1 (or core 0
 * when core 1 is off / late). Scored on its own line (ds-tools/ref_score_tb303.py drums_mix). */
__attribute__((noinline)) static void drums_mix(int32_t *bus, uint32_t n)
{
    uint32_t done = 0, h = 0, l;
    for (l = 0; l < n; l++) bus[l] = 0;
    while (done < n) {
        uint32_t end = n;
        while (h < tbd.nh && tbd.hq[h].off <= (int32_t)done) tbd_voice_start(&tbd.hq[h++]);
        if (h < tbd.nh && tbd.hq[h].off < (int32_t)n) end = (uint32_t)tbd.hq[h].off;
        for (l = 0; l < TBD_NL; l++) if (tbd_v[l].on) tbd_voice_run(&tbd_v[l], bus + done, end - done);
        done = end;
    }
    if (tbd_set.drive) {                         /* DRIVE: gain up to x4, then a cubic soft clip */
        int32_t g = 4096 + (int32_t)tbd_set.drive * 96;
        for (l = 0; l < n; l++) {
            int32_t x = (bus[l] * g) >> 12, x2;
            if (x > 49152) x = 49152;
            if (x < -49152) x = -49152;
            x2 = ((x >> 1) * (x >> 1)) >> 13;    /* x^2 / 2^15 */
            bus[l] = x - ((((x2 * (x >> 4)) >> 11) * 4855) >> 15);   /* x - x^3 / (3 K^2), K = 1.5: 32-bit */
        }
    }
}
static int tbd_any_voice(void);
static void tbd_job(uint32_t n)                  /* core 1: drums, then the pad (v1.7). Pad off: drums_mix only, as v1.6. */
{
#ifndef DINGHY_HOST
    uint32_t t0 = fm1_c1_ticks();
#endif
    if (tbd_set.on || tbd.nh || tbd_any_voice()) drums_mix(tbd_bus, n);
    if (tbp_set.on) tbp_mix(tbp_bus, n);
#ifndef DINGHY_HOST
    tbd_c1_ticks = fm1_c1_ticks() - t0;
#endif
}
/* the half's start (core 0, before the plan): auditions in at offset 0 */
static void tbd_begin(void)
{
    tbd.nst = 0;
    while (tbd_ar != tbd_aw) {
        tbd_hit_put(0, tbd_aq[tbd_ar % TBD_AQ][0] & 7u, tbd_aq[tbd_ar % TBD_AQ][1] & 3u, 0);
        tbd_ar = tbd_ar + 1u;
    }
}
/* after the render: hits not yet due (swing past the half) move to the next one */
static void tbd_end(uint32_t n)
{
    uint32_t i, k = 0;
    for (i = 0; i < tbd.nh; i++)
        if (tbd.hq[i].off >= (int32_t)n) { tbd.hq[k] = tbd.hq[i]; tbd.hq[k].off -= (int32_t)n; k++; }
    tbd.nh = k;
}
#include "tb303_fx.c"
/* ---- the mix (core 0): 303 (v2.0: EQ) x DUCK x GATE (v2.0: + delay + reverb) + the drum bus -> the soft limiter. With nothing to duck or gate and a
 * silent bus the 303 passes as v1.3 did (bit-identical). */
static struct { int32_t duck, duck_t, gate, gctr, glen; uint8_t gpar, gopen; } tbx;
#ifdef DINGHY_HOST
static int tb_padonly;
#endif
__attribute__((noinline)) static void tb_mix(int32_t *out, const int32_t *bus, uint32_t n, int drums, int pads)
{
    uint32_t i, h = 0, s = 0;
    int32_t depth = (int32_t)tbd_set.duck * 200, glen = (int32_t)(tbc_step_q8() >> 9);   /* DUCK up to -12 dB; half a 16th */
    int fx = tbd_set.duck || tbd_set.gate || tbx.duck || tbx.gate != 0;
    tbfx_block(n);                                   /* v2.0: coefficients on change, tails, the delay time */
    if (tbeq_on) tbeq_run(out, n);                   /* v2.0: the 303 EQ, right after the voice (flat: not run) */
    if (!drums && !fx && !pads && !(tbf.dlive | tbf.rlive)) {
        for (i = 0; i < n; i++) { int32_t o = tb_limit(out[2u * i]); out[2u * i] = o; out[2u * i + 1u] = o; }
        return;
    }
    for (i = 0; i < n; i++) {
        int32_t o = out[2u * i];
        if (fx) {
            while (h < tbd.nh && tbd.hq[h].off <= (int32_t)i) { if (tbd.hq[h].lane == TBD_KICK && depth) tbx.duck_t = depth * tbd.hq[h].vel / 3; h++; }
            if (s < tbd.nst && tbd.st_off[s] <= (int32_t)i) { tbx.gctr = 0; tbx.gpar = tbd.st_par[s]; s++; }
            {
                int32_t gt = 32767, g;
                if (tbs.running && tbd_set.gate == 1u && tbx.gctr >= glen) gt = 0;      /* 1/16: the second half of each 16th */
                if (tbs.running && tbd_set.gate == 2u && tbx.gpar) gt = 0;              /* 1/8: the second 16th of each 8th */
                tbx.gctr++;
                tbx.gate += ((32767 - gt) - tbx.gate) >> 5;                               /* (stored as the cut, 0 = open; ~0.7 ms) */
                tbx.duck += (tbx.duck_t - tbx.duck) >> 5;
                tbx.duck_t -= (tbx.duck_t * 7) >> 15;                                    /* release ~100 ms */
                if (tbx.duck < 2 && tbx.duck_t < 2) tbx.duck = tbx.duck_t = 0;
                g = ((32767 - tbx.duck) * (32767 - tbx.gate)) >> 15;
                if (g < 32767) o = (int32_t)(((int64_t)o * g) >> 15);
            }
        }
#ifdef DINGHY_HOST
        if (tb_padonly) o = 0;                           /* (host tests: the pad alone) */
#endif
        {
            int32_t p = 0;
            if (pads) {                                  /* v1.7: pad bus, ducked a bit deeper than the 303 */
                p = tbp_bus[i];
                if (tbx.duck) {
                    int32_t pd = 32767 - tbx.duck - (tbx.duck >> 1);
                    if (pd < 0) pd = 0;
                    p = (p * pd) >> 15;
                }
            }
            if (tbf.dlive | tbf.rlive) tbfx_apply(&o, p);   /* v2.0 delay: 303 only. reverb: 303 send + pad send. drums dry */
            if (pads) o += p;
        }
#ifdef DINGHY_HOST
        if (!tb_padonly)
#endif
        if (drums) o += bus[i];
#ifdef DINGHY_HOST
        if (!tb_padonly)
#endif
        o = tb_limit(o);
        out[2u * i] = o; out[2u * i + 1u] = o;
    }
}
static int tbd_any_voice(void) { uint32_t l; for (l = 0; l < TBD_NL; l++) if (tbd_v[l].on) return 1; return 0; }

/* ---- the main loop's side */
__attribute__((minsize)) static void tbd_defaults(void)
{
    uint32_t l, p;
    static const uint8_t LV[TBD_NL] = {120, 100, 100, 90, 90, 80, 100, 95};   /* CHOICE: lane levels set for the placeholder kit; not retuned by ear for the 808/909 kit */
    memset(&tbd_set, 0, sizeof tbd_set);
    tbd_set.on = 1; tbd_set.pat = 1;             /* CHOICE: drums on, ACID 1 (ARMANDO 151) */
    tbd_set.level = 90;                          /* the drum bus -6 dB ((90/127)^2, decision 4) */
    tbd_set.decay = 64; tbd_set.tune = 0;
    tbd_set.change = 0; tbd_set.every = 2; tbd_set.mutate = 0; tbd_set.pool = 10;
    tbd_set.swing = 50; tbd_set.busy = 2; tbd_set.fill = TBD_FILL_AUTO;
    tbd_set.style = 0; tbd_set.dens = 2; tbd_set.surprise = 0; tbd_set.lock = 0;
    for (l = 0; l < TBD_NL; l++) { tbd_set.lane[l].level = LV[l]; tbd_set.lane[l].smp = 0;   /* SOUND AUTO */ tbd_set.lane[l].decay = 127; }
    for (p = 0; p < 16u; p++) { tbd_fac_get(1u + (p % TBD_NFAC), &tbd_user[p]); memset(&tbd_uch[p], 0, sizeof tbd_uch[p]); tbd_ustyle[p] = 0; }
    tbd.rng = 0x89ABCDEu;
    tbd.reload = 1;
}
/* the pattern the step page edits: the programmed one; a factory pattern is copied into USER first (P-Vox) */
__attribute__((minsize)) static tbd_pat_t *tbd_edit_user(uint32_t p303)
{
    uint32_t p = p303 & 15u;
    if (tbd_set.pat) {
        tbd_fac_get(tbd_set.pat, &tbd_user[p]);
        memset(&tbd_uch[p], 0, sizeof tbd_uch[p]);
        tbd_ustyle[p] = (uint8_t)tbd_genre_of(tbd_set.pat);
        tbd_set.pat = 0;
    }
    return &tbd_user[p];
}
static void tbd_edit_done(uint32_t p303)         /* an edit plays at once: into the playing copy too */
{
    uint32_t p = p303 & 15u;
    if (tbd.wsrc == 100u + p && !tbd.wgen) { tbd.wp = tbd_user[p]; tbd.wch = tbd_uch[p]; }
    else tbd.reload = 1;
}
__attribute__((minsize)) static int tbd_generate_user(uint32_t p303)      /* SEL on GENERATE: a new USER beat (LOCK refuses) */
{
    uint32_t p = p303 & 15u;
    int g;
    if (tbd_set.lock) return 0;
    g = tbd_style();
    tbd_generate(&tbd_user[p], g);
    memset(&tbd_uch[p], 0, sizeof tbd_uch[p]);
    tbd_ustyle[p] = (uint8_t)g;
    tbd_set.pat = 0;
    tbd.reload = 1;
    tbd.gens++;
    return 1;
}
__attribute__((minsize)) static void tbd_restore(void) { tbd.wgen = 0; tbd.reload = 1; }   /* REC on DRUM DRIFT: the programmed pattern back */
static int tbd_break_press(void)                 /* REC on GROOVE: BREAK, again: BUILD (4 bars) and the drop */
{
    if (!tbs.running) return 0;
    if (tbd.brk == 0u && tbd.brk_req != 1u) tbd.brk_req = 1;
    else if (tbd.brk == 1u) tbd.brk_req = 2;
    else tbd.brk_req = 3;
    return 1;
}
#endif
