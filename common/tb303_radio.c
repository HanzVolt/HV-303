/* SPDX-License-Identifier: GPL-3.0-only */
/* HV-303 v2.2 RADIO (ported from /workspace/hv303-radio/proto, DESIGN.md): an autonomous show director. Main loop only, once per new
 * 16th (tbd.cnt); it never runs in the IRQ, USB or tb303_render. It drives the existing engines through their own
 * main-loop entry points: param_set (every page knob, clamped to the page's range, published as a knob turn would be),
 * tb_generate / tb_evolve via the EVOLVE shadow (swapped by the ISR at the pattern end), pattern_select (queued to the
 * pattern end), the drum lane's BREAK / BUILD / DROP requests and FILL hold, the GHOST seed / freeze / toggle calls.
 * One table row per driven knob ("lane"); the code is a small interpreter over the tables.
 * v2.2 firmware: started and stopped in LIVE (OCT- then OCT+); the user's patterns are never written: every RADIO line plays from the
 * scratch slots 15 / 16 (indices 14 / 15), saved at the start and put back once playback has left them (or the transport stops);
 * SAVE waits while RADIO runs (after it, a SAVE stores the saved slots). BUILD top RESONANCE 70 (Hans), back to <= 59 by the drop. */
#ifndef TBR_ARC_SHORT_ONLY
#define TBR_ARC_SHORT_ONLY 0
#endif
enum { TBR_INTRO, TBR_BUILD, TBR_DROP, TBR_BREAK, TBR_OUTRO };
enum { SRC_E, SRC_NE, SRC_TRI, SRC_ETRI, SRC_TRK, SRC_SEC };
#define LN(pg, k, lo, hi, src, st) {(uint8_t)((pg) * 4 + (k)), lo, hi, (uint8_t)((src) | (st) << 4)}
typedef struct { uint8_t pid, lo, hi, mode; } tbr_lane_t;
#ifndef TBR_UPLVL
#define TBR_UPLVL 1                              /* v2.2.2 (SMK-37 only: scene B is its own): scene B's LEVEL over scene A, which MORPH (energy) glides to. Was +10, which in the lift zone above LEVEL 80 is +3..5 dB more pad on every high-energy section: the pad sat 1.7 dB too far up on the SMK (Hans: 303 'a tad too low' vs the pad); +1 puts it 1.7 dB down (pad -9.6 -> -11.3 LU under the 303) */
#endif
#if TBG_FULL
#ifndef TBR_PADLO
#define TBR_PADLO 85                             /* v2.2.1 GHOST LEVEL in RADIO (was 45..105): the SMK-37's ENSEMBLE makes its pad ~4 dB fuller at the same LEVEL */
#define TBR_PADHI 120
#endif
#else
#define TBR_PADLO 100
#define TBR_PADHI 127
#endif
/* the driven knobs: page, slot, the musical range (inside the page's own range), what moves it, the most it moves
   per 16th (0 = a switch: set only on a bar line) */
static const tbr_lane_t TBR_LANE[] = {
    /* ACID GEN (per track, before the line is made) */
    LN(PG_GEN1, 0, 0, 5, SRC_TRK, 0), LN(PG_GEN1, 1, 0, 11, SRC_TRK, 0), LN(PG_GEN1, 2, 45, 80, SRC_TRK, 0), LN(PG_GEN1, 3, 10, 45, SRC_TRK, 0),
    LN(PG_GEN2, 0, 15, 45, SRC_TRK, 0), LN(PG_GEN2, 1, 10, 40, SRC_TRK, 0), LN(PG_GEN2, 2, 5, 30, SRC_TRK, 0), LN(PG_GEN3, 1, 1, 3, SRC_TRK, 0),
    /* 303 panel */
    LN(PG_PANEL_A, 0, 18, 100, SRC_ETRI, 3), LN(PG_PANEL_A, 1, 40, 63, SRC_E, 2), LN(PG_PANEL_A, 2, 25, 100, SRC_ETRI, 3), LN(PG_PANEL_A, 3, 20, 95, SRC_NE, 2),
    LN(PG_PANEL_B, 0, 50, 120, SRC_E, 3), LN(PG_PANEL_B, 2, 0, 1, SRC_TRK, 0),
    /* DEVILFISH (they act when MODEL = DEVILFISH; set all the time so a switch lands on a musical setting) */
    LN(PG_DF1, 0, 28, 68, SRC_E, 2), LN(PG_DF1, 1, 0, 80, SRC_TRK, 0), LN(PG_DF1, 2, 0, 40, SRC_TRK, 0), LN(PG_DF1, 3, 0, 90, SRC_TRK, 0),
    LN(PG_DF2, 0, 40, 120, SRC_NE, 2), LN(PG_DF2, 1, 30, 110, SRC_TRK, 0), LN(PG_DF2, 2, 0, 2, SRC_SEC, 0), LN(PG_DF2, 3, 0, 1, SRC_TRK, 0),
    LN(PG_DF3, 0, 2, 2, SRC_TRK, 0), LN(PG_DF3, 2, 0, 40, SRC_E, 2),
    /* DELAY, REVERB (the throws land on top, the lane rides them back) */
    LN(PG_DELAY, 0, 1, 5, SRC_TRK, 0), LN(PG_DELAY, 1, 30, 75, SRC_SEC, 2), LN(PG_DELAY, 2, 0, 45, SRC_NE, 2), LN(PG_DELAY, 3, 40, 110, SRC_TRK, 0),
    LN(PG_REVERB, 0, 100, 127, SRC_TRK, 0), LN(PG_REVERB, 1, 90, 120, SRC_TRK, 0), LN(PG_REVERB, 2, 0, 55, SRC_NE, 2), LN(PG_REVERB, 3, 60, 105, SRC_TRK, 0),
    /* 303 EQ colour per track (+-3 dB around flat; the build's bass cut is an event) */
    LN(PG_EQ1, 0, 9, 15, SRC_TRK, 0), LN(PG_EQ1, 1, 9, 15, SRC_TRK, 0), LN(PG_EQ1, 2, 9, 14, SRC_TRK, 0), LN(PG_EQ1, 3, 9, 13, SRC_TRK, 0),
    LN(PG_EQ2, 0, 9, 13, SRC_TRK, 0), LN(PG_EQ2, 1, 10, 14, SRC_TRK, 0), LN(PG_EQ2, 2, 10, 15, SRC_TRK, 0), LN(PG_EQ2, 3, 10, 15, SRC_TRK, 0),
    LN(PG_EQ3, 0, 9, 14, SRC_TRK, 0), LN(PG_EQ3, 1, 8, 13, SRC_TRK, 0), LN(PG_EQ3, 2, 1, 1, SRC_TRK, 0),
    /* drums */
    LN(PG_GROOVE, 0, 50, 58, SRC_TRK, 0), LN(PG_GROOVE, 1, 1, 4, SRC_E, 0), LN(PG_DGEN, 1, 1, 4, SRC_E, 0), LN(PG_DGEN, 2, 0, 40, SRC_TRK, 0),
    LN(PG_DFX, 0, 0, 45, SRC_E, 2), LN(PG_DFX, 1, 0, 70, SRC_TRK, 0), LN(PG_DRUMS, 1, 100, 112, SRC_TRK, 0), LN(PG_DRUMS, 2, 10, 14, SRC_TRK, 0),   /* v2.2.6 RADIO drum LEVEL 100..112 (~+3 dB) */
    /* GHOST */
    LN(PG_PAD1, 0, TBR_PADLO, TBR_PADHI, SRC_NE, 2), LN(PG_PAD1, 1, 0, 3, SRC_SEC, 0), LN(PG_PAD1, 2, 40, 100, SRC_TRK, 0), LN(PG_PAD1, 3, 0, 5, SRC_SEC, 0),
    LN(PG_PAD2, 0, 7, 11, SRC_TRK, 0), LN(PG_PAD2, 1, 3, 8, SRC_E, 0), LN(PG_PAD2, 2, 20, 110, SRC_TRK, 0), LN(PG_PAD2, 3, 0, 3, SRC_TRK, 0),
    LN(PG_PAD3, 0, 0, 2, SRC_SEC, 0), LN(PG_PAD3, 1, 40, 100, SRC_TRK, 0), LN(PG_PAD3, 2, 4, 16, SRC_TRK, 0), LN(PG_PAD3, 3, 0, 9, SRC_SEC, 0),
    LN(PG_PAD4, 0, 20, 100, SRC_ETRI, 2), LN(PG_PAD4, 1, 0, 3, SRC_TRK, 0), LN(PG_PAD4, 2, 10, 90, SRC_E, 2), LN(PG_PAD4, 3, 10, 90, SRC_TRK, 0),
#if TBG_FULL
    LN(PG_PAD5, 0, 0, 100, SRC_TRK, 0), LN(PG_PAD5, 1, 0, 90, SRC_SEC, 0), LN(PG_PAD6, 1, 0, 100, SRC_E, 2),
#endif
    LN(PG_DFX, 3, 15, 45, SRC_E, 2),             /* v2.2 PAD DUCK: GHOST under the 303, deeper with the energy (and INTENSITY); v2.2.1: 15..45 (was 40..90: up to -8.6 dB on a drop) */
};
#define TBR_NL (sizeof TBR_LANE / sizeof TBR_LANE[0])
#define TBR_L_CUT 8
#define TBR_L_RES 9
#define TBR_RB 70                                /* a build's top RESONANCE (the normal ceiling is 63; Hans approved 70) */
#define TBR_RD 59                                /* RESONANCE at the drop's downbeat, at most */
#define TBR_SA (TB_NPAT - 2u)                    /* the scratch slots: 15 and 16 */
#define TBR_L_DLYMIX 26
#define TBR_L_DLYFB 25
#define TBR_L_RV303 30
/* the arcs: section << 2 | length code (4, 8, 16, 32 bars), 0xFF ends */
static const uint8_t TBR_ARC[][16] = {
    {0 << 2 | 2, 1 << 2 | 1, 2 << 2 | 3, 3 << 2 | 2, 1 << 2 | 1, 2 << 2 | 2, 4 << 2 | 2, 0xFF},   /* 112 bars: the club track */
    {0 << 2 | 1, 1 << 2 | 1, 2 << 2 | 2, 3 << 2 | 1, 1 << 2 | 1, 2 << 2 | 3, 4 << 2 | 1, 0xFF},   /* 88 */
    {0 << 2 | 2, 2 << 2 | 2, 3 << 2 | 1, 1 << 2 | 1, 2 << 2 | 2, 4 << 2 | 1, 0xFF},              /* 72: straight in */
    {0 << 2 | 1, 1 << 2 | 1, 2 << 2 | 2, 3 << 2 | 1, 1 << 2 | 1, 2 << 2 | 2, 4 << 2 | 1, 0xFF},   /* 72: the radio edit */
    {0 << 2 | 1, 1 << 2 | 1, 2 << 2 | 2, 3 << 2 | 1, 1 << 2 | 1, 2 << 2 | 1, 4 << 2 | 0, 0xFF},   /* 52: the short one */
    /* v2.2.6 GOA 5-7 min arcs (192 / 208 / 240 / 256 bars). Intros and outros are at least 16. */
    {0 << 2 | 2, 1 << 2 | 2, 2 << 2 | 3, 3 << 2 | 2, 1 << 2 | 2, 2 << 2 | 3, 3 << 2 | 2, 1 << 2 | 2, 2 << 2 | 2, 4 << 2 | 2, 0xFF}, /* 192 */
    {0 << 2 | 2, 1 << 2 | 2, 2 << 2 | 3, 3 << 2 | 2, 1 << 2 | 3, 2 << 2 | 3, 3 << 2 | 2, 1 << 2 | 2, 2 << 2 | 2, 4 << 2 | 2, 0xFF}, /* 208 */
    {0 << 2 | 3, 1 << 2 | 2, 2 << 2 | 3, 3 << 2 | 2, 1 << 2 | 3, 2 << 2 | 3, 3 << 2 | 2, 1 << 2 | 2, 2 << 2 | 3, 4 << 2 | 2, 0xFF}, /* 240 */
    {0 << 2 | 3, 1 << 2 | 3, 2 << 2 | 3, 3 << 2 | 2, 1 << 2 | 3, 2 << 2 | 3, 3 << 2 | 2, 1 << 2 | 2, 2 << 2 | 3, 4 << 2 | 2, 0xFF}, /* 256 */
};
#define TBR_GOA_ARC 5u
#define TBR_NGOA_ARC 4u
#define TBR_NARC_SHORT 5u
static const uint8_t TBR_E0[5] = {25, 60, 104, 34, 60}, TBR_E1[5] = {55, 124, 116, 46, 14};
/* v2.2.5 RADIO's five styles: ACID HOUSE TECHNO TRANCE GOA (Hans: "add Goa to RADIO ... with your defaults", /workspace/hv303-goa/DESIGN.md section 4).
   GOA: 143..146 BPM, PHRYGIAN or ACID, root C / E / F, 303 DENSITY 70..85, ACCENTS 12..25, the TRANCE drum pack (4/4 kick, claps, offbeat open hat),
   filter rides of 16 or 24 bars in the drops (v2.2.6), 176-256 bar arcs (5-7 min at 143-146 BPM), and Plastikman-style layer dropouts that never mute the 303.
   It is drawn with the other four (the same 50 % new style per track; GOA takes 1 in 5 of the new styles, from its own random stream so the older four styles play exactly the v2.2.4 shows), no control until a GENRE lock. A jump to or from GOA takes
   the whole tempo step (the 6 BPM per track rule stays for the other four) at 2 BPM a bar while the gap is over 8, then 1 BPM a bar.
   v2.2.6: SELECT is GENRE (AUTO / the five styles), not saved, AUTO at each start. Locked GOA also draws PHRYGIAN DOMINANT as a third scale (AUTO GOA stays PHRYGIAN or ACID). */
#define TBR_NG 5u
#define TBR_ACID 0u
#define TBR_GOA 4u
static const uint8_t TBR_BPM_LO[TBR_NG] = {122, 118, 126, 132, 143}, TBR_BPM_HI[TBR_NG] = {130, 125, 135, 140, 146};   /* ACID HOUSE TECHNO TRANCE GOA */
static const char *const TBR_GNAME[TBR_NG] = {"ACID", "HOUSE", "TECHNO", "TRANCE", "GOA"};
static const char *const TBR_SEC_NAME[5] = {"INTRO", "BUILD", "DROP", "BREAK", "OUTRO"};
/* the kit choices per track: lane, first, last SOUND (1..26; 0 AUTO stays half the time) */
static const uint8_t TBR_KIT[4][3] = {{TBD_KICK, 1, 7}, {TBD_SNARE, 8, 11}, {TBD_CLAP, 12, 13}, {TBD_CH, 14, 16}};
static struct {
    uint8_t on, sec, arc, ai, genre, track, df, mute303, energy, fast;   /* fast: this track's tempo glide is 2 BPM a bar while 9+ away (to or from GOA) */
    uint16_t bar, sbar, slen, bpm_to;            /* show bar, the section's first bar and length */
    uint32_t rng, last_cnt;
    uint8_t rv[TBR_NL], own[TBR_NL], lw[TBR_NL]; /* per lane: the track / section roll; bars a hand keeps it; the hand-back's last write */
    uint8_t os, op;                              /* v2.2.1: the section and page RADIO was started from (it returns there) */
    uint8_t fill, skip, inten, pa, hand, trim, rest;   /* hand: 16ths of easing left after a hand-back; rest: the user's 15 / 16 to put back */
    uint32_t hot, seen;                          /* the output meter: samples at the limiter's hold / samples looked at */
    uint32_t grng;                               /* v2.2.5 GOA: its own random numbers (the style draw and a GOA track's scale / root / density / accents): the other styles' shows are the same as in v2.2.4 */
    uint32_t xrng;                               /* v2.2 excursions: their own random numbers (the show itself is the same with or without them) */
    uint8_t xs, xd, xh, xr, xc, xr0, xc0, xhm;    /* excursion: 0 none / 1 in / 2 out; 16ths to hold; HARSH 16ths so far; target RESO, CUTOFF; where it came from; HARSH limit */
    uint16_t xcool;                              /* 16ths before the next one may start */
    uint8_t key, scl, pf, pn, pmd, pcl, pst, pj; /* v2.2.3 K6 / K7 / K8: KEY (0 AUTO, 1..12 = C..B), SCALE (0 AUTO, 1..TBS_N), the pad feel (0 none, 1..8), rerolls so far, its MOOD and COLOR, the crossfade stage, the jump request */
    uint32_t krng, pt;                           /* the pad rerolls' own random numbers (the show itself is the same with or without them); the crossfade's clock */
    uint8_t pbusy, pnop, psoff, pforce, pba, pbb; /* v2.2.4 calm pad: the 303 is busy (this bar); a pad-free track; a pad-free section; K8 brought the pad back (to the track's end); the bag's 2 pad-free tracks */
    uint32_t prng;                               /* the pad plan's own random numbers (the show is otherwise the same) */
    uint8_t glock, gchg, ride, dlow0, dlow1, dhat0, dhat1; /* v2.2.6: GENRE lock (0 AUTO, 1..5), phrase-change queued, GOA ride bars (16/24), layer-dropout windows (bar in the section, [0,1)) */
    uint8_t psty, plast, pbag[5][10], pbi[5];  /* v2.2.7 the track's pad play style, the last one (+1), the per-genre shuffled bags */
    uint8_t tmv, ltmv; uint32_t mrng;           /* v2.2.7 this track's transition move (once per track), the last track's (+1) */
    uint8_t lkfl;                                /* v2.2.7: the last song's kick (+1; tbr_kfl is this song's) */
    uint32_t drng;                               /* v2.2.6 GOA: arcs, 16/24-bar rides, locked-GOA PHRYG DOM, layer dropouts (the other streams stay as in v2.2.5) */
    uint32_t frng;                               /* v2.2.6: auto pad feel, own stream */
    uint8_t live, tmsg, prid, prl;               /* v2.2.6: lively; feel-banner hold; TONE/MOTION ride bars; last PAD ROLL feel (1-based, the next click skips it) */
    uint8_t mix, nxg, nxarc, planned, mc0, me0;  /* v2.2.6 skip/gchg mix: bars left, planned genre/arc, cutoff and energy at the mix start */
} tbr V22_BSS;
#include "tb303_zone.h"                          /* v2.2: SAFE / EXTREME-GOOD / HARSH / LOUD per model x RESO x CUTOFF (2 bits a cell) */

static uint32_t tbr_rand(void) { uint32_t x = tbr.rng; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return tbr.rng = x ? x : 0x9E37u; }
static uint32_t tbr_n(uint32_t n) { return n ? tbr_rand() % n : 0u; }
/* INTENSITY (K1; SMK K5), 0-127, default 64: s = 32..95 (64 = 1x, the shows measured so far). It scales how often things happen (percentages x s/64), how
   far (the lane's source f moves around its middle x s/64 and is clamped into the lane's range) and how fast (the lane's step x s/64). It never touches
   the level guard or the RESONANCE ceiling (those are applied after it). */
static uint32_t tbr_s(void) { return ((uint32_t)tbr.inten + 64u) >> 1; }
static __attribute__((unused)) uint32_t tbr_fm(void) { uint32_t s = tbr_s(); return s >= 80u ? 7u : s <= 48u ? 31u : 15u; }   /* a fill every 8 / 16 / 32 bars of a drop */
static int tbr_p(uint32_t p) { return tbr_n(100) < p * tbr_s() / 64u; }
static const tb_param_t *tbr_pp(uint32_t l) { return &PG_PARAM[TBR_LANE[l].pid >> 2][TBR_LANE[l].pid & 3u]; }
static void tbr_set(uint32_t pg, uint32_t k, int v) { param_set(&PG_PARAM[pg][k], v); }
#ifdef DINGHY_HOST
static FILE *tbr_log;
#define TBR_EV(...) do { if (tbr_log) { fprintf(tbr_log, "E %u %u ", (unsigned)fm1_ms, (unsigned)tbd.cnt); fprintf(tbr_log, __VA_ARGS__); fprintf(tbr_log, "\n"); } } while (0)
#else
#define TBR_EV(...) ((void)0)
#endif
/* ---- TWEAK (research pass, /workspace/hv303-tweak-research/REPORT.md): the moves real 303 players make, one helper per technique.
   T1 RIDE: the phrase-long cutoff ride (closed -> open over a phrase, then snap shut or fall back), RESONANCE moved with it, ENV MOD counter-ridden
   T2 ACCENT PLACEMENT: sparse accents on the 16th before a beat with ACCENT high (intro, break, outro); a consecutive-accent pair in drops; a 3-note
      accent run into the drop (the C13 accent-sweep charge-up); slides stripped in breaks; one slide into an octave jump in drops and builds
   T3 TWIST: 1-2 bar beat-locked wobbles on CUTOFF / ENV MOD / DECAY ("twisting the knobs with the beat")
   T4 DECAY BREATH: a 2-bar squelch swell of the MEG decay before a phrase line (DEVILFISH: on NORM DECAY, the panel DECAY is the VEG there)
   T5 DEVILFISH: SWEEP SPEED by section (BUILD / BREAK slow, DROP normal, INTRO / OUTRO fast); ACC DECAY long in builds, short in drops
   All of it produces lane WANTS only. The order: tweak value -> INTENSITY -> tbr_reso (ceiling 63, build ramp to TBR_RB) -> the zone map and the
   excursions (tbr_exc); VOLUME through tbr_guard. The pattern edits go to RADIO's own scratch slot (the EVOLVE shadow while it plays), never a user pattern.
   Compile with -DTBR_TWEAK=0 for the show without it. DEVILFISH: the panel DECAY lane is left as it was (open question for Hans). */
