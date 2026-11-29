/* SPDX-License-Identifier: GPL-3.0-only */
/* HV-303 pad, v1.9 SCENES. Renders on core 1 after drums_mix, mixed on core 0 (the oscillator / filter / LFO engine of
 * v1.7, plus per-tone BREATH). The harmony is planned on core 0 (tbp_plan, control rate, integers only):
 *   - the key is ACID GEN's SCALE / ROOT (plus the TRANSPOSE knob); a chord is a scale degree stacked in scale steps
 *     (so its quality comes from the scale), 3 tones;
 *   - STYLE RIFF: at each chord slot (EVERY) every degree is scored against the notes the 303 pattern actually plays in
 *     that slot (chord tones count, a note outside the chord costs, the current chord and a per-degree prior help, a
 *     change needs a margin). The scoring reads the playing pattern, so it follows EVOLVE, ACID GEN and edits;
 *   - WALK limits the choice to the degrees that "lead" from the current one; LOOP plays a 4-chord loop picked by the
 *     pattern's scene seed; HOLD keeps the tonic. DRIFT strengthens the seed's pull away from the riff;
 *   - voice leading: of the inversions x octaves, the voicing nearest the last one; tones shared with the last chord stay
 *     in their voice (BREATH lets each voice take its new note at the start of its own breath);
 *   - each of the 16 patterns has a 16-bit scene seed (rotation, hits, loop, salt) that is saved; PAD LINK on ACID GEN
 *     3/3 rerolls it on a full generate and sometimes mutates one part on an evolve.
 * The ideas (scale-stacked chords, voice leading by minimal movement, a weighted chord score with a change margin,
 * unequal breathing cycles, Euclidean rhythm) are credited in docs/SCENES.md; this code is written for HV-303.
 * 32-bit arithmetic only on core 1. Default OFF: the 303 + drums path is unchanged. */
#include <stdint.h>

enum { TBP_CH_TRIAD, TBP_CH_7TH, TBP_CH_SUS, TBP_CH_QUART, TBP_CH_N };
enum { TBP_ST_RIFF, TBP_ST_WALK, TBP_ST_LOOP, TBP_ST_HOLD, TBP_ST_N };
enum { TBP_EV_8TH, TBP_EV_QTR, TBP_EV_HALF, TBP_EV_BAR, TBP_EV_2BAR, TBP_EV_4BAR, TBP_EV_N };
enum { TBP_LOCK_OFF, TBP_LOCK_SOUND, TBP_LOCK_ALL, TBP_LOCK_N };
enum { TBP_WV_SAW, TBP_WV_PWM, TBP_WV_MIX, TBP_WV_N };
enum { TBP_MD_PAD, TBP_MD_STAB, TBP_MD_STRUM, TBP_MD_ARP, TBP_MD_BREATH, TBP_MD_COMP, TBP_MD_N };   /* FEEL (v1.8's MODE, extended) */

typedef struct {
    uint8_t on, level, chord, style, every, tone, lfo_rate, lfo_depth, lock, wave, mode;
    uint8_t detune, pwm, atk, dec;   /* generated timbre (0..127) */
    uint8_t hits, chance, drift, res;
    uint32_t seed;
} tbp_set_t;
typedef struct {                     /* the v1.7 / v1.8 record (save ver 4 and 5), read once and migrated */
    uint8_t on, level, chord, follow, tone, lfo_rate, lfo_depth, lock, wave, mode;
    uint8_t detune, pwm, atk, dec;
    uint32_t seed;
} tbp_set5_t;

#define TBP_BSS __attribute__((section(".bss.tbp")))
static tbp_set_t tbp_set TBP_BSS;
static int32_t tbp_bus[256] TBP_BSS;
static uint16_t tbp_pseed[16] TBP_BSS;          /* the scene seed of each pattern slot: rot 4 | hits 3 | loop 3 | salt 6 */

