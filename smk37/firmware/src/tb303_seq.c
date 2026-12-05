/* SPDX-License-Identifier: GPL-3.0-only */
/* TB-303 sequencer [8] and random acid pattern generator.
 * Clock: 24 ppqn, 6 ticks a 1/16 step (triplet mode 8 ticks), run in half ticks so the gate can fall at 3.5 ticks
 * (RW-S). Pattern = the 303's two memories: a TIME row (NOTE / TIE / REST per step, 1..16 steps; triplet 1..15) and a
 * PITCH list consumed by NOTE steps only (CHOICE for the UNVERIFIED pointer rule [8.3]); each pitch entry carries
 * key 0..12 (C..C), octave down/mid/up, ACCENT and SLIDE (accent and slide belong to the note, OM [8.3]).
 * Gate [8.4][7.2]: rises at tick 0 of a NOTE step, falls at tick 3.5 of the note's last step (NOTE + its TIEs), unless
 * the note has SLIDE and the next step is a NOTE: then the gate stays high, the next note is not retriggered and the
 * C35 glide runs during that next note (it starts at the next step's tick 0). Slide into a REST does nothing; slide
 * between equal pitches is a tie (same CV, gate held); slide works across the pattern boundary (the lookahead reads
 * the pattern that plays next). Runs in the audio ISR between render chunks (app_audio), sample-exact. */
#ifndef TB303_SEQ_C
#define TB303_SEQ_C
#include <stdint.h>

enum { TB_REST = 0, TB_NOTE = 1, TB_TIE = 2 };
#define TBP_KEY(p) ((p) & 15u)
#define TBP_OCT(p) (((p) >> 4) & 3u)          /* 0 down, 1 mid, 2 up */
#define TBP_ACC 0x40u
#define TBP_SLD 0x80u
#define TBP_MAKE(k, o, a, s) ((uint8_t)((k) | (o) << 4 | ((a) ? TBP_ACC : 0) | ((s) ? TBP_SLD : 0)))
#define TB_NPAT 16u

typedef struct {
    uint8_t len;            /* steps 1..16 (triplet 1..15) */
    uint8_t trip;           /* triplet mode */
    uint8_t time[16];
    uint8_t pitch[16];
} tb_pat_t;

typedef struct {
    tb_pat_t pat[TB_NPAT];
    uint8_t cur, next;      /* playing pattern; queued pattern (applied at the pattern end, as the 303) */
    int8_t transpose;       /* semitones, -12..+12 */
    uint8_t tempo;          /* BPM 40..300 is tempo_bpm; stored separately */
} tb_bank_t;

static tb_bank_t tb_bank;
static volatile uint16_t tb_bpm = 125;
static volatile uint8_t tb_run_req, tb_stop_req;    /* main loop -> ISR */

static struct {
    uint8_t running, step, pp, ht, note_on, note_slide, cur_pat;
    uint32_t acc_q16, per_q16;  /* samples to the next half tick (Q16) */
    int8_t pitch_ix;            /* pitch entry sounding (-1 none) */
    uint8_t play_step;          /* for the UI: the step now */
} tbs;

/* v1.4: one block's sequencer events, planned before the render (tb_seq_plan), applied between render chunks at their
 * sample offsets (tb_block_render). Same positions and order as v1.3's interleaved loop, so the 303 is bit-identical;
 * knowing the step times before the render lets core 1 render the drums for the same half in parallel. */
#define TB_EVQ 48u
enum { TBE_NOTE = 1, TBE_GATEOFF = 2 };
typedef struct { uint16_t off; uint8_t kind, acc, slid, pad[3]; int32_t cv; } tb_ev_t;
static tb_ev_t tb_ev[TB_EVQ];
static uint32_t tb_nev, tb_ev_off;      /* events this block; the offset the plan is at */
static uint8_t tb_planning;             /* 1 while tb_seq_plan runs: voice calls are queued, not applied */
#ifndef TB_SEQ_STEP_HOOK
#define TB_SEQ_STEP_HOOK(off) ((void)0)  /* (the drum lane counts the 303's steps: tb303_drums.c) */
#endif
#ifndef TB_SEQ_START_HOOK
#define TB_SEQ_START_HOOK() ((void)0)
#endif
#ifndef TB_SEQ_WRAP_HOOK
#define TB_SEQ_WRAP_HOOK() ((void)0)   /* v1.8: EVOLVE / AUTO applies a queued pattern at the cycle end */
#endif
static void tb_ev_put(uint8_t kind, int32_t cv, int acc, int slid)
{
    tb_ev_t *e;
    if (tb_nev >= TB_EVQ) return;
    e = &tb_ev[tb_nev++];
    e->off = (uint16_t)tb_ev_off; e->kind = kind; e->cv = cv; e->acc = (uint8_t)(acc != 0); e->slid = (uint8_t)(slid != 0);
}
static void tb_sq_note(int32_t cv, int acc, int slid) { if (tb_planning) tb_ev_put(TBE_NOTE, cv, acc, slid); else tb_note(cv, acc, slid); }
static void tb_sq_gate_off(void) { if (tb_planning) tb_ev_put(TBE_GATEOFF, 0, 0, 0); else tb_gate_off(); }