#ifndef TBR_TWEAK
#define TBR_TWEAK 1
#endif
#define TBT_L_ENV 10                              /* v2.2 lane numbers (TBR_LANE): ENV MOD, DECAY, ACCENT, DF NORM DECAY, DF ACC DECAY, DF SWEEP SPEED; CUTOFF / RESO are TBR_L_CUT / _RES */
#define TBT_L_DEC 11
#define TBT_L_ACC 12
#define TBT_L_NDEC 18
#define TBT_L_ADEC 19
#define TBT_L_SWP 20
static uint32_t tbr_slot(void);
static void tbr_padsm(void);
static void tbr_conform(void);
#if TBR_TWEAK
enum { TBT_SPARSE, TBT_FULL, TBT_RUN, TBT_STRIP };
static struct {
    uint8_t fall, tw_l, tw_left, tw_per, tw_dep, tw_ph, dk_left, amode;
    uint32_t rng;                                /* its own random stream: RADIO's own choices stay exactly as without TWEAK */
    uint8_t as[16];                              /* the track's generated ACCENT / SLIDE bits, per pitch entry (the transforms start from them) */
} tbt V22_BSS;
static uint32_t tbt_n(uint32_t n) { uint32_t x = tbt.rng; x ^= x << 13; x ^= x >> 17; x ^= x << 5; tbt.rng = x ? x : 0x7A3Bu; return n ? tbt.rng % n : 0u; }
static int tbt_p(uint32_t p) { return tbt_n(100) < p * tbr_s() / 64u; }
static const int8_t TBT_SIN8[8] = {0, 90, 127, 90, 0, -90, -127, -90};
static uint32_t tbt_playing(void) { return tbs.cur_pat >= TBR_SA; }   /* (a scratch slot plays: the EVOLVE shadow carries the next line) */
static tb_pat_t tbt_base(void) { return tbt_playing() && tb_evo_ready ? tb_evo_shadow : tb_bank.pat[tbr_slot()]; }   /* the line RADIO is making: its own scratch slot, never a user pattern */
static void tbt_save(void) { uint32_t k; tb_pat_t t = tbt_base(); tbt.rng = tbr.rng ^ 0x5EED303u; for (k = 0; k < 16u; k++) tbt.as[k] = (uint8_t)(t.pitch[k] & (TBP_ACC | TBP_SLD)); }
/* T2: re-place accents and slides on the playing line (into the EVOLVE shadow, swapped at the pattern end, as tbr_new_line) */
__attribute__((noinline, minsize)) static void tbt_line(uint32_t mode)
{
    tb_pat_t t = tbt_base();
    uint8_t stp[16];
    uint32_t i, k, nn = 0, c = 0, pick = 0xFFu;
    for (i = 0; i < t.len && i < 16u; i++) if (t.time[i] == TB_NOTE) stp[nn++] = (uint8_t)i;
    if (nn < 3u) return;
    for (k = 0; k < nn; k++) t.pitch[k] = (uint8_t)((t.pitch[k] & ~(TBP_ACC | TBP_SLD)) | tbt.as[k]);
    if (mode == TBT_SPARSE || mode == TBT_STRIP) {       /* ACCENT high, on one or two notes only; the 16th before a beat (an even 16th) first */
        for (k = 0; k < nn; k++) { t.pitch[k] &= (uint8_t)~TBP_ACC; if ((stp[k] & 3u) == 3u && tbt_n(++c) == 0u) pick = k; }
        if (pick == 0xFFu) pick = nn - 1u;
        t.pitch[pick] |= TBP_ACC;
        if (stp[0] == 0u && tbt_n(2)) t.pitch[0] |= TBP_ACC;          /* (and the downbeat, half the time) */
        if (mode == TBT_STRIP) { c = 0; for (k = 0; k < nn; k++) if (t.pitch[k] & TBP_SLD) { if (c++) t.pitch[k] &= (uint8_t)~TBP_SLD; } }   /* one slide left */
    } else {
        for (k = 0; k + 1u < nn; k++) if (stp[k + 1u] == stp[k] + 1u && tbt_n(2)) { pick = k; break; }   /* two accents on consecutive 16ths: the second sweeps higher */
        if (pick != 0xFFu) { t.pitch[pick] |= TBP_ACC; t.pitch[pick + 1u] |= TBP_ACC; if (pick + 2u < nn) t.pitch[pick + 2u] &= (uint8_t)~TBP_ACC; }
        for (c = 0, k = 0; k + 1u < nn; k++) if ((t.pitch[k] & TBP_SLD) && TBP_OCT(t.pitch[k]) != TBP_OCT(t.pitch[k + 1u])) c = 1;
        if (!c) for (k = 1; k + 1u < nn; k++) if (t.time[(stp[k] + 1u) % t.len] == TB_NOTE) {   /* no slide into an octave yet: make one */
            uint8_t *q = &t.pitch[k + 1u]; uint32_t o = TBP_OCT(*q);
            t.pitch[k] |= TBP_SLD; *q = (uint8_t)((*q & ~0x30u) | (o == 2u ? 1u : 2u) << 4); break;
        }
        if (mode == TBT_RUN) for (k = nn - 1u, c = 0; k > 0u && c < 3u && stp[k] >= 9u; k--, c++) t.pitch[k] |= TBP_ACC;   /* the run: the bar's last 3 notes */
    }
    tbt.amode = (uint8_t)mode;
    if (tbt_playing()) { tb_evo_shadow = t; RING_PUBLISH(); tb_evo_ready = 1; }   /* swapped in at the pattern end, as tbr_new_line */
    else tb_bank.pat[tbr_slot()] = t;                                              /* (the scratch slot, queued) */
    TBR_EV("ACCENTS %s", mode == TBT_SPARSE ? "SPARSE" : mode == TBT_FULL ? "FULL" : mode == TBT_RUN ? "RUN" : "STRIP");
}
static void tbt_section(uint32_t s)                     /* at the section's first downbeat (after tbr_section's own work) */
{
    tbt.fall = (uint8_t)tbt_n(2); tbt.tw_left = 0; tbt.dk_left = 0;
    if (s == TBR_DROP) tbt.fall = 1;                    /* the drop lands open (the build ended open) and falls back before the next ride */
    tbt_line(s == TBR_DROP || s == TBR_BUILD ? TBT_FULL : s == TBR_BREAK ? TBT_STRIP : TBT_SPARSE);
}
/* Drop-ride length in bars: 8 (older styles), 16 or 24 (GOA). 24 is not a power of two, so the
   phase and the snap line must use pos % rb, not pos & (rb-1) (that mask snaps a 24-bar ride at bar 8). */
static uint32_t tbt_rlen(void) { return tbr.genre == TBR_GOA ? (tbr.ride ? tbr.ride : 16u) : 8u; }
/* T1: where the ride is, 0..127 (closed .. open) */
static uint32_t tbt_ride(uint32_t pos, uint32_t st)
{
    uint32_t n = tbr.slen * 16u, p = pos * 16u + st, q = p * 127u / (n ? n : 1u), rb = tbt_rlen(), R = rb * 16u, ph = (pos % rb) * 16u + st;   /* (the drop's ride: 8 bars, GOA 16 or 24) */
    switch (tbr.sec) {
    case TBR_INTRO: return 8u + q * q * 64u / 16129u;                          /* closed, opening by ease-in to ~55 % */
    case TBR_BUILD: return 24u + (q * q / 127u + q) * 103u / 254u;            /* the whole build: half linear, half ease-in, to fully open */
    case TBR_DROP:                                                           /* 8-bar rides; the phrase line snaps it shut, or it falls back over 2 bars */
        if (tbt.fall && ph < 32u) return 112u - ph * 88u / 32u;
        q = tbt.fall ? (ph - 32u) * 127u / (R - 32u) : ph * 128u / R;
        return 40u + (q * q / 127u + q) * 87u / 254u;                        /* (half linear, half ease-in: it spends time in the middle, not only shut) */
    case TBR_BREAK: return 56u - q * 40u / 127u;                              /* settling down, not shut */
    default: return 64u - q * 56u / 127u;                                     /* OUTRO: closing */
    }
}
/* T3: a beat-locked wobble starts on a bar line now and then (drops, the 2nd half of builds) */
static void tbt_bar(uint32_t pos)
{
    static const uint8_t PER[4] = {4, 8, 8, 16};
    int df = kn[TBK_MODEL] != 0;
    if (tbr.sec == TBR_DROP && (pos % tbt_rlen()) == 0u && pos) tbt.fall = (uint8_t)tbt_n(2);   /* each new 8-bar (GOA 16/24-bar) ride: snap shut or fall back */
    if (tbt.dk_left) {} else if (tbr.sec == TBR_DROP && (pos & 7u) == 5u && tbt_p(50u)) { tbt.dk_left = 32; TBR_EV("DECAY BREATH"); }   /* T4 */
    if (tbt.tw_left || !(tbr.sec == TBR_DROP || (tbr.sec == TBR_BUILD && pos * 2u >= tbr.slen))) return;
    if ((pos & 7u) == 7u || !tbt_p(20u)) return;          /* (never across the phrase line) */
    { uint32_t r = tbt_n(100); tbt.tw_l = (uint8_t)(r < 60u ? TBR_L_CUT : r < 85u ? TBT_L_ENV : df ? TBT_L_NDEC : TBT_L_DEC); }
    tbt.tw_per = PER[tbt_n(4)];
    tbt.tw_left = (uint8_t)(16u * (1u + tbt_n(2)));
    tbt.tw_dep = (uint8_t)((14u + tbt_n(16)) * tbr_s() / 64u);
    tbt.tw_ph = 0;
    TBR_EV("TWIST lane %u period %u depth %u bars %u", tbt.tw_l, tbt.tw_per, tbt.tw_dep, tbt.tw_left / 16u);
}
/* the lane's source value f (0..127) with the tweaks; *big = 1 lets the lane jump (a snap, a wobble) */
static uint32_t tbt_f(uint32_t l, uint32_t f, uint32_t st, int *big)
{
    uint32_t pos = tbr.bar - tbr.sbar, r = tbt_ride(pos, st);
    int g = (int)f;
    if (l == TBR_L_CUT) { g = (int)r; if (tbr.sec == TBR_DROP && !tbt.fall && (pos % tbt_rlen()) == 0u && st < 2u) { *big = 2; TBR_EV("SNAP"); } }   /* the snap: shut in two 16ths, on the downbeat */
    else if (l == TBR_L_RES) g = (int)(tbr.energy + r) / 2;                   /* cutoff and resonance ridden together */
    else if (l == TBT_L_ENV) g = 127 - (int)r / 2;                       /* ENV MOD high while the filter is shut, eased as it opens */
    else if (l == TBT_L_ACC) g = tbt.amode == TBT_RUN ? 127 : tbt.amode == TBT_FULL ? (int)f : 112;   /* ACCENT: high for few accents, max for the run */
    else if (l == TBT_L_ADEC) g = tbr.sec == TBR_BUILD ? 110 : tbr.sec == TBR_DROP ? 30 : 64;                      /* DF ACC DECAY: long wow in builds, short wapp in drops */
    else if (l == TBT_L_SWP) g = tbr.sec == TBR_BUILD || tbr.sec == TBR_BREAK ? 127 : tbr.sec == TBR_DROP ? 64 : 0;   /* DF SWEEP: slow / normal / fast */
    if (tbt.dk_left && (l == (kn[TBK_MODEL] ? TBT_L_NDEC : TBT_L_DEC))) { uint32_t d = 32u - tbt.dk_left; g += (int)(d < 16u ? d : 32u - d) * 4; }   /* T4 */
    if (tbt.tw_left && l == tbt.tw_l) { g += TBT_SIN8[(tbt.tw_ph * 8u / tbt.tw_per) & 7u] * (int)tbt.tw_dep / 127; *big = 1; }
    if (tbr.sec == TBR_BUILD || tbr.sec == TBR_DROP) {   /* v2.2.7 FILTER down / RES swell in the last 2 bars */
        uint32_t lt = tbr.slen > pos ? (tbr.slen - pos) * 16u - st : 99u;
        if (lt <= 32u && tbr.slen >= 8u) {
            if (tbr.tmv == 1u && l == TBR_L_CUT) g = 6 + (g > 6 ? (g - 6) * (int)lt / 32 : 0);
            if (tbr.tmv == 7u && l == TBR_L_RES) g = 127;
        }
    }
    return (uint32_t)(g < 0 ? 0 : g > 127 ? 127 : g);
}
static void tbt_step(void) { if (tbt.tw_left) { tbt.tw_left--; tbt.tw_ph = (uint8_t)((tbt.tw_ph + 1u) % tbt.tw_per); } if (tbt.dk_left) tbt.dk_left--; }
#endif
/* the level guard: VOLUME from the model, OVERDRIVE, MUFFLER and RESONANCE (measured on the host model, docs) */
__attribute__((noinline, minsize)) static int tbr_guard(void)
{
    int v = 100;
    if (kn[TBK_MODEL]) { int d = (int)kn[TBK_DF_DRIVE]; v -= (d - 36) * 21 / 64; if (kn[TBK_RESO] < 80u) v -= (80 - (int)kn[TBK_RESO]) * (d - 28) / 256; }   /* DEVILFISH: ~5 dB per 32 of OVERDRIVE, more at low RESONANCE */
    else v += (64 - (int)kn[TBK_RESO]) / 4;                             /* ORIGINAL: RESONANCE adds about 3.5 dB from 40 to 118 */
    v -= tbr.trim + kn[TBK_BASS] / 4;
    if (tbr.genre == TBR_GOA) v -= 6;           /* v2.2.6: 5-7 min arcs and 16/24-bar rides keep the 303 more present; hold LU / TP with TRANCE */
    return v < 24 ? 24 : v > 127 ? 127 : v;
}
/* the shrill guard: the most RESONANCE RADIO sets. Hans's ear: 63. From CUTOFF 58 up it tapers to 58 at CUTOFF 90+ (the host model: the 1-8 kHz resonant peak
   passes the bass note at RESO 57-62 there, and at 63-64 below). A build lifts it to TBR_RB over its last 4 bars; the 303-out half bar and the drop ease it back. */
static int tbr_sl(uint32_t st) { return ((int)tbr.slen - (int)(tbr.bar - tbr.sbar)) * 16 - (int)st; }   /* 16ths to the next section */
static int tbr_ceil(uint32_t st)
{
    int c = ((int)kn[TBK_CUTOFF] - 50) / 8;              /* (negative / 8 rounds toward 0: no taper below CUTOFF 58) */
    c = 63 - (c < 0 ? 0 : c > 5 ? 5 : c);
    if (tbr.sec == TBR_BUILD) return tbr_sl(st) <= 8 ? (c < TBR_RD ? c : TBR_RD) : TBR_RB;   /* the last half bar: down to <= 59 for the drop */
    return c;
}
static int tbr_reso(int w, uint32_t st)                   /* the lane's want, plus the build's ramp, under the ceiling */
{
    int sl = tbr_sl(st), c = tbr_ceil(st);
    if (tbr.sec == TBR_BUILD && sl > 8 && sl < 64) w += (TBR_RB - w) * (64 - sl) / 55;   /* the last 4 bars: up to exactly TBR_RB a half bar out */
    return w > c ? c : w;
}
__attribute__((noinline, minsize)) static void tbr_roll(int src)          /* new rolls for the TRK (track) or SEC (section) lanes */
{
    uint32_t l;
    for (l = 0; l < TBR_NL; l++) if ((TBR_LANE[l].mode & 15u) == (uint32_t)src) tbr.rv[l] = (uint8_t)tbr_n(256);
}
/* v2.2 excursions (Hans: "research where harshness occurs and code that into it, and great extremes also"). RADIO alone: the user's knobs
 * are never touched. The sustained ceiling stays (63, a build's 70); an excursion dives into an EXTREME-GOOD cell (RESO 70-127 with the low
 * end kept and the ringing under the note: R1 < -6 dB) for a tempo-locked hold, then backs out to where it was. Passing HARSH cells (R1 > 0
 * or the 2-6 kHz band over a quarter of the energy or a whistle off the harmonics) is counted and cut short; LOUD cells (the level > 8 dB
 * over the reference: the drive's and the open filter's level) are left to the level guard. The zone map: docs/RADIO-ZONES.md. */
