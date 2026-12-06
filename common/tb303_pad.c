/* SPDX-License-Identifier: GPL-3.0-only */
/* HV-303 GHOST (v2.1): the generative pad that replaces v1.9 SCENES. It renders on core 1 after drums_mix (tbd_job) into
 * tbp_bus, which tb_mix adds after the 303 (and sends to the reverb, PAD SEND). The plan runs on core 0 at control rate
 * (tbp_plan, once per audio half, integers only):
 *   EAR    the notes the 303 pattern plays in the coming chord slot (pitch class, accent, downbeat weights);
 *   MIND   each slot (EVERY) every scale degree is scored: a MOOD table (HOME / WANDER / DARK / FLOAT: how likely a
 *          degree follows the current one), how well the 303's notes sit on it (scaled by FOLLOW), seeded noise (the
 *          rest of FOLLOW), and the voice-leading cost. A change needs a margin. COLOR stacks scale steps (TRIAD, 7TH,
 *          9TH, SUS, QUARTAL, CLOUD) over VOICES 3..8 voices; each voice glides to the nearest octave of its new tone;
 *   FATE   a 16-bit shift register (LOCK = how rarely the recycled bit flips, LENGTH = the loop) plays the GHOST LINE
 *          (a plucked voice on chord tones) and a Euclidean PULSE (stabs, a ratchet when the register says so);
 *   CLOUD  8 voices x 2 detuned oscillators (SHAPE), each breathing on its own loop (LOOPS: TIGHT / EVEN / ODD / PRIME
 *          step counts), a two-pole low-pass (TONE, MOTION LFO, a slow TIDE, the 303's accents brighten it), FREEZE.
 *   SMK-37 Elite only (TBG_FULL): ENSEMBLE (a two-tap chorus), GRAIN (FREEZE plays grains of the last 0.37 s), MIDI OUT
 *          (the chord and the line as notes on a channel), scenes A / B and MORPH.
 * Ideas (no code) from: Mutable Instruments Marbles / Music Thing Turing Machine (the looping shift register), Toussaint
 * (Euclidean rhythm), Tymoczko (voice leading by least motion), Eno's tape loops of unequal length, AMB-1 / SAMSARA
 * (MPL-2.0: ideas only). Credits in docs/MANUAL.md. 32-bit arithmetic on core 1. Default OFF: the pad-off path is v2.0's. */
#include <stdint.h>

#if BOARD_SMK37
#define TBG_FULL 1
#else
#define TBG_FULL 0
#endif
#if TBG_FULL
#define TBG_NPG 6                                /* GHOST pages: PLAY, TIME, FATE, VOICE, SPACE, SCENE */
#else
#define TBG_NPG 4                                /* GHOST pages: PLAY, TIME, FATE, VOICE */
#endif
enum { TBP_EV_8TH, TBP_EV_QTR, TBP_EV_HALF, TBP_EV_BAR, TBP_EV_2BAR, TBP_EV_4BAR,
       TBP_EV_8T, TBP_EV_8D, TBP_EV_4T, TBP_EV_4D, TBP_EV_2T, TBP_EV_2D, TBP_EV_N };   /* the v1.9.1 values (saves keep them) */
static const uint8_t TBP_EVORD[TBP_EV_N] = {TBP_EV_8T, TBP_EV_8TH, TBP_EV_8D, TBP_EV_4T, TBP_EV_QTR, TBP_EV_4D, TBP_EV_2T, TBP_EV_HALF, TBP_EV_2D, TBP_EV_BAR, TBP_EV_2BAR, TBP_EV_4BAR};

/* the GHOST record (24 B, saved twice: scene A with the globals, scene B). Fields 1..16 belong to a scene. */
typedef struct {
    uint8_t on, level, mood, follow, color, every, voices, spread, loops, line, lock, length, pulse, tone, shape, motion, tide;
    uint8_t ens, grain, midi, morph, edit, r0, r1;
} tbp_set_t;
enum { TBG_ON, TBG_LEVEL, TBG_MOOD, TBG_FOLLOW, TBG_COLOR, TBG_EVERY, TBG_VOICES, TBG_SPREAD, TBG_LOOPS, TBG_LINE, TBG_LOCK,
       TBG_LENGTH, TBG_PULSE, TBG_TONE, TBG_SHAPE, TBG_MOTION, TBG_TIDE, TBG_ENS, TBG_GRAIN, TBG_MIDI, TBG_MORPH, TBG_EDIT, TBG_NF };