typedef struct {
    uint32_t ph[6], inc[6], lfo_ph, lfo_inc, env, env_t, kenv, k0, pwm0;
    int32_t lp, g, lfo_depth, detune_d;
    uint32_t delay[3];               /* strum: samples until each tone starts */
    uint32_t bph[3], binc[3];        /* BREATH: each tone's phase and rate */
    uint8_t wave, mode, arp, alive, breath;
} tbp_st_t;
static tbp_st_t tbpv TBP_BSS;

/* last chosen chord (MIDI notes of the 3 tones, the voices; the notes each voice is heading for) and the plan state */
static uint8_t tbp_midi[3] TBP_BSS, tbp_have TBP_BSS, tbp_deg TBP_BSS, tbp_prev TBP_BSS;
static uint32_t tbp_tinc[6] TBP_BSS;
static uint8_t tbp_armed TBP_BSS, tbp_snap TBP_BSS, tbp_cyc TBP_BSS;
static uint32_t tbp_slotn TBP_BSS, tbp_hold TBP_BSS;
static int32_t tbp_dr TBP_BSS, tbp_drt TBP_BSS;  /* DRIFT: the filter wander (Q8) and its target */

#define TBP_NSMARK 16u
static uint16_t tbp_moff[TBP_NSMARK] TBP_BSS;
static uint8_t tbp_mstep[TBP_NSMARK], tbp_nm TBP_BSS;

static const uint32_t TBP_INC4[12] = {          /* MIDI 60..71, 2^32 * f / 44100 */
    25480119u, 26995246u, 28600467u, 30301139u, 32102938u, 34011878u,
    36034330u, 38177043u, 40447168u, 42852281u, 45400411u, 48100060u
};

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

static uint32_t tbp_hash(uint32_t a, uint32_t b)
{
    uint32_t x = (a + 1u) * 2654435761u ^ (b + 1u) * 2246822519u;
    x ^= x >> 15; x *= 2246822519u; x ^= x >> 13;
    return x;
}
/* scene seed: rot 0..15 | hits 3..10 | loop 0..7 | salt */
static uint32_t tbp_cur_seed(void) { return tbp_pseed[tbs.cur_pat & 15u]; }
static void tbp_seed_roll(uint32_t pat)
{
#ifdef DINGHY_HOST
    printf("pad: scene seed P%u roll %04x", (unsigned)(pat & 15u) + 1u, (unsigned)tbp_pseed[pat & 15u]);
#endif
    tbp_pseed[pat & 15u] = (uint16_t)(tbp_hash(tbp_pseed[pat & 15u], 7u) >> 8);
#ifdef DINGHY_HOST
    printf(" -> %04x\n", (unsigned)tbp_pseed[pat & 15u]);
#endif
}
static void tbp_seed_mutate(uint32_t pat)       /* one part moves: the rotation, the hits, the loop, or the salt */
{
    uint32_t o = tbp_pseed[pat & 15u], s = o, m = tbp_hash(s, 5u) >> 8;
    switch (m & 3u) {
    case 0: s = (s & ~15u) | ((s + 1u) & 15u); break;
    case 1: s = (s & ~0x70u) | ((s + 0x10u) & 0x70u); break;
    case 2: s = (s & ~0x380u) | ((s + 0x80u) & 0x380u); break;
    default: s = (s & 0x3FFu) | ((s + 0x400u) & 0xFC00u); break;
    }
    tbp_pseed[pat & 15u] = (uint16_t)s;
#ifdef DINGHY_HOST
    printf("pad: scene seed P%u mutate %04x -> %04x\n", (unsigned)(pat & 15u) + 1u, (unsigned)o, (unsigned)s);
#endif
}

/* chord shapes: stacked scale steps (TRIAD 1-3-5, 7TH shell 1-3-7 (255 = the note below the root), SUS 1-4-5, QUARTAL 1-4-7).
 * Every other note of the scale is a third in a 7-note scale; in the 5-note MIN PENT / ACID scales it gives root, b3, b7 */