#define TBZ_SAFE 0u
#define TBZ_GOOD 1u
#define TBZ_HARSH 2u
static uint32_t tbz_m(void) { uint32_t d = kn[TBK_DF_DRIVE]; return !kn[TBK_MODEL] ? 0u : d < 38u ? 1u : d < 58u ? 2u : 3u; }
static uint32_t tbz_at(uint32_t m, uint32_t ri, uint32_t ci) { uint32_t i = ((m * 15u + ri) * 11u + ci) * 2u; return (uint32_t)(TBZ_MAP[i >> 3] >> (i & 7u)) & 3u; }
__attribute__((noinline, minsize)) static uint32_t tbz_class(int res, int cut)   /* the nearest cell */
{
    uint32_t r = 0, c = 0;
    while (r < 14u && res * 2 >= TBZ_RES[r] + TBZ_RES[r + 1]) r++;
    while (c < 10u && cut * 2 >= TBZ_CUT[c] + TBZ_CUT[c + 1]) c++;
    return tbz_at(tbz_m(), r, c);
}
static uint32_t tbr_gn(uint32_t n) { uint32_t x = tbr.grng; x ^= x << 13; x ^= x >> 17; x ^= x << 5; tbr.grng = x ? x : 0x60A1u; return n ? tbr.grng % n : 0u; }
static uint32_t tbr_dn(uint32_t n) { uint32_t x = tbr.drng; x ^= x << 13; x ^= x >> 17; x ^= x << 5; tbr.drng = x ? x : 0xD70Du; return n ? tbr.drng % n : 0u; }   /* v2.2.6 GOA extras */
static uint32_t tbr_fn(uint32_t n) { uint32_t x = tbr.frng; x ^= x << 13; x ^= x >> 17; x ^= x << 5; tbr.frng = x ? x : 0xFE11u; return n ? tbr.frng % n : 0u; }   /* v2.2.6 auto feel */
static uint32_t tbr_xn(uint32_t n) { uint32_t x = tbr.xrng; x ^= x << 13; x ^= x >> 17; x ^= x << 5; tbr.xrng = x ? x : 0x51EDu; return n ? tbr.xrng % n : 0u; }
__attribute__((noinline, minsize)) static void tbr_xglide(void)   /* main loop: the knobs glide to the target (3 a tick, 4 ms ticks: no zipper, ~0.1 s); out: RESO first */
{
    static uint32_t t V22_BSS;
    int r = kn[TBK_RESO], c = kn[TBK_CUTOFF], tr = tbr.xs == 1u ? tbr.xr : tbr.xr0, tc = tbr.xs == 1u ? tbr.xc : tbr.xc0;
    if ((int32_t)(fm1_ms - t) < 4) return;
    t = fm1_ms;
    if (tbr.xs == 1u && (c - tc > 20 || tc - c > 20)) tr = r;            /* in: the CUTOFF gets there first; out: the RESO is down first */
    if (tbr.xs == 2u && r > 63) tc = c;
    if (r != tr) tbr_set(PG_PANEL_A, 1, r + (tr > r ? (tr - r > 3 ? 3 : tr - r) : (r - tr > 3 ? -3 : tr - r)));
    if (c != tc) tbr_set(PG_PANEL_A, 0, c + (tc > c ? (tc - c > 3 ? 3 : tc - c) : (c - tc > 3 ? -3 : tc - c)));
    if (tbr.xs == 2u && kn[TBK_RESO] == tbr.xr0 && kn[TBK_CUTOFF] == tbr.xc0) {
        tbr.xs = 0; tbr.lw[TBR_L_CUT] = tbr.xc0; tbr.lw[TBR_L_RES] = tbr.xr0; TBR_EV("XE harsh %u", tbr.xh);   /* (after a stop: still RADIO's, not the user's) */
    }
}
static void tbr_rdrop(uint32_t st)               /* RESO <= 59 on the drop downbeat, even while an excursion is gliding out */
{
    uint32_t pos = (uint32_t)(tbr.bar - tbr.sbar);
    if (tbr.sec == TBR_BUILD && tbr_sl(st) <= 16 && tbr.xs == 2u && tbr.xr0 > TBR_RD) tbr.xr0 = TBR_RD;
    if ((tbr.sec == TBR_BUILD && tbr_sl(st) <= 8) || (tbr.sec == TBR_DROP && pos == 0u && st < 2u)) {
        if (tbr.xr0 > TBR_RD) tbr.xr0 = TBR_RD;
        if (kn[TBK_RESO] > TBR_RD) tbr_set(PG_PANEL_A, 1, TBR_RD);
    }
}
__attribute__((noinline, minsize)) static void tbr_exc(uint32_t st)   /* once a 16th (RADIO on, playing) */
{
    if (tbr.xcool) tbr.xcool--;
    tbr_rdrop(st);
    if (tbr.xs == 1u) {
        if (tbz_class(kn[TBK_RESO], kn[TBK_CUTOFF]) == TBZ_HARSH && ++tbr.xh > tbr.xhm) { tbr.xd = 0; TBR_EV("XH cut"); }   /* (lingering in HARSH: out now) */
        if (tbr.sec == TBR_BUILD && tbr_sl(st) <= 16) tbr.xd = 0;      /* (out before the drop's guard: RESO <= 59 on the downbeat) */
        if (tbr.xd) tbr.xd--;
        if (!tbr.xd) { tbr.xs = 2; TBR_EV("XO"); }
        return;
    }
    if (tbr.xs || tbr.xcool || (st & 3u) || tbr.mute303 || tbr.skip || (tbl_mute & 8u)) return;
    {
        uint32_t p, d, m = tbz_m(), ri, ci, best = 0xFFu, k;
        int sl = tbr_sl(st);
        if (tbr.sec == TBR_BUILD && sl > 16 && sl <= 80) { p = 45u; d = 16u; }            /* a build's last 4 bars: a dive of up to a bar */
        else if (tbr.fill) { p = 35u; d = 4u; }                                           /* a fill: a beat */
        else if ((tbr.bar & 7u) == 7u && st >= 8u) { p = 30u; d = 8u; }                    /* a phrase end: up to half a bar */
        else if ((tbr.bar & 3u) == 3u && st == 8u && tbr.sec != TBR_INTRO) { p = 12u; d = 8u; }
        else return;
        p = p * tbr_s() / 64u;                                                            /* INTENSITY: more often */
        if (tbr_xn(100) >= p) return;
        for (k = 0; k < 2u; k++) {                                                        /* two random EXTREME-GOOD cells: the one nearer the CUTOFF now */
            uint32_t n = 0, pick, i;
            for (i = 8u * 11u; i < 15u * 11u; i++) n += tbz_at(m, i / 11u, i % 11u) == TBZ_GOOD;
            if (!n) return;
            pick = tbr_xn(n);
            for (i = 8u * 11u; i < 15u * 11u; i++) if (tbz_at(m, i / 11u, i % 11u) == TBZ_GOOD && !pick--) break;
            if (best == 0xFFu) best = i;
            else { int c0 = kn[TBK_CUTOFF], a = TBZ_CUT[best % 11u] - c0, b = TBZ_CUT[i % 11u] - c0; if (b * b < a * a) best = i; }
        }
        ri = best / 11u; ci = best % 11u;
        d = d / 2u + tbr_xn(d / 2u + 1u) * tbr_s() / 64u;                                 /* the hold: half the limit up to the limit, longer with INTENSITY */
        d = (d + 1u) & ~1u; if (d < 2u) d = 2u; if (d > 16u) d = 16u;                     /* (on the 8th grid; at most a bar) */
        if (tbr.sec == TBR_BUILD && (int)d > sl - 16) d = (uint32_t)(sl - 16) & ~1u;
        if (d < 2u) return;
        tbr.xr0 = kn[TBK_RESO]; tbr.xc0 = kn[TBK_CUTOFF];
        tbr.xr = TBZ_RES[ri]; tbr.xc = TBZ_CUT[ci];
        tbr.xd = (uint8_t)d; tbr.xh = 0; tbr.xhm = (uint8_t)(1u + (tbr.inten >= 96u)); tbr.xs = 1;   /* HARSH: at most an 8th (INTENSITY 96+: a dotted 8th) */
        tbr.xcool = (uint16_t)(d + 16u * (8u - tbr.inten / 32u));                        /* the next: 4-8 bars later (INTENSITY: sooner) */
        TBR_EV("XS reso %u cutoff %u hold %u", tbr.xr, tbr.xc, (unsigned)d);
    }
}
/* v2.2.3 K8 (SMK K8, FM-1 K4): every click rerolls the pad. A "feel" is the pad's rhythm and colour: EVERY, PULSE, LINE, SHAPE, LOOPS set outright, TONE / MOTION / SPREAD /
   LEVEL (a trim per board) added to what the lanes want (so the pad still follows the energy; LEVEL is a trim that keeps every feel at the loudness of the un-rerolled pad under the 303, measured: tests-host/v22/knobs.py).
   The lanes carry it (tbr_feel, from tbr_lanes); the crossfade (tbr_padsm) fades the pad out, lets the lanes jump on the next 16th, and swells it back in. */
typedef struct { const char *name; uint8_t ev, pu, ln, sh, lp; int8_t tn, mo, sp, lv, lvs; } tbr_feel_t;   /* lv: LEVEL trim, FM-1; lvs: SMK-37 */
static const tbr_feel_t TBR_FEEL[8] = {
    {"SOFT SLOW",    10,   0,   0,   3,   0, -22,  15,  10,  10,  12},
    {"HARD HITS",     9,   2,   0,   2,   2,  10, -15, -10,   0,  -1},
    {"CALM BED",     11,   0,   0,   1,   2, -12,   0,  15,   9,  11},   /* v2.2.4: was BUSY (8TH chords, PULSE 7, LINE BUSY) */
    {"SPARSE",       11,   0,   1,   3,   0,  -8, -10, -15,   6,   9},
    {"WIDE DREAM",   10,   0,   0,   1,   1,  -5,  25,  40,   9,   9},
    {"PLUCKY",       10,   0,   1,   0,   2,  15,   0,   0,   6,   8},   /* v2.2.4: sparse (was BAR, PULSE 3, LINE BUSY) */
    {"DARK SWELL",   11,   0,   0,   3,   1, -35,  20,  20,  13,  13},
    {"BRIGHT STAB",   9,   2,   0,   2,   3,  30,  -5,  -5,  -1,  -3},   /* v2.2.4: sparse (was HALF, PULSE 8, LINE SPARSE) */
};
/* v2.2.7: no auto feel (v2.2.6's calm / lively bags are gone): every track draws a pad play style instead (PAD ROLL still overrides for the rest of the track). */
/* v2.2.7 pad play styles, all on the v2.2.2 pad voice and its chords from the 303 line. 10-slot bag per genre (weights = slots: EARLY 3 = 30 %, the rest 1-2 = 10-20 %),
   shuffled with no style twice in a row (also across a bag refill and a genre change). */
static const char *const TBR_PSN[8] = {"EARLY", "HELD", "SWELL", "DRONE", "STABS", "ANSWER", "ARP", "HUSH"};
static const uint8_t TBR_PSW[TBR_NG][8] = {
    /* EARLY HELD SWELL DRONE STABS ANSWER ARP HUSH */
    {3, 1, 1, 1, 1, 2, 0, 1},                    /* ACID */
    {3, 2, 1, 0, 2, 1, 0, 1},                    /* HOUSE */
    {3, 1, 2, 2, 1, 0, 0, 1},                    /* TECHNO */
    {3, 2, 2, 0, 0, 0, 2, 1},                    /* TRANCE */
    {3, 1, 1, 2, 0, 0, 2, 1},                    /* GOA */
};
static void tbr_psfill(uint32_t g)
{
    uint8_t *b = tbr.pbag[g]; uint32_t i, j, n = 0, t, ok, tries = 0;
    for (i = 0; i < 8u; i++) for (j = 0; j < TBR_PSW[g][i]; j++) b[n++] = (uint8_t)i;
    do {
        for (i = 9u; i > 0u; i--) { j = tbr_fn(i + 1u); t = b[i]; b[i] = b[j]; b[j] = (uint8_t)t; }
        for (ok = b[0] + 1u != tbr.plast, i = 1; i < 10u; i++) ok &= b[i] != b[i - 1u];
    } while (!ok && ++tries < 64u);
    tbr.pbi[g] = 1;                              /* (1-based: 0 = not filled yet) */
}
static void tbr_padfeel(void)
{
    uint32_t g = tbr.genre % TBR_NG, i, k, s;
    static char m[28] V22_BSS;
    tbr.live = 0; tbp_live = 0; tbr.pf = 0;      /* v2.2.7 no auto feel; the pad is the v2.2.2 pad, shaped by the style */
    if (!tbr.pbi[g] || tbr.pbi[g] > 10u) tbr_psfill(g);
    k = tbr.pbi[g] - 1u; s = tbr.pbag[g][k];
    if (s + 1u == tbr.plast) {                   /* (a genre change: the next slot that differs comes forward) */
        for (i = k + 1u; i < 10u && tbr.pbag[g][i] == s; i++) ;
        if (i < 10u) { tbr.pbag[g][k] = tbr.pbag[g][i]; tbr.pbag[g][i] = (uint8_t)s; s = tbr.pbag[g][k]; }
        else { tbr_psfill(g); s = tbr.pbag[g][0]; }
    }
#ifdef DINGHY_HOST
    if (getenv("TBR_PSTY")) s = (uint32_t)atoi(getenv("TBR_PSTY")) & 7u;
#endif
    tbr.pbi[g]++;
    tbr.psty = (uint8_t)s; tbr.plast = (uint8_t)(s + 1u); tbp_ps = (uint8_t)s; tbp_calm = 0;
#if TBG_FULL
    if (s == 0u) {                               /* EARLY on the SMK: scene B as v2.2.2 had it (TONE +40, MOTION +45, 8 voices) */
        static const uint8_t UP[TBG_TIDE + 1] = {[TBG_TONE] = 40, [TBG_MOTION] = 45, [TBG_SPREAD] = 30, [TBG_TIDE] = 30, [TBG_LEVEL] = TBR_UPLVL};
        uint8_t *pa = &tbp_set.on, *pb = &tbp_setb.on; uint32_t l;
        for (l = 1; l <= TBG_TIDE; l++) { uint32_t v = pa[l] + UP[l]; pb[l] = (uint8_t)(v > TBG_HI[l] ? TBG_HI[l] : v); }
        pb[TBG_VOICES] = 8;
    }
#endif
    TBR_EV("PADSTYLE %s", TBR_PSN[s]);
    s_cpy(m, TBR_GNAME[tbr.genre]); s_cat(m, " PAD "); s_cat(m, TBR_PSN[s]);
    ui_message(m); tbr.tmsg = 1;
}
static int tbr_style(uint32_t pid, int w)        /* v2.2.7 the lane's want under the track's play style (EARLY: the v2.2.2 lanes as they are) */
{
    uint32_t s = tbr.psty, q = pid - PG_PAD1 * 4u, t = tbr.bar & 15u;
    if (tbr.pf) return w;
    if (!s) {
        if (q == 12u) return w > 12 ? w - 12 : 0;   /* v2.2.7 G2: EARLY TONE -12 (darker, behind the 303) */
        return w;
    }
    switch (q) {
    case 0: if (s == 7u) return w * 55 / 100;                                   /* LEVEL: HUSH about -13 dB */
            if (s == 1u) return w * 90 / 100;                                   /* HELD: about -4.5 dB (measured +4.5 dB over v2.2.2 on HOUSE s18) */
            if (s == 3u) return w * 96 / 100;                                   /* DRONE: about -1.5 dB (the pedal adds weight; measured +1.3 dB over v2.2.2) */
            if (s >= 4u && s <= 6u) return w + 8 > 127 ? 127 : w + 8;           /* the stab kinds: a little up (short notes) */
            if (s == 2u) return w - 28 + (int)(t < 8u ? t : 15u - t) * 4;       /* SWELL: a 16-bar rise and fall */
            return w;
    case 4: return s >= 4u && s <= 6u ? (w < 9 ? 9 : w) : 11;                   /* EVERY: 4 bars (held kinds), a bar or more (stab kinds) */
    case 5: return s == 3u || s == 7u ? 3 : s == 1u || s == 2u ? (w < 4 ? 4 : w > 6 ? 6 : w) : (w > 4 ? 4 : w);   /* VOICES */
    case 7: return s == 2u || s == 7u ? 3 : s == 1u || s == 3u ? 2 : w;         /* LOOPS: slow staggered breaths */
    case 8: return 0;                                                           /* LINE out */
    case 11: return s >= 4u && s <= 6u ? 1 : 0;                                 /* PULSE: the stab gate only (the triggers are the style's) */
    case 12: return w - (s == 7u ? 25 : s == 3u ? 20 : 10) < 0 ? 0 : w - (s == 7u ? 25 : s == 3u ? 20 : 10);   /* TONE: never brighter, darker */
    case 13: return s == 2u || s == 7u ? 3 : w;                                 /* SHAPE: SWELL / HUSH soft */
    case 14: return w > (s <= 3u || s == 7u ? 30 : 60) ? (s <= 3u || s == 7u ? 30 : 60) : w;   /* MOTION gentle */
    case 15: return s == 2u || s == 3u ? (w + 30 > 127 ? 127 : w + 30) : w;     /* TIDE: SWELL / DRONE ebb more */
    }
    return w;
}
static int tbr_padride(uint32_t pid, int w)
{
    uint32_t q = pid - PG_PAD1 * 4u, pos, left, win, num, den, st;
    int add, hi;
    if (!tbr.live || (q != 12u && q != 14u)) return w;
    win = tbr.prid ? tbr.prid : 8u;
    pos = (uint32_t)(tbr.bar - tbr.sbar);
    left = tbr.slen > pos ? (uint32_t)tbr.slen - pos : 0u;
    st = tbd.cnt ? (tbd.cnt - 1u) & 15u : 0u;
    if (tbr.sec == TBR_DROP && pos < 8u) num = den = 1u;          /* hold the peak into the drop */
    else if ((tbr.sec == TBR_BUILD || tbr.sec == TBR_BREAK) && left <= win && win) {
        den = win * 16u;
        num = (win - left) * 16u + st;
        if (num > den) num = den;
    } else return w;
    add = (int)((q == 12u ? 24u : 36u) * num / (den ? den : 1u));   /* TONE +0..24, MOTION +0..36 */
    hi = q == 14u ? 100 : 127;
    w += add;
    return w > hi ? hi : w;
}
static int tbr_feel(uint32_t pid, int w)         /* the lane's want with the pad's feel (pid: the pad lanes only, GHOST pages 1..4) */
{
    const tbr_feel_t *f = &TBR_FEEL[tbr.pf - 1u];
    switch (pid - PG_PAD1 * 4u) {
    case 0: w += TBG_FULL ? f->lvs : f->lv; break;   /* LEVEL */
    case 1: w = tbr.pmd; break;                  /* MOOD */
    case 3: w = tbr.pcl; break;                  /* COLOR */
    case 4: w = f->ev; break;                    /* EVERY (knob order) */
    case 6: w += f->sp; break;                   /* SPREAD */
    case 7: w = f->lp; break;                    /* LOOPS */
    case 8: w = f->ln; break;                    /* LINE */
    case 11: w = f->pu; break;                   /* PULSE */
    case 12: w += f->tn; break;                  /* TONE */
    case 13: w = f->sh; break;                   /* SHAPE */
    case 14: w += f->mo; break;                  /* MOTION */
    default: return w;
    }
    return w < 0 ? 0 : w > 127 ? 127 : w;
}
__attribute__((noinline, minsize)) static void tbr_lanes(uint32_t st, int bar_line)
{
    uint32_t l, ph = (tbr.bar & 7u) * 16u + st;            /* 0..127 across the 8-bar phrase */
#if TBG_FULL
    uint8_t sa[TBG_TIDE + 1u];
    if (tbr.pj) memcpy(sa, &tbp_set.on, sizeof sa);       /* v2.2.3 K8: scene A before the pad lanes jump (scene B follows it below) */
#endif
    for (l = 0; l < TBR_NL; l++) {
        const tbr_lane_t *ln = &TBR_LANE[l];
        uint32_t src = ln->mode & 15u, mx = ln->mode >> 4, f, tri, pjl = tbr.pj && (uint32_t)ln->pid - PG_PAD1 * 4u < 16u;   /* pjl: a pad lane while a K8 reroll jumps */
        int cur, want, d;
        if (tbr.own[l] || (l < 8u) || (!tbr.on && l != TBR_L_RES && l != TBR_L_DLYFB && l != TBR_L_DLYMIX && l != TBR_L_RV303)) continue;
        if (!tbr.on && param_get(tbr_pp(l)->id) != tbr.lw[l]) { tbr.own[l] = 1; continue; }   /* (after RADIO OFF: the user moved it (knob, fader, CC): theirs, no guard) */            /* (the ACID GEN lanes are set at the track start) */
        if (!mx && !bar_line && !pjl) continue;
        if (tbr.xs && (l == TBR_L_CUT || l == TBR_L_RES)) continue;     /* (an excursion has them) */
        tri = (ph + l * 37u) & 127u; tri = tri < 64u ? tri * 2u : (127u - tri) * 2u;
        f = src == SRC_E ? tbr.energy : src == SRC_NE ? 127u - tbr.energy : src == SRC_TRI ? tri : src == SRC_ETRI ? (tbr.energy * 3u + tri) / 4u : tbr.rv[l] / 2u;
#if TBR_TWEAK
        { int big = 0;
        if (tbr.on && l >= 8u && l <= 20u) f = tbt_f(l, f, st, &big);
#endif
        if (mx) { int g = 64 + ((int)f - 64) * (int)tbr_s() / 64; f = (uint32_t)(g < 0 ? 0 : g > 127 ? 127 : g); mx = (mx * tbr_s() + 32u) / 64u; }   /* INTENSITY: depth and rate */
#if TBR_TWEAK
        if (big && mx) mx = big == 2 ? 36u : 127u; }
#endif
        want = ln->lo + (int)(((uint32_t)(ln->hi - ln->lo) * f + 63u) / 127u);
#if TBR_TIER
        if (l == TBR_L_CUT) want -= tbr_dk303;                    /* v2.2.14: the 303 a little darker while the 101 has its FEATURED window (0 otherwise) */
#endif
        if (l == 31u) { want += 12; if (want > 127) want = 127; }   /* v2.2.7 G2: the pad's reverb send +12 (behind the 303) */
        if (tbr.pf && (uint32_t)ln->pid - PG_PAD1 * 4u < 16u) want = tbr_feel(ln->pid, want);   /* v2.2.3 K8 */
        if (tbr.on && (uint32_t)ln->pid - PG_PAD1 * 4u < 16u) want = tbr_style(ln->pid, want);   /* v2.2.7 (was the v2.2.4 calm / v2.2.6 lively shaping) */
        if (tbr.on && (uint32_t)ln->pid - PG_PAD1 * 4u < 16u) want = tbr_padride(ln->pid, want);   /* lively TONE/MOTION into a drop (also on an ACID build, where the rest of lively is break-only) */
        cur = param_get(tbr_pp(l)->id);
        if (l == TBR_L_RES) { want = tbr_reso(want, st); if (cur > tbr_ceil(st)) mx = 4u; }   /* (over the ceiling: down 4 a 16th; 70 -> 58 in 3) */   /* shrill guard (a hand on the knob skipped this lane above) */
        d = want - cur;
        if (pjl) mx = 0;
        if (mx && d > (int)mx) d = (int)mx;
        if (mx && d < -(int)mx) d = -(int)mx;
        if (d) param_set(tbr_pp(l), cur + d);
        tbr.lw[l] = (uint8_t)param_get(tbr_pp(l)->id);
    }
    if (tbr.pj) {                                                   /* the pad lanes have jumped: the swell back in */
#if TBG_FULL
        const uint8_t *pa = &tbp_set.on; uint8_t *pb = &tbp_setb.on; uint32_t f;   /* SMK-37: MORPH switches the choices to scene B's at the middle, so B takes the new ones, and the amounts the same move as A */
        for (f = TBG_LEVEL; f <= TBG_TIDE; f++) {
            if ((0x1A48Au >> f) & 1u) { int v = (int)pb[f] + (int)pa[f] - (int)sa[f]; pb[f] = (uint8_t)(v < (int)TBG_LO[f] ? TBG_LO[f] : v > (int)TBG_HI[f] ? TBG_HI[f] : v); }
            else if (f != TBG_VOICES && f != TBG_LENGTH) pb[f] = pa[f];
        }
        tbp_publish();
#endif
        tbr.pj = 0; tbr.pst = 3; tbr.pt = fm1_ms;
    }
#if TBG_FULL
    if (bar_line && tbr.on && tbr.psty) { const uint8_t *pa = &tbp_set.on; uint8_t *pb = &tbp_setb.on; uint32_t f;   /* v2.2.4: scene B plays A's choices (MORPH glides the sound, not the rhythm or the voices) */
        for (f = TBG_LEVEL; f <= TBG_TIDE; f++) if (!((0x1A48Au >> f) & 1u)) pb[f] = pa[f];
        tbp_publish(); }
#endif
    if (!tbr.mute303) { int d = tbr_guard() - kn[TBK_VOLUME]; if (d > 2) d = 2; if (d < -2) d = -2; if (d) tbr_set(PG_PANEL_B, 3, kn[TBK_VOLUME] + d); }
}
static uint32_t tbr_slot(void) { return tbs.cur_pat >= TBR_SA ? tbs.cur_pat : TBR_SA; }   /* the scratch slot playing (or the next) */
static tb_pat_t tbr_keep[2] V22_BSS;                    /* the user's slots 15 / 16 and their GHOST seeds, from the start */
static uint16_t tbr_kseed[2] V22_BSS;
#ifdef DINGHY_HOST
static uint32_t tbr_bank_sum(void)               /* host check: every user pattern and GHOST seed (the bank RADIO must not write) */
{
    const uint8_t *q = (const uint8_t *)tb_bank.pat; uint32_t i, h = 2166136261u;
    for (i = 0; i < sizeof tb_bank.pat; i++) h = (h ^ q[i]) * 16777619u;
    for (i = 0; i < 16u; i++) h = (h ^ tbp_pseed[i]) * 16777619u;
    return h;
}
static uint32_t tbr_sum0;
#endif
static void tbr_swap(void)                       /* the saved slots <-> the scratch (a SAVE before they are back; the restore) */
{
    uint32_t i;
    for (i = 0; i < 2u; i++) { tb_pat_t t = tb_bank.pat[TBR_SA + i]; uint16_t s = tbp_pseed[TBR_SA + i]; tb_bank.pat[TBR_SA + i] = tbr_keep[i]; tbp_pseed[TBR_SA + i] = tbr_kseed[i]; tbr_keep[i] = t; tbr_kseed[i] = s; }
}
#ifdef DINGHY_HOST
static void tbr_dump(const char *w, const tb_pat_t *t)   /* host check: the line (time row, then the pitches as 12 * octave + key, a = accent, s = slide) */
{
    uint32_t i, k = 0;
    if (!tbr_log) return;
    fprintf(tbr_log, "E %u %u LINE %s len %u time ", (unsigned)fm1_ms, (unsigned)tbd.cnt, w, (unsigned)t->len);
    for (i = 0; i < 16u; i++) fputc(t->time[i] == TB_NOTE ? 'N' : t->time[i] == TB_TIE ? 'T' : '.', tbr_log);
    fprintf(tbr_log, " notes");
    for (i = 0; i < t->len && i < 16u; i++) if (t->time[i] == TB_NOTE) { uint8_t e = t->pitch[k++]; fprintf(tbr_log, " %u%s%s", (unsigned)(TBP_OCT(e) * 12u + TBP_KEY(e)), e & TBP_ACC ? "a" : "", e & TBP_SLD ? "s" : ""); }
    fprintf(tbr_log, "\n");
}
#define TBR_DUMP(w, t) tbr_dump(w, t)
#else
#define TBR_DUMP(w, t) ((void)0)
#endif
__attribute__((noinline, minsize)) static void tbr_new_line(int fresh)     /* a new 303 line (fresh) or a small change, swapped in at the pattern end */
{
    uint32_t c = tbs.cur_pat, s = tbr_slot();
    tb_pat_t t = c >= TBR_SA && tb_evo_ready ? tb_evo_shadow : tb_bank.pat[s];
    if (fresh) { tb_seed = tb_seed * 1664525u + 1013904223u + tbr_rand(); tb_generate(&t, &tb_gen, tb_seed); }
    else tb_evolve(&t, &tb_gen, tb_evo_notes);
    TBR_DUMP(fresh ? "new" : "evolve", &t);
    if (c >= TBR_SA) { tb_evo_shadow = t; RING_PUBLISH(); tb_evo_ready = 1; }   /* playing scratch: the EVOLVE shadow swaps it in at the end */
    else { tb_bank.pat[s] = t; pattern_select((int)s); }                      /* (a user's slot playing: scratch 15, queued) */
}
static void tbr_draw_g(uint32_t *g, uint32_t tr)   /* AUTO style draws (always consumed, also under a GENRE lock); then a GENRE lock, if any */
{
    (void)tr;
    *g = tbr_n(4); if (!tbr_gn(TBR_NG)) *g = TBR_GOA;   /* v2.2.7: every track makes the draw (v2.2.5-v2.2.6 kept the last style on a coin toss and drew only on heads: a show
                                                           could go 28 tracks without TRANCE and with 2 GOA, as the SMK did); GOA takes 1 in 5, from its own stream */
#ifdef DINGHY_HOST
    if (getenv("RADIO_GENRE")) { const char *q = getenv("RADIO_GENRE"); uint32_t n = (uint32_t)strlen(q), i = tr - 1u; *g = (uint32_t)(q[i < n ? i : n - 1u] - '0') % TBR_NG; }
#endif
    if (tbr.glock) *g = (uint32_t)tbr.glock - 1u;
}
static void tbr_draw_arc(uint32_t g)
{
    tbr.arc = (uint8_t)(TBR_ARC_SHORT_ONLY ? 3u + tbr_n(2) : tbr_n(5));   /* (always the v2.2.5 draw among 5) */
    if (g == TBR_GOA) tbr.arc = (uint8_t)(TBR_GOA_ARC + tbr_dn(TBR_NGOA_ARC));   /* v2.2.6: GOA 5-7 min arcs, own stream */
}
static void tbr_set_bpm(uint32_t g, uint32_t og, uint32_t tr)
{
    uint32_t l = TBR_BPM_LO[g] + tbr_n(TBR_BPM_HI[g] - TBR_BPM_LO[g] + 1u);
    if (tr > 1u && g != TBR_GOA && og != TBR_GOA) { int p = tb_bpm, d = (int)l - p; if (d > 6) d = 6; if (d < -6) d = -6; l = (uint32_t)(p + d); }
    tbr.bpm_to = (uint16_t)l; tbr.fast = (uint8_t)(g == TBR_GOA || og == TBR_GOA);
}
static void tbr_plan_next(void)                  /* v2.2.6: draw the next track's genre, arc and tempo (AUTO draws run even when locked) */
{
    uint32_t g = tbr.genre, og = g, tr = (uint32_t)tbr.track + 1u;
    tbr_draw_g(&g, tr);
    tbr_draw_arc(g);
    tbr_set_bpm(g, og, tr);
    tbr.nxg = (uint8_t)g; tbr.nxarc = tbr.arc; tbr.planned = 1;
    TBR_EV("MIX plan genre %s arc %u bpm %u", TBR_GNAME[g], (unsigned)tbr.nxarc, (unsigned)tbr.bpm_to);
}
static void tbr_mix_begin(void)                  /* v2.2.6: an 8-bar skip / GENRE mix (kick and hats hold, the 303 dulls, the new track lands at the end) */
{
    uint32_t pos = (uint32_t)(tbr.bar - tbr.sbar);
    if (!tbr.planned) tbr_plan_next();
    tbr.mc0 = (uint8_t)param_get(tbr_pp(TBR_L_CUT)->id);
    tbr.me0 = tbr.slen;                          /* (the section length, so a cancelled mix can put it back) */
    if (tbr.slen < pos + 8u) tbr.slen = (uint8_t)(pos + 8u);   /* hold the section until the land */
    tbr.mix = 8; tbr.skip = 3; tbr.gchg = 0;
    TBR_EV("MIX begin bars 8 to %s", TBR_GNAME[tbr.nxg]);
}
static void tbr_mix_apply(uint32_t st)           /* during the mix: keep the drum bed, filter the outgoing 303 down */
{
    int cut;
    if (tbr.skip < 3u || !tbr.mix) return;
    tbd_set.lst[TBD_KICK] = tbd_set.lst[TBD_SNARE] = tbd_set.lst[TBD_CLAP] = tbd_set.lst[TBD_CH] = tbd_set.lst[TBD_OH] = 0;
    cut = (int)tbr.mc0 * (int)tbr.mix / 8;
    if (cut < 8) cut = 8;
    param_set(tbr_pp(TBR_L_CUT), cut);
    (void)st;
}
static void tbr_genre(int32_t e)                 /* v2.2.6 SELECT: AUTO, ACID, HOUSE, TECHNO, TRANCE, GOA; takes effect at the next 4-bar phrase as an 8-bar mix */
{
    static char m[28] V22_BSS;
    int v, next;
    if (!tbr.on || !e) return;
    v = (int)tbr.glock + (e > 0 ? 1 : -1) * (int)(e < 0 ? -e : e);
    if (v < 0) v = 0;
    if (v > (int)TBR_NG) v = (int)TBR_NG;
    tbr.glock = (uint8_t)v;
    if (v && v - 1 == (int)tbr.genre) {          /* lock to the style already playing: drop a pending genre change (a SKIP still goes) */
        tbr.gchg = 0;
        if (tbr.skip < 2u && !tbr.mix) tbr.planned = 0;
        else if (tbr.mix && tbr.planned) { tbr.nxg = (uint8_t)(v - 1); }
        next = 0;
    } else if (tbr.mix || tbr.skip >= 3u) {      /* already mixing: retarget the plan, no NEXT on the banner */
        if (tbr.planned && v) {
            tbr.nxg = (uint8_t)(v - 1);
            if (tbr.nxg == TBR_GOA && tbr.nxarc < TBR_GOA_ARC) tbr.nxarc = (uint8_t)(TBR_GOA_ARC + tbr_dn(TBR_NGOA_ARC));
            else if (tbr.nxg != TBR_GOA && tbr.nxarc >= TBR_GOA_ARC) tbr.nxarc = 3;
            tbr_set_bpm(tbr.nxg, tbr.genre, (uint32_t)tbr.track + 1u);
        } else if (!tbr.planned) tbr_plan_next();
        next = 0;
    } else {
        tbr.gchg = 1; next = 1;
    }
    s_cpy(m, "GENRE "); s_cat(m, v ? TBR_GNAME[v - 1] : "AUTO");
    if (next) s_cat(m, " NEXT");
    ui_message(m);
}
#if TBR_101
/* ---- v2.2.11 RADIO's 101 part (Hans, Dec 7 2026: "make HV-303 RADIO generate and play an HV-101 part in every song, alongside the 303").
   One role per genre, from how real records pair a 303 with an SH-101 / a second mono line (sources and every CHOICE: docs/RADIO101.md):
   ACID   OCTAVE BASS  a snaking 16th bass with octave jumps, the 303 above it as the counter riff (808 State 'Pacific State': "a snaking 16th-note
                       bass line ... octaves in it", SOS Apr 2014; A Guy Called Gerald 'Voodoo Ray': SH-101 bass, "the 303 ... a counter riff", SOS Jul 2015)
   HOUSE  DEEP BASS    a syncopated sub bass off the kick (RBMA 2017, 'Instrumental Instruments: SH-101': the 101's deep tones, Voodoo Ray / Dextrous / Ital Anthem)
   TECHNO STABS        3-4 short resonant stabs a bar, the same each bar, a change every 2 bars, in the mids (wemakedancemusic, peak-time techno: stabs
                       that repeat every bar, a variation every two, EQ'd around 500 Hz)
   TRANCE OFFBEAT BASS one note on every offbeat 8th, cut before the next kick; at high INTENSITY the double offbeat (The Producer School, 5 trance bass patterns)
   GOA    ROLLING BASS three 16ths after each kick, a lightly filtered square, low resonance, short decay (gearspace 'ultimate Goa trance technique thread':
                       SH-101 basses "with a lightly filtered square wave"; myloops Goa melodies: the bass as rolling 16ths, the filter clamped)
   Under the 303 or above it, never on it: the bass roles sit at 16' with the sub oscillator (their weight under 100 Hz), the stabs at 4' (C4..B4).
   Its own random numbers (from tbr.rng and the track number, nothing drawn from tbr.rng): the 303, drums, pad and every RADIO draw are the show without it.
   The line: 2 bars x 16 steps in t101_lane's format (the 303's scale degree + octave, tie bit), every step with a rank. The section plays the steps ranked
   under its density: INTRO silent; BUILD 20 -> 100 % with the filter opening; DROP all; BREAK 25 %, filter down; OUTRO 60 %, out for its last 8 bars;
   a SKIP / GENRE mix thins it and dulls it with the 303 (out by the land); INTENSITY scales the density and the ENV depth. The next bar's half is written
   from the middle of the bar (the half that plays is never touched). KEY / SCALE: t101_step reads tb_gen.root / scale and the transpose at each note. */