static const uint8_t TBG_LO[TBG_NF] = {0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
static const uint8_t TBG_HI[TBG_NF] = {1, 127, 3, 100, 5, 11, 8, 127, 3, 2, 100, 16, 16, 127, 3, 127, 127, 127, 127, 16, 100, 1};
static const uint8_t TBG_DEF[TBG_NF] = {0, 80, 0, 70, 1, TBP_EV_BAR, 6, 40, 3, 0, 70, 8, 0, 40, 0, 30, 25, 0, 0, 0, 0, 0};
/* the v1.9 SCENES record (save ver 6 / 7) and the v1.7 / v1.8 record (ver 4 / 5), read once and mapped */
typedef struct {
    uint8_t on, level, chord, style, every, tone, lfo_rate, lfo_depth, lock, wave, mode;
    uint8_t detune, pwm, atk, dec;
    uint8_t hits, chance, drift, res;
    uint32_t seed;
} tbp_set6_t;
typedef struct {
    uint8_t on, level, chord, follow, tone, lfo_rate, lfo_depth, lock, wave, mode;
    uint8_t detune, pwm, atk, dec;
    uint32_t seed;
} tbp_set5_t;
_Static_assert(sizeof(tbp_set_t) == 24u && sizeof(tbp_set6_t) == 24u, "GHOST: a 24 B record, as SCENES'");

#define TBP_BSS __attribute__((section(".bss.tbp")))
#define TBG_NV 8u
static tbp_set_t tbp_set TBP_BSS;                /* scene A + the globals (on, ENSEMBLE, GRAIN, MIDI, MORPH, EDIT) */
static tbp_set_t tbp_setb TBP_BSS;               /* scene B (SMK-37 Elite; saved by both builds) */
static tbp_set_t tbg_e TBP_BSS;                  /* what plays: A, or A..B by MORPH */
static int32_t tbp_bus[256] TBP_BSS;
static uint16_t tbp_pseed[16] TBP_BSS;           /* each pattern slot's seed (noise, PULSE rotation, the register's start) */

typedef struct {
    uint32_t ph[2u * TBG_NV + 2u], inc[2u * TBG_NV + 2u], tinc[2u * TBG_NV + 2u];   /* 8 cloud voices x 2, the line x 2 */
    uint32_t bph[TBG_NV], binc[TBG_NV];          /* each voice's breath phase and rate */
    int32_t lp, lp2, k, g, env, envt, stab, lenv, norm;
    uint8_t nv, shape, pulse, line;
} tbg_v_t;
static tbg_v_t tbgv TBP_BSS;
static uint8_t tbg_note[TBG_NV] TBP_BSS, tbg_have TBP_BSS, tbg_deg TBP_BSS, tbp_armed TBP_BSS, tbg_frz TBP_BSS, tbg_cyc TBP_BSS;
static volatile uint8_t tbg_chg TBP_BSS;         /* the chord changed (the title shows it) */
static volatile uint8_t tbp_dip TBP_BSS;         /* v2.2.3 RADIO K8: 1 = the pad's master level is pulled to 0, fast (46 ms): the crossfade of a pad reroll; 0 = as before */
/* v2.2.4 RADIO's calm pad (Hans: "the pads sound so busy at times and they fight the 303"; docs: hv303-pads/RESEARCH.md). Set by RADIO only (0 in LIVE and by hand:
   the pad is exactly as before). tbp_calm 1: the voicing sits over the 303 (lowest voice the 3rd or 5th, rootless 7ths, from G3..C4 by the line's top note), a 12 dB/oct
   high-pass at ~180 Hz, a slow attack and release (~0.74 s), PULSE a gentle pump (to 60 %, not to silence), LINE one pluck in about 16 steps. tbp_gate 1: RADIO's pad-free
   phrase: the pad fades out (~0.74 s) and stays silent (GHOST stays on); 0: it fades back in. */
static volatile uint8_t tbp_calm TBP_BSS, tbp_gate TBP_BSS;
static volatile uint8_t tbp_live TBP_BSS, tbp_sty TBP_BSS;   /* v2.2.6: lively track, RADIO style (0..4) */
static volatile uint8_t tbp_ps TBP_BSS, tbg_av TBP_BSS;   /* v2.2.7: RADIO's pad play style (0 = EARLY: the v2.2.2 pad as it is), the ARP voice */
static uint8_t tbp_floor TBP_BSS;
static int32_t tbp_hp1 TBP_BSS, tbp_hp2 TBP_BSS;
static uint16_t tbg_reg TBP_BSS;                 /* FATE: the shift register */
static uint32_t tbg_slotn TBP_BSS, tbg_acc TBP_BSS, tbg_hold TBP_BSS, tbg_stepn TBP_BSS, tbg_tide TBP_BSS, tbg_lfo TBP_BSS, tbg_rat TBP_BSS;
static int32_t tbg_bright TBP_BSS;               /* the 303's accents open the filter (FOLLOW) */
#ifdef DINGHY_HOST
static FILE *tbp_hl; static int tbp_hl0;            /* host: PAD_LOG=<file>: "ms what ..." per pad event (chord, line pluck, stab) for the density / register checks */
#define TBP_HLOG(...) do { if (!tbp_hl0) { tbp_hl0 = 1; if (getenv("PAD_LOG")) tbp_hl = fopen(getenv("PAD_LOG"), "w"); } if (tbp_hl) { fprintf(tbp_hl, "%u ", (unsigned)fm1_ms); fprintf(tbp_hl, __VA_ARGS__); fputc('\n', tbp_hl); } } while (0)
#else
#define TBP_HLOG(...) ((void)0)
#endif
#define TBP_NSMARK 16u
static uint16_t tbp_moff[TBP_NSMARK] TBP_BSS;
static uint8_t tbp_mstep[TBP_NSMARK] TBP_BSS, tbp_nm TBP_BSS;

static const uint32_t TBP_INC4[12] = {          /* MIDI 60..71, 2^32 * f / 44100 */
    25480119u, 26995246u, 28600467u, 30301139u, 32102938u, 34011878u,
    36034330u, 38177043u, 40447168u, 42852281u, 45400411u, 48100060u
};
__attribute__((minsize)) static uint32_t tbp_inc_of(int note)
{
    int oct = 0;
    if (note < 0) note = 0;
    if (note > 96) note = 96;
    while (note < 60) { note += 12; oct--; }
    while (note >= 72) { note -= 12; oct++; }
    if (oct >= 0) return TBP_INC4[note - 60] << oct;
    return TBP_INC4[note - 60] >> -oct;
}
__attribute__((noinline)) static uint32_t tbp_hash(uint32_t a, uint32_t b)
{
    uint32_t x = (a + 1u) * 2654435761u ^ (b + 1u) * 2246822519u;
    x ^= x >> 15; x *= 2246822519u; x ^= x >> 13;
    return x;
}
static uint32_t tbp_cur_seed(void) { return tbp_pseed[tbs.cur_pat & 15u]; }
__attribute__((minsize)) static void tbp_seed_roll(uint32_t pat)          /* NEW SEED (GHOST 3 SEL), PAD LINK on a generate */
{
    uint32_t o = tbp_pseed[pat & 15u];
    tbp_pseed[pat & 15u] = (uint16_t)(tbp_hash(o, 7u) >> 8);
    tbp_armed = 1;                               /* the register restarts from the new seed */
#ifdef DINGHY_HOST
    printf("pad: seed P%u roll %04x -> %04x\n", (unsigned)(pat & 15u) + 1u, (unsigned)o, (unsigned)tbp_pseed[pat & 15u]);
#endif
}
__attribute__((minsize)) static void tbp_seed_mutate(uint32_t pat)        /* MUTATE (GHOST 4 SEL), PAD LINK on an evolve: one bit */
{
    uint32_t o = tbp_pseed[pat & 15u];
    tbp_pseed[pat & 15u] = (uint16_t)(o ^ (1u << (tbp_hash(o, 5u) & 15u)));
    tbg_reg ^= (uint16_t)(1u << (tbp_hash(o, 9u) & 15u));                  /* and one step of the line */
#ifdef DINGHY_HOST
    printf("pad: seed P%u mutate %04x -> %04x\n", (unsigned)(pat & 15u) + 1u, (unsigned)o, (unsigned)tbp_pseed[pat & 15u]);
#endif
}

static uint32_t tbp_n_of(void) { return TB_SCALES[tb_gen.scale < TBS_N ? tb_gen.scale : 0][0]; }
static uint32_t tbp_key(void) { return (uint32_t)((int)tb_gen.root + tb_bank.transpose + 120) % 12u; }
/* COLOR: scale steps stacked over the degree; voice i takes step S[i % k] (k tones, doubled up the voices) */
static const uint8_t TBG_CK[6] = {3, 4, 5, 3, 4, 7};
static const uint8_t TBG_CS[6][7] = {{0, 2, 4}, {0, 2, 4, 6}, {0, 2, 4, 6, 8}, {0, 3, 4}, {0, 3, 6, 9}, {0, 2, 4, 6, 8, 10, 12}};
__attribute__((noinline, minsize)) static uint32_t tbg_pc(uint32_t d, uint32_t step)  /* the pitch class of scale step d + step */
{
    const uint8_t *sc = TB_SCALES[tb_gen.scale < TBS_N ? tb_gen.scale : 0];
    return (tbp_key() + sc[1u + (d + step) % sc[0]]) % 12u;
}
__attribute__((minsize)) static void tbg_tones(uint32_t d, uint8_t *pc)
{
    uint32_t c = tbg_e.color % 6u, i;
    for (i = 0; i < TBG_NV; i++) pc[i] = (uint8_t)tbg_pc(d, TBG_CS[c][i % TBG_CK[c]]);
}

/* EAR: the notes the 303 pattern plays in steps [step, step + win): the weight of each pitch class (accent +2, on the beat +1) */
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

/* the voicing (least motion, after Tymoczko): the root in the bass voice; each upper voice takes the nearest chord tone at
 * least GAP semitones (SPREAD: 3..9, less when the room left under E6 is short) above the voice below, a tone not yet
 * sounding first when one is within a fifth. Of 4 starting points x 2 bass octaves, the voicing that moves the voices least
 * (the first chord: the one nearest the middle); a voicing over E6 loses to any under it, and when none fits (8 voices of a
 * sparse COLOR, wide SPREAD) the tight stack (each voice the next chord tone 2+ above) is taken. Returns that motion (the
 * MIND's voice-leading cost; for that estimate, full = 0: the 8 open starts only, no E6 penalty, half the work). */
__attribute__((minsize)) static int32_t tbg_voice(const uint8_t *pc, uint8_t *out, uint32_t full)
{
    uint32_t nv = tbgv.nv, k = TBG_CK[tbg_e.color % 6u], r, i, j, cm = 0;
    int32_t best = 0x7FFFFFF, gap = 3 + (int32_t)tbg_e.spread * 6 / 127;
    for (i = 0; i < k; i++) cm |= 1u << pc[i];
    if (tbp_calm && k > 3u) cm &= ~(1u << pc[0]);   /* calm: a rootless 7th / 9th (the 303 has the root) */
    for (r = 0; r < 16u; r++) {               /* (r 8..15: the tight stack, voice on voice: only when nothing else stays under E6) */
        uint8_t c[TBG_NV];
        uint32_t b0 = tbp_calm ? pc[1u + (r & 1u)] : pc[0], used = 1u << b0;
        if (r == 8u && (best < 256 || !full)) break;   /* (the MIND's estimate: the 8 open starts only) */
        int32_t cost = (int32_t)(r >> 3) * 128, nt = 41 + (int32_t)((pc[0] + 7u) % 12u) + (int32_t)(r & 1u) * 12;   /* the bass: F2..E3, or an octave up */
        if (tbp_calm) nt = tbp_floor + (int32_t)((b0 + 12u - tbp_floor % 12u) % 12u);   /* calm: the 3rd (or the 5th) lowest, at the floor or the next one up */
        for (i = 0; i < nv; i++) {
            if (i) {
                int32_t g = (88 - nt) / (int32_t)(nv - i), st, f = -1;   /* (the room left shared by the voices left) */
                if (g > gap) g = gap;
                if (g < 2 || r > 7u) g = 2;
                st = nt + g + (i == 1u ? (int32_t)(r >> 1 & 3u) * 2 : 0);
                for (j = 0; j < 8u && r < 8u && f < 0 && st + (int32_t)j <= 88 - (int32_t)(nv - 1u - i) * 4; j++) if ((cm & ~used) >> ((uint32_t)(st + (int32_t)j) % 12u) & 1u) f = st + (int32_t)j;
                for (j = 0; f < 0; j++) if (cm >> ((uint32_t)(st + (int32_t)j) % 12u) & 1u) f = st + (int32_t)j;
                if (f > 88 && full) cost += 256;                 /* (over E6: any voicing that stays under wins) */
                nt = f > 96 ? f - 12 : f;
                used |= 1u << ((uint32_t)nt % 12u);
            }
            c[i] = (uint8_t)nt;
            cost += tbg_have ? (nt > tbg_note[i] ? nt - tbg_note[i] : tbg_note[i] - nt) : (nt > 62 + tbp_calm * 8 ? nt - 62 - tbp_calm * 8 : 62 + tbp_calm * 8 - nt);
        }
        if (cost < best) { best = cost; memcpy(out, c, nv); }
    }
    return tbg_have ? best : 0;
}

/* MIND: the degree for a slot. MOOD: how likely degree d follows degree c (7-degree tables, a 5-note scale scaled in) */
static const uint8_t TBG_MOODT[4][7][4] = {   /* (two 4-bit weights a byte: degree 2j low, 2j + 1 high) */
    {{0x21,0x53,0x36,0x02},{0x16,0x22,0x25,0x01},{0x22,0x51,0x63,0x02},{0x26,0x11,0x26,0x03},{0x18,0x22,0x51,0x03},{0x43,0x51,0x16,0x02},{0x28,0x21,0x25,0x01}},   /* HOME: cadences back to i */
    {{0x41,0x43,0x44,0x03},{0x13,0x44,0x43,0x03},{0x43,0x41,0x43,0x03},{0x43,0x13,0x34,0x04},{0x33,0x44,0x41,0x03},{0x43,0x43,0x14,0x03},{0x34,0x43,0x43,0x01}},   /* WANDER: anywhere but here */
    {{0x11,0x35,0x72,0x05},{0x13,0x22,0x55,0x04},{0x24,0x21,0x62,0x06},{0x25,0x12,0x53,0x06},{0x35,0x22,0x71,0x05},{0x26,0x32,0x13,0x06},{0x27,0x22,0x63,0x01}},   /* DARK: bVI, bVII, iv */
    {{0x51,0x51,0x51,0x01},{0x11,0x15,0x15,0x05},{0x15,0x51,0x51,0x01},{0x51,0x11,0x15,0x05},{0x15,0x15,0x51,0x01},{0x51,0x51,0x11,0x05},{0x15,0x15,0x15,0x01}},   /* FLOAT: a third away */
};
__attribute__((minsize)) static void tbp_floor_of(void)   /* calm: the voicing's floor: a step over the 303 line's top note (C2 = 36), G3..C4 */
{
    const tb_pat_t *p = &tb_bank.pat[tbs.cur_pat & 15u];
    uint32_t j, k = 0; int32_t t = 0;
    for (j = 0; j < tb_len(p); j++) if (p->time[j] == TB_NOTE) { uint8_t e = p->pitch[(uint32_t)tb_pitch_index(p, j) & 15u]; int32_t m = 36 + (int32_t)(TBP_OCT(e) * 12u + TBP_KEY(e)) + tb_bank.transpose; if (m > t) t = m; k++; }
    t = k ? t + 1 : 60;
    tbp_floor = (uint8_t)(t < 55 ? 55 : t > 60 ? 60 : t);
}
__attribute__((minsize)) static uint32_t tbg_pick(const uint8_t *w, uint32_t slot)
{
    static const int8_t IVS[12] = {10, -5, 0, 8, 8, 2, -3, 6, -3, 1, 4, 3};   /* a note this many semitones above the chord root: how well it sits */
    uint32_t n = tbp_n_of(), cur = tbg_deg % n, d, i, best = cur, seed = tbp_cur_seed(), fol = tbg_e.follow;
    int32_t bs = -0x7FFFFFF, cs = 0;
    if (tbp_calm) tbp_floor_of();
    for (d = 0; d < n; d++) {
        uint8_t pc[TBG_NV], vo[TBG_NV];
        uint32_t dd = d * 7u / n;
        int32_t s = (int32_t)((TBG_MOODT[tbg_e.mood & 3u][cur * 7u / n][dd >> 1] >> (dd & 1u) * 4u) & 15u) * 6;
        s += ((int32_t)(tbp_hash(seed, slot * 16u + d) % 17u) - 8) * (int32_t)(140u - fol) / 32;
        tbg_tones(d, pc);
        for (i = 0; i < 12u; i++) {
            uint32_t k;
            int32_t g;
            if (!w[i]) continue;
            g = IVS[(i + 12u - pc[0]) % 12u];
            for (k = 1; k < TBG_CK[tbg_e.color % 6u]; k++) if (i == pc[k]) { g += 2; break; }
            s += (int32_t)w[i] * g * (int32_t)(fol + 8u) / 64;
        }
        s -= tbg_voice(pc, vo, 0) / 3;
        if (d == cur) { s += 6; cs = s; }
        if (s > bs) { bs = s; best = d; }
    }
    return bs > cs + 6 ? best : cur;             /* a change needs a margin */
}

#if TBG_FULL
/* MIDI OUT: the chord and the line as notes on a channel; queued here (the plan runs in the audio interrupt), sent by the main loop */
static uint32_t tbg_mq[32] TBP_BSS;
static volatile uint8_t tbg_mw TBP_BSS, tbg_mr TBP_BSS;
static uint8_t tbg_mon[TBG_NV + 1u] TBP_BSS, tbg_mch TBP_BSS;   /* the notes sounding on MIDI (the line last), their channel */
static void tbg_mput(uint32_t on, uint32_t note, uint32_t vel)
{
    if ((uint8_t)(tbg_mw - tbg_mr) < 32u) { tbg_mq[tbg_mw & 31u] = (on ? 0x90u : 0x80u) | (tbg_mch - 1u) | note << 8 | vel << 16; tbg_mw++; }
}
__attribute__((minsize)) static void tbg_midi_off(uint32_t line_only)
{
    uint32_t i;
    for (i = line_only ? TBG_NV : 0u; i <= TBG_NV; i++) if (tbg_mon[i]) { tbg_mput(0, tbg_mon[i], 0); tbg_mon[i] = 0; }
}
__attribute__((minsize)) static void tbg_midi_chord(void)
{
    uint32_t i, j;
    if (tbg_mch != tbg_e.midi || !tbp_set.on) { tbg_midi_off(0); tbg_mch = tbp_set.on ? tbg_e.midi : 0u; }
    if (!tbg_mch || !tbgv.envt) return;          /* (only while it sounds: playing, a live key, FREEZE) */
    for (i = 0; i < TBG_NV; i++) {               /* off: a sounding note not in the new chord; on: a new one */
        uint32_t keep = 0;
        for (j = 0; j < tbgv.nv; j++) keep |= tbg_mon[i] == tbg_note[j];
        if (tbg_mon[i] && !keep) { tbg_mput(0, tbg_mon[i], 0); tbg_mon[i] = 0; }
    }
    for (j = 0; j < tbgv.nv; j++) {
        uint32_t have = 0, fr = TBG_NV;
        for (i = 0; i < TBG_NV; i++) { have |= tbg_mon[i] == tbg_note[j]; if (!tbg_mon[i] && fr == TBG_NV) fr = i; }
        if (!have && fr < TBG_NV) { tbg_mon[fr] = tbg_note[j]; tbg_mput(1, tbg_note[j], 64); }
    }
}
static void tbp_midi_service(void)               /* main loop */
{
    while (tbg_mr != tbg_mw) { uint32_t v = tbg_mq[tbg_mr & 31u]; midi_send(v & 0xFFu, (v >> 8) & 0x7Fu, (v >> 16) & 0x7Fu); tbg_mr++; }
}
#define TBG_MIDI_CHORD() tbg_midi_chord()
#else
#define TBG_MIDI_CHORD() ((void)0)
#endif

__attribute__((minsize)) static void tbg_set_chord(uint32_t deg)
{
    uint8_t pc[TBG_NV], vo[TBG_NV];
    uint32_t i, sh = tbgv.shape == 1u ? 7u : 10u;   /* WIDE: ~7 cents apart, else ~1.7 */
    tbg_deg = (uint8_t)deg;
    if (tbp_calm) tbp_floor_of();
    tbg_tones(deg, pc);
    tbg_voice(pc, vo, 1);
    for (i = 0; i < TBG_NV; i++) {
        uint32_t b;
        tbg_note[i] = vo[i < tbgv.nv ? i : 0];
        b = tbp_inc_of(tbg_note[i]);
        tbgv.tinc[2u * i] = b; tbgv.tinc[2u * i + 1u] = b + (b >> sh);
    }
    if (tbp_ps == 3u) {                          /* v2.2.7 DRONE: the lowest voice an octave down: a pedal under the chord */
        uint32_t j = 0, b;
        for (i = 1; i < tbgv.nv; i++) if (tbg_note[i] < tbg_note[j]) j = i;
        if (tbg_note[j] >= 53u) tbg_note[j] -= 12u;   /* (never under F2 41: v2.2.2's own lowest voices are 41..46) */
        b = tbp_inc_of(tbg_note[j]); tbgv.tinc[2u * j] = b; tbgv.tinc[2u * j + 1u] = b + (b >> sh);
    }
    tbg_have = 1; tbg_chg = 1;
    TBG_MIDI_CHORD();
#ifdef DINGHY_HOST
    printf("pad: chord deg %u notes", (unsigned)deg);
    for (i = 0; i < tbgv.nv; i++) printf(" %u", (unsigned)tbg_note[i]);
    printf(" (slot %u)\n", (unsigned)tbg_slotn);
    TBP_HLOG("C %u %u %u %u %u %u %u %u %u %u", (unsigned)tbgv.nv, tbg_note[0], tbg_note[1], tbg_note[2], tbg_note[3], tbg_note[4], tbg_note[5], tbg_note[6], tbg_note[7], (unsigned)tbp_set.on);
#endif
}

/* the length of a chord slot (v1.9.1's EVERY): twelfths of a step for triplet / dotted values, else steps */
static uint32_t tbp_u12(uint32_t len)
{
    static const uint8_t U[4] = {16, 36, 32, 72};
    uint32_t e = (uint32_t)tbg_e.every - TBP_EV_8T;
    return e < 4u ? U[e] : (e == 4u ? 4u : 9u) * len;
}
static uint32_t tbp_slot_unit(uint32_t len)
{
    static const uint8_t U[3] = {2, 4, 0};
    uint32_t e = tbg_e.every % TBP_EV_N;
    if (e >= TBP_EV_8T) return (tbp_u12(len) + 11u) / 12u;
    if (e < 2u) return U[e];
    if (e == 2u) return len / 2u ? len / 2u : 1u;
    return len;
}

/* v2.2: the louder top of the GHOST LEVEL curve: the extra gain at LEVEL 127 (Q15; 59584 ~ 32767 x (10^(9/20) - 1) = 59583.0, so 127 = +9.00 dB).
 * The one place to change it (0 = the v2.1.1 curve). TBP_G80 = the LEVEL 80 gain, (80 x 80 x 32767) / 16129 */
#define TBP_LEVEL_TOP 59584u
#define TBP_G80 13001
_Static_assert(TBP_G80 == (80 * 80 * 32767) / 16129, "LEVEL 80 gain");
/* what plays (control rate, also called by the knobs): scene A, or A..B by MORPH; then the coefficients */
__attribute__((minsize)) static void tbp_publish(void)
{
    uint32_t t = tbg_tide >> 24, tide = (t < 128u ? t : 255u - t), l = tbg_lfo >> 17;
    int32_t k, lfo = (int32_t)(l < 16384u ? l : 32767u - l);   /* 0..16383 */
#if TBG_FULL
    {
        uint32_t i, m = tbp_set.morph;
        const uint8_t *a = &tbp_set.on, *b = &tbp_setb.on;
        uint8_t *e = &tbg_e.on;
        tbg_e = tbp_set;
        for (i = TBG_LEVEL; i <= TBG_TIDE; i++)  /* the amounts glide from A to B; the choices switch at the middle */
            e[i] = (0x1A48Au >> i) & 1u ? (uint8_t)(a[i] + ((int32_t)(b[i] - a[i]) * (int32_t)m) / 100) : m >= 50u ? b[i] : a[i];
    }
#else
    tbg_e = tbp_set;
#endif
    tbgv.nv = tbg_e.voices < 3u ? 3u : tbg_e.voices > TBG_NV ? TBG_NV : tbg_e.voices;
    tbgv.shape = tbg_e.shape;
    tbgv.pulse = tbg_e.pulse;
    tbgv.line = tbg_e.line;
    {   /* Q15, squared (127 = 1.0, v1.7-v2.1.1). v2.2 (Hans: the pads louder at the top): LEVEL 0..80 keep that gain exactly; above 80 a
           smooth lift (u^2: no step and no kink at 80, rising all the way) adds up to TBP_LEVEL_TOP at 127 = +9.00 dB (32767 -> 92351) */
        uint32_t lv = tbg_e.level, g0 = (lv * lv * 32767u) / 16129u, u = lv > 80u ? lv - 80u : 0u;
        tbgv.g = (int32_t)(g0 + ((g0 * u * u) / 2209u) * TBP_LEVEL_TOP / 32767u);   /* (2209 = 47^2; <= 32767 x 59584 fits 32 bits) */
        if (tbp_calm) tbgv.g -= tbgv.g >> 2;     /* v2.2.4 calm: -2.5 dB (the keytracked filter and no PULSE gating would make it ~2.5 LU louder; it must not be: measured over 30-min shows) */
    }
    {
        static const uint8_t NORM[6] = {181, 157, 140, 128, 118, 111};  /* 256 x sqrt(3 / voices): the level does not jump with VOICES */
        tbgv.norm = NORM[tbgv.nv - 3u];
    }
    k = 200 + (int32_t)tbg_e.tone * 80;
    k += ((k * lfo) >> 12) * (int32_t)tbg_e.motion >> 7;                  /* MOTION: up to x5 at the top of the LFO (brightness, not level) */
    k -= (k * (int32_t)(127u - tide) >> 8) * (int32_t)tbg_e.tide >> 7;   /* TIDE: the slow ebb closes it up to half */
    k += tbg_bright;
    if (tbp_calm) k += k >> 1;                   /* v2.2.4 calm: the filter keytracks the voicing's lift (about 7 semitones up: the cutoff x 1.5), so TONE sounds as before */
    tbgv.k = k < 120 ? 120 : k > 16000 ? 16000 : k;
    tbgv.envt = (tbs.running || tbg_hold || (tbg_frz && tbg_have)) && !tbp_dip && !tbp_gate ? 32767 : 0;   /* stopped: it lets go (FREEZE keeps it) */
}

static int tbp_active(void) { return tbp_set.on && (tbs.running || tbgv.env > 32 || tbgv.envt > 0); }
static void tbp_begin(void) { tbp_nm = 0; }
static void tbp_mark_step(uint32_t off, uint8_t step)
{
    if (!tbp_set.on || tbp_nm >= TBP_NSMARK) return;
    tbp_moff[tbp_nm] = (uint16_t)off;
    tbp_mstep[tbp_nm] = step;
    tbp_nm++;
}

/* FATE, each step: the register moves (LOCK: the recycled bit flips with 0..50 % chance; FREEZE holds it), the LINE plucks a
 * chord tone an octave up, the PULSE stabs (Euclidean, rotated by the seed; a ratchet half a step later when bit 4 is set) */
__attribute__((noinline, minsize)) static void tbg_step(uint32_t st)
{
    uint32_t r = tbg_reg, len = tbg_e.length < 2u ? 2u : tbg_e.length > 16u ? 16u : tbg_e.length, fb = (r >> (len - 1u)) & 1u;
    const tb_pat_t *p = &tb_bank.pat[tbs.cur_pat & 15u];
    if (!tbg_frz && tbp_hash(r ^ tbp_cur_seed() << 16, tbg_stepn) % 200u >= 100u + tbg_e.lock) fb ^= 1u;
    r = ((r << 1) | fb) & 0xFFFFu;               /* bit len-1 comes back round: a loop of LENGTH steps */
    tbg_reg = (uint16_t)r;
    tbg_stepn++;
    if (tbgv.line && ((tbp_calm && !tbp_live) ? (r & 15u) == 15u : ((r & 3u) == 3u || (tbgv.line == 2u && (r & 1u))))) {   /* (calm: one step in 16; lively: the feel's LINE) */
        uint32_t note = tbg_note[(r >> 2) % tbgv.nv] + 12u, b;
        if (note > 96u) note -= 12u;
        b = tbp_inc_of((int)note);
        tbgv.inc[2u * TBG_NV] = b; tbgv.inc[2u * TBG_NV + 1u] = b + (b >> 9);
        tbgv.lenv = 26000;
        TBP_HLOG("L %u", (unsigned)note);
#if TBG_FULL
        if (tbg_mch) { tbg_midi_off(1); tbg_mon[TBG_NV] = (uint8_t)note; tbg_mput(1, note, 90); }
#endif
    }
    if (tbp_ps >= 4u && tbp_ps <= 6u) {          /* v2.2.7 STABS (off-beat 8ths, ~2 a bar, looping with LENGTH), ANSWER (in the 303's gaps), ARP (dotted 8ths up the chord) */
        uint32_t L = tb_len(p), s0 = st % L, s1 = (st + L - 1u) % L, s2 = (st + 1u) % L, tr;
        if (tbp_ps == 4u) tr = (st & 3u) == 2u && ((r >> 3) & 1u);
        else if (tbp_ps == 5u) tr = p->time[s0] == TB_REST && p->time[s2] == TB_REST && p->time[s1] != TB_REST;
        else {
            tr = (tbg_stepn % 3u) == 0u;
            if (tr) {                            /* the next voice up (by pitch), round */
                uint32_t i, k = (tbg_stepn / 3u) % tbgv.nv, best = 0, rk;
                for (i = 0; i < tbgv.nv; i++) { uint32_t j; rk = 0; for (j = 0; j < tbgv.nv; j++) rk += tbg_note[j] < tbg_note[i] || (tbg_note[j] == tbg_note[i] && j < i); if (rk == k) best = i; }
                tbg_av = (uint8_t)best;
            }
        }
        if (tr) { tbgv.stab = 32767; TBP_HLOG("P"); }
    } else if (tbgv.pulse && (((st & 15u) + (tbp_cur_seed() & 15u)) * tbgv.pulse) % 16u < tbgv.pulse) {
        tbgv.stab = 32767; TBP_HLOG("P");
        if ((r & 16u) && (!tbp_calm || tbp_live)) tbg_rat = (tbs.per_q16 >> 16) * 6u;   /* (calm: no ratchet; lively may) */
    }
#ifdef DINGHY_HOST
    if (p->time[st & 15u] == TB_NOTE) { uint8_t e = p->pitch[(uint32_t)tb_pitch_index(p, st & 15u) & 15u]; TBP_HLOG("N %d %u", 36 + (int)(TBP_OCT(e) * 12u + TBP_KEY(e)) + tb_bank.transpose, (unsigned)((e & TBP_ACC) != 0)); }
#endif
    if (p->time[st & 15u] == TB_NOTE && (p->pitch[(uint32_t)tb_pitch_index(p, st & 15u) & 15u] & TBP_ACC))
        tbg_bright = (int32_t)tbg_e.follow * 40;   /* an accent of the 303 opens the cloud a little (decays in ~0.1 s) */
}

__attribute__((noinline, minsize)) static void tbp_plan(uint32_t n)   /* (control rate: small, not fast) */
{
    static const uint8_t LOOP[4][TBG_NV] = {{32, 32, 32, 32, 32, 32, 32, 32}, {32, 64, 48, 96, 32, 64, 48, 96},
                                            {36, 44, 52, 60, 68, 76, 84, 92}, {33, 39, 51, 57, 69, 87, 93, 111}};   /* LOOPS, in 303 steps */
    uint32_t i, v, steplen;
    if (!tbp_set.on) return;
    tbg_tide += n * 23u;                         /* the tide: about 3 minutes a cycle */
    tbg_lfo += n * (40u + (uint32_t)tbg_e.motion * 2u) * 16u;   /* MOTION's LFO: ~12 s .. ~2 s */
    tbg_bright -= tbg_bright >> 4;
    if (tbg_rat) { if (tbg_rat > n) tbg_rat -= n; else { tbg_rat = 0; tbgv.stab = 32767; } }
    tbp_publish();
    if (!tbs.running) {                          /* stopped: a live key blooms its chord for about a second */
        tbp_armed = 1;
        if (tbg_hold > n) tbg_hold -= n; else tbg_hold = 0;
        for (i = 0; i < tb_nev && !tbg_frz; i++) {
            uint8_t w[12] = {0};
            if (tb_ev[i].kind != TBE_NOTE) continue;
            w[(((uint32_t)(tb_ev[i].cv - TB_CV_LOWC_Q16 + 8 * 65536) * 3u) >> 14) % 12u] = 5;   /* (the key's pitch class; cv: 1 V / octave, Q16) */
            tbg_set_chord(tbg_pick(w, tbg_slotn++));
            tbg_hold = 52920u; tbgv.stab = 32767;     /* (PULSE: a stab) */
        }
#if TBG_FULL
        if (!tbg_hold && !tbg_frz && tbg_mch) { tbg_midi_off(0); tbg_mch = 0; }
#endif
    }
    for (i = 0; i < tbp_nm; i++) {               /* the plan: each step the 303 plays */
        uint32_t st = tbp_mstep[i], len = tb_len(&tb_bank.pat[tbs.cur_pat & 15u]), first = tbp_armed, unit = tbp_slot_unit(len);
        static const uint8_t BARS[6] = {1, 1, 1, 1, 2, 4};
        uint32_t e = tbg_e.every % TBP_EV_N, sub = e < TBP_EV_BAR || e >= TBP_EV_8T, fire = first;
        if (first) {                             /* a start: the register from the seed, the breaths staggered */
            tbp_armed = 0; tbg_cyc = 0; tbg_slotn = 0; tbg_stepn = 0; tbg_reg = (uint16_t)(tbp_cur_seed() ^ 0xACE1u);
            for (v = 0; v < TBG_NV; v++) tbgv.bph[v] = v * 0x9E3779B9u;
        }
        else if (st == 0u) tbg_cyc++;
        if (e >= TBP_EV_8T) {
            tbg_acc = first ? 0u : tbg_acc + 12u;
            if (!first && tbg_acc >= tbp_u12(len)) { tbg_acc -= tbp_u12(len); fire = 1; }
        } else if (!first) fire = e < TBP_EV_BAR ? (st % unit) == 0u : (st == 0u && (tbg_cyc % BARS[e]) == 0u);
        if (tbp_ps == 3u && !first && st == 0u) fire = (tbg_cyc % 16u) == 0u;   /* v2.2.7 DRONE: one chord for 16 bars */
        if (tbp_live && !first && st == 0u) {    /* v2.2.6 style movement: acid holds 16-32 bars, house/trance 4/8, GOA a drone (upper voices still move) */
            static const uint8_t HOLD[5] = {16, 8, 8, 4, 32};   /* ACID HOUSE TECHNO TRANCE GOA */
            uint32_t h = HOLD[tbp_sty < 5u ? tbp_sty : 0];
            fire = (tbg_cyc % h) == 0u;
        }
        if (fire && !(tbg_frz && tbg_have)) {
            uint8_t w[12];
            tbp_window(w, st, sub ? unit : len);
            tbg_set_chord(tbg_pick(w, tbg_slotn));
            tbg_slotn++;
        }
        if (first) for (v = 0; v < 2u * TBG_NV; v++) tbgv.inc[v] = tbgv.tinc[v];   /* a start: the voices take their notes at once */
        tbg_step(st);
    }
    if (!tbg_have) { tbg_set_chord(0); for (v = 0; v < 2u * TBG_NV; v++) tbgv.inc[v] = tbgv.tinc[v]; }
    steplen = (tbs.per_q16 >> 16) * 12u + 1u;   /* (the breaths run at the tempo: LOOPS counts 303 steps) */
    for (v = 0; v < TBG_NV; v++) {
        tbgv.binc[v] = 0xFFFFFFFFu / (steplen * LOOP[tbg_e.loops & 3u][v]);
        tbgv.inc[2u * v] += (uint32_t)((int32_t)(tbgv.tinc[2u * v] - tbgv.inc[2u * v]) >> 2);            /* each voice glides to its new tone (~20 ms) */
        tbgv.inc[2u * v + 1u] += (uint32_t)((int32_t)(tbgv.tinc[2u * v + 1u] - tbgv.inc[2u * v + 1u]) >> 2);
    }
}

/* a breath (0..32767) at phase ph: rise 40 %, hang 15 %, fall 35 %, rest 10 %; the cloud never quite empties (floor 1/4) */
static int32_t tbp_breath(uint32_t ph)
{
    uint32_t x;
    ph >>= 16;
    if (ph < 26214u) { x = ph * 5u >> 2; x = ((x * x) >> 16) >> 1; }
    else if (ph < 36044u) x = 32767u;
    else if (ph < 58982u) { x = (58982u - ph) * 2u; x = ((x * x) >> 16) >> 1; if (x > 32767u) x = 32767u; }
    else x = 0;
    return 8192 + (int32_t)(x * 3u >> 2);
}
static inline int32_t tbg_osc(uint32_t ph, uint32_t sh)
{
    int32_t s = (int32_t)(ph >> 16) - 32768;
    if (sh == 2u) return s < 0 ? -26000 : 26000;            /* PULSE */
    if (sh == 3u) return ((s < 0 ? -s : s) << 1) - 32768;   /* SOFT (triangle) */
    return s;                                               /* SAW, WIDE */
}

#if TBG_FULL
#define TBG_GN 16384u                            /* GRAIN: the last 0.37 s, 16-bit */
#define TBG_GL 8192u                             /* a grain: 0.19 s, two overlapping */
#define TBG_EN 1024u                             /* ENSEMBLE: a 23 ms line */
static int16_t tbg_gbuf[TBG_GN] TBP_BSS, tbg_ebuf[TBG_EN] TBP_BSS;
static uint32_t tbg_gw TBP_BSS, tbg_gp[2] TBP_BSS, tbg_gc[2] TBP_BSS, tbg_ew TBP_BSS, tbg_eph TBP_BSS;
static inline int32_t tbg_sat16(int32_t x) { return x > 32767 ? 32767 : x < -32768 ? -32768 : x; }
static inline int32_t tbg_tap(uint32_t dq)       /* the ENSEMBLE line dq / 256 samples back (linear interpolation) */
{
    uint32_t j = tbg_ew - (dq >> 8);
    int32_t a = tbg_ebuf[j & (TBG_EN - 1u)], b = tbg_ebuf[(j - 1u) & (TBG_EN - 1u)];
    return a + (((b - a) * (int32_t)(dq & 255u)) >> 8);
}
#endif

/* core 1 (tbd_job): the cloud, the line, the filter; SMK: GRAIN, ENSEMBLE */
__attribute__((noinline)) static void tbp_mix(int32_t *bus, uint32_t n)
{
    uint32_t i, v, sh = tbgv.shape, nv = tbgv.nv, calm = tbp_calm, arp = tbp_ps == 6u, av = tbg_av;
    int32_t lp = tbgv.lp, lp2 = tbgv.lp2, k = tbgv.k, g = tbgv.g, lenv = tbgv.lenv;
    int32_t amp[TBG_NV];
#if TBG_FULL
    int32_t gr = tbg_e.grain, en = tbg_e.ens;
#endif
    if (!tbp_set.on) return;
    for (i = 0; i < n; i++) {
        int32_t x = 0, y;
        if ((i & 31u) == 0u) {                   /* the levels at 1/32 the rate: breath x the master envelope x the stab */
            int32_t m;
            tbgv.env += (tbgv.envt - tbgv.env) >> (tbp_dip && tbgv.envt < tbgv.env ? 6 : tbp_calm ? 10 : tbgv.envt > tbgv.env ? 5 : 8);   /* (calm: 0.74 s both ways) */
            if (tbgv.pulse) tbgv.stab = (tbgv.stab * 32610) >> 15;
            m = ((tbgv.env * (tbgv.pulse ? (tbp_calm ? 19661 + ((tbgv.stab * 13107) >> 15) : tbgv.stab) : 32767)) >> 15) * tbgv.norm >> 8;   /* (calm PULSE: 60 %..100 %, a 4.4 dB pump) */
            if (arp) { int32_t m0 = (tbgv.env * tbgv.norm) >> 8;   /* v2.2.7 ARP */
                for (v = 0; v < TBG_NV; v++) { amp[v] = v < nv ? (tbp_breath(tbgv.bph[v]) * (v == av ? m << 1 : m0 >> 3)) >> 16 : 0; tbgv.bph[v] += tbgv.binc[v] * 32u; }
            } else
            for (v = 0; v < TBG_NV; v++) {
                amp[v] = v < nv ? (tbp_breath(tbgv.bph[v]) * m) >> 16 : 0;   /* Q14 */
                tbgv.bph[v] += tbgv.binc[v] * 32u;
            }
        }
        for (v = 0; v < TBG_NV; v++) {
            tbgv.ph[2u * v] += tbgv.inc[2u * v];
            tbgv.ph[2u * v + 1u] += tbgv.inc[2u * v + 1u];
            x += ((tbg_osc(tbgv.ph[2u * v], sh) + tbg_osc(tbgv.ph[2u * v + 1u], sh)) * amp[v]) >> 14;
        }
        if (lenv) {                              /* the GHOST LINE: a pluck */
            tbgv.ph[2u * TBG_NV] += tbgv.inc[2u * TBG_NV];
            tbgv.ph[2u * TBG_NV + 1u] += tbgv.inc[2u * TBG_NV + 1u];
            x += ((tbg_osc(tbgv.ph[2u * TBG_NV], 0) + tbg_osc(tbgv.ph[2u * TBG_NV + 1u], 0)) * ((lenv * tbgv.env) >> 15)) >> 15;
            lenv = (lenv * 32763) >> 15;
        }
        x >>= 2;
        lp += ((x - lp) * k) >> 15;              /* two poles: brightness */
        lp2 += ((lp - lp2) * k) >> 15;
        y = (int32_t)(((int64_t)lp2 * g) >> 15);
        if (calm) {                              /* calm: two one-pole high-passes at ~180 Hz (12 dB / octave): the pad leaves the 303's body alone */
            tbp_hp1 += ((y - tbp_hp1) * 830) >> 15; y -= tbp_hp1;
            tbp_hp2 += ((y - tbp_hp2) * 830) >> 15; y -= tbp_hp2;
        }
#if TBG_FULL
        if (!tbg_frz) tbg_gbuf[tbg_gw++ & (TBG_GN - 1u)] = (int16_t)tbg_sat16(y);   /* GRAIN: it records while it moves, */
        else if (gr) {                           /* FREEZE plays two overlapping grains of it */
            {
                int32_t s = 0;
                for (v = 0; v < 2u; v++) {
                    uint32_t c = tbg_gc[v]++, w = c < TBG_GL / 2u ? c : TBG_GL - c;
                    s += (tbg_gbuf[(tbg_gp[v] + c) & (TBG_GN - 1u)] * (int32_t)w) >> 12;
                    if (tbg_gc[v] >= TBG_GL) { tbg_gc[v] = 0; tbg_gp[v] = tbg_gw - TBG_GN + tbp_hash(tbg_gp[v], tbg_gw) % (TBG_GN - TBG_GL); }
                }
                y += ((s - y) * gr) >> 7;
            }
        }
        if (en) {                                /* ENSEMBLE: two taps 3..15 ms back (140..652 samples), moving in opposition (~0.5 Hz) */
            int32_t t;
            tbg_ebuf[tbg_ew & (TBG_EN - 1u)] = (int16_t)tbg_sat16(y);
            tbg_eph += 48700u;
            t = (int32_t)(tbg_eph >> 16) - 32768; t = (t < 0 ? -t : t) - 16384;   /* -16384..16384 */
            y += ((tbg_tap((uint32_t)(101376 + t * 4)) + tbg_tap((uint32_t)(101376 - t * 4))) * en) >> 8;
            tbg_ew++;
        }
#endif
        bus[i] = g > TBP_G80 ? tb_limit(y) : y;   /* v2.2: above LEVEL 80 the bus goes through the mix's soft limiter (a wide-open ENSEMBLE can't overshoot); 0..80 untouched */
    }
    tbgv.lp = lp; tbgv.lp2 = lp2; tbgv.lenv = lenv;
}

/* ---- the main loop's side */
__attribute__((minsize)) static void tbp_clamp_set(void)
{
    uint32_t i;
    uint8_t *a = &tbp_set.on, *b = &tbp_setb.on;
    for (i = 0; i < TBG_NF; i++) {
        if (a[i] < TBG_LO[i] || a[i] > TBG_HI[i]) a[i] = TBG_DEF[i];
        if (b[i] < TBG_LO[i] || b[i] > TBG_HI[i]) b[i] = TBG_DEF[i];
    }
#if !TBG_FULL
    tbp_set.ens = tbp_set.grain = tbp_set.midi = tbp_set.morph = tbp_set.edit = 0;   /* (FM-1: none of these) */
#endif
}
__attribute__((minsize)) static void tbp_defaults(void)    /* pad OFF; scene B = scene A */
{
    uint32_t i;
    memcpy(&tbp_set.on, TBG_DEF, TBG_NF);
    tbp_set.r0 = tbp_set.r1 = 0;
    tbp_setb = tbp_set;
    for (i = 0; i < 16u; i++) tbp_pseed[i] = (uint16_t)(tbp_hash(i, 0x303u) >> 8);
    tbg_have = 0; tbg_deg = 0; tbp_armed = 1; tbg_frz = 0;
    memset(&tbgv, 0, sizeof tbgv);
    tbg_e = tbp_set;
}
/* v1.9 SCENES (ver 6 / 7) -> GHOST: on, LEVEL, TONE, EVERY kept; LFO DEPTH -> MOTION; CHORD TRIAD / 7TH / SUS / QUARTAL -> COLOR
 * the same; STYLE RIFF / WALK / LOOP / HOLD -> MOOD HOME / WANDER / FLOAT / HOME; FEEL STAB / COMP -> PULSE (HITS; SCENE = 5),
 * STRUM -> LINE SPARSE, ARP -> LINE BUSY; LOCK ALL -> LOCK 100; WAVE SAW / PWM / MIX -> SHAPE SAW / PULSE / WIDE; DRIFT d ->
 * FOLLOW 70 - d / 2. The rest at the defaults; scene B = A. A pad-off save stays off. */
__attribute__((noinline, minsize)) static void tbp_from6(const tbp_set6_t *o)
{
    static const uint8_t COL[4] = {0, 1, 3, 4}, MOOD[4] = {0, 1, 3, 0}, SHP[4] = {0, 2, 1, 0}, MD[8] = {0, 16, 1, 2, 0, 16, 0, 0};
    uint32_t md = MD[o->mode & 7u];
    tbp_set.on = o->on & 1u; tbp_set.level = o->level; tbp_set.tone = o->tone; tbp_set.motion = o->lfo_depth; tbp_set.every = o->every;
    tbp_set.color = COL[o->chord & 3u]; tbp_set.mood = MOOD[o->style & 3u]; tbp_set.shape = SHP[o->wave & 3u];
    tbp_set.line = (uint8_t)(md & 3u);
    if (md & 16u) tbp_set.pulse = o->hits ? o->hits : 5u;
    if (o->lock == 2u) tbp_set.lock = 100;
    tbp_set.follow = (uint8_t)(70u - o->drift / 2u);   /* (out of range: tbp_clamp_set puts the default back) */
    tbp_setb = tbp_set;
}
/* v1.7 / v1.8 (ver 4 / 5): on, LEVEL, TONE, LFO DEPTH -> MOTION; CHORD 7THs -> COLOR 7TH, SUS -> SUS; the rest at the defaults */
__attribute__((minsize)) static void tbp_from5(const tbp_set5_t *o)
{
    static const uint8_t CH[8] = {0, 3, 0, 0, 3, 3, 1, 1};
    tbp_set.on = o->on & 1u; tbp_set.level = o->level; tbp_set.tone = o->tone; tbp_set.motion = o->lfo_depth;
    tbp_set.color = CH[o->chord & 7u];
    tbp_setb = tbp_set;
}
__attribute__((minsize)) static void tbp_toggle(void)       /* GHOST 1 SEL */
{
    tbp_set.on ^= 1u; tbp_armed = 1; tbg_frz = 0;
#if TBG_FULL
    tbg_midi_off(0); tbg_mch = 0;
#endif
    tbp_publish();
}
/* the knobs: field f (1..21) of the scene being edited (EDIT, SMK) or the globals; EVERY by its knob order */
static tbp_set_t *tbg_ed(uint32_t f) { return (TBG_FULL && tbp_set.edit && f <= TBG_TIDE) ? &tbp_setb : &tbp_set; }
__attribute__((minsize)) static int tbp_pget(uint32_t f)
{
    uint32_t v = (&tbg_ed(f)->on)[f], q = 0;
    if (f != TBG_EVERY) return (int)v;
    while (q + 1u < TBP_EV_N && TBP_EVORD[q] != v) q++;
    return (int)q;
}
__attribute__((minsize)) static void tbp_pset(uint32_t f, int v)
{
    (&tbg_ed(f)->on)[f] = (uint8_t)(f == TBG_EVERY ? TBP_EVORD[(uint32_t)v % TBP_EV_N] : (uint32_t)v);
    tbp_publish();
}
__attribute__((minsize)) static const char *tbp_list(uint32_t f, int v)     /* the names of the list knobs */
{
    static const char T[] = "HOME\0WANDER\0DARK\0FLOAT\0TRIAD\0" "7TH\0" "9TH\0SUS\0QUARTAL\0CLOUD\0TIGHT\0EVEN\0ODD\0PRIME\0OFF\0SPARSE\0BUSY\0SAW\0WIDE\0PULSE\0SOFT\0A\0B";
    const char *p = T;
    uint32_t o = (uint32_t)v + (f == TBG_MOOD ? 0u : f == TBG_COLOR ? 4u : f == TBG_LOOPS ? 10u : f == TBG_LINE ? 14u : f == TBG_SHAPE ? 17u : 21u);
    while (o--) while (*p++) {}
    return p;
}
#if TBG_FULL
__attribute__((minsize)) static void tbp_copy_scene(void)   /* GHOST 6 SEL: the scene being edited onto the other */
{
    tbp_set_t s = tbp_set;
    if (tbp_set.edit) memcpy(&tbp_set.level, &tbp_setb.level, TBG_TIDE);
    else memcpy(&tbp_setb.level, &s.level, TBG_TIDE);
    tbp_publish();
}
#endif
#ifdef DINGHY_HOST
static void tbp_host_env(void)                   /* host tests: TB_GHOST="on=1 mood=2 ... frz=1 b.tone=90" */
{
    static const char *const K[TBG_NF] = {"on", "level", "mood", "follow", "color", "every", "voices", "spread", "loops", "line", "lock",
                                          "length", "pulse", "tone", "shape", "motion", "tide", "ens", "grain", "midi", "morph", "edit"};
    char kv[400], *t;
    uint32_t f;
    if (!getenv("TB_GHOST")) return;
    strncpy(kv, getenv("TB_GHOST"), sizeof kv - 1); kv[sizeof kv - 1] = 0;
    for (t = strtok(kv, " "); t; t = strtok(0, " ")) {
        char *q = strchr(t, '='), *nm = t;
        uint8_t *rec = &tbp_set.on;
        if (!q) continue;
        *q = 0;
        if (nm[0] == 'b' && nm[1] == '.') { rec = &tbp_setb.on; nm += 2; }
        if (!strcmp(nm, "frz")) { tbg_frz = (uint8_t)atoi(q + 1); continue; }
        for (f = 0; f < TBG_NF; f++) if (!strcmp(nm, K[f])) rec[f] = (uint8_t)atoi(q + 1);
    }
    tbp_clamp_set();
    tbp_publish();
}
#endif