static const uint8_t TBP_DS[TBP_CH_N][3] = {{0, 2, 4}, {0, 2, 255}, {0, 3, 4}, {0, 3, 6}};
/* "the way chords lead" (a hand-written functional table, minor-key flavoured): the next degrees after degree d */
static const uint8_t TBP_NEXT[7][4] = {{5, 6, 3, 4}, {4, 6, 3, 5}, {5, 3, 6, 0}, {0, 4, 6, 1}, {0, 5, 3, 2}, {6, 3, 1, 0}, {0, 5, 2, 4}};
static const uint8_t TBP_LOOPS[8][4] = {{0, 5, 2, 6}, {0, 6, 5, 6}, {0, 3, 6, 4}, {0, 5, 3, 6}, {0, 2, 6, 3}, {0, 4, 5, 3}, {0, 3, 0, 6}, {0, 5, 6, 0}};
static const int8_t TBP_PRIOR[7] = {8, 0, 2, 6, 4, 4, 2};   /* the tonic first, then iv, v, bVI, the rest */

static uint32_t tbp_n_of(void) { return TB_SCALES[tb_gen.scale < TBS_N ? tb_gen.scale : 0][0]; }
static uint32_t tbp_key(void) { return (uint32_t)((int)tb_gen.root + tb_bank.transpose + 120) % 12u; }
/* the 3 pitch classes of degree d in the key */
__attribute__((minsize)) static void tbp_tones(uint32_t d, uint8_t *pc)
{
    const uint8_t *sc = TB_SCALES[tb_gen.scale < TBS_N ? tb_gen.scale : 0];
    uint32_t n = sc[0], i;
    for (i = 0; i < 3u; i++) {
        uint32_t st = TBP_DS[tbp_set.chord % TBP_CH_N][i];
        pc[i] = (uint8_t)((tbp_key() + sc[1u + (d + (st == 255u ? n - 1u : st)) % n]) % 12u);
    }
}

/* the notes the 303 pattern plays in steps [step, step + win): the weight of each pitch class (accent +2, on the beat +1) */
__attribute__((minsize)) static void tbp_window(uint8_t *w, uint32_t step, uint32_t win)
{
    const tb_pat_t *p = &tb_bank.pat[tbs.cur_pat & 15u];
    uint32_t len = tb_len(p), j;
    for (j = 0; j < 12u; j++) w[j] = 0;
    for (j = 0; j < win; j++) {
        const tb_pat_t *q = p;
        uint32_t s = step + j, pe, pc, wt;
        if (s >= len) {                          /* past the end: the queued pattern, else the same one again */
            if (tb_bank.next < TB_NPAT) q = &tb_bank.pat[tb_bank.next];
            s = (s - len) % tb_len(q);
        }
        if (q->time[s] != TB_NOTE) continue;
        pe = q->pitch[(uint32_t)tb_pitch_index(q, s) & 15u];
        pc = (TBP_KEY(pe) + (uint32_t)(tb_bank.transpose + 120)) % 12u;
        wt = 2u + ((pe & TBP_ACC) ? 2u : 0u) + ((s & 3u) == 0u ? 1u : 0u);
        if (wt > w[pc]) w[pc] = (uint8_t)wt;
    }
}