enum { T1R_OCT, T1R_DEEP, T1R_STAB, T1R_OFF, T1R_ROLL };
static const uint8_t T1R_PK[21] = {T101_LEVEL, T101_RANGE, T101_PULSE, T101_SAW, T101_SUB, T101_SUBM, T101_PW, T101_PWSRC, T101_CUT, T101_RES, T101_ENVD, T101_KYB,
                                   T101_A, T101_D, T101_S, T101_R, T101_GATE, T101_LFOR, T101_GLEN, T101_PORT, T101_PORTM};
static const uint8_t T1R_PV[5][21] = {   /* LEVEL RANGE PULSE SAW SUB SUBM PW PWSRC CUT RES ENVD KYB  A  D  S  R GATE LFOR GLEN PORT PORTM */
    {112, 0, 70, 100,  70, 0, 40, 1, 24, 50, 40, 40, 0, 32,  0, 18, 1, 36, 55, 30, 2},   /* ACID OCTAVE BASS: saw + pulse (PWM by the LFO), sub -1 */
    {50, 0,  60,   0, 120, 0,  0, 0, 26, 18, 30, 64, 0, 52, 40, 30, 1,  0, 85, 20, 2},   /* HOUSE DEEP BASS: sub-heavy square, held */
    {127, 2, 60, 127,   0, 0, 60, 2, 30, 70, 50, 64, 0, 44, 24, 16, 1,  0, 60,  0, 0},   /* TECHNO STABS: 4', resonant, ENV PWM */
    {118, 0, 90,  60,  80, 0, 20, 0, 30, 46, 52, 64, 0, 26,  0, 14, 1,  0, 40,  0, 0},   /* TRANCE OFFBEAT BASS */
    {50, 0, 120,   0,  60, 0, 10, 0, 32, 26, 50, 64, 0, 20,  0, 12, 1,  0, 60,  0, 0},   /* GOA ROLLING BASS: square, low resonance */
};
static struct { uint32_t rng; uint8_t role, cut, env, ud, lb, cb, nc, ne; uint8_t ln[32], rk[32];
#if TBR_TIER
    uint32_t rt, sb;                             /* v2.2.14: the tiers' own random stream; the song's first bar */
    uint16_t w0, w1, d2;                         /* the FEATURED window (song bars), the second drop's first bar */
    uint8_t tier, pf, half, trip, res, pw, dd, gt, w, nw, fz, ntr, nh, tg[5], nt[5];
#endif
} t1r V22_BSS;
static uint32_t t1r_n(uint32_t n) { uint32_t x = t1r.rng; x ^= x << 13; x ^= x >> 17; x ^= x << 5; t1r.rng = x ? x : 0x101u; return n ? x % n : 0u; }
static uint32_t t1r_deg(uint32_t semi)            /* the scale degree at or under a semitone (in key whatever the scale) */
{
    const uint8_t *sc = TB_SCALES[tb_gen.scale < TBS_N ? tb_gen.scale : 0];
    uint32_t i, d = 0;
    for (i = 0; i < sc[0]; i++) if (sc[1u + i] <= semi) d = i;
    return d;
}
static void t1r_put(uint32_t i, uint32_t deg, uint32_t oct, uint32_t rk, uint32_t tie) { t1r.ln[i] = (uint8_t)((tie ? 0x80u : 0u) | (1u + oct * 8u + deg)); t1r.rk[i] = (uint8_t)rk; }
#if TBR_TIER
/* ---- v2.2.14 the 101's three tiers (Hans approved the plan, Dec 8 2026; research: /var/tmp/sh101-research/report.md, docs/RADIO101.md). Drawn once a song from the
   101's own stream (t1r.rt: the 303, drums, pad and every RADIO draw are the show without it), never FEATURED twice in a row:
   QUIET    -5 dB, CUTOFF 8 down, 60 % of the notes, no movement
   SUPPORT  the v2.2.13 part; its CUTOFF a layer per section, held (INTRO closed, the first drop +2, later drops +5, BREAK -18 as before) and the genre's main
            movement, gentle, in the drops only (CUTOFF / RESONANCE within +-6)
   FEATURED one window: the BREAK and the BUILD after it (at most 24 bars where the break allows), landing on the drop, or the middle 8 bars of the second drop.
            The 101 +2.5 dB, CUTOFF +10, RESONANCE +6 (<= 85), ENV +8, 75 % of the notes or more, the movement bold; the 303 -1.25 dB and its CUTOFF 5 down.
            The last bar of the window hands back: every value glides to SUPPORT and lands on the next downbeat.
   Main movement per genre (an 8-bar triangle, its peak 4 bars off the 303's ride): ACID PW (the LFO's PWM) sweep; HOUSE PW breathing; TECHNO CUTOFF + RESONANCE
   ride; TRANCE CUTOFF counter to the 303's ride (open at the phrase start, closing as the 303 opens) + DECAY swells on alternate phrases; GOA PW (a filtered square).
   The 101 holds still (no glide) in a bar where the 303 snaps or twists (except the hand-back bar).
   HALF-TIME (some songs, BREAK; HOUSE / TRANCE also OUTRO): a note every 2nd step tied over the next, GATE (no retrigger).
   TRIPLETS (some songs, never QUIET): 1-bar 8T runs on the last bar of 16-bar lines / of the drop; GOA: the 8T roll (kick, bass, bass) for 8 bars of its second drop;
   TECHNO / GOA FEATURED: a 16T bar 2 bars before the hand-back. Whole bars, so every run lands on the bar line. */
static const uint16_t T1R_TF[TBR_NG] = {333, 111, 250, 176, 538}, T1R_TQ[TBR_NG] = {267, 444, 313, 294, 154};   /* per mille: FEATURED (never twice: p / (1 - p) gives p), QUIET of the rest */
static const uint16_t T1R_TH[TBR_NG] = {150, 250, 100, 200, 50}, T1R_TT[TBR_NG] = {100, 0, 160, 70, 290};      /* half-time, triplets (of the non-QUIET songs) */
static const int8_t T1R_MV[2][TBR_NG][4] = {   /* PW, CUTOFF, RESONANCE, DECAY swing: SUPPORT (drops), FEATURED (the window) */
    {{20, 0, 0, 0}, {24, 0, 0, 0}, {0, 5, 4, 0}, {0, 4, 0, 4}, {20, 0, 0, 0}},
    {{56, 4, 4, 0}, {64, 4, 0, 0}, {0, 16, 12, 0}, {0, 10, 0, 10}, {56, 6, 0, 0}}};