/* the pitch index each step plays (NOTE steps consume the list in order) */
static int tb_pitch_index(const tb_pat_t *p, uint32_t step)
{
    uint32_t i;
    int k = 0;
    if (p->time[step] != TB_NOTE) return -1;
    for (i = 0; i < step; i++) k += p->time[i] == TB_NOTE;
    return k;
}
static int32_t tb_cv_of(uint8_t pe)
{
    int32_t key = (int32_t)TBP_KEY(pe), oct = (int32_t)TBP_OCT(pe) - 1;
    if (key > 12) key = 12;
    return TB_CV_LOWC_Q16 + oct * 65536 + (key + tb_bank.transpose) * 65536 / 12;
}
static uint32_t tb_ht_per_step(const tb_pat_t *p) { return p->trip ? 16u : 12u; }
static uint32_t tb_gateoff_ht(const tb_pat_t *p) { return p->trip ? 9u : 7u; }   /* 3.5 of 6; triplet CHOICE 4.5 of 8 */
__attribute__((noinline)) static uint32_t tb_len(const tb_pat_t *p)
{
    uint32_t n = p->len, mx = p->trip ? 15u : 16u;
    return n < 1u ? 1u : n > mx ? mx : n;
}
static void tb_seq_tempo(void)
{
    uint32_t bpm = tb_bpm < 40u ? 40u : tb_bpm > 300u ? 300u : tb_bpm;
    /* samples per half tick = FS * 60 / (bpm * 48), Q16 */
    tbs.per_q16 = 3612672000u / bpm;        /* 44100 * 60 / 48 = 55125 exactly; x 65536 fits 32 bits (no 64-bit divide) */
}
/* the next step after the current one, possibly in the queued pattern (wrap) */
static uint8_t tb_next_time(void)
{
    const tb_pat_t *p = &tb_bank.pat[tbs.cur_pat];
    if (tbs.step + 1u < tb_len(p)) return p->time[tbs.step + 1u];
    return tb_bank.pat[tb_bank.next < TB_NPAT ? tb_bank.next : tbs.cur_pat].time[0];
}
static void tb_step_start(void)
{
    const tb_pat_t *p = &tb_bank.pat[tbs.cur_pat];
    uint8_t t = p->time[tbs.step];
    tbs.play_step = tbs.step;
    TB_SEQ_STEP_HOOK(tb_ev_off);
    if (tbs.step == 0) tbs.pp = 0;
    if (t == TB_NOTE) {
        uint8_t pe = p->pitch[tbs.pp & 15u];
        int slid = tbs.note_on && tbs.note_slide;
        tbs.pitch_ix = (int8_t)(tbs.pp & 15u);
        tbs.pp++;
        tb_sq_note(tb_cv_of(pe), (pe & TBP_ACC) != 0, slid);
        tbs.note_on = 1;
        tbs.note_slide = (pe & TBP_SLD) != 0;
    } else if (t == TB_REST) {
        tbs.note_on = 0;
        tbs.note_slide = 0;
        tbs.pitch_ix = -1;
    }   /* TIE: the note (if any) goes on */
}
__attribute__((minsize)) static void tb_half_tick(void)
{
    const tb_pat_t *p = &tb_bank.pat[tbs.cur_pat];
    if (tbs.ht == 0)
        tb_step_start();
    if (tbs.ht == tb_gateoff_ht(p) && tbs.note_on) {
        uint8_t nt = tb_next_time();
        int keep = nt == TB_TIE || (tbs.note_slide && nt == TB_NOTE);
        if (!keep) { tb_sq_gate_off(); tbs.note_on = 0; tbs.note_slide = 0; }
    }
    if (++tbs.ht >= tb_ht_per_step(p)) {
        tbs.ht = 0;
        if (++tbs.step >= tb_len(p)) {
            tbs.step = 0;
            if (tb_bank.next < TB_NPAT) { tbs.cur_pat = tb_bank.next; tb_bank.cur = tb_bank.next; tb_bank.next = 0xFF; }
            TB_SEQ_WRAP_HOOK();
        }
    }
}
__attribute__((minsize)) static void tb_seq_start(void)
{
    tb_seq_tempo();
    tbs.running = 1; tbs.step = 0; tbs.ht = 0; tbs.pp = 0; tbs.acc_q16 = 0;
    tbs.note_on = 0; tbs.note_slide = 0; tbs.pitch_ix = -1;
    tbs.cur_pat = tb_bank.cur < TB_NPAT ? tb_bank.cur : 0;
    if (tb_bank.next < TB_NPAT) { tbs.cur_pat = tb_bank.next; tb_bank.cur = tb_bank.next; tb_bank.next = 0xFF; }
    TB_SEQ_START_HOOK();
    tb_half_tick();                         /* step 1 starts now (tick 0), not one half tick later */
}
__attribute__((noinline)) static void tb_seq_stop(void)
{
    tbs.running = 0;
    tb_sq_gate_off();
    tbs.note_on = 0;
    tbs.pitch_ix = -1;
}
/* samples until the next sequencer event (at most n) */
static uint32_t tb_seq_until(uint32_t n)
{
    uint32_t k;
    if (!tbs.running) return n;
    k = (tbs.per_q16 - tbs.acc_q16 + 65535u) >> 16;
    if (k == 0) k = 1;
    return k < n ? k : n;
}
static void tb_seq_advance(uint32_t ran)
{
    if (!tbs.running) return;
    tbs.acc_q16 += ran << 16;
    while (tbs.acc_q16 >= tbs.per_q16) {
        tbs.acc_q16 -= tbs.per_q16;
        tb_half_tick();
        tb_seq_tempo();
    }
}