/* the chord degree for a slot: score every candidate degree against the weights w */
__attribute__((minsize)) static uint32_t tbp_pick(const uint8_t *w, uint32_t slot)
{
    static const int8_t IVS[12] = {10, -5, 0, 8, 8, 2, -3, 6, -3, 1, 4, 3};   /* a note this many semitones above the chord root: how well it sits */
    uint32_t n = tbp_n_of(), cur = tbp_deg % n, d, best = cur, i;
    uint32_t seed = tbp_cur_seed(), pull = 4u + tbp_set.drift * 3u / 2u;
    int32_t bs = -0x7FFFFFF, cs = 0;
    if (tbp_set.style == TBP_ST_HOLD) return 0;
    if (tbp_set.style == TBP_ST_LOOP) return (uint32_t)TBP_LOOPS[(seed >> 7) & 7u][slot & 3u] * n / 7u;
    for (d = 0; d < n; d++) {
        uint8_t pc[3];
        int32_t s;
        if (tbp_set.style == TBP_ST_WALK) {                   /* only the degrees that lead from here: it always leaves the chord */
            for (i = 0; i < 4u && (uint32_t)TBP_NEXT[cur * 7u / n][i] * n / 7u != d; i++) {}
            if (i == 4u || d == cur) continue;
        }
        s = TBP_PRIOR[d * 7u / n] + (d == cur ? 6 : 0) - (tbp_set.style == TBP_ST_WALK && d == tbp_prev ? 12 : 0);   /* WALK goes on, it does not bounce back */
        s += ((int32_t)(tbp_hash(seed >> 10, (slot & 3u) * 16u + d) % 17u) - 8) * (int32_t)pull / 8;
        tbp_tones(d, pc);
        for (i = 0; i < 12u; i++) {
            int32_t g;
            if (!w[i]) continue;
            g = IVS[(i + 12u - pc[0]) % 12u] + (i == pc[1] || i == pc[2] ? 2 : 0);   /* (+2 for the voiced chord tones) */
            s += (int32_t)w[i] * g;
        }
        if (d == cur) cs = s;
        if (s > bs) { bs = s; best = d; }
    }
    return bs > cs + 6 || tbp_set.style == TBP_ST_WALK ? best : cur;             /* a change needs a margin */
}

/* the voicing: of the inversions x octaves, the one nearest the last (sum of distances), kept in G3..G5; tones the new chord
 * shares with the old one stay in their voice */
__attribute__((minsize)) static void tbp_voice(const uint8_t *pc, uint8_t *out)
{
    uint32_t inv, o, i, j;
    int32_t best = 0x7FFFFFF;
    uint8_t cand[3], v[3];
    for (inv = 0; inv < 3u; inv++)
        for (o = 0; o < 3u; o++) {
            int32_t cost = 0;
            for (i = 0; i < 3u; i++)
                cand[i] = (uint8_t)(60u + pc[0] + (uint32_t)(pc[i] + 12u - pc[0]) % 12u + (i < inv ? 12u : 0u) + o * 12u - 24u);
            for (i = 0; i < 3u; i++)             /* ascending */
                for (j = i + 1u; j < 3u; j++)
                    if (cand[j] < cand[i]) { uint8_t t = cand[i]; cand[i] = cand[j]; cand[j] = t; }
            for (i = 0; i < 3u; i++) { int32_t d = (int32_t)cand[i] - (int32_t)tbp_midi[i]; cost += d < 0 ? -d : d; }
            cost = cost * 4 + (int32_t)inv + (o != 1u ? 2 : 0);
            if (cand[0] < 55u || cand[2] > 79u) cost += 200;
            { int32_t c = (int32_t)cand[0] + (int32_t)cand[1] + (int32_t)cand[2] - 192; cost += (c < 0 ? -c : c) * 2; }   /* stay near the middle (a drifting register) */
            if (cost < best) { best = cost; for (i = 0; i < 3u; i++) v[i] = cand[i]; }
        }
    for (i = 0; i < 3u; i++) out[i] = 0;
    for (i = 0; i < 3u; i++)                     /* a shared tone keeps its voice */
        for (j = 0; j < 3u; j++)
            if (v[j] && v[j] == tbp_midi[i] && !out[i]) { out[i] = v[j]; v[j] = 0; }
    for (i = 0; i < 3u; i++)
        for (j = 0; j < 3u; j++)
            if (!out[i] && v[j]) { out[i] = v[j]; v[j] = 0; }
}

__attribute__((minsize)) static void tbp_apply_incs(void)
{
    uint32_t i, base, det, d;
    det = 4u + ((uint32_t)tbp_set.detune * 24u) / 127u;         /* ~4..28 cents-ish as a ratio shift */
    for (i = 0; i < 3u; i++) {
        base = tbp_inc_of((int)tbp_midi[i]);
        d = base >> (16 - (det > 15u ? 15u : det));
        if (d == 0u) d = 1u;
        tbp_tinc[i * 2u] = base;
        tbp_tinc[i * 2u + 1u] = base + d;
        if (tbp_set.mode != TBP_MD_BREATH || tbp_snap || !tbp_have) {   /* BREATH: a voice takes its note when its breath starts */
            tbpv.inc[i * 2u] = tbp_tinc[i * 2u];
            tbpv.inc[i * 2u + 1u] = tbp_tinc[i * 2u + 1u];
        }
    }
}