static uint32_t t1r_n(uint32_t n);
static uint32_t t1r_t(uint32_t n) { uint32_t s = t1r.rng, r; t1r.rng = t1r.rt; r = t1r_n(n); t1r.rt = t1r.rng; t1r.rng = s; return r; }
__attribute__((noinline, minsize)) static void t1r_plan(void)   /* t1r_song: the tier, the window, half-time, triplets */
{
    uint32_t i, o = 0, nd = 0, c, s, L, bs = 0xFFFFu, bl = 0, b0 = 0, b1 = 0, m0 = 0, g = tbr.genre % TBR_NG, tr;
    t1r.sb = tbr.bar; t1r.d2 = 0xFFFFu;
    for (i = 0; (c = TBR_ARC[tbr.arc][i]) != 0xFFu; i++) {
        s = c >> 2; L = 4u << (c & 3u);
        if ((s == TBR_INTRO || s == TBR_OUTRO) && L < 16u) L = 16u;
        if (s == TBR_BREAK) { bs = nd && L >= 8u ? o : 0xFFFFu; bl = L; }
        else if (s == TBR_DROP) {
            if (bs != 0xFFFFu && !b1) { b0 = bs; b1 = o; if (b1 - b0 > 24u) { uint32_t x = b1 - b0 - 24u; b0 += x > bl - 8u ? bl - 8u : x; } }
            bs = 0xFFFFu;
            if (++nd == 2u) { t1r.d2 = (uint16_t)o; if (L >= 16u) m0 = o + (L - 8u) / 2u; }
        } else if (s != TBR_BUILD) bs = 0xFFFFu;
        o += L;
    }
    tr = !t1r.pf && t1r_t(1000) < T1R_TF[g] ? 2u : t1r_t(1000) < T1R_TQ[g] ? 0u : 1u;
    t1r.w0 = t1r.w1 = 0;
    if (tr == 2u) {
        uint32_t a = b1 != 0u;
        if (a && m0) a = t1r_t(2);
        if (a) { t1r.w0 = (uint16_t)b0; t1r.w1 = (uint16_t)b1; } else if (m0) { t1r.w0 = (uint16_t)m0; t1r.w1 = (uint16_t)(m0 + 8u); } else tr = 1u;
    }
    t1r.tier = (uint8_t)tr; t1r.pf = tr == 2u;
    t1r.half = t1r_t(1000) < T1R_TH[g];
    t1r.trip = tr && t1r_t(1000) < T1R_TT[g];
    t1r.res = t101_p[T101_RES]; t1r.pw = t101_p[T101_PW]; t1r.dd = t101_p[T101_D]; t1r.gt = t101_p[T101_GATE];
    TBR_EV("101 TIER %u window %u..%u half %u trip %u", (unsigned)tr, (unsigned)t1r.w0, (unsigned)t1r.w1, (unsigned)t1r.half, (unsigned)t1r.trip);
}
#ifdef DINGHY_HOST
static void t1r_drawtest(void)                   /* (host, T1R_DRAWS=n: n songs a genre through the real t1r_plan, many seeds and arcs; tests-host/v22/tier101.py) */
{
    uint32_t n = (uint32_t)atoi(getenv("T1R_DRAWS")), g, i, sg = tbr.genre, sa = tbr.arc, sr = tbr.rng, st = tbr.track; FILE *lg = tbr_log;
    tbr_log = 0;
    for (g = 0; g < TBR_NG; g++) {
        uint32_t c[3] = {0, 0, 0}, ff = 0, hf = 0, tp = 0, pv = 0, wl = 0, wb = 0;
        t1r.pf = 0; tbr.genre = (uint8_t)g;
        for (i = 0; i < n; i++) {
            tbr.rng = 0x9E3779B9u * (i / 7u + 1u) ^ (g << 20); tbr.track = (uint8_t)(i % 7u + 1u);
            tbr.arc = (uint8_t)(g == TBR_GOA ? TBR_GOA_ARC + i % TBR_NGOA_ARC : i % TBR_NARC_SHORT);
            t1r.rt = ((tbr.rng ^ ((uint32_t)tbr.track * 0x9E3779B1u) ^ 0x101F00Du) | 1u) ^ 0x7E1E5A3Bu;
            t1r_plan();
            c[t1r.tier]++; ff += pv && t1r.tier == 2u; pv = t1r.tier == 2u; hf += t1r.half; tp += t1r.trip;
            if (t1r.tier == 2u) { wl += t1r.w1 - t1r.w0; wb += t1r.w1 - t1r.w0 != 8u; }
        }
        printf("t1r draws %s n %u quiet %u support %u featured %u ff %u half %u trip %u winbars %u breakwin %u\n", TBR_GNAME[g], (unsigned)n, (unsigned)c[0], (unsigned)c[1], (unsigned)c[2], (unsigned)ff, (unsigned)hf, (unsigned)tp, (unsigned)wl, (unsigned)wb);
    }
    tbr.genre = (uint8_t)sg; tbr.arc = (uint8_t)sa; tbr.rng = sr; tbr.track = (uint8_t)st; t1r.pf = 0; tbr_log = lg;
}
#endif
#endif
__attribute__((noinline, minsize)) static void t1r_song(void)   /* tbr_track: this song's patch and 2-bar line */
{
    uint32_t i, k, r, b, fifth, third, m;
    t1r.rng = (tbr.rng ^ ((uint32_t)tbr.track * 0x9E3779B1u) ^ 0x101F00Du) | 1u;
#if TBR_TIER
    t1r.rt = t1r.rng ^ 0x7E1E5A3Bu;
#endif
    t1r_n(1); t1r_n(1);
    r = t1r.role = (uint8_t)(tbr.genre == TBR_GOA ? T1R_ROLL : tbr.genre == 1u ? T1R_DEEP : tbr.genre == 2u ? T1R_STAB : tbr.genre == 3u ? T1R_OFF : T1R_OCT);
    for (k = 0; k < sizeof T1R_PK; k++) t101_p[T1R_PK[k]] = T1R_PV[r][k];
    t101_p[T101_CUT] = (uint8_t)(t101_p[T101_CUT] + t1r_n(9) - 4u);       /* the song's own shade: CUTOFF +-4, RESONANCE +-6, DECAY +-3 */
    t101_p[T101_RES] = (uint8_t)(t101_p[T101_RES] + t1r_n(13) - 6u);
    t101_p[T101_D] = (uint8_t)(t101_p[T101_D] + t1r_n(7) - 3u);
    t1r.cut = t101_p[T101_CUT]; t1r.env = t101_p[T101_ENVD];
    fifth = t1r_deg(7); third = t1r_deg(3);
    memset(t1r.ln, 0, sizeof t1r.ln); memset(t1r.rk, 0xFF, sizeof t1r.rk);
    if (r == T1R_STAB) {                                  /* 3 or 4 stab places, bar B moves one of them and changes its note */
        static const uint8_t PL[7] = {2, 3, 6, 7, 10, 11, 14};
        uint32_t n = 3u + t1r_n(2), j = 0, d;
        m = 0;
        while (j < n) { k = PL[t1r_n(7)]; if (!(m >> k & 1u)) { m |= 1u << k; j++; } }
        for (k = 0, j = 0; k < 16u; k++) if (m >> k & 1u) { d = j == 1u ? third : j == 2u ? fifth : 0u; t1r_put(k, d, j == 2u, 4u + j * 10u + t1r_n(8), 0); t1r_put(16u + k, d, j == 2u, 4u + j * 10u + t1r_n(8), 0); j++; }
        for (k = 31; k >= 16u; k--) if (t1r.ln[k]) { uint32_t to = 16u + PL[t1r_n(7)]; uint8_t rk = t1r.rk[k]; t1r.ln[k] = 0; t1r.rk[k] = 0xFF; if (!t1r.ln[to]) t1r_put(to, t1r_n(2) ? fifth : third, t1r_n(2), rk, 0); else t1r_put(k, fifth, 1, rk, 0); break; }
    } else {
        static const uint16_t DEEP[3] = {0x4484, 0x4C44, 0x4448};   /* HOUSE: steps 2 7 10 14 / 2 6 10 11 14 / 3 6 10 14 (off the kick) */
        uint32_t alt = t1r_n(2), tp = DEEP[t1r_n(3)], ld = 0, lo = 0;
        for (b = 0; b < 2u; b++) for (i = 0; i < 16u; i++) {
            uint32_t q = i & 3u, st = b * 16u + i, end = b && i >= 12u, d = 0, o = 0, rk = 0xFFu, tie = 0, pv = st ? t1r.ln[st - 1u] : 0u;
            switch (r) {
            case T1R_OFF:                                  /* every offbeat 8th; the double offbeat's 16ths after them only at high INTENSITY (ranked past 100) */
                if (q == 2u) { rk = (i & 7u) == 2u ? 6u + t1r_n(14) : 30u + t1r_n(20); if (end) { if (alt) o = 1; else d = fifth; } ld = d; lo = o; }   /* (beats 1 and 3's offbeats first: the BREAK keeps those) */
                else if (q == 3u) { rk = 104u + t1r_n(30); d = ld; o = lo; }
                break;
            case T1R_ROLL:                                 /* the three 16ths after each kick; the last beat of bar B: the 2nd degree (PHRYGIAN: the minor 2nd) or the octave */
                if (q) { rk = q == 2u ? 6u + t1r_n(14) : 30u + t1r_n(40); if (end) { if (alt) d = t1r_deg(1); else o = 1; } }
                break;
            case T1R_DEEP:
                if (tp >> i & 1u) { rk = q == 2u ? 6u + t1r_n(20) : 30u + t1r_n(40); if (end && !(tp >> (i + 1u))) d = alt ? fifth : t1r_deg(10); else if (!t1r_n(5)) o = 1; tie = pv && !t1r_n(3); }
                break;
            default:                                       /* ACID: snaking 16ths, octave jumps mostly on the offbeat 8ths */
                if (t1r_n(100) < (q == 2u ? 85u : q ? 45u : 35u)) {
                    rk = q == 2u ? 6u + t1r_n(20) : q ? 45u + t1r_n(50) : 30u + t1r_n(20);
                    o = (q == 2u && t1r_n(100) < 45u) || t1r_n(100) < 15u;
                    if (end && t1r_n(2)) d = t1r_n(2) ? third : fifth;
                    tie = pv && t1r_n(100) < 15u;
                }
                break;
            }
            if (rk != 0xFFu) t1r_put(st, d, o, rk, tie);
        }
    }
    TBR_EV("101 SONG role %u cut %u res %u", (unsigned)r, (unsigned)t1r.cut, (unsigned)t101_p[T101_RES]);
#if TBR_TIER
    t1r_plan();
#endif
}
#if TBR_TIER
static int t1r_sl(int c, int g, int m) { int d = g - c; return c + (d > m ? m : d < -m ? -m : d); }
__attribute__((noinline, minsize)) static void t1r_tick(uint32_t st)   /* tbr_service, each 16th of a running section (v2.2.14: with the tiers) */
{
    static const uint8_t P[5] = {T101_CUT, T101_RES, T101_PW, T101_D, T101_ENVD};
    uint32_t nb, pos, s, len, i, h, sbn, g = tbr.genre % TBR_NG, w, hb, wv, k, p, tri;
    int keep, co, e, v[5], hf, r = 16 - (int)(st & 15u);
    const int8_t *mv;
    uint8_t *L = t101_lane[t101_li];
    if (t1r.cb != (uint8_t)tbr.bar) {             /* the bar line: the bar's plan (made a half bar ago) */
        t1r.cb = (uint8_t)tbr.bar;
        memcpy(t1r.tg, t1r.nt, 5); t1r.w = t1r.nw; t101_p[T101_GATE] = t1r.nh ? 0u : t1r.gt;
        t1r.fz = 0;
#if TBR_TWEAK
        t1r.fz = !(t1r.w & 2u) && (tbt.tw_left || (tbr.sec == TBR_DROP && !tbt.fall && (tbr.bar - tbr.sbar) % tbt_rlen() == 0u));   /* the 303 snaps or twists: the 101 holds */
#endif
    }
    hb = t1r.w & 2u;                              /* the hand-back bar: land on the next downbeat */
    if (!t1r.fz) for (k = 0; k < 5u; k++) { int c = t101_p[P[k]], d = (int)t1r.tg[k] - c; t101_p[P[k]] = (uint8_t)t1r_sl(c, t1r.tg[k], hb ? ((d < 0 ? -d : d) + r - 1) / r : 1); }
    {   int a = t1r.w == 1u, m = hb ? 0 : 48, d;
#ifdef DINGHY_HOST
        int32_t o1 = tbr_g101, o3 = tbr_g303; uint8_t ok = tbr_dk303;
#endif
        d = (a ? 5464 : t1r.tier ? 4096 : 2303) - tbr_g101; tbr_g101 = t1r_sl(tbr_g101, tbr_g101 + d, m ? m : ((d < 0 ? -d : d) + r - 1) / r);   /* the 101: FEATURED +2.5 dB, QUIET -5 dB */
        d = (a ? 3547 : 4096) - tbr_g303; tbr_g303 = t1r_sl(tbr_g303, tbr_g303 + d, m ? m : ((d < 0 ? -d : d) + r - 1) / r);                      /* the 303 -1.25 dB in the window */
        d = (a ? 5 : 0) - (int)tbr_dk303; tbr_dk303 = (uint8_t)t1r_sl(tbr_dk303, tbr_dk303 + d, hb ? ((d < 0 ? -d : d) + r - 1) / r : 1);     /* and 5 darker */
#ifdef DINGHY_HOST
        if (o1 != tbr_g101 || o3 != tbr_g303 || ok != tbr_dk303) TBR_EV("101 LV %d %d %u", (int)tbr_g101, (int)tbr_g303, (unsigned)tbr_dk303);
#endif
    }
    if (st < 8u || t1r.lb == (uint8_t)tbr.bar) return;
    t1r.lb = (uint8_t)tbr.bar;
    nb = tbr.bar + 1u; pos = nb - tbr.sbar; s = tbr.sec; len = tbr.slen;   /* the next bar: its section and place */
    if (pos >= len) { uint8_t c = TBR_ARC[tbr.arc][tbr.ai]; if (c == 0xFF) { s = TBR_INTRO; len = 16; } else { s = c >> 2; len = 4u << (c & 3u); } pos = 0; }
    sbn = nb - t1r.sb;
    w = t1r.tier == 2u && sbn >= t1r.w0 && sbn < t1r.w1 && !(tbr.skip == 3u && tbr.mix);
    hb = w && sbn + 1u == t1r.w1; wv = w && !hb;
    keep = s == TBR_BUILD ? 20 + (int)(80u * pos / len) : s == TBR_DROP ? 100 : s == TBR_BREAK ? 25 : s == TBR_OUTRO ? (len - pos > 8u ? 60 : 0) : 0;
    co = s == TBR_BUILD ? -24 + (int)(24u * pos / len) : s == TBR_BREAK ? -18 : s == TBR_OUTRO ? -8 : s == TBR_DROP ? (sbn >= t1r.d2 ? 5 : 2) : 0;   /* the layers, held a section */
    if (!t1r.tier) { keep = keep * 3 / 5; co -= 8; }
    if (w && keep < 75) keep = 75;
    if (tbr.skip == 3u && tbr.mix) { int m = (int)tbr.mix - 1; keep = keep * m / 8; co -= (8 - m) * 3; }   /* the mix: thinner and duller to the land (out on it) */
    keep = keep * (int)tbr_s() / 64;
    h = (nb & 1u) * 16u;
    hf = t1r.half && (s == TBR_BREAK || (s == TBR_OUTRO && (g == 1u || g == 3u)));
    if (hf) {                                     /* half-time: a note every 2nd step, tied over the next (twice the density: half the steps) */
        for (i = 0; i < 16u; i += 2u) {
            uint32_t j = h + i + (t1r.ln[h + i] ? 0u : 1u);
            uint8_t n = (int)t1r.rk[j] < keep * 2 ? (uint8_t)(t1r.ln[j] & 0x7Fu) : 0u;
            L[h + i] = n; L[h + i + 1u] = n ? (uint8_t)(n | 0x80u) : 0u;
        }
    } else for (i = 0; i < 16u; i++) L[h + i] = (int)t1r.rk[h + i] < keep ? t1r.ln[h + i] : 0u;
    p = pos & 7u; tri = p < 4u ? p : 8u - p;      /* the 8-bar triangle, its peak on bar 4 (the 303's ride peaks on the phrase line) */
    mv = wv ? T1R_MV[1][g] : (t1r.tier == 1u && s == TBR_DROP) ? T1R_MV[0][g] : 0;
    v[0] = (int)t1r.cut + co; v[1] = t1r.res; v[2] = t1r.pw; v[3] = t1r.dd;
    e = (int)t1r.env + ((int)tbr.inten - 64) / 4;
    if (mv) {                                     /* (SUPPORT: CUTOFF / RESONANCE swing both ways round the layer, so the level stays; FEATURED: up) */
        int c2 = wv ? (int)tri : 2 * (int)tri - 4;
        v[2] += mv[0] * (int)tri / 4;
        v[0] += g == 3u ? mv[1] * (4 - (int)p) / 4 : mv[1] * c2 / 4;   /* TRANCE: against the 303's ride */
        v[1] += mv[2] * c2 / 4;
        if (!(g == 3u && (pos & 8u))) v[3] += mv[3] * (int)tri / 4;
    }
    if (wv) { v[0] += 10; v[1] += 6; e += 8; }
    else if (v[0] > (int)t1r.cut + 6) v[0] = (int)t1r.cut + 6;   /* outside a window: at most +6 on the song's CUTOFF */
    if (v[1] > 85) v[1] = 85;
    v[4] = e;
    for (k = 0; k < 5u; k++) t1r.nt[k] = (uint8_t)(v[k] < 0 ? 0 : v[k] > 127 ? 127 : v[k]);
    t1r.nc = t1r.nt[0]; t1r.ne = t1r.nt[4];
    t1r.nw = (uint8_t)(w | hb << 1);
    k = 0;                                        /* the bar's triplets */
    if (t1r.trip && t1r.tier) {
        if (g == TBR_GOA) { if (s == TBR_DROP && sbn >= t1r.d2 + 8u && sbn < t1r.d2 + 16u) k = 3; }
        else if (s == TBR_DROP && ((pos & 15u) == 15u || pos + 1u == len)) k = 1;
        if (w && (g == 2u || g == TBR_GOA) && sbn + 2u == t1r.w1) k = 2;
    }
    if (tbr.skip == 3u && tbr.mix) k = 0;
    if (k != t1r.ntr || t1r.nw != t1r.w || (uint32_t)hf != t1r.nh) TBR_EV("101 BAR %u win %u trip %u half %u", (unsigned)sbn, (unsigned)t1r.nw, (unsigned)k, (unsigned)hf);
    t1r.ntr = (uint8_t)k; t1r.nh = (uint8_t)hf; t101_tr[h >> 4] = (uint8_t)k;   /* (with the lane half: the drum clock picks it, sample-exact on the bar line) */
}
#else
__attribute__((noinline, minsize)) static void t1r_tick(uint32_t st)   /* tbr_service, each 16th of a running section */
{
    uint32_t nb, pos, s, len, i, h;
    int keep, co, e;
    uint8_t *L = t101_lane[t101_li];
    if (t1r.cb != (uint8_t)tbr.bar) { t1r.cb = (uint8_t)tbr.bar; t101_p[T101_CUT] = t1r.nc; t101_p[T101_ENVD] = t1r.ne; }   /* the bar's filter (planned a half bar ago) */
    if (st < 8u || t1r.lb == (uint8_t)tbr.bar) return;
    t1r.lb = (uint8_t)tbr.bar;
    nb = tbr.bar + 1u; pos = nb - tbr.sbar; s = tbr.sec; len = tbr.slen;   /* the next bar: its section and place */
    if (pos >= len) { uint8_t c = TBR_ARC[tbr.arc][tbr.ai]; if (c == 0xFF) { s = TBR_INTRO; len = 16; } else { s = c >> 2; len = 4u << (c & 3u); } pos = 0; }
    keep = s == TBR_BUILD ? 20 + (int)(80u * pos / len) : s == TBR_DROP ? 100 : s == TBR_BREAK ? 25 : s == TBR_OUTRO ? (len - pos > 8u ? 60 : 0) : 0;
    co = s == TBR_BUILD ? -24 + (int)(24u * pos / len) : s == TBR_BREAK ? -18 : s == TBR_OUTRO ? -8 : 0;
    if (tbr.skip == 3u && tbr.mix) { int m = (int)tbr.mix - 1; keep = keep * m / 8; co -= (8 - m) * 3; }   /* the mix: thinner and duller to the land (out on it) */
    keep = keep * (int)tbr_s() / 64;
    h = (nb & 1u) * 16u;
    for (i = 0; i < 16u; i++) L[h + i] = (int)t1r.rk[h + i] < keep ? t1r.ln[h + i] : 0u;
    co += t1r.cut; t1r.nc = (uint8_t)(co < 0 ? 0 : co > 127 ? 127 : co);
    e = (int)t1r.env + ((int)tbr.inten - 64) / 4; t1r.ne = (uint8_t)(e < 0 ? 0 : e > 127 ? 127 : e);
}
#endif
static void t1r_start(void)                      /* tbr_start: RADIO takes the voice (the user's settings kept) */
{
    memcpy(t101_usr, t101_p, T101_NP); t1r.ud = t101_dirty;
    memcpy(t101_p, T101_DEF, T101_NP); t101_p[T101_ON] = 1;
    memset(t101_lane[t101_li], 0, 32);
    t1r.lb = t1r.cb = 0xFF; t1r.nc = t101_p[T101_CUT]; t1r.ne = t101_p[T101_ENVD];
#if TBR_TIER
    t1r.pf = 0; t1r.tier = 1; t1r.w = t1r.nw = t1r.ntr = t1r.nh = t1r.fz = 0; t101_tr[0] = t101_tr[1] = 0; tbr_dk303 = 0; tbr_g101 = tbr_g303 = 4096;
    t1r.gt = t101_p[T101_GATE]; t1r.tg[0] = t1r.nt[0] = t1r.nc; t1r.tg[1] = t1r.nt[1] = t101_p[T101_RES]; t1r.tg[2] = t1r.nt[2] = t101_p[T101_PW];
    t1r.tg[3] = t1r.nt[3] = t101_p[T101_D]; t1r.tg[4] = t1r.nt[4] = t1r.ne;
#ifdef DINGHY_HOST
    if (getenv("T1R_DRAWS")) t1r_drawtest();
#endif
#endif
    t101_rad = 1;
}
static void t1r_stop(void)                       /* tbr_stop: the user's 101 back as it was (OFF: its note releases) */
{
    t101_rad = 0;
    memset(t101_lane[t101_li], 0, 32);
#if TBR_TIER
    t101_tr[0] = t101_tr[1] = 0; tbr_dk303 = 0; tbr_g101 = tbr_g303 = 4096;
#endif
    memcpy(t101_p, t101_usr, T101_NP); t101_dirty = t1r.ud; t101_sig = 0;
}
#endif
__attribute__((noinline, minsize)) static void tbr_track(void)             /* the next track: genre, tempo, key, sound, a new line, new GHOST seed, kit */
{
    uint32_t l, g = tbr.genre, og = g;
    tbr.track++;
    if (tbr.planned) { g = tbr.nxg; tbr.arc = tbr.nxarc; tbr.planned = 0; tbr.mix = 0; }   /* (genre, arc and tempo were drawn at the mix start) */
    else {
        tbr_draw_g(&g, tbr.track);
        tbr_draw_arc(g);
        tbr_set_bpm(g, og, tbr.track);
    }
    tbr.genre = (uint8_t)g;
    tbc_extra = (int16_t)(TBC_RADIO_HEAD + (tbr.genre == TBR_GOA ? TBC_GOA_HEAD : 0));  /* GOA keeps its extra half dB */
    tbr.ai = 0;
    tbr_roll(SRC_TRK);
    for (l = 0; l < 8u; l++) { const tbr_lane_t *ln = &TBR_LANE[l]; param_set(tbr_pp(l), ln->lo + (int)((uint32_t)(ln->hi - ln->lo) * tbr.rv[l] / 255u)); }
    tbr.ride = 16;
    if (g == TBR_GOA) {                                      /* v2.2.5 GOA: PHRYGIAN or ACID on C / E / F, a rolling 303 with 12..25 % accents (its own draws only on a GOA track) */
        static const uint8_t R[3] = {0, 4, 5};
        tb_gen.scale = tbr_gn(2) ? 2u : 5u; tb_gen.root = R[tbr_gn(3)];
        tbr_set(PG_GEN1, 2, 70 + (int)tbr_gn(16)); tbr_set(PG_GEN2, 0, 12 + (int)tbr_gn(14));
        tbr.ride = tbr_dn(2) ? 24 : 16;                      /* v2.2.6: 16 or 24 bar drop rides */
        if (tbr.glock == TBR_GOA + 1u && !tbr.scl) {         /* locked GOA, SCALE AUTO: PHRYGIAN / ACID / PHRYG DOM (the tbr_gn(2) draw above is kept) */
            static const uint8_t SC[3] = {TBS_PHRYG, TBS_ACID, TBS_PHRYGDOM};
            tb_gen.scale = SC[tbr_dn(3)];
        }
    }
    if (tbr.key) tb_gen.root = (uint8_t)(tbr.key - 1u);      /* v2.2.3 K6 / K7: a locked KEY / SCALE holds for the new tracks (the draws above are kept: AUTO shows are the same) */
    if (tbr.scl) tb_gen.scale = (uint8_t)(tbr.scl - 1u);
    tb_gen.len = 16;
    tbr.df = (uint8_t)(tbr_p(20u) ? 2u : tbr_p(45u) ? 1u : 0u);   /* 2: DEVILFISH all track, 1: on the drops, 0: ORIGINAL */
    tbd_set.style = 0; tbd_set.lock = 0; tbd_set.drift = 0;
    {   /* v2.2.8 snare cap: the track's first groove is never a factory ROLL pattern (the same draw, folded onto pack steps 1-8) */
        uint32_t pk = (g == TBR_GOA ? 3u : g) * TBD_NFAC, pn = tbr_n(TBD_NFAC);
        if (TBD_FAC[pk + pn].fill) pn &= 7u;
        tbr_set(PG_DRUMS, 0, 1 + (int)(pk + pn));   /* (GOA plays the TRANCE pack) */
    }
    for (l = 0; l < 4u; l++) tbd_set.lane[TBR_KIT[l][0]].smp = (uint8_t)(tbr_n(2) ? 0u : TBR_KIT[l][1] + tbr_n(TBR_KIT[l][2] - TBR_KIT[l][1] + 1u));
    tbp_seed_roll(tbr_slot());
    tbr_new_line(1);
#if TBR_TWEAK
    tbt_save();
#endif
    tb_bank.transpose = 0;
#if TBG_FULL
    {   /* scene B = the same pad, opened up: MORPH (energy) moves between them */
        static const uint8_t UP[TBG_TIDE + 1] = {[TBG_TONE] = 25, [TBG_MOTION] = 20, [TBG_SPREAD] = 30, [TBG_TIDE] = 30, [TBG_LEVEL] = TBR_UPLVL};   /* v2.2.4: TONE 40 -> 25, MOTION 45 -> 20, VOICES no longer 8 (the calm pad) */
        uint8_t *a = &tbp_set.on, *b = &tbp_setb.on;
        for (l = 1; l <= TBG_TIDE; l++) { uint32_t v = a[l] + UP[l]; b[l] = (uint8_t)(v > TBG_HI[l] ? TBG_HI[l] : v); }
    }
#endif
    TBR_EV("TRACK %u genre %s scale %s root %u bpm %u arc %u df %u", tbr.track, TBR_GNAME[g], TB_SCALE_NAME[tb_gen.scale], tb_gen.root, tbr.bpm_to, tbr.arc, tbr.df);
    {   /* v2.2.7 this track's transition move, once; never the last track's; GOA keeps the 303 playing */
        static const uint8_t W[9] = {1, 3, 2, 2, 2, 2, 2, 2, 1};
        uint32_t i, tot = 0, x, wv[9];
        tbr.mrng = (uint32_t)(tb_seed * 2654435761u) ^ ((uint32_t)tbr.track * 40503u) ^ 0xA5A5u; if (!tbr.mrng) tbr.mrng = 1u;
        tbr.mrng ^= tbr.mrng << 13; tbr.mrng ^= tbr.mrng >> 17; tbr.mrng ^= tbr.mrng << 5;
        for (i = 0; i < 9u; i++) { wv[i] = (i + 1u == tbr.ltmv || (g == TBR_GOA && (i == 2u || i == 4u || i == 6u))) ? 0u : W[i]; tot += wv[i]; }
        x = tbr.mrng % tot;
        for (i = 0; i < 9u; i++) { if (x < wv[i]) break; x -= wv[i]; }
        tbr.tmv = (uint8_t)i; tbr.ltmv = (uint8_t)(i + 1u);
        TBR_EV("TRACKMOVE %u", (unsigned)i);
    }
    {   /* v2.2.7: the song's kick, drawn once at its start and kept to its end; never the last song's. ACID and TECHNO lean to the driven kicks (75 %),
           HOUSE and TRANCE to the clean ones (75 %), GOA half and half with HEAVY the rarest (its 303 and pad are the busiest; HEAVY works the ceiling clip most) */
        static const uint8_t KW[TBR_NG][4] = {   /* CLEAN +1, CLEAN +2, LIGHT DRIVE, HEAVY DRIVE */
            {1, 1, 3, 3}, {3, 3, 1, 1}, {1, 1, 3, 3}, {3, 3, 1, 1}, {2, 2, 3, 1}};   /* ACID HOUSE TECHNO TRANCE GOA */
        static const char *const KN[4] = {"CLEAN +1", "CLEAN +2", "LIGHT DRIVE", "HEAVY DRIVE"};
        uint32_t i, tot = 0, x, wv[4], r = (uint32_t)(tb_seed * 2246822519u) ^ ((uint32_t)tbr.track * 3266489917u) ^ 0x6B1Cu;
        if (!r) r = 1u;
        r ^= r << 13; r ^= r >> 17; r ^= r << 5;
        for (i = 0; i < 4u; i++) { wv[i] = i + 1u == tbr.lkfl ? 0u : KW[g % TBR_NG][i]; tot += wv[i]; }
        x = r % tot;
        for (i = 0; i < 4u; i++) { if (x < wv[i]) break; x -= wv[i]; }
#ifdef DINGHY_HOST
        if (getenv("TBR_KFLAV")) i = (uint32_t)atoi(getenv("TBR_KFLAV")) & 3u;   /* (host renders: one kick for the whole show) */
#endif
        tbr_kfl = (uint8_t)i; tbr.lkfl = (uint8_t)(i + 1u);
        TBR_EV("KICK %u %s", (unsigned)i, KN[i]);
        (void)KN;
    }
    tbr_padfeel();                               /* v2.2.6: auto feel and the track-start banner (does not force a pad-free track back on) */
#if TBR_101
    t1r_song();                                  /* v2.2.11: the song's 101 part (its own random numbers) */
#endif
}
__attribute__((noinline, minsize)) static void tbr_model(int df)
{
    if ((kn[TBK_MODEL] != 0) == df) return;
    tbr_set(PG_DF3, 1, df);
    TBR_EV("MODEL %s", df ? "DEVILFISH" : "ORIGINAL");
    if (tbr.tmsg) tbr.tmsg = 0;                  /* v2.2.6: the feel banner stays; the MODEL event is still logged */
    else ui_message(df ? "RADIO: DEVILFISH" : "RADIO: ORIGINAL");
}
__attribute__((noinline, minsize)) static void tbr_ghost(int on)
{
    if (tbp_set.on != on) { tbp_toggle(); TBR_EV("GHOST %s", on ? "ON" : "OFF"); }
}
/* ---- v2.2.3 HOUSE (Hans: "research basic dance music house music song structure and implement how the drums play and fills are done", "and synth switch
   ups"; /workspace/hv303-house-structure/RESEARCH.md). On top of the arcs: the drum layers per section and per 8-bar phrase; a fill at the phrase ends, planned a
   bar ahead (tier by the phrase: 4 / 8 / 16 bars / the section's end; never the same fill twice in a row; INTENSITY scales how often); the 303's switch-ups: a late
   entry in 16+ bar intros and an early exit in outros (a drums-only seam to mix in and out), the pad alone at the start of some breakdowns, the build's "repeat and
   shorten" (a half-bar then a quarter-bar loop), one switch-up per 8-bar phrase of a drop (an octave lift for 2 bars, a beat out, sparse accents), a new riff on
   some second drops. Its own random numbers (RADIO's own draws, the tracks and the arcs stay as in v2.2.2). The 303 rests through LIVE's mute ramp (tbl_mute bit 3:
   one audio block, no click): VOLUME, the compressor and its ride are not touched, it comes back at its level. -DTBR_HOUSE=0: v2.2.2's show. */