/* v1.4 plan (internal clock): the sequencer's events for the next n samples, at the offsets v1.3 applied them */
static void tb_seq_plan_int(uint32_t n)
{
    uint32_t done = 0;
    while (done < n && tbs.running) {
        uint32_t k = tb_seq_until(n - done);
        tb_ev_off = done + k;               /* (an event at n is applied after the last chunk, as v1.3 did) */
        tb_seq_advance(k);
        done += k;
    }
}
static void tb_ev_apply(const tb_ev_t *e)
{
    if (e->kind == TBE_NOTE) tb_note(e->cv, e->acc, e->slid);
    else tb_gate_off();
}
/* the render: chunks split at every planned event and every envelope event (sample-exact timing) */
static void tb_block_render(int32_t *out, uint32_t n)
{
    uint32_t done = 0, e = 0;
    while (e < tb_nev && tb_ev[e].off == 0) tb_ev_apply(&tb_ev[e++]);
    while (done < n) {
        uint32_t lim = (e < tb_nev ? tb_ev[e].off : n) - done, run = tb_voice_until(lim);
        tb303_render(out + 2u * done, run);
        tb_voice_advance(run);
        done += run;
        while (e < tb_nev && tb_ev[e].off <= done) tb_ev_apply(&tb_ev[e++]);
    }
}
/* events before the block's plan (start/stop requests at offset 0) belong to the plan too */
static void tb_plan_begin(void) { tb_nev = 0; tb_ev_off = 0; tb_planning = 1; }
static void tb_plan_end(void) { tb_planning = 0; }
/* v1.3-compatible one-call block (host tests): plan with the internal clock, then render */
static void tb_block(int32_t *out, uint32_t n)
{
    tb_plan_begin();
    tb_seq_plan_int(n);
    tb_plan_end();
    tb_block_render(out, n);
}