__attribute__((minsize)) static void tbp_set_chord(uint32_t deg, int retrig)
{
    uint8_t pc[3];
    if (deg != tbp_deg) tbp_prev = tbp_deg;
    tbp_deg = (uint8_t)deg;
    tbp_tones(deg, pc);
    tbp_voice(pc, tbp_midi);
    tbp_apply_incs();
    tbp_have = 1;
#ifdef DINGHY_HOST
    printf("pad: chord deg %u midi %u %u %u (slot %u)\n", (unsigned)deg, (unsigned)tbp_midi[0], (unsigned)tbp_midi[1], (unsigned)tbp_midi[2], (unsigned)tbp_slotn);
#endif
    if (!retrig) return;
    tbpv.env_t = 32767u;
    if (tbp_set.mode == TBP_MD_STAB || tbp_set.mode == TBP_MD_COMP) tbpv.env = 32767u;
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

/* v1.8 -> v1.9: the settings of a ver 4 / ver 5 record. CHORD AUTO/MIN/MAJ -> TRIAD, 5TH/SUS2/SUS4 -> SUS, MIN7/7TH -> 7TH;
 * FOLLOW NOTE, 1/8 -> RIFF 1/8, 1/4 -> RIFF 1/4, BAR -> RIFF 1 BAR, HOLD -> HOLD, PROG -> LOOP; MODE (now FEEL) is kept */
__attribute__((minsize)) static void tbp_from5(const tbp_set5_t *o)
{
    static const uint8_t CH[8] = {TBP_CH_TRIAD, TBP_CH_SUS, TBP_CH_TRIAD, TBP_CH_TRIAD, TBP_CH_SUS, TBP_CH_SUS, TBP_CH_7TH, TBP_CH_7TH};
    static const uint8_t ST[6] = {TBP_ST_RIFF, TBP_ST_RIFF, TBP_ST_RIFF, TBP_ST_RIFF, TBP_ST_HOLD, TBP_ST_LOOP};
    static const uint8_t EV[6] = {TBP_EV_8TH, TBP_EV_8TH, TBP_EV_QTR, TBP_EV_BAR, TBP_EV_BAR, TBP_EV_BAR};
    tbp_set.on = o->on & 1u; tbp_set.level = o->level; tbp_set.tone = o->tone; tbp_set.lfo_rate = o->lfo_rate;
    tbp_set.lfo_depth = o->lfo_depth; tbp_set.lock = o->lock; tbp_set.wave = o->wave; tbp_set.mode = o->mode;
    tbp_set.detune = o->detune; tbp_set.pwm = o->pwm; tbp_set.atk = o->atk; tbp_set.dec = o->dec; tbp_set.seed = o->seed;
    tbp_set.chord = CH[o->chord & 7u]; tbp_set.style = ST[o->follow % 6u]; tbp_set.every = EV[o->follow % 6u];
    tbp_set.hits = 0; tbp_set.chance = 80; tbp_set.drift = 0; tbp_set.res = 0;
}

__attribute__((minsize)) static void tbp_defaults(void)
{
    uint32_t i;
    memset(&tbp_set, 0, sizeof tbp_set);
    tbp_set.on = 0;
    tbp_set.level = 80;
    tbp_set.chord = TBP_CH_TRIAD;
    tbp_set.style = TBP_ST_RIFF;
    tbp_set.every = TBP_EV_BAR;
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
    tbp_set.hits = 0;                            /* 0 = the scene's rhythm */
    tbp_set.chance = 80;
    tbp_set.drift = 0;
    tbp_set.seed = 0x303u;
    for (i = 0; i < 16u; i++) tbp_pseed[i] = (uint16_t)(tbp_hash(i, 0x303u) >> 8);
    tbp_have = 0;
    tbp_deg = 0;
    tbp_armed = 1;
    memset(&tbpv, 0, sizeof tbpv);
    tbp_midi[0] = 60; tbp_midi[1] = 64; tbp_midi[2] = 67;
}

/* the length of a chord slot, in steps, for the playing pattern */
static uint32_t tbp_slot_unit(uint32_t len)
{
    static const uint8_t U[3] = {2, 4, 0};
    uint32_t e = tbp_set.every % TBP_EV_N;
    if (e < 2u) return U[e];
    if (e == 2u) return len / 2u ? len / 2u : 1u;
    return len;
}

static void tbp_publish(void)
{
    /* map knobs to renderer coeffs (control rate) */
    uint32_t rate = 2000u + (uint32_t)tbp_set.lfo_rate * 400u;    /* slow..moderate LFO */
    int32_t k0 = 200 + (int32_t)tbp_set.tone * 80 + (((tbp_dr >> 8) * (int32_t)tbp_set.drift) >> 0);
    tbpv.lfo_inc = rate;
    tbpv.lfo_depth = (int32_t)tbp_set.lfo_depth * 80;
    tbpv.k0 = (uint32_t)(k0 < 200 ? 200 : k0 > 14000 ? 14000 : k0);
    tbpv.pwm0 = 16384u + (uint32_t)tbp_set.pwm * 256u;
    tbpv.detune_d = 50 + (int32_t)tbp_set.detune;
    tbpv.g = (int32_t)((tbp_set.level * tbp_set.level * 24576) / 16129);   /* Q15, squared, a bit under 0 dB */
    tbpv.wave = tbp_set.wave;
    tbpv.mode = tbp_set.mode == TBP_MD_COMP ? TBP_MD_STAB : tbp_set.mode;  /* COMP stabs with the STAB envelope */
    tbpv.breath = tbp_set.mode == TBP_MD_BREATH;
    if (tbpv.mode == TBP_MD_STAB) {                               /* v1.9: a stab rings 70 ms .. 0.5 s (v1.8's decayed in about a millisecond: a tick) */
        uint32_t tau = 3000u + (uint32_t)tbp_set.dec * 150u;     /* samples; the envelope falls by 1 / tau each sample */
        tbpv.kenv = 65536u - 65536u / tau;
    }
    else if (!tbs.running && tbpv.env_t == 0u)
        tbpv.kenv = 400u;                                         /* v1.9: STOP lets the pad go (about 0.8 s), it does not drone */
    else
        tbpv.kenv = 16u + (uint32_t)tbp_set.atk;
    if (tbp_have) tbp_apply_incs();
}

__attribute__((minsize)) static void tbp_generate(void)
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

/* the scene's comp rhythm: k hits spread over 16 steps (the Euclidean / Bresenham family), rotated by the seed */
static uint32_t tbp_comp_hit(uint32_t step)
{
    uint32_t seed = tbp_cur_seed(), k = tbp_set.hits ? tbp_set.hits : 3u + ((seed >> 4) & 7u), i = (step & 15u) + (seed & 15u);
    return ((i * k) % 16u) < k;
}

static void tbp_plan(uint32_t n)
{
    uint32_t i;
    if (!tbp_set.on) return;
    tbp_publish();
    if (!tbs.running) {
        /* v1.9: stopped: the pad is released (it no longer drones); a live key blooms a chord for about a second */
        tbp_armed = 1;
        if (tbp_hold > n) tbp_hold -= n; else { tbp_hold = 0; tbpv.env_t = 0u; }
        for (i = 0; i < tb_nev && tbp_set.lock != TBP_LOCK_ALL; i++) {
            const tb_ev_t *e = &tb_ev[i];
            uint8_t w[12];
            uint32_t j;
            if (e->kind != TBE_NOTE) continue;
            for (j = 0; j < 12u; j++) w[j] = 0;
            w[((uint32_t)(((int64_t)(e->cv - TB_CV_LOWC_Q16) * 12) / 65536) + 120u) % 12u] = 5;
            tbp_snap = 0;
            tbp_set_chord(tbp_pick(w, 0), 1);
            tbpv.env_t = 32767u;
            tbp_hold = 52920u;
        }
        return;
    }
    for (i = 0; i < tbp_nm; i++) {                /* the plan: each step the 303 plays */
        uint32_t st = tbp_mstep[i], len = tb_len(&tb_bank.pat[tbs.cur_pat & 15u]), first = tbp_armed, unit = tbp_slot_unit(len), bars;
        static const uint8_t BARS[6] = {1, 1, 1, 1, 2, 4};
        bars = BARS[tbp_set.every % TBP_EV_N];
        if (first) {                              /* a start: the breath cycles are staggered, voices take their notes at once */
            tbp_armed = 0; tbp_snap = 1; tbp_cyc = 0; tbp_slotn = 0;
            tbpv.bph[0] = 0u; tbpv.bph[1] = 0x55555555u; tbpv.bph[2] = 0xAAAAAAAAu;
        } else if (st == 0u) tbp_cyc++;
        if (first || (tbp_set.every < TBP_EV_BAR ? (st % unit) == 0u : (st == 0u && (tbp_cyc % bars) == 0u))) {
            if (!(tbp_set.lock == TBP_LOCK_ALL && tbp_have)) {
                uint8_t w[12];
                uint32_t deg;
                tbp_window(w, st, tbp_set.every < TBP_EV_BAR ? unit : len);
                deg = tbp_pick(w, tbp_slotn);
                tbp_set_chord(deg, tbp_set.mode != TBP_MD_COMP);
                tbp_drt = ((int32_t)(tbp_hash(tbp_cur_seed(), tbp_slotn) % 129u) - 64) << 8;
            }
            tbp_snap = 0;
            tbp_slotn++;
        }
        if (tbp_set.mode == TBP_MD_COMP && tbp_have && tbp_comp_hit(st) &&
            tbp_hash(tbp_cur_seed(), tbp_slotn * 64u + st + tbp_cyc * 16u) % 100u < tbp_set.chance) {
            tbpv.env = 32767u; tbpv.env_t = 32767u;
        }
    }
    tbp_dr += (tbp_drt - tbp_dr) >> 9;           /* DRIFT: the filter wanders to a new target each chord slot (~3 s smoothing) */
    /* BREATH: each tone's cycle is the chord slot (at least one pattern cycle) x 1, 1.21, 1.43 */
    if (tbpv.breath) {
        static const uint16_t R[3] = {256, 310, 366};
        uint32_t len = tb_len(&tb_bank.pat[tbs.cur_pat & 15u]), unit = tbp_slot_unit(len), steps, dur, base;
        steps = tbp_set.every < TBP_EV_BAR ? len : unit * (uint32_t)(tbp_set.every == TBP_EV_2BAR ? 2 : tbp_set.every == TBP_EV_4BAR ? 4 : 1);
        dur = (((tbs.per_q16 >> 8) * 12u) >> 8) * steps;
        if (dur < 4096u) dur = 4096u;
        base = 0xFFFFFFFFu / dur;
        for (i = 0; i < 3u; i++) {
            tbpv.binc[i] = base * 256u / R[i];
            if ((tbpv.bph[i] >> 16) >= 58982u) {  /* in the rest: the voice takes its new note now */
                tbpv.inc[i * 2u] = tbp_tinc[i * 2u];
                tbpv.inc[i * 2u + 1u] = tbp_tinc[i * 2u + 1u];
            }
        }
    }
    /* ARP: walk the chord on every 16th (each marked step) */
    if (tbp_set.mode == TBP_MD_ARP && tbp_have) {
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
    if (!tbp_have) tbp_set_chord(0, 0);
}

/* BREATH: the level (0..32767) of one tone at phase ph (0..65535) of its cycle: rise 40 %, hang 15 %, fall 35 %, rest 10 % */
static int32_t tbp_breath(uint32_t ph)
{
    uint32_t x;
    if (ph < 26214u) { x = ph * 5u >> 2; return (int32_t)(((x * x) >> 16) >> 1); }
    if (ph < 36044u) return 32767;
    if (ph < 58982u) { x = (58982u - ph) * 2u; x = ((x * x) >> 16) >> 1; return x > 32767u ? 32767 : (int32_t)x; }
    return 0;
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
    uint32_t del0, del1, del2, bp0, bp1, bp2, bi0, bi1, bi2;
    int32_t ba0 = 32767, ba1 = 32767, ba2 = 32767;
    uint8_t wave, mode, breath;

    if (!tbp_set.on) return;
    ph0 = tbpv.ph[0]; ph1 = tbpv.ph[1]; ph2 = tbpv.ph[2];
    ph3 = tbpv.ph[3]; ph4 = tbpv.ph[4]; ph5 = tbpv.ph[5];
    inc0 = tbpv.inc[0]; inc1 = tbpv.inc[1]; inc2 = tbpv.inc[2];
    inc3 = tbpv.inc[3]; inc4 = tbpv.inc[4]; inc5 = tbpv.inc[5];
    lfo_ph = tbpv.lfo_ph; lfo_inc = tbpv.lfo_inc; k0 = tbpv.k0; pwm0 = tbpv.pwm0;
    env = tbpv.env; env_t = tbpv.env_t; kenv = tbpv.kenv;
    lp = tbpv.lp; g = tbpv.g; depth = tbpv.lfo_depth; ddep = tbpv.detune_d;
    del0 = tbpv.delay[0]; del1 = tbpv.delay[1]; del2 = tbpv.delay[2];
    wave = tbpv.wave; mode = tbpv.mode; breath = tbpv.breath;
    bp0 = tbpv.bph[0]; bp1 = tbpv.bph[1]; bp2 = tbpv.bph[2];
    bi0 = tbpv.binc[0]; bi1 = tbpv.binc[1]; bi2 = tbpv.binc[2];
    e = 0;
    for (i = 0; i < n; i++) bus[i] = 0;
    for (i = 0; i < n; i++) {
        int32_t lfo, k, x, o, s0, s1, s2, s3, s4, s5;
        uint32_t w;
        if (breath) {                           /* v1.9 BREATH: each tone swells on its own cycle (levels at 1/32 the rate) */
            if ((i & 31u) == 0u) { ba0 = tbp_breath(bp0 >> 16); ba1 = tbp_breath(bp1 >> 16); ba2 = tbp_breath(bp2 >> 16); }
            bp0 += bi0; bp1 += bi1; bp2 += bi2;
        }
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
        x = ((((s0 + s1) * ba0) >> 15) + (((s2 + s3) * ba1) >> 15) + (((s4 + s5) * ba2) >> 15)) >> 3;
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
    tbpv.bph[0] = bp0; tbpv.bph[1] = bp1; tbpv.bph[2] = bp2;
    tbpv.alive = (uint8_t)(env > 32u || env_t > 32u);
}

__attribute__((minsize)) static void tbp_clamp_set(void)
{
    if (tbp_set.chord >= TBP_CH_N) tbp_set.chord = TBP_CH_TRIAD;
    if (tbp_set.style >= TBP_ST_N) tbp_set.style = TBP_ST_RIFF;
    if (tbp_set.every >= TBP_EV_N) tbp_set.every = TBP_EV_BAR;
    if (tbp_set.lock >= TBP_LOCK_N) tbp_set.lock = TBP_LOCK_OFF;
    if (tbp_set.wave >= TBP_WV_N) tbp_set.wave = TBP_WV_SAW;
    if (tbp_set.mode >= TBP_MD_N) tbp_set.mode = TBP_MD_PAD;
    if (tbp_set.hits > 16u) tbp_set.hits = 0;
    if (tbp_set.chance > 100u) tbp_set.chance = 80;
    if (tbp_set.drift > 100u) tbp_set.drift = 0;
    tbp_set.on &= 1u;
}