#ifndef TBR_HOUSE
#define TBR_HOUSE 1
#endif
#if TBR_HOUSE
enum { TBH_NONE, TBH_OCT, TBH_OUT, TBH_SPARSE };
static struct { uint32_t rng; uint8_t lf, sw, lsw, brk; } tbh V22_BSS;
static uint32_t tbh_n(uint32_t n) { uint32_t x = tbh.rng; x ^= x << 13; x ^= x >> 17; x ^= x << 5; tbh.rng = x ? x : 0x4853u; return n ? tbh.rng % n : 0u; }
#ifdef DINGHY_HOST
static const char *const TBH_FN[TBD_NRF] = {"PICKUP", "OPEN HAT", "KICK OUT BEAT", "CLAPS", "SNARE BUILD", "TOMS BEAT", "3+3+2", "SNARE+CLAP",
    "HALF ROLL", "SNARE+TOMS", "KICK OUT HALF", "CLAP ROLL", "KICK OUT BAR", "TOMS BAR", "STAB AND STOP", "ROLL INTO GAP"};
#endif
__attribute__((noinline, minsize)) static void tbh_plan(uint32_t pos)   /* st 8: the next bar's fill (written to the slot the playing bar does not use) */
{
    static const uint8_t P[4] = {30, 70, 90, 100};
    uint32_t p = pos + 1u, L = p + 1u, nb = tbr.bar + 1u, s = tbr.sec, t, f;
    if (p >= tbr.slen || (s == TBR_BREAK && tbd.brk)) return;   /* (the next bar starts a section; the drums are out) */
    if (p + 1u != tbr.slen || s != TBR_DROP) return;   /* v2.2.7: a fill only on the last bar of a drop */
    t = p + 1u == tbr.slen ? 3u : !(L & 15u) ? 2u : !(L & 7u) ? 1u : !(L & 3u) ? 0u : 9u;
    if (s == TBR_BUILD) { if (tbr.slen - p <= 6u) return; if (t > 1u && t < 9u) t = 1u; }   /* (the drum lane's break and build own a build's last 6 bars) */
    else if (s != TBR_DROP) t = t == 3u ? 2u : t > 1u && t < 9u ? 1u : t;          /* intro, break, outro: small fills, half a bar at the end */
    if (t > 3u || tbh_n(100) >= P[t] * tbr_s() / 64u) return;
    do f = t * 4u + tbh_n(4); while (f == tbh.lf || (s == TBR_OUTRO && p + 1u == tbr.slen && (f == 2u || f == 10u || f == 12u)));   /* v2.2.6: no KICK OUT on the last outro bar */
    tbh.lf = (uint8_t)f;
    tbd_rf_id[nb & 1u] = (uint8_t)(f + 1u); RING_PUBLISH(); tbd_rf_bar[nb & 1u] = (uint16_t)nb;
    TBR_EV("FILL bar %u tier %u %s", (unsigned)nb, (unsigned)t, TBH_FN[f]);
}
__attribute__((noinline, minsize)) static void tbh_layers(uint32_t pos)   /* every 16th: the drum lanes playing */
{
    static const uint8_t ORD[4] = {0x09, 0x16, 0x60, 0x80};          /* kick + c-hat, snare + clap + o-hat, ride + tom, perc (bit = lane) */
    uint32_t m = 0xFFu, q, k, l, g = tbr.slen >= 16u ? tbr.slen / 4u : 4u;   /* intro / outro: a group every quarter of the section (32 bars: every 8) */
    if (tbr.sec == TBR_INTRO || tbr.sec == TBR_OUTRO) {
        q = (tbr.sec == TBR_OUTRO ? tbr.slen - pos - 1u : pos) / g;
        for (m = 0, k = 0; k <= q && k < 4u; k++) m |= ORD[k];
        if ((tbr.sec == TBR_INTRO && pos < 16u) || (tbr.sec == TBR_OUTRO && tbr.slen - pos <= 16u))
            m |= 0x1Fu;                          /* v2.2.6 seam: kick, snare, clap and hats through the last 16 / first 16 */
    } else if (tbr.sec == TBR_BUILD) { if (!tbd.brk && pos * 2u < tbr.slen) m = 0x8Fu; }   /* the open hat, ride and toms come in for the build's 2nd half */
    else if (tbr.sec == TBR_DROP) { if (pos < 8u && tbr.ai <= 3u) m = 0x5Fu; }           /* the first drop holds the ride and perc back for 8 bars */
    else return;                                                                         /* (BREAK: as tbr_section set it) */
    for (l = 0; l < TBD_NL; l++) tbd_set.lst[l] = (uint8_t)!((m >> l) & 1u);
    if (tbr.genre == TBR_GOA) {                   /* v2.2.6 layer dropouts: kick+tom and optional hats; never the 303 */
        if (pos >= tbr.dlow0 && pos < tbr.dlow1) { tbd_set.lst[TBD_KICK] = 1; tbd_set.lst[TBD_TOM] = 1; }
        if (pos >= tbr.dhat0 && pos < tbr.dhat1) { tbd_set.lst[TBD_CH] = 1; tbd_set.lst[TBD_OH] = 1; }
    }
}
__attribute__((noinline, minsize)) static void tbh_303(uint32_t pos, uint32_t st)   /* every 16th: the 303's rests and switch-ups */
{
    uint32_t s = tbr.sec, n = tbr.slen, left = n - pos, out = 0, w;
    if (tbr.genre != TBR_GOA) {                       /* v2.2.6: GOA never rests the 303 (layer dropouts take the kick / hats only) */
        if (s == TBR_INTRO && pos < 8u) out = 1;                                          /* first phrase only: the 303 returns on the intro's first phrase line */
        if (s == TBR_BREAK && tbh.brk && pos * 2u < n) out = 1;                           /* some breakdowns: the pad alone first */
        if (s == TBR_DROP && tbh.sw == TBH_OUT && (pos & 7u) == 7u && st >= 12u) out = 1;   /* the last beat of the phrase out */
        if ((s == TBR_BUILD || (s == TBR_DROP && n >= 8u)) && left == 1u) {   /* v2.2.7 DROPOUT (the last bar), CUT (the last beat), ECHO (the last half bar) */
            if (tbr.tmv == 2u || (tbr.tmv == 4u && st >= 12u) || (tbr.tmv == 6u && st >= 8u)) out = 1;
            if (tbr.tmv == 6u && st == 8u) { param_set(tbr_pp(TBR_L_DLYMIX), 85); param_set(tbr_pp(TBR_L_DLYFB), 82); }
        }
    }
    if (out != ((tbl_mute >> 3) & 1u)) { tbl_mute = (uint8_t)(tbl_mute ^ 8u); TBR_EV("303 %s", out ? "REST" : "BACK"); }
    if (st) return;
    if (s == TBR_BUILD && left <= 2u && tbr.tmv == 8u) { tbr_set(PG_SEQ, 1, left == 2u ? 8 : 4); TBR_EV("SHORTEN %u", left == 2u ? 8u : 4u); }   /* repeat and shorten into the drop (v2.2.7 the STUTTER track only) */
    if ((s == TBR_BUILD || (s == TBR_DROP && n >= 8u)) && left == 2u) {   /* v2.2.7 once per transition */
        static const char *const TMN[9] = {"NONE", "FILTER", "DROPOUT", "NEW", "CUT", "OCT", "ECHO", "RES", "STUTTER"};
        TBR_EV("TMOVE %u %s into %s", (unsigned)tbr.tmv, TMN[tbr.tmv], s == TBR_BUILD ? "DROP" : "BREAK"); (void)TMN;
        if (tbr.tmv == 5u && !tb_bank.transpose) tb_bank.transpose = 12;
        if (tbr.tmv == 3u) tbr_new_line(0);
    }
    if (s != TBR_DROP) return;
    if ((pos & 7u) == 6u && tbh.sw == TBH_OCT && !tb_bank.transpose) { tb_bank.transpose = 12; TBR_EV("OCTAVE UP"); }
    if (pos & 7u) return;
    if (tb_bank.transpose == 12) tb_bank.transpose = 0;
#if TBR_TWEAK
    if (tbh.sw == TBH_SPARSE) tbt_line(TBT_FULL);
#endif
    do w = tbh_n(4u); while (w && w == tbh.lsw);                                     /* each 8-bar phrase: one switch-up, not the same twice in a row */
    if (!pos && w == TBH_SPARSE) w = TBH_NONE;                                        /* (the drop lands full) */
    tbh.sw = (uint8_t)w; if (w) tbh.lsw = (uint8_t)w;
#if TBR_TWEAK
    if (w == TBH_SPARSE) tbt_line(TBT_SPARSE);
#endif
    TBR_EV("SWITCH %s", w == TBH_OCT ? "OCTAVE" : w == TBH_OUT ? "BEAT OUT" : w == TBH_SPARSE ? "SPARSE" : "NONE");
}
static void tbh_section(uint32_t s)                     /* at the section's first downbeat */
{
    tbh.sw = TBH_NONE; tbh.brk = 0;
    if (tb_bank.transpose == 12) tb_bank.transpose = 0;
    if (s == TBR_BREAK) {
        tbh.brk = (uint8_t)(tbr.slen >= 8u && tbh_n(100) < 40u);
        if (tbd_set.lst[TBD_KICK] && tbh_n(2)) { tbd_set.lst[TBD_SNARE] = tbd_set.lst[TBD_CLAP] = 1; TBR_EV("BREAK HATS ONLY"); }   /* kick out, hats only */
    }
    if (s == TBR_DROP && tbr.ai > 3u && tbh_n(100) < 35u) {   /* the second drop: a new riff (the track's key, scale and ACID GEN) */
        uint32_t r = tbr.rng, sd = tb_seed;
        tbr_new_line(1); tbr.rng = r; tb_seed = sd;      /* (RADIO's own draws and the next track's seed stay as they were) */
#if TBR_TWEAK
        tbt_save();
#endif
        TBR_EV("NEW RIFF");
    }
}
#endif
/* v2.2.6 Plastikman-style GOA layer dropouts: kick/tom and sometimes hats, never the 303, and never on the join seam (first/last 16 bars of intro/outro). */
__attribute__((noinline, minsize)) static void tbr_dropouts(uint32_t s, uint32_t n)
{
    uint32_t k, len, a;
    tbr.dlow0 = tbr.dlow1 = tbr.dhat0 = tbr.dhat1 = 0;
    if (tbr.genre != TBR_GOA || !n) return;
    if (s == TBR_BREAK) {
        k = 8u + tbr_dn(9u); if (k > n) k = n;
        tbr.dlow0 = 0; tbr.dlow1 = (uint8_t)k;
        if (n >= 8u) tbr_dn(2);                  /* (the draw is kept; hats also stay through a short break) */
    } else if (s == TBR_DROP && n >= 16u && tbr_dn(10u) < 3u) {   /* ~30 %: an 8-16 bar low-end hole in a long drop */
        len = 8u + tbr_dn(9u); if (len + 8u > n) len = n - 8u;
        a = 8u + (n - 8u - len ? tbr_dn(n - 8u - len) : 0u);
        tbr.dlow0 = (uint8_t)a; tbr.dlow1 = (uint8_t)(a + len);
        if (tbr_dn(20u) == 0u && len >= 8u) { tbr.dhat0 = (uint8_t)a; tbr.dhat1 = (uint8_t)(a + 8u); }   /* rare 8-bar hat hole, never the whole drop */
    } else if (s == TBR_INTRO || s == TBR_OUTRO) {
        /* stay off the seam: no windows in the first/last 16 */
    }
    if (tbr.dlow1 || tbr.dhat1)
        TBR_EV("LAYER low %u..%u hats %u..%u sec %s bars %u", (unsigned)tbr.dlow0, (unsigned)tbr.dlow1, (unsigned)tbr.dhat0, (unsigned)tbr.dhat1, TBR_SEC_NAME[s], (unsigned)n);
}
__attribute__((noinline, minsize)) static void tbr_section(void)          /* a section starts on this bar line */
{
    uint8_t c = TBR_ARC[tbr.arc][tbr.ai];
    uint32_t l, s;
    if (c == 0xFF) { tbr_track(); c = TBR_ARC[tbr.arc][0]; }
    s = c >> 2;
    tbr.sec = (uint8_t)s; tbr.sbar = tbr.bar; tbr.slen = (uint16_t)(4u << (c & 3u)); tbr.ai++;
    if ((s == TBR_INTRO || s == TBR_OUTRO) && tbr.slen < 16u) tbr.slen = 16;   /* v2.2.6: intros and outros are at least 16 bars */
    if (tbr.live && (s == TBR_BUILD || s == TBR_BREAK)) tbr.prid = (uint8_t)(8u + 8u * tbr_fn(2));   /* 8 or 16 bar TONE/MOTION ride into the drop, own stream */
    tbr_roll(SRC_SEC);
#if TBR_HOUSE
    if (tb_evo_ready) tb_evo_shadow.len = 16;            /* (the build's shortened loop ends on the downbeat) */
    if (ui_pat()->len != 16u) tbr_set(PG_SEQ, 1, 16);
#endif
    for (l = 0; l < TBD_NL; l++) tbd_set.lst[l] = 0;
    tbd.brk_req = 3;                                     /* (any BREAK left over ends here) */
    tbg_frz = 0; tbp_publish();
    if (tbr.mute303) tbr_set(PG_PANEL_B, 3, tbr_guard());   /* v2.2.1: the 303 is back at its level on the downbeat (it climbed 2 a 16th from 7: ~4 s of a quiet 303 at every drop) */
    tbr.mute303 = 0;
    for (l = 0; l < 3u; l++) tbr_set(PG_EQ1, l, 9 + (int)(tbr.rv[32u + l] * 6u / 255u));   /* the bass back (a build cut it) */
    if (s == TBR_INTRO) { tbr_ghost((int)tbr_n(2)); tbr_model(tbr.df == 2u); }   /* v2.2.7 v2.2.2's intro coin toss */   /* v2.2.4: GHOST stays on; the pad plan (tbr_padplan) fades it out and in (the draw is kept) */
    if (s == TBR_BUILD) { tbr_ghost(1); }
    if (s == TBR_DROP) {
        tbr_model(tbr.df != 0u);
        tbr_n(2); tbr_ghost(1);                          /* v2.2.1: the pad is in on every drop (was a coin toss; the draw is kept so the show is the same otherwise) */
        tbd_set.drift = 1; tbd_set.change = 2; tbd_set.every = 2; tbd_set.mutate = 1; tbd_set.fill = TBD_FILL_AUTO;
        if (tbr.ai > 3u) tbr_new_line(0);                /* the second drop: the line moves on */
        param_set(&PG_PARAM[PG_REVERB][2], 0);
    } else tbd_set.drift = 0;
    if (s == TBR_BREAK) {
        tbr_model(tbr.df == 2u);
        tbr_ghost(1);
        if (tbr_p(60u)) tbd.brk_req = 1; else tbd_set.lst[TBD_KICK] = 1;   /* the drums out, or the kick only out */
        tbr_set(PG_REVERB, 2, 100);                      /* a reverb throw into the breakdown */
        TBR_EV("THROW REVERB");
    }
    if (s == TBR_OUTRO) { tbr_model(tbr.df == 2u); }
    TBR_EV("SECTION %s bars %u", TBR_SEC_NAME[s], tbr.slen);
    tbr_dropouts(s, tbr.slen);
#if TBR_HOUSE
    tbh_section(s);
#endif
#if TBR_TWEAK
    tbt_section(s);
#endif
}
static void tbr_stop(void)                       /* hand back: the music plays on as it is (in LIVE); RADIO-only moves ease back over 2 bars */
{
    uint32_t l;
    tbr.on = 0; tbr.fill = 0; tbr.hand = 32; tbrv.on = 0; tbr.rest = 1;
    tbr_mix = 0;                                         /* v2.2.8: RADIO MIX closes (the levels are stored after the hand-back) */
    tbr.pst = 0; tbr.pj = 0; tbp_dip = 0;                  /* v2.2.3: a pad crossfade in progress ends (the pad comes back) */
    tbp_calm = 0; tbp_live = 0; tbp_sty = 0; tbp_ps = 0;              /* v2.2.4: the pad as LIVE / GHOST have it; a pad faded out by the plan is GHOST OFF */
    if (tbp_gate) { tbp_gate = 0; if (tbp_set.on) tbp_toggle(); }
    tbd_bv_en = 0;                                       /* (a manual BUILD is the classic one again) */
    tb_comp_force = 0;                                   /* v2.2: the 303 comp goes back to the user's COMP setting (tbfx_set.comp was never touched) */
#if TBR_101
    t1r_stop();                                          /* v2.2.11: the user's 101 back */
#endif
    tbc_extra = 0;                                       /* v2.2.5: GOA headroom ends with the show */
    tbd.brk_req = 3;                                     /* (a BREAK / BUILD in the drums ends: the pattern plays) */
    for (l = 0; l < TBD_NL; l++) tbd_set.lst[l] = 0;     /* the drum lanes in again */
    tbg_frz = 0; tbp_publish();                          /* GHOST thaws */
    tbr.mute303 = 0;                                     /* the 303 back (VOLUME rides to the guard's value) */
    tbl_mute &= (uint8_t)~8u; tbd_rf_id[0] = tbd_rf_id[1] = 0;   /* v2.2.3: a HOUSE rest and a planned fill end */
    for (l = 0; l < 3u; l++) tbr_set(PG_EQ1, l, 9 + (int)(tbr.rv[32u + l] * 6u / 255u));
    tbr.sec = TBR_DROP;                                  /* (the ceiling is then the normal one: RESO eases to <= 63 / 58) */
    for (l = 0; l < TBR_NL; l++) { tbr.own[l] = 0; tbr.lw[l] = (uint8_t)param_get(tbr_pp(l)->id); }
    if (tbr.os != SEC_LIVE && ui_sec == SEC_LIVE) { ui_sec = tbr.os; ui_page = tbr.op; ui_dirty |= 7; ui_message("RADIO OFF"); }   /* v2.2.1: back to where it started (if still on RADIO's screen) */
    else ui_message("RADIO OFF: LIVE");
    TBR_EV("HAND BACK sec %u page %u comp %u force %u", (unsigned)ui_sec, (unsigned)ui_page, (unsigned)tbfx_set.comp, (unsigned)tb_comp_force);
}
__attribute__((noinline, minsize)) static void tbr_start(uint32_t seed)
{
    if (tbr.rest) tbr_swap();                    /* (the last show's slots not back yet: back first) */
    memset(&tbr, 0, sizeof tbr);
#ifdef DINGHY_HOST
    tbr_sum0 = tbr_bank_sum();
#endif
    memcpy(tbr_keep, &tb_bank.pat[TBR_SA], sizeof tbr_keep); memcpy(tbr_kseed, &tbp_pseed[TBR_SA], sizeof tbr_kseed);
    /* v2.2.1: OCT- then OCT+ starts RADIO from any section and page: where it was is kept (the stop returns there), a REC in progress ends, an armed SAVE is dropped */
    tbr.os = ui_sec; tbr.op = ui_page; ui_rec = 0; ui_drec = 0; ui_save_armed_until = fm1_ms;
    if (ui_sec != SEC_LIVE) { tbl.sec0 = ui_sec; tbl.pg0 = ui_page; ui_sec = SEC_LIVE; }   /* (GLO's LIVE leaves to the same place) */
    tbl_end(); ui_page = PG_LIVE_A; tbrv.on = 1; ui_unsaved = 1; ui_dirty |= 7;
    tbr_mix = 0;                                         /* v2.2.8: RADIO opens on the robot (FX: RADIO MIX) */
#ifdef DINGHY_HOST
    if (!tbr_log && getenv("RADIO_LOG")) tbr_log = fopen(getenv("RADIO_LOG"), "w");
#endif
    tbr.rng = (seed ^ 0x9E3779B9u) * 2654435761u | 1u;   /* (scrambled, then warmed up: close seeds give unrelated shows) */
    tbr_rand(); tbr_rand(); tbr_rand();
    tbr.xrng = tbr.rng ^ 0xA5A5F00Du; tbr.grng = tbr.rng ^ 0x60A60A60u;
    tbr.drng = tbr.rng ^ 0xD70D70D7u; tbr.frng = tbr.rng ^ 0xFE11F00Du; tbr.ride = 16;   /* v2.2.6: GOA extras and auto-feel streams (glock / windows are 0 from the memset) */
#if TBR_HOUSE
    memset(&tbh, 0, sizeof tbh); tbh.rng = tbr.rng ^ 0x48305553u; tbh.lf = 0xFFu;
#endif
    tbl_mute &= (uint8_t)~8u; tbd_rf_id[0] = tbd_rf_id[1] = 0;
    tbr.on = 1; tbr.last_cnt = 0xFFFFFFFFu;
    tbr.arc = TBR_NARC_SHORT - 1u; tbr.ai = 0;   /* (the last short arc's end: the first bar starts track 1; do not sit on a GOA arc) */
    while (TBR_ARC[tbr.arc][tbr.ai] != 0xFF) tbr.ai++;
    tbfx_set.eq_on = 1; tbfx_dirty = 1;
    tbd_bv_en = 1; tbd_bv_last = 0xFFu; tbd_bv_cool = 0;     /* v2.2.2: varied BUILDs, the same sequence from the same seed */
    tb_comp_force = 1;                                   /* v2.2: the 303 comp and its level ride are ON for the whole show, whatever COMP says */
#if TBR_101
    t1r_start();                                         /* v2.2.11: RADIO's 101 part */
#endif
    tbc_extra = TBC_RADIO_HEAD;                  /* v2.2.6: from RADIO ON (not only from the first track) */
    tbr.inten = 64;                                      /* (v2.2.3: KEY and SCALE start AUTO, the pad un-rerolled: tbr is cleared above) */
    tbr.krng = tbr.rng ^ 0xB10CF00Du;
    tbr.prng = tbr.rng ^ 0x7AD0F00Du; tbp_calm = 0; tbp_gate = 0; tbp_ps = 0; tbr_kfl = 0;   /* (the first song draws its kick; until then CLEAN +1) */   /* v2.2.7 the v2.2.2 pad voice (no calm voicing / high-pass / slow envelope) */
    if (kn[TBK_RESO] > 63u) tbr_set(PG_PANEL_A, 1, 63);          /* (RADIO starts under its own ceiling) */
    tbr_set(PG_DF3, 0, 2);                                       /* ACC SW: 2 all show (the lane keeps it) */
    if (!tbs.running) transport(1);
    TBR_EV("RADIO ON seed %08x from sec %u page %u comp %u force %u", (unsigned)seed, (unsigned)tbr.os, (unsigned)tbr.op, (unsigned)tbfx_set.comp, (unsigned)tb_comp_force);
    ui_message("RADIO ON");
}
#ifndef DINGHY_HOST
static void tbr_meter(void)                       /* main loop: a look at the half the I2S is playing (as smk_audio_snap_playing_q15) */
{
    const int32_t *s;
    int32_t th = (int32_t)(((int64_t)(32000 << 8) * master_q12) >> 12);   /* (abuf is after MASTER: Q15 << 8 x MASTER) */
    uint32_t i, h = fm1_audio_free_half();
    static uint32_t last_h V22_BSS;
    if (h == last_h || master_q12 < 256) return;        /* once per new 256-frame half (5.8 ms), not every pass */
    last_h = h;
    s = &abuf[(h ^ 1u) * HALF_WORDS];
    for (i = 0; i < 2u * HALF_FRAMES; i += 8u) { int32_t a = s[i] < 0 ? -s[i] : s[i]; tbr.hot += a >= th; tbr.seen++; }
}
#else
static void tbr_meter(void) { tbr.hot += tbr_hot_h; tbr.seen += tbr_seen_h; tbr_hot_h = tbr_seen_h = 0; }   /* (host: app_audio counts every output sample) */
#endif
__attribute__((noinline, minsize)) static void tbr_service(void)
{
    uint32_t c, st, pos;
    if (tbr.rest && !tbr.on && (!tbs.running || (tbs.cur_pat < TBR_SA && (tb_bank.next >= TB_NPAT || tb_bank.next < TBR_SA)))) {   /* the user's 15 / 16 back */
        tbr_swap(); tbr.rest = 0;
#ifdef DINGHY_HOST
        printf("radio: user patterns %s (bank %08x, at the start %08x)\n", tbr_bank_sum() == tbr_sum0 ? "INTACT" : "CHANGED", (unsigned)tbr_bank_sum(), (unsigned)tbr_sum0);
#endif
    }
    if (tbr.xs) { if (!tbs.running || !tbr.on) tbr.xs = 2; tbr_xglide(); }   /* v2.2 excursion glide (also out after a stop) */
    if (tbr_mixdirty && !tbr.on && (!tbr.hand || !tbs.running)) {   /* v2.2.8: RADIO MIX is stored once the 2-bar hand-back is over (never while RADIO plays) */
        int r = tb_save_mix();
        tbr_mixdirty = 0;
        ui_message(r == 0 ? "RADIO MIX STORED" : r > 0 ? "SAVE TO KEEP THE MIX" : "MIX STORE FAILED");
    }
    tbr_padsm();
    tbrv.seq++; __asm__ volatile("" ::: "memory");           /* (the visualizer snapshot: odd while written) */
    tbrv.inten = tbr.inten; tbrv.skip = tbr.skip; tbrv.sec = tbr.sec; tbrv.energy = tbr.energy; tbrv.genre = tbr.genre; tbrv.df = tbr.df;
    tbrv.bar = tbr.bar; tbrv.sbar = tbr.sbar; tbrv.slen = tbr.slen; tbrv.cnt = (uint16_t)tbd.cnt;
    __asm__ volatile("" ::: "memory"); tbrv.seq++;
    if (tbr.on) tbr_meter();
    tbr.fill = 0;
    if (!(tbr.on | tbr.hand) || !tbs.running) return;
    if (!tbr.on) {                                       /* the 2 bars after a hand-back: RESONANCE, the delay and reverb throws and VOLUME ease to safe values; the rest is the user's */
        c = tbd.cnt;
        if (c == tbr.last_cnt || !c) return;
        tbr.last_cnt = c; st = (c - 1u) & 15u; tbr.hand--;
        if (!st) { tb_bank.transpose = 0; if (ui_pat()->len != 16u) tbr_set(PG_SEQ, 1, 16); }   /* a RADIO transpose / half-bar loop ends on the bar line */
        tbr_lanes(st, !st);
#ifdef DINGHY_HOST
        goto hlog;
#else
        return;
#endif
    }
    c = tbd.cnt;                                         /* the next 16th to play; the one sounding is c - 1 */
    if (c == tbr.last_cnt || !c) goto keep;
    if (c < tbr.last_cnt && tbr.last_cnt != 0xFFFFFFFFu) tbr.bar = tbr.sbar = (uint16_t)((c - 1u) >> 4);   /* Start / SPP moved the song: the section goes on from here */
    tbr.last_cnt = c;
    c--;
    st = c & 15u;
    if (st == 0u) {                                      /* a bar line (it has just sounded) */
        uint32_t l;
        tbr.bar = (uint16_t)(c >> 4);
        for (l = 0; l < TBR_NL; l++) if (tbr.own[l]) tbr.own[l]--;
        if (tbr.skip == 4u && (tbr.bar & 3u) == 3u) { tbr.planned = 0; tbr_mix_begin(); }   /* a second SKIP: finish this 4-bar block, start a new mix */
        else if (tbr.skip == 1u && (tbr.bar & 3u) == 3u) tbr.skip = 2;
        else if (tbr.gchg == 1u && (tbr.bar & 3u) == 3u) tbr.gchg = 2;   /* last bar of the phrase; the mix starts on the next bar line */
        else if (tbr.skip == 2u || (tbr.gchg == 2u && tbr.skip < 2u)) tbr_mix_begin();
        else if (tbr.skip == 3u && tbr.mix) {
            tbr.mix--;
            if (!tbr.mix) {                      /* the land: the next track starts on this bar line */
                tbr.skip = 0; tbr.slen = 0; tbr.gchg = 0;
                while (TBR_ARC[tbr.arc][tbr.ai] != 0xFF) tbr.ai++;
            }
        }
        if (tbr.seen) {                                  /* closed loop: more than 0.05 % of the last bar at the limiter -> the 303 down */
            if (tbr.hot * 2000u > tbr.seen) { if (tbr.trim < 48u) tbr.trim = (uint8_t)(tbr.trim + 6u); }
            else if (!tbr.hot && tbr.trim) tbr.trim = (uint8_t)(tbr.trim > 2u ? tbr.trim - 2u : 0u);
            tbr.hot = tbr.seen = 0;
        }
        if (tbr.bar - tbr.sbar >= tbr.slen || tbr.slen == 0u) tbr_section();
        if (!tbc_follow() && tb_bpm != tbr.bpm_to) { int d = (int)tbr.bpm_to - (int)tb_bpm, a = d < 0 ? -d : d; tb_bpm = (uint16_t)(tb_bpm + (d > 0 ? 1 : -1) * (tbr.fast && a > 8 ? 2 : 1)); }   /* 1 BPM a bar, 2 while 9+ away (a jump to / from GOA); EXT clock: never */
    }
    if (!tbr.slen) goto keep;                            /* v2.2: started mid-bar: the show begins on the next bar line (no section yet: /0) */
    pos = tbr.bar - tbr.sbar;                            /* the bar in the section */
    if (st == 0u) {                                      /* v2.2.4: the 303 busy (9+ notes or 4+ accents in the bar, or a TWEAK accent run): the pad's density ducks */
        const tb_pat_t *p = &tb_bank.pat[tbs.cur_pat & 15u]; uint32_t j, nn = 0, na = 0;
        for (j = 0; j < tb_len(p); j++) if (p->time[j] == TB_NOTE) { nn++; na += (p->pitch[(uint32_t)tb_pitch_index(p, j) & 15u] & TBP_ACC) != 0; }
        tbr.pbusy = nn >= 9u || na >= 4u
#if TBR_TWEAK
            || tbt.amode == TBT_RUN
#endif
            ;
        /* v2.2.7 no v2.2.4 pad plan (v2.2.2 had none) */
    }
    {   /* energy: the section's ramp, a lift in the 2nd half of every 8-bar phrase */
        uint32_t s = tbr.sec, p = pos * 16u + st, n = tbr.slen * 16u;
        int e = TBR_E0[s] + ((int)TBR_E1[s] - (int)TBR_E0[s]) * (int)p / (int)n;
        if (s != TBR_BUILD && (tbr.bar & 7u) >= 4u) e += 6;
        if ((s == TBR_INTRO || s == TBR_OUTRO) && e < 52) e = 52;   /* v2.2.6: the join does not bottom out (drops and breaks stay as they were) */
        tbr.energy = (uint8_t)(e < 0 ? 0 : e > 127 ? 127 : e);
    }
#if TBR_TWEAK
    if (st == 0u) tbt_bar(pos);
#endif
    tbr_lanes(st, st == 0u);
#if TBR_TWEAK
    tbt_step();
#endif
    tbr_exc(st);
#ifdef DINGHY_HOST
    if (tbd_bv_new) { static const char *const N[TBD_NBV] = {"CLASSIC", "ACCEL", "HALF", "GHOST", "FLAM", "TOMS", "CLAP", "GAP"}; TBR_EV("BUILD VARIANT %u %s", (unsigned)tbd_bv, N[tbd_bv]); tbd_bv_new = 0; }
#endif
#if TBR_HOUSE
    tbh_layers(pos);
    tbh_303(pos, st);
    if (st == 8u) tbh_plan(pos);
    tbr_mix_apply(st);
#else
    if (tbr.sec == TBR_INTRO || tbr.sec == TBR_OUTRO) {  /* lanes come in (intro) / go (outro), one group every 4 bars */
        static const uint8_t ORD[4] = {0x09, 0x16, 0x60, 0x80};   /* kick + c-hat, snare + o-hat... (bit = lane) */
        uint32_t q = pos / 4u, l, m = 0, k;
        if (tbr.sec == TBR_OUTRO) q = (tbr.slen - pos - 1u) / 4u;
        for (k = 0; k <= q && k < 4u; k++) m |= ORD[k];
        for (l = 0; l < TBD_NL; l++) tbd_set.lst[l] = (uint8_t)!((m >> l) & 1u);
    }
#endif
    if (tbr.sec == TBR_BUILD) {
        uint32_t left = tbr.slen - pos;                  /* bars to the drop, this one included */
        if (left == 6u && st == 12u && tbr.slen >= 8u) tbd.brk_req = 1;   /* one bar BREAK, then the drum lane's 4-bar BUILD and its drop */
        if (left == 5u && st == 12u && tbd.brk == 1u) tbd.brk_req = 2;
#if TBR_TWEAK
        if (left == 4u && st == 0u && tbr.slen >= 8u) tbt_line(TBT_RUN);   /* the accent run, 4 bars before the drop */
#endif
        if (left == 2u && st == 0u) tbr.own[32] = tbr.own[33] = tbr.own[34] = 3;
        if (left <= 2u) { uint32_t b; for (b = 0; b < 3u; b++) if (st & 1u) tbr_set(PG_EQ1, b, (int)param_get(TBX_EQ0 + b) - 1); }   /* the bass goes */
        if (left == 1u && st == 0u) { tbg_frz = 1; tbp_publish(); TBR_EV("FREEZE"); }
        if (left == 1u && st >= 8u && tbr.tmv == 8u) { tbr.mute303 = 1; tbr_set(PG_PANEL_B, 3, kn[TBK_VOLUME] > 14u ? kn[TBK_VOLUME] - 14 : 0); }   /* the 303 out for the last half bar */
        if (left == 1u && st == 8u && tbr.tmv == 8u) TBR_EV("303 OUT");
    }
    if (tbr.sec == TBR_DROP) {
        if ((pos & 7u) == 3u && st == 0u && tbr_p(40u) ) { tb_bank.transpose = (int8_t)(tbr_n(2) ? 5 : (tbr_n(2) ? 7 : -2)); TBR_EV("TRANSPOSE %d", tb_bank.transpose); }
        if ((pos & 7u) == 4u && st == 0u && tb_bank.transpose) { tb_bank.transpose = 0; TBR_EV("TRANSPOSE 0"); }
        if ((pos & 7u) == 5u && st == 0u && tbr_p(40u)) {   /* chain: A A A B, B = A with a few notes moved */
            uint32_t a = tbs.cur_pat, b = a ^ 1u;   /* (v2.2: scratch 15 <-> 16 only) */
            if (a < TBR_SA) goto nochain;
            tb_bank.pat[b] = tb_bank.pat[a]; tb_evolve(&tb_bank.pat[b], &tb_gen, 3); tbp_pseed[b] = tbp_pseed[a];
            tbr.pa = (uint8_t)(a + 1u); pattern_select((int)b); TBR_EV("CHAIN B P%u", (unsigned)b + 1u);
        }
    nochain:
        if ((pos & 7u) == 6u && st == 0u && tbr.pa) { pattern_select(tbr.pa - 1); tbr.pa = 0; }
        if ((pos & 7u) == 7u && st == 0u && tbr_p(55u)) { tbr_new_line(0); TBR_EV("EVOLVE"); }
        if (pos == 8u && st == 0u && tbr.slen >= 16u && tbr.tmv == 8u && tbr_p(50u)) { tbr_set(PG_SEQ, 1, 8); TBR_EV("LENGTH 8"); }   /* a half-bar loop for a bar (stays on the bar grid) */
        if (pos == 9u && st == 0u) tbr_set(PG_SEQ, 1, 16);
    }
    if (tbr.sec == TBR_BREAK && pos == 0u && st == 0u && tbr.slen >= 8u && tbr.tmv == 8u && tbr_p(40u)) { tbr_set(PG_SEQ, 1, 12); TBR_EV("LENGTH 12"); }   /* 12 against 16 for 3 bars: back on the bar line */
    if (tbr.sec == TBR_BREAK && pos == 3u && st == 0u) tbr_set(PG_SEQ, 1, 16);
    if ((tbr.bar & 7u) == 7u && st == 12u) {             /* the phrase end: a delay throw on the last beat */
        if (tbr_p(60u)) { param_set(tbr_pp(TBR_L_DLYMIX), 85); param_set(tbr_pp(TBR_L_DLYFB), 82); TBR_EV("THROW DELAY"); }
    }
#if !TBR_HOUSE
    if (tbr.sec == TBR_DROP && (pos & tbr_fm()) == tbr_fm() && st == 0u) TBR_EV("FILL");
#endif
    if (st == 0u) tbr_conform();                         /* v2.2.3: a locked KEY / SCALE holds for the chain's B and for lines made a bar ago */
#if TBR_101
    t1r_tick(st);                                        /* v2.2.11: the 101's next bar */
#endif
keep:;
#if !TBR_HOUSE                                           /* (v2.2.3 HOUSE: tbh_plan's fills instead of the same roll) */
    if (tbr.sec == TBR_DROP && ((tbr.bar - tbr.sbar) & tbr_fm()) == tbr_fm() && (tbd.cnt & 15u) >= 12u) tbr.fill = 1;   /* a roll into the next 16 */
    if (tbr.sec == TBR_OUTRO && tbr.bar - tbr.sbar == tbr.slen - 1u && (tbd.cnt & 15u) >= 8u) tbr.fill = 1;
#endif
#ifdef DINGHY_HOST
hlog:
    if (tbr_log && c != 0xFFFFFFFFu && tbr.last_cnt == tbd.cnt) {
        static uint32_t lastp = 0xFFFFFFFFu;
        uint32_t l;
        if (lastp != tbd.cnt) {
            lastp = tbd.cnt;
            fprintf(tbr_log, "S %u %u %u %u %u %u %u %u %u %u %u %u", (unsigned)fm1_ms, (unsigned)tbd.cnt - 1u, tbr.track, tbr.sec, tbr.energy, kn[TBK_MODEL], tb_bpm, (unsigned)tbp_set.on, (unsigned)tbg_frz, (unsigned)tbd.brk, (unsigned)tbr.fill, (unsigned)(tb_bank.transpose + 12));
            for (l = 0; l < TBR_NL; l++) fprintf(tbr_log, " %d", param_get(tbr_pp(l)->id));
            fprintf(tbr_log, " %u %u %d %u %u %u\n", kn[TBK_VOLUME], (unsigned)ui_pat()->len, tbr_ceil(st), (unsigned)tbs.cur_pat + 1u, tbr.xs, tbz_class(kn[TBK_RESO], kn[TBK_CUTOFF]));
        }
    }
#endif
}