/* ---------------- random acid generator ----------------
 * Builds a 303-language pattern (time row + pitch list with accent / slide) that grooves like the classic acid lines:
 *  1. Time row: step 0 is always a NOTE (the one). Each other step is a NOTE with probability `dens`, raised on the
 *     8th-note grid (even steps) and lowered on the last 16th of each beat; otherwise a TIE (only right after a
 *     NOTE/TIE, at most 2 in a row, probability `tie`) or a REST. No more than 3 silent steps in a row.
 *  2. Pitches: from the chosen scale over the root. The root dominates (weight 6), then the fifth and the minor
 *     seventh / octave (weights by scale degree table), the rest equal. Octave: mostly middle; up with probability
 *     `oct` (more likely right after a root, the classic octave jump), down with oct/3.
 *  3. Phrase: with 50 % the second half repeats the first half's pitches with one or two notes re-rolled
 *     (call-and-answer repetition), otherwise all notes are free.
 *  4. Accent with probability `acc` per note (x1.5 on the beat, x0.5 on the 2nd 16th); never 3 accents in a row.
 *  5. Slide with probability `sld` per note, x2 when the next note differs by an octave (the squelchy octave slide),
 *     never on a note followed by a REST (it would do nothing), never 3 in a row.
 *  PRNG: xorshift32, seed shown on screen (same seed + settings = same pattern). */
typedef struct { uint8_t scale, root, dens, acc, sld, oct, tie, len; } tb_gen_t;
enum { TBS_MINPENT, TBS_MINOR, TBS_PHRYG, TBS_DORIAN, TBS_BLUES, TBS_ACID, TBS_PHRYGDOM, TBS_N };
static const char *const TB_SCALE_NAME[TBS_N] = {"MIN PENT", "MINOR", "PHRYGIAN", "DORIAN", "BLUES", "ACID", "PHRYG DOM"};
/* semitone sets (<= 8) and the weight of each degree */
static const uint8_t TB_SCALES[TBS_N][9] = {
    {5, 0, 3, 5, 7, 10},
    {7, 0, 2, 3, 5, 7, 8, 10},
    {7, 0, 1, 3, 5, 7, 8, 10},
    {7, 0, 2, 3, 5, 7, 9, 10},
    {6, 0, 3, 5, 6, 7, 10},
    {5, 0, 1, 3, 7, 10},           /* root, b2, b3, 5, b7: the Phuture / Hardfloor colours */
    {7, 0, 1, 4, 5, 7, 8, 10},     /* v2.2.6 PHRYGIAN DOMINANT: 1 b2 3 4 5 b6 b7 (Acid Baba: F with b2, major 3rd, b7) */
};
static uint32_t tb_rng = 0x303u;
__attribute__((noinline)) static uint32_t tb_rand(void) { uint32_t x = tb_rng; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return tb_rng = x ? x : 0x303u; }
static uint32_t tb_pct(uint32_t pct) { return (tb_rand() % 100u) < pct; }   /* 1 with probability pct % */
__attribute__((minsize)) static uint8_t tb_gen_pitch(const tb_gen_t *g, int after_root)
{
    const uint8_t *sc = TB_SCALES[g->scale < TBS_N ? g->scale : 0];
    uint32_t n = sc[0], r = tb_rand() % (n + 10u), deg, semi, oct = 1, key;
    if (r < 6u) deg = 0;                              /* root, weight 6 */
    else if (r < 9u) { for (deg = 0; deg + 1u < n && sc[1u + deg] != 7u; deg++) {} }   /* the fifth (7 semitones; every set has it), weight 3 */
    else if (r < 10u) deg = n - 1u;                    /* the seventh, weight 1 */
    else deg = r - 10u;                               /* any degree, weight 1 each */
    semi = sc[1u + deg] + g->root % 12u;
    if (tb_pct(after_root ? g->oct * 3u / 2u : g->oct)) oct = 2;
    else if (tb_pct(g->oct / 3u)) oct = 0;
    key = semi;
    if (key > 12u) { key -= 12u; if (oct < 2u) oct++; }   /* keep the key 0..12, carry into the octave */
    return TBP_MAKE(key, oct, 0, 0);
}
__attribute__((minsize)) static void tb_generate(tb_pat_t *p, const tb_gen_t *g, uint32_t seed)
{
    uint32_t i, n = g->len < 1u ? 16u : g->len > 16u ? 16u : g->len, rests = 0, ties = 0, notes = 0, acc_run = 0, sld_run = 0;
    int prev_root = 0;
    tb_rng = seed ? seed : 0x303u;
    p->len = (uint8_t)n;
    p->trip = 0;
    for (i = 0; i < 16u; i++) { p->time[i] = TB_REST; p->pitch[i] = TBP_MAKE(0, 1, 0, 0); }
    for (i = 0; i < n; i++) {
        uint32_t d = g->dens;
        if (i == 0) { p->time[i] = TB_NOTE; notes++; rests = 0; ties = 0; continue; }
        if ((i & 1u) == 0) d = d + (100u - d) / 3u;       /* the 8th grid */
        if ((i & 3u) == 3u) d = d * 2u / 3u;              /* the last 16th of a beat: lighter */
        if (rests >= 3u || tb_pct(d)) { p->time[i] = TB_NOTE; notes++; rests = 0; ties = 0; }
        else if (p->time[i - 1] != TB_REST && ties < 2u && tb_pct(g->tie)) { p->time[i] = TB_TIE; ties++; }
        else { p->time[i] = TB_REST; rests++; ties = 0; }
    }
    if (notes > 16u) notes = 16u;
    for (i = 0; i < notes; i++) {
        uint8_t pe = tb_gen_pitch(g, prev_root);
        prev_root = TBP_KEY(pe) == g->root % 12u;
        p->pitch[i] = pe;
    }
    if (notes >= 4u && tb_pct(50)) {                      /* phrase repetition: answer = call with 1-2 changes */
        uint32_t h = notes / 2u, ch = 1u + tb_rand() % 2u;
        for (i = 0; i < h && h + i < notes; i++) p->pitch[h + i] = p->pitch[i];
        while (ch--) p->pitch[h + tb_rand() % (notes - h)] = tb_gen_pitch(g, 0);
    }
    /* accents and slides, by the step each note sits on */
    {
        uint32_t k = 0;
        for (i = 0; i < n; i++) {
            uint32_t a, s, j, nt;
            uint8_t *pe;
            if (p->time[i] != TB_NOTE) continue;
            pe = &p->pitch[k];
            a = g->acc;
            if ((i & 3u) == 0) a = a * 3u / 2u;
            if ((i & 3u) == 1) a /= 2u;
            if (acc_run < 2u && tb_pct(a)) { *pe |= TBP_ACC; acc_run++; } else acc_run = 0;
            for (j = i + 1u; j < n && p->time[j] == TB_TIE; j++) {}
            nt = j < n ? p->time[j] : p->time[0];          /* what follows the note (wraps) */
            s = g->sld;
            if (nt == TB_NOTE && k + 1u < notes && TBP_OCT(p->pitch[k + 1u]) != TBP_OCT(*pe)) s *= 2u;
            if (nt == TB_NOTE && sld_run < 2u && tb_pct(s)) { *pe |= TBP_SLD; sld_run++; } else sld_run = 0;
            k++;
        }
    }
}

