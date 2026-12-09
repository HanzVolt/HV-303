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
#if !defined(TBD_SHARED_KIT)
#include "tb303_drum_samples_fm1.h"     /* v2.2 both boards: the same kit, its PCM16 sounds stored losslessly (tools/fm1_kit.py; room for the RADIO robot). The name is from the FM-1 branch; the SMK-37 uses it too */
#else
#include "tb303_drum_samples.h"
#endif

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
    uint8_t drive, duck, gate;                   /* DRUM FX: DRIVE, DUCK (the 303 and GHOST under the kick), GATE OFF 1/16 1/8 */
    uint8_t perf, onplay, pduck;                 /* PERFORM keys armed; ONPLAY (not saved, as P-Vox); v2.2 PAD DUCK 0-127 (GHOST under
                                                    the 303; was a spare byte, always 0: old saves load PAD DUCK 0) */
    tbd_lane_t lane[TBD_NL];                     /* DRUM LANE */
    uint8_t lst[TBD_NL];                         /* PERFORM: 0 PLAY, 1 MUTE, 2 SOLO */
    uint8_t kdrv;                                /* v2.2.7 KICK DRIVE 0-127 (the record's padding byte before: every save wrote 0, so old saves load clean) */
} tbd_set_t;
_Static_assert(sizeof(tbd_set_t) == 64u, "v2.2.7: KICK DRIVE fills the drum record's spare byte; the save layout is unchanged");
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
static uint8_t tbd_bv_en;                        /* RADIO: varied builds on (declared early: tbd_change and tbd_step are RADIO-aware) */
static void tbd_change(void)
{
    uint32_t lo, hi, c = tbd_set.pat, n;
    int g = c ? tbd_genre_of(c) : tbd_style();
    if (tbd_set.pool >= 11u) { lo = 1; hi = TBD_NPAT - 1u; }
    else { lo = 1u + (uint32_t)g * TBD_NFAC; hi = lo + 1u + tbd_set.pool; }
    if (tbd_set.change == 1u) n = (c >= lo && c < hi) ? c + 1u : lo;                  /* NEXT */
    else { n = lo + tbd_rndn(hi - lo); if (n >= c && c >= lo && c <= hi) n++; if (n > hi) n = lo; }   /* RANDOM: not the same */
    if (tbd_bv_en && TBD_FAC[n - 1u].fill) {   /* v2.2.8 snare cap (RADIO only): the factory ROLL patterns (fill flag: ACID 12, TECHNO 12, TRANCE 9-12; 16th snare rolls) never play as a groove, which held them for 8 bars to a whole section; the same draw, folded onto pack steps 1-8 */
        n = lo + ((n - lo) & 7u);
        if (n == c) n = lo + ((n - lo + 1u) & 7u);
    }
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
/* ---- v2.2.2: the BUILD's variants (RADIO picks one per build; a manual BUILD is variant 0). Rows: 4 bars; columns: snare, ghost snare, accent snare, clap, tom, closed hat. */
enum { TBD_BV_CLASSIC, TBD_BV_ACCEL, TBD_BV_HALF, TBD_BV_GHOST, TBD_BV_FLAM, TBD_BV_TOMS, TBD_BV_CLAP, TBD_BV_GAP, TBD_NBV };
static const uint16_t TBD_BV[TBD_NBV][4][6] = {
    {{0, 0x1111, 0, 0, 0, 0x4444}, {0, 0x5555, 0, 0, 0, 0x5555}, {0x5555, 0xAAAA, 0, 0, 0, 0xFFFF}, {0xFFFF, 0, 0, 0, 0, 0xFFFF}},      /* CLASSIC: quarter ghosts, 8ths, 16ths, the full 16th roll */
    {{0x1010, 0, 0, 0, 0, 0x4444}, {0x1111, 0, 0, 0, 0, 0x5555}, {0x5555, 0, 0, 0, 0, 0x5555}, {0x3F55, 0, 0xC000, 0, 0, 0x5555}},      /* ACCEL: quarters -> 8ths -> 16ths in the last half bar only */
    {{0x0100, 0, 0, 0, 0, 0x1111}, {0x0100, 0x4000, 0, 0, 0, 0x1111}, {0x1010, 0x8080, 0, 0, 0, 0x5555}, {0x5555, 0, 0x8000, 0, 0, 0x5555}},   /* HALF-TIME, then double */
    {{0, 0, 0, 0, 0, 0x4444}, {0, 0, 0, 0, 0, 0x5555}, {0, 0, 0, 0, 0, 0x5555}, {0, 0, 0, 0, 0, 0xFFFF}},                              /* GHOST: skipped / ghosted (hash, in tbd_step_vel) */
    {{0, 0x0800, 0x1000, 0, 0, 0x4444}, {0, 0x0808, 0x1010, 0, 0, 0x4444}, {0, 0x8888, 0x1111, 0, 0, 0x5555}, {0, 0xA888, 0x5111, 0, 0, 0x5555}},   /* FLAMS and accents */
    {{0x1010, 0, 0, 0, 0, 0x4444}, {0x1010, 0, 0, 0x1010, 0x8000, 0x5555}, {0x5555, 0, 0, 0x1010, 0xA000, 0x5555}, {0x0055, 0, 0, 0x1100, 0xF500, 0xFFFF}},   /* TOMS and a clap mixed in */
    {{0, 0, 0, 0x1010, 0, 0x4444}, {0, 0, 0, 0x1111, 0, 0x5555}, {0, 0x2222, 0, 0x5555, 0, 0x5555}, {0, 0x2222, 0x8000, 0xFF55, 0, 0xFFFF}},     /* CLAP-led, the snare only ghosts and one accent */
    {{0, 0, 0, 0, 0, 0x1111}, {0x1010, 0, 0, 0, 0, 0x5555}, {0x5555, 0, 0, 0, 0, 0x5555}, {0x07FF, 0, 0x0800, 0, 0, 0x0555}},          /* SHORT: the roll stops on the 12th 16th: a beat of silence into the drop */
};
static const uint8_t TBD_BV_W[TBD_NBV] = {3, 4, 3, 4, 3, 3, 3, 3};   /* weights: the full roll 3 of 26, and never twice within 4 builds; no variant twice in a row */
static uint8_t tbd_bv, tbd_bv_last = 0xFFu, tbd_bv_cool;   /* RADIO: varied builds on; this build; the last; builds left before the full roll may come back */
static uint32_t tbd_bv_seed;
#ifdef DINGHY_HOST
static uint8_t tbd_bv_new; static uint32_t tbd_bv_cnt[TBD_NBV];
#endif
static uint32_t tbd_bvh(uint32_t x) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; x *= 0x9E3779B1u; return (x ^ (x >> 15)) * 0x85EBCA6Bu >> 8; }
static void tbd_bv_pick(void)                    /* the BUILD starts: a weighted pick from the show's own state (the drum random numbers are only read, never advanced) */
{
    uint32_t i, tot = 0, r;
    tbd_bv_seed = tbd.rng * 0x2545F491u + tbd.bar * 0x9E3779B1u;
    if (tbd_bv_cool) tbd_bv_cool--;
    for (i = 0; i < TBD_NBV; i++) if (i != tbd_bv_last && !(i == TBD_BV_CLASSIC && tbd_bv_cool)) tot += TBD_BV_W[i];
    r = tbd_bvh(tbd_bv_seed) % tot;
    for (i = 0; i < TBD_NBV; i++) {
        if (i == tbd_bv_last || (i == TBD_BV_CLASSIC && tbd_bv_cool)) continue;
        if (r < TBD_BV_W[i]) break;
        r -= TBD_BV_W[i];
    }
    tbd_bv = tbd_bv_last = (uint8_t)i;
    if (i == TBD_BV_CLASSIC) tbd_bv_cool = 4;
#ifdef DINGHY_HOST
    tbd_bv_new = (uint8_t)(i + 1u); tbd_bv_cnt[i]++;
#endif
}
/* ---- v2.2.3 RADIO fills (house structure, /workspace/hv303-house-structure/RESEARCH.md): RADIO plans one fill per phrase end, bar by bar, into two slots (bar & 1),
   so the plan for the next bar never touches the bar playing. Rows: snare, ghost snare, accent snare, clap, tom, open hat (one bit per 16th), then the lanes cut
   (bits 0-7; a row with snare hits cuts the groove's snare from its first 16th) | the first 16th << 8 | a crash (ride accent) on the next downbeat << 12. Tiers of 4: 0 the last beat (4 bars), 1 one beat (8 bars), 2 half a bar (16),
   3 the section's last bar. Kick 0 snare 1 clap 2 c-hat 3 o-hat 4 ride 5 tom 6 perc 7. */