/* start / stop: OCT- then OCT+ within 0.4 s, in LIVE (both at once is still KEYS: MID). The octave is put back. */
static int tbr_live(void) { return tbr.on; }
static void tbr_skip(void)
{
    if (!tbr.on) return;
    if (!tbr.skip) { tbr.skip = 1; ui_message("SKIP: NEXT TRACK"); }           /* queue: mix at the next 4-bar phrase */
    else if (tbr.skip == 3u) { tbr.skip = 4; ui_message("SKIP: NEXT TRACK"); } /* already mixing: finish this 4-bar block, start a new mix */
}
static const char TBR_KEYN[] = "C\0C#\0D\0D#\0E\0F\0F#\0G\0G#\0A\0A#\0B";
static const char *tbr_nm(const char *t, uint32_t i) { while (i--) while (*t++) {} return t; }
/* v2.2.3 K6 / K7: a locked KEY or SCALE re-keys the line that plays now and the one beside it (the scratch pair), in place: every note keeps its place in the bar, its octave and its
   accent / slide; its interval over the old root moves to the nearest interval of the new scale (the root stays the root, the fifth the fifth) over the new root, by the shortest way.
   The playing bar goes on; the new line swaps in at its end (the EVOLVE shadow, as every RADIO line change), so no note is cut and none sticks. New tracks use the lock (tbr_track).
   GHOST follows tb_gen at once (its chords come from the 303 line and the scale). */