/* v1.8 EVOLVE: nudge a few pitches by one scale degree, keep the TIME row. Ornament (~1 in 4): one accent,
 * slide (only into a NOTE) or octave. Does not touch tb_seed. */
static int tb_evo_abs(uint8_t pe)
{
    uint32_t o = TBP_OCT(pe), k = TBP_KEY(pe);
    int a = (int)(o * 12u + k);
    if (a < 0) a = 0;
    if (a > 36) a = 36;
    return a;
}
static uint8_t tb_evo_from_abs(int a, uint8_t acc, uint8_t sld)
{
    uint32_t o, k;
    if (a < 0) a = 0;
    if (a > 36) a = 36;
    if (a < 12) { o = 0; k = (uint32_t)a; }
    else if (a < 24) { o = 1; k = (uint32_t)(a - 12); }
    else { o = 2; k = (uint32_t)(a - 24); }
    return TBP_MAKE(k, o, acc, sld);
}
__attribute__((minsize)) static int tb_evo_degree(int pc, const tb_gen_t *g, int *n_out)
{
    const uint8_t *sc = TB_SCALES[g->scale < TBS_N ? g->scale : 0];
    uint32_t n = sc[0], i, root = g->root % 12u, d, best_i = 0, best = 12u;
    int iv = (pc - (int)root) % 12;
    if (iv < 0) iv += 12;
    for (i = 0; i < n; i++) {
        d = (uint32_t)(sc[1u + i] > (uint8_t)iv ? sc[1u + i] - (uint8_t)iv : (uint8_t)iv - sc[1u + i]);
        if (d > 6u) d = 12u - d;
        if (d < best) { best = d; best_i = i; }
    }
    if (n_out) *n_out = (int)n;
    return best == 0u ? (int)best_i : -(int)best_i - 1;   /* >=0 in-scale index, <0 snap to -(idx+1) */
}
__attribute__((minsize)) static uint8_t tb_evo_neighbor(uint8_t pe, const tb_gen_t *g, int dir)
{
    uint8_t acc = (uint8_t)(pe & TBP_ACC), sld = (uint8_t)(pe & TBP_SLD);
    int abs = tb_evo_abs(pe), n = 0, deg, pc, iv, neu;
    const uint8_t *sc = TB_SCALES[g->scale < TBS_N ? g->scale : 0];
    uint32_t root = g->root % 12u;
    pc = ((abs % 12) + 12) % 12;
    deg = tb_evo_degree(pc, g, &n);
    if (n <= 0) return pe;
    if (deg < 0) {                                                /* out of scale: snap to the nearest degree, that is the change */
        deg = -deg - 1;
        iv = (int)((sc[1u + (uint32_t)deg] + root) % 12u);
        neu = abs - (abs % 12) + iv;
        if (neu - abs > 6) neu -= 12;
        if (abs - neu > 6) neu += 12;
        if (neu < 0) neu = 0;
        if (neu > 36) neu = 36;
        return tb_evo_from_abs(neu, acc, sld);
    }
    deg += dir;
    if (deg < 0) { deg = n - 1; abs -= 12; }
    else if (deg >= n) { deg = 0; abs += 12; }
    iv = (int)((sc[1u + (uint32_t)deg] + root) % 12u);
    neu = abs - (abs % 12) + iv;
    /* after an octave carry the residue of abs may not match; fix a 12-wide jump the wrong way */
    if (neu - abs > 14) neu -= 12;
    if (abs - neu > 14) neu += 12;
    if (neu < 0 || neu > 36) return pe;                           /* would leave the 303's three octaves */
    return tb_evo_from_abs(neu, acc, sld);
}
__attribute__((minsize)) static uint32_t tb_evo_nnotes(const tb_pat_t *p)
{
    uint32_t i, n = 0, len = tb_len(p);
    for (i = 0; i < len; i++) if (p->time[i] == TB_NOTE) n++;
    return n > 16u ? 16u : n;
}
__attribute__((minsize)) static void tb_evolve(tb_pat_t *p, const tb_gen_t *g, uint32_t want)
{
    uint32_t notes = tb_evo_nnotes(p), i, j, t;
    uint8_t idx[16];
    if (want < 1u) want = 1u;
    if (want > 4u) want = 4u;
    if (notes == 0u) return;
    if (want > notes) want = notes;
    for (i = 0; i < notes; i++) idx[i] = (uint8_t)i;
    for (i = 0; i < want; i++) {                                  /* pick distinct notes */
        j = i + tb_rand() % (notes - i);
        t = idx[i]; idx[i] = idx[j]; idx[j] = (uint8_t)t;
        p->pitch[idx[i]] = tb_evo_neighbor(p->pitch[idx[i]], g, tb_rand() & 1u ? 1 : -1);
    }
    if (tb_pct(25)) {                                             /* one ornament, about one press in four */
        uint32_t ix = tb_rand() % notes, kind = tb_rand() % 3u, st = 0, nt, q, run, len = tb_len(p);
        uint8_t *pe = &p->pitch[ix];
        for (st = 0, q = 0; st < len; st++) if (p->time[st] == TB_NOTE) { if (q == ix) break; q++; }
        if (kind == 0) *pe ^= TBP_ACC;
        else if (kind == 1) {
            for (run = st + 1u; run < len && p->time[run] == TB_TIE; run++) {}
            nt = run < len ? p->time[run] : p->time[0];
            if (nt == TB_NOTE) *pe ^= TBP_SLD;
            else kind = 2;                                        /* slide would do nothing: try an octave */
        }
        if (kind == 2) {
            uint32_t o = TBP_OCT(*pe);
            if (o == 1u) o = (tb_rand() & 1u) ? 2u : 0u;
            else if (o == 0u) o = 1u;
            else o = 1u;
            *pe = (uint8_t)((*pe & (TBP_ACC | TBP_SLD | 15u)) | (o << 4));
        }
    }
}
#endif