#define TBD_NRF 16u
static const uint16_t TBD_RF[TBD_NRF][7] = {
    {0x4000, 0x2000, 0x8000, 0, 0, 0, 0x0C02},           /* PICKUP: ghost, hit, accent on the last three 16ths */
    {0, 0, 0, 0, 0, 0x4000, 0x0E08},                     /* OPEN HAT on the and of 4 (the closed hat out) */
    {0, 0, 0, 0, 0, 0x4000, 0x0C01},                     /* KICK OUT for the last beat, an open hat */
    {0, 0, 0, 0xA000, 0, 0, 0x0C00},                     /* CLAPS doubled */
    {0x6000, 0x1000, 0x8000, 0, 0, 0, 0x1C1A},           /* SNARE BUILD: four 16ths, ghost to accent, the hats stop */
    {0, 0, 0, 0, 0xF000, 0, 0x1C1A},                     /* TOMS falling, one beat */
    {0, 0xB600, 0x4900, 0, 0, 0, 0x181E},                /* 3+3+2 accents across beats 3-4 */
    {0x5000, 0, 0, 0xA000, 0, 0, 0x1C0E},                /* SNARE + CLAP trade */
    {0x3800, 0x0700, 0xC000, 0, 0, 0, 0x181C},           /* HALF-BAR ROLL rising */
    {0x0500, 0, 0, 0, 0xF800, 0, 0x181E},                /* SNARE then TOMS falling */
    {0x6000, 0x1000, 0x8000, 0, 0, 0x0100, 0x1803},      /* KICK OUT half a bar, a snare build */
    {0x0500, 0, 0, 0xF000, 0, 0, 0x180C},                /* CLAP ROLL (acid) */
    {0x6511, 0x1000, 0x8000, 0, 0, 0, 0x1003},           /* KICK OUT the whole bar (quarters, 8ths, 16ths) */
    {0, 0, 0, 0, 0xF111, 0, 0x1016},                     /* TOMS one a beat, then falling 16ths */
    {0, 0, 0x0400, 0x0400, 0, 0x0400, 0x1AFF},           /* STAB AND STOP: all on the and of 3, then silence */
    {0x0C00, 0x0300, 0x3000, 0, 0, 0, 0x18FF},           /* ROLL INTO A GAP: everything out from beat 3, a snare roll, the last 2 16ths silent */
};
static volatile uint8_t tbd_rf_id[2];            /* main loop: the fill + 1 (0 none) for the bar tbd_rf_bar[k] (k = bar & 1) */
static volatile uint16_t tbd_rf_bar[2];
static uint32_t tbd_rf_now(uint32_t bar) { uint32_t k = bar & 1u; return tbd_rf_id[k] && tbd_rf_bar[k] == (uint16_t)bar ? tbd_rf_id[k] : 0u; }
static void tbd_row(const uint16_t *e, uint32_t st, uint8_t *v, int8_t *semi, uint32_t hat)   /* a row's hits at st (BUILD variants: hat = the closed hat; fills: the open hat) */
{
    uint32_t b = 1u << st, x = e[2] & b ? 3u : e[0] & b ? 2u : e[1] & b ? 1u : 0u;
    if (x) v[TBD_SNARE] = (uint8_t)x;
    if (e[3] & b) v[TBD_CLAP] = 2;
    if (e[4] & b) { v[TBD_TOM] = 2; semi[TBD_TOM] = (int8_t)(((15u - st) * 5u) >> 2); }
    if (e[5] & b) v[hat] = 2;
}
static uint32_t tbd_every(void) { return tbd_set.every ? 4u << (tbd_set.every - 1u) : 0u; }   /* 0 = PAT (the 303 pattern changes) */
__attribute__((noinline)) static void tbd_bar_start(uint32_t bar)
{
    uint32_t N = tbd_every();
    int was = tbd.brk, moment = 0, fill = 0;
    tbd.bar = bar; tbd.crash_next = 0; tbd.smute = 0;
    if (tbd.brk >= 2u) tbd.brk = (uint8_t)(tbd.brk >= 5u ? 0u : tbd.brk + 1u);   /* BUILD 1..4, then the drop */
    if (tbd.brk_req == 1u && tbd.brk == 0u) tbd.brk = 1;
    else if (tbd.brk_req == 2u && tbd.brk == 1u) { tbd.brk = 2; if (tbd_bv_en) tbd_bv_pick(); else tbd_bv = 0; }
    else if (tbd.brk_req == 3u) tbd.brk = 0;
    tbd.brk_req = 0;
    if (was && !tbd.brk) tbd.crash_next = 1;     /* the drop lands on a ride accent (no crash lane: CHOICE) */
    { uint32_t f = tbd_rf_now(bar - 1u); if (f && (TBD_RF[f - 1u][6] & 0x1000u)) tbd.crash_next = 1; }   /* v2.2.3: a crash after a RADIO fill */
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
    if (tbd.brk >= 2u) {                         /* BUILD 1..4: no kick, the hats come in; v2.2.2: one of 8 builds (tbd_bv, picked when the BUILD starts; 0 = the v2.2.1 one, the 16th roll) */
        const uint16_t *e = TBD_BV[tbd_bv][tbd.brk - 2u];   /* snare, ghost, accent, clap, tom, closed hat: one bit per 16th */
        memset(v, 0, TBD_NL);
        tbd_row(e, st, v, semi, TBD_CH);
        if (tbd_bv == TBD_BV_GHOST) {            /* skipped / ghosted hits: a hash of the build's seed (never the drum random numbers: the rest of the show is the same) */
            uint32_t k = tbd.brk - 2u, r1 = tbd_bvh(tbd_bv_seed + k * 3u), r2 = tbd_bvh(tbd_bv_seed + k * 3u + 1u), r3 = tbd_bvh(tbd_bv_seed + k * 3u + 2u);
            uint32_t m = (k == 0u ? r1 & r2 : k == 1u ? r1 : k == 2u ? r1 | (r2 & r3) : r1 | r2) & 0xFFFFu;
            if (k) m |= 0x1111u & r3;
            if (k == 3u) m &= 0xB6DBu;           /* (never the full roll: the 3rd step of every 3 is a rest) */
            v[TBD_SNARE] = m & b ? ((b & 0xAAAAu) ? 1u : 2u) : 0u;   /* (the 16ths between are ghosts) */
            if (k == 3u && st >= 12u && v[TBD_SNARE] == 1u) v[TBD_SNARE] = 2;
        }
#ifdef DINGHY_HOST
        { static FILE *bl; static int ob; if (!ob) { ob = 1; if (getenv("TB_BVLOG")) bl = fopen(getenv("TB_BVLOG"), "w"); }
          if (bl) fprintf(bl, "%u %u %u %u %u %u %u %u\n", (unsigned)tbd_bv, (unsigned)tbd.brk - 2u, (unsigned)st, (unsigned)v[TBD_SNARE], (unsigned)v[TBD_CLAP], (unsigned)v[TBD_TOM], (unsigned)v[TBD_CH], 0u); }
#endif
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
    {   /* v2.2.3: RADIO's fill for this bar (after the groove's own hits: it cuts lanes from its first 16th, then plays its row) */
        uint32_t f = tbd_rf_now(tbd.bar);
        if (f) {
            const uint16_t *e = TBD_RF[f - 1u];
            if (st >= ((e[6] >> 8) & 15u)) {
                for (l = 0; l < TBD_NL; l++) if ((e[6] >> l) & 1u) v[l] = 0;
                tbd_row(e, st, v, semi, TBD_OH);
#ifdef DINGHY_HOST
                { static FILE *rl; static int o; if (!o) { o = 1; if (getenv("TB_RFLOG")) rl = fopen(getenv("TB_RFLOG"), "w"); }
                  if (rl) { fprintf(rl, "%u %u %u", (unsigned)tbd.bar, (unsigned)st, (unsigned)f - 1u); for (l = 0; l < TBD_NL; l++) fprintf(rl, " %u", v[l]); fprintf(rl, "\n"); } }
#endif
                return;
            }
        }
    }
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
    if (tbd_bv_en) {   /* v2.2.8 snare cap (RADIO only; the safety net behind the ROLL-pattern fix): a snare / clap / tom roll (hits at most two 16ths apart) plays 4 bars at most (64 16ths = the 4-bar BUILD, the longest legitimate roll; the longest in the code today is 3 bars). Past that only the backbeat (beats 2 and 4) plays until the groove itself leaves the roll, whatever path made it. */
        static uint32_t rl_last, rl_0;
        uint32_t n = tbd.cnt;
        if (((v[TBD_SNARE] | v[TBD_CLAP] | v[TBD_TOM]) != 0u) && (((aud >> TBD_SNARE) | (aud >> TBD_CLAP) | (aud >> TBD_TOM)) & 1u)) {
            if (n - rl_last > 2u) rl_0 = n;   /* a new roll: this hit is more than two 16ths after the last one */
            rl_last = n;
            if (n - rl_0 >= 64u && (st & 7u) != 4u) {
#ifdef DINGHY_HOST
                { static FILE *ll; static int ol; if (!ol) { ol = 1; if (getenv("TB_LIMLOG")) ll = fopen(getenv("TB_LIMLOG"), "w"); } if (ll) { fprintf(ll, "L %u %u\n", (unsigned)n, (unsigned)tbd.brk); fflush(ll); } }   /* host test log: the net caught something */
#endif
                v[TBD_SNARE] = v[TBD_CLAP] = v[TBD_TOM] = 0;
            }
        }
    }
#ifdef DINGHY_HOST
    { static FILE *dl; static int od; if (!od) { od = 1; if (getenv("TB_DRUMLOG")) dl = fopen(getenv("TB_DRUMLOG"), "w"); }   /* host test log (v22/snare.py): the snare / clap / tom / kick hits of each 16th, after the cap */
      if (dl) fprintf(dl, "D %u %u %u %u %u %u %u %u\n", (unsigned)(tbd.cnt - 1u), (unsigned)tbd.brk, (unsigned)((tbd.fill_hold || (tbd.fill_on && st >= 8u)) ? 1u : 0u), (unsigned)tbd.fill_on,
          (unsigned)(v[TBD_SNARE] * ((aud >> TBD_SNARE) & 1u)), (unsigned)(v[TBD_CLAP] * ((aud >> TBD_CLAP) & 1u)), (unsigned)(v[TBD_TOM] * ((aud >> TBD_TOM) & 1u)), (unsigned)(v[TBD_KICK] * ((aud >> TBD_KICK) & 1u))); }
#endif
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
    uint8_t on, choke, lane, pcm;                /* pcm: the sound's format (TBD_FMT_PCM16, TBD_FMT_LL, else IMA ADPCM) */
#ifdef TBD_FMT_LL
    const uint8_t *lp; int16_t lb[16];           /* v2.2 FM-1 lossless sounds: the next block, the decoded block (lb[13..15]: the history) */
#endif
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
/* v2.2.7 KICK DRIVE (DRUMS 3/8 SWING+FILL, K4; saved in the drum record's last byte, a spare that every save wrote 0: old saves load 0 = clean)
 * and RADIO's per-song kick. The kick voice only, before the drum bus: the low end under ~180 Hz stays dry (a one-pole split), the rest gets a cubic soft
 * clip (gain g, Q12) and a ~2.2 kHz one-pole low-pass, blended in by w (Q15): dark, not fizzy; the sub stays solid. KICK DRIVE 0 (and a clean RADIO song)
 * does not run it: the kick is the v2.2.6 one sample for sample. 32-bit only (core 1). */
static uint8_t tb_comp_force;                    /* RADIO: the comp (and the ride) are on whatever the setting says; hand-back clears it (declared here: the RADIO kick runs in tbd_voice_start) */
static int32_t tbd_kg, tbd_kw;                   /* this block's drive: gain Q12, wet Q15 (0 = off) */
static int32_t tbd_klo, tbd_kwet;                /* the split and the wet low-pass */
static uint8_t tbr_kfl;                          /* RADIO: this song's kick (TBR_KFL row), drawn by tbr_track */
/* v2.2.8 RADIO MIX (FX while RADIO plays; tb303_radio.c tbr_knob): DRUMS, 303, PAD 0 = mute, 1..127 = -24..+6 dB even in dB (64 = 0 dB = the v2.2.7 G2
 * level, sample for sample), 101 LEVEL (v2.2.12, the 4th, in place of KICK DRIVE: RADIO's kick is always AUTO, the song's own as v2.2.7): the same law on RADIO's own 101 part, 0 = mute. Written by the main loop,
 * read once a block by the audio (bytes). Saved in tb_save_t.rmix (ver 9), stored only after RADIO's 2-bar hand-back. RADIO only (tb_comp_force). */
enum { TBR_MX_DR, TBR_MX_303, TBR_MX_PAD, TBR_MX_101 };   /* v2.2.12: the 4th knob is RADIO's 101 LEVEL (it was KICK DRIVE; RADIO's kick is now always AUTO) */
static uint8_t tbr_mixv[4] = {64, 64, 64, 64};
static const uint16_t TBR_MXG[128] = {   /* Q12: 0 = mute, 1..64 = -24..0 dB, 64..127 = 0..+6 dB (64 = 4096 exactly) */
    0, 258, 270, 282, 295, 308, 322, 336, 351, 367, 384, 401, 419, 437, 457, 478, 499, 521, 545, 569, 595, 621, 649, 678, 709, 740, 774, 808, 845, 882, 922, 963, 1007, 1052, 1099, 1148, 1200, 1253, 1310, 1368, 1430, 1494, 1561, 1631, 1704, 1780, 1860, 1943, 2030, 2122, 2217, 2316, 2420, 2528, 2642, 2760, 2884, 3013, 3148, 3289, 3437, 3591, 3752, 3920, 4096, 4141, 4187, 4233, 4280, 4327, 4375, 4423, 4472, 4521, 4571, 4621, 4672, 4724, 4776, 4828, 4881, 4935, 4990, 5045, 5100, 5157, 5213, 5271, 5329, 5388, 5447, 5507, 5568, 5629, 5691, 5754, 5818, 5882, 5947, 6012, 6078, 6145, 6213, 6282, 6351, 6421, 6492, 6563, 6636, 6709, 6783, 6858, 6933, 7010, 7087, 7165, 7244, 7324, 7405, 7486, 7569, 7652, 7737, 7822, 7908, 7995, 8083, 8173};
/* a level change ramps over one audio block (5.8 ms, linear, Q8 under Q12): no zipper, no click. At rest st = 0 and g = cur (64: the old value exactly). */
typedef struct { int32_t cur, acc, st; } tbr_ramp_t;
static tbr_ramp_t tbr_rdr = {8192, 8192 << 8, 0}, tbr_r303 = {2584, 2584 << 8, 0}, tbr_rpad = {4096, 4096 << 8, 0}, tbr_r101 = {4096, 4096 << 8, 0};
#if TBR_TIER
static int32_t tbr_g101 = 4096, tbr_g303 = 4096;  /* v2.2.14 RADIO's 101 tier (tb303_radio.c t1r): the 101 and the 303 level on top of RADIO MIX, Q12 (4096 = v2.2.13 exactly) */
static uint8_t tbr_dk303;                         /* and the 303's CUTOFF lane darkened by this many units (FEATURED windows only) */
#endif
static inline __attribute__((always_inline)) void tbr_rbeg(tbr_ramp_t *r, int32_t tgt, uint32_t n)
{
    r->acc = r->cur << 8; r->st = tgt == r->cur ? 0 : (int32_t)(((tgt - r->cur) << 8) / (int32_t)n); r->cur = tgt;
}
static const uint16_t TBR_KFL[4][3] = {          /* kick Q12, drive g Q12, wet Q15: CLEAN +1 dB, CLEAN +2 dB, LIGHT DRIVE +1 dB (+6 dB, 50 %), HEAVY DRIVE +1 dB (+11 dB, 80 %) */
    {4595, 0, 0}, {5157, 0, 0}, {4595, 8192, 16384}, {4595, 14482, 26214}};
static const uint16_t TBD_KDG[17] = {            /* KICK DRIVE 0, 8, .. 120, 127: the drive gain, even in dB from 0 to +11 dB (127 = RADIO's HEAVY, 14482) */
    4096, 4435, 4802, 5200, 5631, 6097, 6602, 7148, 7740, 8381, 9075, 9827, 10640, 11521, 12475, 13508, 14482};
__attribute__((noinline)) static void tbd_kdrive_set(void)   /* once a block (drums_mix) */
{
    uint32_t ku = tb_comp_force ? 0u : tbd_set.kdrv;   /* v2.2.12: in RADIO the kick is always AUTO (the song's own flavour; the knob that set it is now 101 LEVEL) */
    if (tb_comp_force && !ku) { tbd_kg = TBR_KFL[tbr_kfl & 3u][1]; tbd_kw = TBR_KFL[tbr_kfl & 3u][2]; return; }
    {
        uint32_t k = ku > 127u ? 127u : ku, i = k >> 3, f = k & 7u;
        int32_t a = TBD_KDG[i], b = i < 16u ? TBD_KDG[i + 1u] : TBD_KDG[16];
        tbd_kg = i == 15u ? a + (((b - a) * (int32_t)f) / 7) : a + (((b - a) * (int32_t)f) >> 3);   /* (the last step is 7 wide: 127 lands on 14482) */
        tbd_kw = k ? (int32_t)((26214u * k) / 127u) : 0;
    }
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
#ifdef TBD_FMT_LL
    v->lp = S->d; v->lb[13] = v->lb[14] = v->lb[15] = 0;
#endif
    v->env = 32768u; v->k = TBD_DECAY_K[dec]; v->choke = 0; v->cnt = 0;
    v->g = (TBD_VEL_Q15[h->vel & 3u] * tbd_sq15(L->level)) >> 15;     /* (32-bit only: this runs on core 1) */
    v->g = (v->g * tbd_sq15(tbd_set.level)) >> 15;
    if (tb_comp_force && h->lane == TBD_KICK) v->g = (v->g * (int32_t)TBR_KFL[tbr_kfl & 3u][0]) >> 12;   /* v2.2.7 RADIO: the song's kick level (+1 / +2 dB); v2.2.8 a RADIO MIX KICK: +1 dB */
    v->gq = v->g;
    v->on = 1; v->lane = h->lane;
    if (h->lane == TBD_CH && tbd_v[TBD_OH].on) { tbd_v[TBD_OH].choke = 1; tbd_v[TBD_OH].k = 45875u; }   /* the closed hat cuts the open one (2 ms) */
}
#ifdef TBD_FMT_LL
/* v2.2 FM-1: one block of a lossless sound (tools/fm1_kit.py): header W | O << 5, then 16 residuals of W bits (LSB
 * first, 2W bytes). The fixed predictor of order O runs on the previous samples (lb[13..15] from the last block). */
__attribute__((noinline)) static void tbd_ll_block(tbd_voice_t *v)
{
    const uint8_t *p = v->lp;
    uint32_t h = *p++, w = h & 31u, o = h >> 5, i, bit = 0, sh = 32u - w;
    int32_t x1 = v->lb[15], x2 = v->lb[14], x3 = v->lb[13];
    for (i = 0; i < 16u; i++) {
        int32_t r = 0, pr;
        if (w) {
            const uint8_t *q = p + (bit >> 3);
            uint32_t u = (uint32_t)q[0] | (uint32_t)q[1] << 8 | (uint32_t)q[2] << 16 | (uint32_t)q[3] << 24;
            r = (int32_t)((u >> (bit & 7u)) << sh) >> sh;
            bit += w;
        }
        pr = o == 0u ? 0 : o == 1u ? x1 : o == 2u ? 2 * x1 - x2 : 3 * (x1 - x2) + x3;
        x3 = x2; x2 = x1; x1 = pr + r;
        v->lb[i] = (int16_t)x1;
    }
    v->lp = p + 2u * w;
}
#endif
static inline __attribute__((always_inline)) int32_t tbd_dec(tbd_voice_t *v)
{
    uint32_t b, code, st;
    int32_t d;
    if (v->ip >= v->n) { v->ip++; return 0; }
#ifdef TBD_FMT_LL
    if (v->pcm == TBD_FMT_LL) {                  /* v2.2 FM-1: lossless, a block of 16 at a time */
        uint32_t j = v->ip++ & 15u;
        if (!j) tbd_ll_block(v);
        return v->lb[j];
    }
#endif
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
    uint32_t i, frac = v->frac, rate = v->rate, cnt = v->cnt, kd = v->lane == TBD_KICK && tbd_kw;
    int32_t s0 = v->s0, s1 = v->s1, gq = v->gq, kg = tbd_kg, kw = tbd_kw;
    for (i = 0; i < n; i++) {
        int32_t x;
        frac += rate;
        while (frac >= 65536u) { frac -= 65536u; s0 = s1; s1 = tbd_dec(v); }
        x = s0 + (((s1 - s0) * (int32_t)(frac >> 1)) >> 15);
        if (kd) {                                /* v2.2.7 KICK DRIVE (the kick voice only) */
            int32_t y = (x * gq) >> 15, mid, d, a, a3;
            tbd_klo += ((y - tbd_klo) * 830) >> 15;   /* ~180 Hz: the dry sub */
            mid = y - tbd_klo;
            d = (mid * kg) >> 12;
            if (d > 24576) d = 24576;
            if (d < -24576) d = -24576;
            a = (d * 43691) >> 15;               /* 4/3: Q15 of K = 24576 */
            if (a > 32767) a = 32767;
            if (a < -32767) a = -32767;
            a3 = (((a * a) >> 15) * a) >> 15;
            d = ((a - ((a3 * 10923) >> 15)) * 24576) >> 15;   /* a - a^3 / 3, back to K */
            tbd_kwet += ((d - tbd_kwet) * 8810) >> 15;        /* ~2.2 kHz on the wet */
            bus[i] += tbd_klo + ((mid * ((32767 - kw) >> 3)) >> 12) + ((tbd_kwet * (kw >> 3)) >> 12);
        } else
        bus[i] += (x * gq) >> 15;
        if (((++cnt) & 31u) == 0u || v->choke) {     /* the envelope every 32 samples (the choke: every sample) */
            if (v->k != 65536u) { v->env = (v->env * v->k) >> 16; gq = (v->g * (int32_t)v->env) >> 15; }
            if (v->env < 32u || v->ip > v->n + 2u) { v->on = 0; break; }
        }
    }
    v->frac = frac; v->cnt = cnt; v->s0 = s0; v->s1 = s1; v->gq = gq;
}
/* v2.2.7 RADIO DRUM MIX (RADIO only: everything here is gated on tb_comp_force, so normal play is bit-identical to v2.2.6). The drum bus gets TBR_DG (+6 dB)
 * after DRIVE and then the same cubic soft clip as DRIVE, scaled so that its peak is the ceiling c (K = 1.5 c); the 303 is trimmed TBR_T303 (-2 dB) after the
 * comp (the comp and its ride see the untrimmed 303); the pad is trimmed TBR_TPAD (-3 dB); the ceiling's head is TBC_RADIO_HEAD 4500 for every style (c = 22300). */
#define TBR_DG 8192                              /* Q12: x2 = +6.02 dB on the drum bus */
#define TBR_T303 2584                            /* Q12: -4.0 dB on the 303 (after the comp; v2.2.7 G2: 2 dB more, so it never sits over the drums) */
#define TBR_TPAD 2900                            /* Q12: -3.0 dB on the pad (v2.2.7), then the play style's trim: */
/* v2.2.7 G2: the pad behind the 303 (measured short-term LUFS on the drops, pad -10 .. -16 LU under the 303): every style -2 dB (the 303 came down 2 dB more),
 * EARLY -6 dB in all (instead of the -2: it was the loudest, TRANCE EARLY -5.7 LU), ARP -5 dB in all, as rendered in clipsG2. One Q12 gain = TBR_TPAD x the style's (EARLY HELD SWELL DRONE STABS ANSWER ARP HUSH). */
static const int16_t TBR_PST[8] = {1454, 2304, 2304, 2304, 2304, 2304, 1631, 2304};
#ifndef TBC_CEIL
#define TBC_CEIL 26800                           /* the 303 side's ceiling with COMP on (-1.74 dBFS sample peak: about -1.2 dBTP measured) */
#endif
static int16_t tbc_extra;                        /* subtracted from TBC_CEIL; RADIO sets TBC_RADIO_HEAD for the show, 0 otherwise */
static int32_t tbr_mxh;                          /* v2.2.8 RADIO MIX: more head while DRUMS / 303 / PAD are boosted (0 at 64 and below; up to 1500 = -0.6 dB at +6 dB), glided 32 a block; 0 outside RADIO */
/* the whole drum bus for one half: the voices, hit by hit at their offsets, then DRIVE. Runs on core 1 (or core 0
 * when core 1 is off / late). Scored on its own line (ds-tools/ref_score_tb303.py drums_mix). */
__attribute__((noinline)) static void drums_mix(int32_t *bus, uint32_t n)
{
    uint32_t done = 0, h = 0, l;
    for (l = 0; l < n; l++) bus[l] = 0;
    tbd_kdrive_set();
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
    if (tb_comp_force) {                         /* v2.2.7 RADIO: +6 dB, then the DRIVE curve scaled to the ceiling (peak c, K = 1.5 c) */
        int32_t K = (TBC_CEIL - (int32_t)tbc_extra - tbr_mxh) * 3 / 2, kq = (int32_t)(1073741824u / (uint32_t)K);
        tbr_rbeg(&tbr_rdr, (TBR_DG * (int32_t)TBR_MXG[tbr_mixv[TBR_MX_DR] & 127u]) >> 12, n);   /* v2.2.8 RADIO MIX DRUMS, before the ceiling (64: TBR_DG) */
        for (l = 0; l < n; l++) {
            int32_t g = tbr_rdr.acc >> 8, x, a, a3;
            tbr_rdr.acc += tbr_rdr.st;
            x = g <= TBR_DG ? (bus[l] * g) >> 12 : ((bus[l] >> 1) * g) >> 11;   /* (a boost: one bit down first, no overflow) */
            if (x > K) x = K;
            if (x < -K) x = -K;
            a = (x * kq) >> 15; a3 = (((a * a) >> 15) * a) >> 15;      /* Q15 of K: a - a^3 / 3 */
            bus[l] = ((a - a3 / 3) * K) >> 15;
        }
    }
}
#ifdef TBR_VIS_C1                                /* v2.2: the RADIO visualizer's frames on core 1 (the hook: tb303_large.c) */
#define TBR_VIS_X 116
#define TBR_VIS_Y 128
#define TBR_VIS_W 120
#define TBR_VIS_H 44
static uint16_t tbr_vis_fb[2][TBR_VIS_W * TBR_VIS_H];
static volatile uint8_t tbr_vis_front, tbr_vis_want, tbr_vis_frame;
static void tbr_vis_c1(uint32_t t0);                 /* the design's renderer (core 1) */
#endif
static int tbd_any_voice(void);
static volatile uint8_t t101_run;               /* v2.2.9 SH-101 voice (tb303_sh101.c; core 1 renders it after the pad) */
static int32_t t101_bus[256];
static void t101_mix(int32_t *bus, uint32_t n);
static void tbd_job(uint32_t n)                  /* core 1: drums, then the pad (v1.7). Pad off: drums_mix only, as v1.6. */
{
#ifndef DINGHY_HOST
    uint32_t t0 = fm1_c1_ticks();
#endif
    if (tbd_set.on || tbd.nh || tbd_any_voice()) drums_mix(tbd_bus, n);
    if (tbp_set.on) tbp_mix(tbp_bus, n);
    if (t101_run) t101_mix(t101_bus, n);
#ifndef DINGHY_HOST
#ifdef TBR_VIS_C1
    if (tbr_vis_want) tbr_vis_c1(t0);           /* v2.2 hook: the RADIO visualizer's slice, after the audio work (tb303_large.c); counted in core 1's CPU */
#endif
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
/* ---- v2.2 COMP: the 303-bus compressor (FX 3/3 "COMP"; RADIO forces it on) and, in RADIO only, a slow level ride. THE 303 ONLY: it runs on out[2i] right after the
 * EQ, before the kick DUCK, the pad, the FX and the drums, so nothing the 303 does can move the drums. Peak follower (attack ~1 ms, release ~100 ms per sample) ->
 * soft-knee 3:1 above TBC_THR (a 1-octave knee, 6 dB, in log2 units from clz and a corrected 8-bit mantissa) -> a gain smoothed 3 ms down / 93 ms up. The curve is
 * computed every 4th sample. RADIO's ride (tbc.gl, Q12): a 0.75 s mean of |303| compared with TBC_TGT; below it the 303 is lifted up to +6 dB at 0.37 s per step (gated:
 * it holds in rests, and the 303-out half bar), above it the compressor alone acts. The comp is a pure function of the 303: its state is only 7 words. */
#ifndef TBC_THR
#define TBC_THR 16384                            /* the peak threshold (-6 dBFS); the 303's 100 ms peaks sit at -4.5..-5.7 dBFS median, +0.5..+3 at the top */
#endif
#ifndef TBC_TGT
#define TBC_TGT 4400                             /* RADIO's ride: the 0.75 s mean |303| it steers to (-17.5 dBFS; the show median stays where it was, -14.9 LUFS) */
#endif
#define TBC_GATE 1200                            /* mean |303| below this (-28.7 dBFS): the ride holds */
static struct { int32_t pe, g, m, gl; uint32_t k; } tbc_s = {0, 32767, 0, 4096, 32767};
static inline __attribute__((always_inline)) int32_t tbc_l2(uint32_t v)   /* log2(v) in Q8 (v >= 1), error < 0.01 octave */
{
    uint32_t n = 31u - (uint32_t)__builtin_clz(v), m = (v << (31u - n) >> 23) & 255u;
    return (int32_t)(n * 256u + m + ((m * (256u - m) * 89u) >> 16));
}
__attribute__((noinline)) static int32_t tbc_curve(int32_t pe)   /* Q15 gain for a peak of pe (Q15 samples) */
{
    int32_t x, red, ri, rf;
    if (pe < TBC_THR / 2) return 32767;
    x = tbc_l2((uint32_t)pe) - tbc_l2(TBC_THR);   /* octaves over the threshold, Q8 */
    if (x <= -128) return 32767;
    red = x < 128 ? (171 * (x + 128) * (x + 128)) >> 9 : 171 * x;   /* 2/3 of x, soft over +-0.5 octave (Q16 of an octave: x 256 x 171 / 256) */
    red >>= 8;                                   /* Q8 octaves of reduction */
    ri = red >> 8; rf = red & 255;
    if (ri > 13) return 0;
    if (!rf) return 32767 >> ri;
    return (int32_t)(tb_exp2f((uint32_t)(256 - rf) << 8) >> (ri + 2));
}
#define TBC_GOA_HEAD 0                           /* v2.2.7: GOA's extra half dB (v2.2.5, 1500) is part of the common head now */
#define TBC_RADIO_HEAD 4500                      /* v2.2.7: ceiling 22300 (-3.7 dBFS) for every RADIO style (v2.2.6: 3000, GOA 4500) */
#define TBC_KNEE 2048
/* COMP on: what is left of the ceiling after the drums goes to the 303 (and pad / FX): a soft knee, then a hold. The drums are never touched (d is added after). */
static inline __attribute__((always_inline)) int32_t tbc_cap(int32_t x, int32_t d)
{
    int32_t c = TBC_CEIL - (int32_t)tbc_extra - tbr_mxh, u = c - d, l = -c - d, t;
    if (x > u - TBC_KNEE) { t = x - (u - TBC_KNEE); x = t >= 2 * TBC_KNEE ? u : x - ((t * t) >> 13); }
    else if (x < l + TBC_KNEE) { t = (l + TBC_KNEE) - x; x = t >= 2 * TBC_KNEE ? l : x + ((t * t) >> 13); }
    return x;
}
__attribute__((noinline)) static void tb_comp(int32_t *out, uint32_t n, int ride)
{
    uint32_t i;
#if TBR_TIER
    if (ride) tbr_rbeg(&tbr_r303, (((TBR_T303 * (int32_t)TBR_MXG[tbr_mixv[TBR_MX_303] & 127u]) >> 12) * tbr_g303) >> 12, n);   /* v2.2.14: x the tier's 303 level (4096: as v2.2.13) */
#else
    if (ride) tbr_rbeg(&tbr_r303, (TBR_T303 * (int32_t)TBR_MXG[tbr_mixv[TBR_MX_303] & 127u]) >> 12, n);   /* v2.2.8 (64: TBR_T303) */
#endif
    for (i = 0; i < n; i++) {
        int32_t x = out[2u * i], a, gt;
        if (ride) x = (int32_t)(((int64_t)x * tbc_s.gl) >> 12);
        a = x < 0 ? -x : x;
        if (a > tbc_s.pe) tbc_s.pe += (a - tbc_s.pe) >> 2; else tbc_s.pe -= (tbc_s.pe >> 10) + 1;
        if (tbc_s.pe < 0) tbc_s.pe = 0;
        if ((i & 3u) == 0) tbc_s.k = (uint32_t)tbc_curve(tbc_s.pe);
        gt = (int32_t)tbc_s.k;
        if (gt < tbc_s.g) tbc_s.g -= (tbc_s.g - gt) >> 7; else tbc_s.g += ((gt - tbc_s.g) >> 12) + (tbc_s.g < gt);
        out[2u * i] = (int32_t)(((int64_t)x * tbc_s.g) >> 15);
        if (ride) { out[2u * i] = (out[2u * i] * (tbr_r303.acc >> 8)) >> 12; tbr_r303.acc += tbr_r303.st; }   /* v2.2.7 RADIO: the 303 -4 dB after the comp (the follower and the ride above saw the untrimmed 303); v2.2.8 x RADIO MIX 303 */
        tbc_s.m += ((a << 8) - tbc_s.m) >> 15;
        if ((i & 255u) == 255u) {                /* 5.8 ms: the ride */
            int32_t m = tbc_s.m >> 8, tg = 4096;
            if (ride && m >= TBC_GATE) { tg = (int32_t)((int64_t)TBC_TGT * tbc_s.gl / m); if (tg < 4096) tg = 4096; if (tg > 8192) tg = 8192; }   /* (m is of the leveled 303: TGT / (m / gl)) */
            if (!ride || m >= TBC_GATE) tbc_s.gl += (tg - tbc_s.gl) >> 8;   /* (1.5 s; in a rest it holds, off it eases back to 1) */
        }
    }
}
static struct { int32_t duck, duck_t, gate, gctr, glen, pe; uint8_t gpar, gopen; } tbx;
/* v2.2 PAD DUCK: GHOST under the 303. A follower on |303| (after the EQ, the kick DUCK and the GATE; before the delay / reverb), x256:
 * attack 256 samples (5.8 ms), release 6554 samples (149 ms). The cut = depth(PAD DUCK) x min(level / 2^TBX_PD_EF, 1); depth: -12 dB at
 * 127, even in dB along the knob (0 / -3 / -6 / -9 / -12 dB at 0 / 32 / 64 / 96 / 128, straight lines between). */
#define TBX_PD_EF 14
static const uint16_t TBX_PD[5] = {0, 9598, 16384, 21183, 24576};   /* 32768 x (1 - 2^(-k/2)) */
#ifdef DINGHY_HOST
static int tb_padonly;
#endif
__attribute__((noinline)) static void tb_mix(int32_t *out, const int32_t *bus, uint32_t n, int drums, int pads, int sh)
{
    uint32_t i, h = 0, s = 0;
    int32_t depth = (tb_comp_force && !tbr_mixv[TBR_MX_DR]) ? 0 : (int32_t)tbd_set.duck * 200, glen = (int32_t)(tbc_step_q8() >> 9);   /* DUCK up to -12 dB; half a 16th */
    int fx = tbd_set.duck || tbd_set.gate || tbx.duck || tbx.gate != 0;
    uint32_t pv = tbd_set.pduck, pj = pv >> 5;
    int32_t pdr = pads && pv ? TBX_PD[pj] + (((int32_t)TBX_PD[pj + 1u] - TBX_PD[pj]) * (int32_t)(pv & 31u) >> 5) : 0;   /* PAD DUCK depth */
    int cmp = tbfx_set.comp || tb_comp_force || tbc_s.g < 32767 || tbc_s.gl != 4096;   /* v2.2 COMP: the 303 compressor (RADIO: always, + its ride) */
    int32_t pst = TBR_PST[tbp_ps & 7u];              /* v2.2.7 RADIO: the pad's trim for the song's play style */
    if (tb_comp_force) {                             /* v2.2.8: a boost clips harder (more true-peak overshoot): lower the ceiling with the largest boost */
        int32_t m = tbr_mixv[TBR_MX_DR], t;
        if (tbr_mixv[TBR_MX_303] > m) m = tbr_mixv[TBR_MX_303];
        if (tbr_mixv[TBR_MX_PAD] > m) m = tbr_mixv[TBR_MX_PAD];
        t = m > 64 ? 1500 * (m - 64) / 63 - tbr_mxh : -tbr_mxh;
        tbr_mxh += t > 32 ? 32 : t < -32 ? -32 : t;
    } else tbr_mxh = 0;
#if TBR_TIER
    if (tb_comp_force) { tbr_rbeg(&tbr_rpad, TBR_MXG[tbr_mixv[TBR_MX_PAD] & 127u], n); tbr_rbeg(&tbr_r101, ((int32_t)TBR_MXG[tbr_mixv[TBR_MX_101] & 127u] * tbr_g101) >> 12, n); }   /* v2.2.14: x the tier's 101 level */
#else
    if (tb_comp_force) { tbr_rbeg(&tbr_rpad, TBR_MXG[tbr_mixv[TBR_MX_PAD] & 127u], n); tbr_rbeg(&tbr_r101, TBR_MXG[tbr_mixv[TBR_MX_101] & 127u], n); }   /* (v2.2.12: and RADIO's 101 LEVEL; 64 = 4096, not applied) */   /* v2.2.8 RADIO MIX PAD, after the style's trim (64: 4096, not applied) */
#endif
    if (!pdr) tbx.pe = 0;
    tbfx_block(n);                                   /* v2.0: coefficients on change, tails, the delay time */
    if (tbeq_on) tbeq_run(out, n);                   /* v2.0: the 303 EQ, right after the voice (flat: not run) */
    if (cmp) tb_comp(out, n, tb_comp_force);
    if (!drums && !fx && !pads && !sh && !(tbf.dlive | tbf.rlive)) {
        for (i = 0; i < n; i++) { int32_t o = cmp ? tbc_cap(out[2u * i], 0) : tb_limit(out[2u * i]); out[2u * i] = o; out[2u * i + 1u] = o; }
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
            if (pads) {                                  /* v1.7: pad bus; v2.2: under the kick as deep as the 303, and PAD DUCK */
                p = tbp_bus[i];
                if (tb_comp_force) {                     /* v2.2.7 RADIO: the pad -3 dB and the play style's trim (behind the 303) */
                    int32_t gp = tbr_rpad.acc >> 8;
                    tbr_rpad.acc += tbr_rpad.st;
                    p = (p * pst) >> 12;
                    if (gp != 4096) p = (p * gp) >> 12;   /* v2.2.8 RADIO MIX PAD */
                }
                if (tbx.duck) p = (p * (32767 - tbx.duck)) >> 15;
                if (pdr) {
                    int32_t a = (o < 0 ? -o : o) << 8, f;
                    if (a > tbx.pe) tbx.pe += (a - tbx.pe) >> 8; else tbx.pe -= (tbx.pe >> 13) + (tbx.pe >> 15);
                    f = tbx.pe >> 8;
                    if (f > (1 << TBX_PD_EF)) f = 1 << TBX_PD_EF;
                    p = (p * (32767 - ((pdr * f) >> TBX_PD_EF))) >> 15;
                }
            }
            if (tbf.dlive | tbf.rlive) tbfx_apply(&o, p);   /* v2.0 delay: 303 only. reverb: 303 send + pad send. drums dry */
            if (pads) o += p;
        }
        if (sh) {
            int32_t q = t101_bus[i];
            if (tb_comp_force) { int32_t g1 = tbr_r101.acc >> 8; tbr_r101.acc += tbr_r101.st; if (g1 != 4096) q = (q * g1) >> 12; }   /* v2.2.12 RADIO MIX 101 LEVEL (0 = mute; 64 = as 2dc66cf, sample for sample) */
            if (tbx.duck) q = (q * (32767 - tbx.duck)) >> 15; o += q;
        }   /* v2.2.9 SH-101: dry, under the kick's DUCK like the pad */
#ifdef DINGHY_HOST
        if (!tb_padonly)
#endif
        if (cmp) { int32_t d = drums ? bus[i] : 0; o = tbc_cap(o, d) + d; if (o > 32767) o = 32767; if (o < -32767) o = -32767; }   /* COMP: the 303 side takes the limiting, the drums go through as they are */
        else {
        if (drums) o += bus[i];
#ifdef DINGHY_HOST
        if (!tb_padonly)
#endif
        o = tb_limit(o);
        }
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