static void tbr_remap(tb_pat_t *t, uint32_t o_root, uint32_t o_scale, uint32_t n_root, uint32_t n_scale)
{
    const uint8_t *sc = TB_SCALES[n_scale < TBS_N ? n_scale : 0];
    int dr = (int)((n_root + 12u - o_root + 5u) % 12u) - 5;
    int nn[16], lo = 99, hi = -99, sum0 = 0, sum1 = 0, sh = 0, bs = 99999, q, cnt = 0;
    uint32_t i, k = 0;
    (void)o_scale;
    for (i = 0; i < t->len && i < 16u; i++) {            /* pass 1: each note's new absolute pitch (12 * octave + key), unclamped */
        int a, rel, base, best = 0, bd = 99, j;
        uint8_t e;
        if (t->time[i] != TB_NOTE) continue;
        e = t->pitch[k];
        a = (int)TBP_OCT(e) * 12 + (int)TBP_KEY(e);
        rel = (a % 12 + 12 - (int)(o_root % 12u)) % 12; base = a - rel;
        for (j = 0; j <= (int)sc[0]; j++) {
            int v = j < (int)sc[0] ? sc[1 + j] : 12, d = v > rel ? v - rel : rel - v;
            if (d < bd) { bd = d; best = v; }
        }
        nn[k] = base + dr + best; sum0 += a; sum1 += nn[k];
        if (nn[k] < lo) lo = nn[k];
        if (nn[k] > hi) hi = nn[k];
        k++;
    }
    if (!k) return;
    cnt = (int)k;
    for (q = -24; q <= 24; q += 12) {                    /* the whole line moves by octaves into 0..36 (the contour stays), as near to where it was as it can */
        int d;
        if (lo + q < 0 || hi + q > 36) continue;
        d = (sum1 + q * cnt) - sum0; d = d < 0 ? -d : d;
        if (d < bs) { bs = d; sh = q; }
    }
    for (k = 0, i = 0; i < t->len && i < 16u; i++) {     /* pass 2 */
        int n2;
        if (t->time[i] != TB_NOTE) continue;
        n2 = nn[k] + sh;
        while (n2 < 0) n2 += 12;                         /* (a line wider than the range: per note, as a last resort) */
        while (n2 > 36) n2 -= 12;
        t->pitch[k] = (uint8_t)((t->pitch[k] & (TBP_ACC | TBP_SLD)) | (n2 >= 36 ? (2 << 4 | 12) : ((n2 / 12) << 4 | (n2 % 12))));
        k++;
    }
}
static void tbr_ks(void)                         /* a KEY / SCALE lock now: tb_gen and the line */
{
    uint32_t or_ = tb_gen.root, os = tb_gen.scale, nr = tbr.key ? (uint32_t)tbr.key - 1u : or_, ns = tbr.scl ? (uint32_t)tbr.scl - 1u : os;
    uint32_t s = tbr_slot(), playing = tbs.cur_pat >= TBR_SA;
    tb_pat_t t, u;
    if (nr == or_ && ns == os) return;
    t = playing && tb_evo_ready ? tb_evo_shadow : tb_bank.pat[s];
    TBR_DUMP("before", &t);
    tbr_remap(&t, or_, os, nr, ns);
    TBR_DUMP("after", &t);
    if (playing) { tb_evo_shadow = t; RING_PUBLISH(); tb_evo_ready = 1; }   /* swapped in at the pattern end, as tbr_new_line */
    else tb_bank.pat[s] = t;                                                /* (the scratch slot, queued) */
    u = tb_bank.pat[s ^ 1u]; tbr_remap(&u, or_, os, nr, ns); tb_bank.pat[s ^ 1u] = u;   /* (the chain's B) */
    tb_gen.root = (uint8_t)nr; tb_gen.scale = (uint8_t)ns;
    TBR_EV("KEYSCALE root %u scale %s", (unsigned)nr, TB_SCALE_NAME[ns]);
}
/* a line made before the lock can still be queued (the chain's B is a copy of A; a bar in play): while KEY or SCALE is locked, every bar line the playing line and the one beside it are looked at, and a note
   that is not in tb_gen's scale over its root moves to the nearest one that is (same octave side, the lower on a tie). A line in key is left alone, so with the locks off nothing here runs. */
static int tbr_snap(tb_pat_t *t)
{
    const uint8_t *sc = TB_SCALES[tb_gen.scale < TBS_N ? tb_gen.scale : 0];
    uint32_t i, k = 0; int ch = 0;
    for (i = 0; i < t->len && i < 16u; i++) {
        int a, p, best = -1, bd = 99, j;
        uint8_t e;
        if (t->time[i] != TB_NOTE) continue;
        e = t->pitch[k];
        a = (int)TBP_OCT(e) * 12 + (int)TBP_KEY(e);
        for (p = 0; p <= 36; p++) {
            int rel = (p + 12 - (int)(tb_gen.root % 12u)) % 12, in = 0, d = p > a ? p - a : a - p;
            for (j = 0; j < (int)sc[0]; j++) in |= sc[1 + j] == rel;
            if (in && d < bd) { bd = d; best = p; }
        }
        if (best >= 0 && best != a) { t->pitch[k] = (uint8_t)((e & (TBP_ACC | TBP_SLD)) | (best >= 36 ? (2 << 4 | 12) : ((best / 12) << 4 | (best % 12)))); ch = 1; }
        k++;
    }
    return ch;
}
static void tbr_conform(void)
{
    uint32_t s = tbr_slot(), playing = tbs.cur_pat >= TBR_SA;
    tb_pat_t t, u;
    if (!(tbr.key | tbr.scl)) return;
    t = playing && tb_evo_ready ? tb_evo_shadow : tb_bank.pat[s];
    if (tbr_snap(&t)) {
        TBR_DUMP("snap", &t);
        if (playing) { tb_evo_shadow = t; RING_PUBLISH(); tb_evo_ready = 1; }
        else tb_bank.pat[s] = t;
    }
    u = tb_bank.pat[s ^ 1u];
    if (tbr_snap(&u)) { TBR_DUMP("snap", &u); tb_bank.pat[s ^ 1u] = u; }
}
/* v2.2.3 K8: the pad reroll's crossfade. stage 1: the pad fades out (tbp_dip: ~46 ms time constant, 120 ms = -22 dB); 2: the pad lanes jump on the next 16th (tbr_lanes), the
   seeds roll; 3: 50 ms later the pad swells back in (23 ms time constant). It cannot stick (a stage that waits for the music times out) and tbr_stop ends it. */
static void tbr_padsm(void)
{
    if (!tbr.pst) return;
    if (tbr.pst == 1u && fm1_ms - tbr.pt >= 120u) {
        tbr.pst = 2; tbr.pt = fm1_ms; tbr.pj = 1; tbp_seed_roll(TBR_SA); tbp_seed_roll(TBR_SA + 1u);
        if (tbp_gate || !tbp_set.on) TBR_EV("PAD IN sec %s why K", TBR_SEC_NAME[tbr.sec]);
        tbr.pforce = 1; tbp_gate = 0; tbr_ghost(1);      /* v2.2.4: a reroll brings a faded-out pad back, to the track's end */
    }
    else if (tbr.pst == 2u && fm1_ms - tbr.pt >= 800u) { tbr.pj = 0; tbr.pst = 3; tbr.pt = fm1_ms; }   /* (stopped transport: the lanes never ran) */
    else if (tbr.pst == 3u && fm1_ms - tbr.pt >= 50u) { tbr.pst = 0; tbp_dip = 0; }
}
static uint32_t tbr_krn(uint32_t n) { uint32_t x = tbr.krng; x ^= x << 13; x ^= x >> 17; x ^= x << 5; tbr.krng = x ? x : 0xB10Cu; return x % n; }
static int tbr_knob(int k, int32_t e)                    /* K1 (SMK K5) INTENSITY, K2 KEY, K3 SCALE, K4 pad reroll (SMK K6 / K7 / K8) while RADIO runs */
{
    static char m[28] V22_BSS;
    if (!tbr.on) return 0;
    if (tbr_mix) {                                       /* v2.2.8 RADIO MIX: DRUMS, 303, PAD (0 mute, 1..127 = -24..+6 dB, 64 = 0 dB), 101 LEVEL (v2.2.12; was KICK DRIVE: the kick is always AUTO now; 0 mutes RADIO's 101) */
        static const char *const NM[4] = {"DRUMS ", "303 ", "PAD ", "101 "};
        int v = (int)tbr_mixv[k & 3] + (int)tba_accel(&knob_acc[k & 3], e, 127, fm1_ms);
        v = v < 0 ? 0 : v > 127 ? 127 : v;
        if (v != (int)tbr_mixv[k & 3]) { tbr_mixv[k & 3] = (uint8_t)v; tbr_mixdirty = 1; }
        s_cpy(m, NM[k & 3]); tbr_mixt(m + s_len(m), (uint32_t)(k & 3), (uint32_t)v, 0); ui_message(m);
        ui_dirty |= 2;
        return 1;
    }
    if (!k) {
        int v = (int)tbr.inten + (int)tba_accel(&knob_acc[0], e, 127, fm1_ms);
        tbr.inten = (uint8_t)(v < 0 ? 0 : v > 127 ? 127 : v);
        s_cpy(m, "INTENSITY "); u2s(m + s_len(m), tbr.inten); ui_message(m);
    } else if (k == 1 || k == 2) {                       /* KEY: AUTO, C .. B; SCALE: AUTO + the six (13 / 7 detents: one step a click, no acceleration) */
        uint8_t *p = k == 1 ? &tbr.key : &tbr.scl;
        int v = (int)*p + (e > 0 ? 1 : -1) * (int)(e < 0 ? -e : e), hi = k == 1 ? 12 : (int)TBS_N;
        v = v < 0 ? 0 : v > hi ? hi : v;
        if (v != (int)*p) {
            *p = (uint8_t)v;
            if (v) tbr_ks();                             /* (AUTO: the track in play keeps its key; the next track picks its own) */
        }
        s_cpy(m, k == 1 ? "KEY " : "SCALE "); s_cat(m, v ? (k == 1 ? tbr_nm(TBR_KEYN, (uint32_t)v - 1u) : TB_SCALE_NAME[v - 1]) : "AUTO"); ui_message(m);
    } else {                                             /* the pad: a new feel on every click (never the one before), MOOD and COLOR rolled, the seeds at the crossfade's bottom */
        uint32_t n = (uint32_t)(e < 0 ? -e : e);
        if (n > 8u) n = 8u;
        while (n--) {
            uint32_t skip = tbr.prl ? tbr.prl : tbr.pf;   /* skip the last click, even if a new track's auto-feel changed pf */
            uint32_t f = skip ? ((uint32_t)skip + tbr_krn(7)) % 8u : tbr_krn(8);   /* (1-based: + 1 + 0..6 skips it) */
#ifdef DINGHY_HOST
            if (getenv("TBR_FEEL")) f = (uint32_t)atoi(getenv("TBR_FEEL")) % 8u;
#endif
            tbr.pf = (uint8_t)(f + 1u); tbr.prl = tbr.pf; tbp_ps = 0; tbr.pmd = (uint8_t)tbr_krn(4); tbr.pcl = (uint8_t)tbr_krn(6);
            if (tbr.pn < 255u) tbr.pn++;
            if (tbr_krn(2)) { tbr.live = (uint8_t)!tbr.live; tbp_live = tbr.live; }   /* v2.2.6: a roll may flip calm/lively for the rest of the track */
        }
        tbr.pt = fm1_ms;
        if (tbr.pst != 1u) { tbr.pst = 1; tbp_dip = 1; tbr.pj = 0; }     /* (a click in the swell back: down again; a click while it is down: it waits 120 ms more) */
        s_cpy(m, "PAD "); u2s(m + s_len(m), tbr.pn); s_cat(m, " "); s_cat(m, TBR_FEEL[tbr.pf - 1u].name); ui_message(m);
        TBR_EV("PAD %u %s mood %u color %u", (unsigned)tbr.pn, TBR_FEEL[tbr.pf - 1u].name, (unsigned)tbr.pmd, (unsigned)tbr.pcl);
    }
    return 1;
}
static int tbr_oct(uint32_t b)
{
    static uint32_t t_dn V22_BSS; static uint8_t k0 V22_BSS;
    uint32_t dn = (b >> BTN_OCT_DOWN) & 1u, up = (b >> BTN_OCT_UP) & 1u;
    if (dn && !up) { t_dn = fm1_ms | 1u; k0 = ui_kboct; return 0; }
    if (up && !dn && t_dn && fm1_ms - t_dn <= 400u) {
        t_dn = 0; ui_kboct = k0;
        if (tbr.on) tbr_stop(); else tbr_start(fm1_ticks() ^ tb_seed * 2654435761u ^ tb_gen_count << 16);   /* the 24 MHz timer at the press + the saved seed */
        return 1;
    }
    if (dn | up) t_dn = 0;
    return 0;
}
__attribute__((noinline, minsize)) static int tbr_title(char *b)          /* "RADIO 3 DROP 5/16" */
{
    if (!tbr.on) return 0;
    if (tbr_mix) s_cpy(b, "RADIO MIX ");                 /* v2.2.8: "RADIO MIX DROP 5/16" (the track number gives way) */
    else { s_cpy(b, "RADIO "); u2s(b + s_len(b), tbr.track); s_cat(b, " "); }
    s_cat(b, TBR_SEC_NAME[tbr.sec]); s_cat(b, " ");
    u2s(b + s_len(b), tbr.bar - tbr.sbar + 1); s_cat(b, "/"); u2s(b + s_len(b), tbr.slen);
    return 1;
}

