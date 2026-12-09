/* SPDX-License-Identifier: GPL-3.0-only */
/* TB-303 circuit-model firmware: the app (UI, keys, storage, audio entry) for the FM-1 and the SMK-37 Elite.
 * One source for both boards (BOARD_SMK37 from tools/build.py); each board is built as its own image.
 * The sound is tb303_dsp.c, the sequencer and the acid generator tb303_seq.c; this file only drives them.
 *
 * Controls (docs/TB303-CONTROLS.md has the full map):
 *   HOME        303 panel: CUTOFF RESO ENVMOD DECAY / again: ACCENT TUNE WAVE VOLUME
 *   ENV         SEQ setup: TEMPO STEPS TRIPLET PATTERN
 *   SEQ         STEP editor: SELECT (SMK also LEFT/RIGHT, pads) moves the cursor; K1 pitch, K2 NOTE/TIE/REST,
 *               K3 accent, K4 slide; SEL toggles NOTE/REST
 *   ARP         acid GENERATOR (3 pages); SEL on 1/2 and 2/2 generates a new pattern; 3/3 is EVOLVE
 *   FX          DEVILFISH controls (3 pages); they act in DEVILFISH mode only
 *   GLO         ORIGINAL / DEVILFISH (GLO lit = DEVILFISH)
 *   LFO         SETUP: KEY OCTAVE, LIVE ACCENT, MIDI CHANNEL
 *   screen      the HV-303 panel skins (tb303_skin.c): ORIGINAL = stock panel, DEVILFISH = Devil Fish panel
 *   PLAY        start / stop.  REC: step record (keys write the cursor step and advance; SEL rest, SEQ tie)
 *   SAVE        twice: store patterns + sound.  PRESETS: pattern 1..16 (queued to the pattern end while playing)
 *   ALGORITHM   transpose -12..+12.  OCT- / OCT+: keyboard octave (both: reset)
 *   keys        stopped: play the voice live (legato = slide); playing: transpose from middle C
 *   SMK-37      faders: CUTOFF RESO ENVMOD DECAY (FADER BANK: ACCENT TUNE TEMPO VOLUME); pads = the 16 steps;
 *               velocity >= 100 = accent (live and step record); KNOB BANK = HOME */
#include "tb303_dsp.c"
#ifndef TB_KEYS101
#define TB_KEYS101 (!BOARD_SMK37)               /* v2.2.13: the FM-1's keys play the 303 or the 101 (OCT+ then OCT-); the SMK-37 Elite stays v2.2.12 */
#endif
#ifndef TBR_TIER
#if defined(TBR_101) && !TBR_101
#define TBR_TIER 0
#else
#define TBR_TIER (!BOARD_SMK37)                 /* v2.2.14: RADIO's 101 tiers (QUIET / SUPPORT / FEATURED), half-time, triplets (tb303_radio.c t1r); 0 = v2.2.13's RADIO; the SMK-37 Elite stays v2.2.12 */
#endif
#endif
#ifndef RING_PUBLISH
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
#endif
#ifdef DINGHY_HOST
static void fm1_wdt_feed(void) {}
#endif
/* v1.4: the drum lane hangs on the 303's step events, the MIDI clock sets the drum position (SPP) */
static void tbd_step(uint32_t off);
static void tbd_start(void);
static void tbd_spp(uint32_t steps);
static void t101_step(uint32_t off);          /* v2.2.9 SH-101 voice (tb303_sh101.c): its lane follows the 303's 16ths */
static void t101_start(void);
static void t101_spp(uint32_t steps);
static void tbp_mark_step(uint32_t off, uint8_t step);   /* v1.7: pad follow (defined in tb303_pad.c, after seq) */
#ifdef DINGHY_HOST                              /* host only: TB_STEP_LOG=file logs every 303 step (the absolute sample, the step) */
#include <stdio.h>
static FILE *tb_steplog;
static uint32_t tb_host_fr;
#define TB_SEQ_STEP_HOOK(off) (tbd_step(off), t101_step(off), tbp_mark_step(off, tbs.step), tb_steplog ? (void)fprintf(tb_steplog, "%u %u\n", tb_host_fr + (uint32_t)(off), (unsigned)tbs.step) : (void)0)
#else
#define TB_SEQ_STEP_HOOK(off) (tbd_step(off), t101_step(off), tbp_mark_step(off, tbs.step))
#endif
static void tb_evo_on_start(void);
static void tb_evo_on_wrap(void);
#define TB_SEQ_START_HOOK() (tbd_start(), t101_start(), tb_evo_on_start())
#define TB_SEQ_SPP_HOOK(steps) (tbd_spp(steps), t101_spp(steps))
#define TB_SEQ_WRAP_HOOK() tb_evo_on_wrap()
#include "tb303_seq.c"
#include "tb303_knob.h"          /* v1.3: knob acceleration */
static tb_gen_t tb_gen = {TBS_ACID, 0, 55, 30, 25, 20, 15, 16};
#include "tb303_pad.c"           /* v1.7: pad / chord synth (needs tbs / tb_gen / tb_ev) */

#ifndef DINGHY_HOST
#include "fm1_cpu1.h"           /* (fm1_cpu1.S, linked by build.py, enters fm1_c1_main; v1.4: core 1 renders the drum lane) */
#else
static uint32_t fm1_ticks(void) { return fm1_ms * 24000u; }   /* (host: the 24 MHz wall clock from the ms count) */
#endif
#include "tb303_clock.c"         /* v1.4: MIDI clock follow (INT / EXT / AUTO) */
#include "tb303_drums.c"         /* v1.4: the drum lane */
#include "tb303_sh101.c"         /* v2.2.9: the SH-101 voice (core 1, like the drums; off by default) */

#ifndef BT_DEADLINE_US
#define BT_DEADLINE_US 5805u                    /* (host: platform.c's figure) */
#endif
/* (no C library is linked: libc.c has memcpy / memset only) */
static uint32_t s_len(const char *s) { uint32_t n = 0; while (s[n]) n++; return n; }
__attribute__((noinline)) static void s_cpy(char *d, const char *s) { while ((*d++ = *s++) != 0) {} }
static void s_cat(char *d, const char *s) { s_cpy(d + s_len(d), s); }
/* ------------------------------------------------------------------ state */
enum { TBX_TEMPO = 64, TBX_STEPS, TBX_TRIP, TBX_PAT, TBX_GSCALE, TBX_GROOT, TBX_GDENS, TBX_GOCT, TBX_GACC, TBX_GSLD,
       TBX_GTIE, TBX_GLEN, TBX_KBOCT, TBX_LIVEACC, TBX_PAL, TBX_MIDICH,
       /* v1.4: the drum lane (tb303_drums.c), the MIDI clock, the CPU readout */
       TBX_DPAT, TBX_DLEVEL, TBX_DTUNE, TBX_DDECAY, TBX_DCHANGE, TBX_DEVERY, TBX_DMUTATE, TBX_DPOOL, TBX_DSWING,
       TBX_DBUSY, TBX_DFILL, TBX_DSTYLE, TBX_DDENS, TBX_DSURP, TBX_DLOCK, TBX_DDRIVE, TBX_DDUCK, TBX_DGATE, TBX_DPDUCK, TBX_DLANE,
       TBX_DLST, TBX_DKEYS, TBX_DSTEP, TBX_DCHANCE, TBX_DONPLAY, TBX_DLLEVEL, TBX_DLTUNE, TBX_DLDECAY, TBX_DLSMP,
       TBX_CLOCK, TBX_CPU0, TBX_CPU1, TBX_CORES, TBX_EXTIN,
       /* v2.1 GHOST: the record's fields 1..21 in their order (tbp_pget / tbp_pset in tb303_pad.c), then PAD LINK (ACID GEN 3/3) */
       TBX_GLEVEL, TBX_GEDIT = TBX_GLEVEL + TBG_EDIT - 1, TBX_EPAD,
       /* v1.8: EVOLVE (ACID GEN 3/3) */
       TBX_EVO, TBX_ENOTES, TBX_EAUTO,
       /* v2.0: DELAY, REVERB (tbfx_set in this order), the 303 EQ's 10 bands and EQ ON (FX section) */
       TBX_DLYTIME, TBX_DLYFB, TBX_DLYMIX, TBX_DLYTONE, TBX_RVSIZE, TBX_RVDECAY, TBX_RV303, TBX_RVPAD,
       TBX_EQ0, TBX_EQ9 = TBX_EQ0 + 9, TBX_EQON,
       TBX_LSWEEP,                               /* v2.2 LIVE B: SWEEP, a cutoff offset (64 = none; not saved) */
       TBX_COMP,                                 /* v2.2 FX 3/3: COMP, the 303 compressor (tbfx_set.comp, saved) */
       TBX_DKDRV,                                /* v2.2.7 DRUMS 3/8 (SWING+FILL) K4: KICK DRIVE (tbd_set.kdrv, saved) */
       TBX_H0, TBX_HEND = TBX_H0 + 33,           /* v2.2.9 SH-101: the voice's 34 settings (tb303_sh101.c T101_*, saved in blob 3) */
       TBX_NONE };
enum { FMT_NUM, FMT_WAVE, FMT_OFFON, FMT_MUF, FMT_SWEEP, FMT_ACCSW, FMT_SCALE, FMT_ROOT, FMT_PCT, FMT_BPM, FMT_TUNE,
       FMT_MODEL, FMT_PAT, FMT_SOCT, FMT_PAL, FMT_CH, FMT_BLANK,
       FMT_DPAT, FMT_SEMI, FMT_DDEC, FMT_CHANGE, FMT_EVERY, FMT_MUTATE, FMT_POOL, FMT_BUSY, FMT_FILL, FMT_STYLE, FMT_DENS,
       FMT_GATE, FMT_LANE, FMT_LST, FMT_STEP, FMT_CHANCE, FMT_LDEC, FMT_SMP, FMT_CLOCK, FMT_RO, FMT_BASS,
       FMT_GLIST, FMT_OFFNUM, FMT_NOTES, FMT_AUTO, FMT_PEVERY, FMT_DDIV, FMT_DB, FMT_SWEEPO, FMT_HTXT };
typedef struct { const char *name; uint8_t id, lo, hi, fmt; } tb_param_t;
/* v2.2: the pages in section order (the section buttons, Hans's layout): 303 SOUND, 303 PATTERN, DRUMS, PAD, FX, SEQUENCER, SETUP, LIVE
 * v2.2.5 (Hans, "the pages need to be described better"): 303 PATTERN opens on NEW MELODY (GEN1, GEN2, EVOLVE, then EDIT NOTES = the step editor last) */
enum { PG_PANEL_A, PG_PANEL_B, PG_DF1, PG_DF2, PG_DF3, PG_GEN1, PG_GEN2, PG_GEN3, PG_STEP,
       PG_DRUMS, PG_DDRIFT, PG_GROOVE, PG_DGEN, PG_DFX, PG_PERF, PG_DSTEP, PG_DLANE, PG_PAD1, PG_PAD2, PG_PAD3, PG_PAD4,
#if TBG_FULL
       PG_PAD5, PG_PAD6,                         /* v2.1: SMK-37 Elite: GHOST SPACE and SCENE */
#endif
       PG_DELAY, PG_REVERB, PG_EQ1, PG_EQ2, PG_EQ3, PG_SEQ, PG_SETUP, PG_SETUP2, PG_LIVE_A, PG_LIVE_B,
       PG_SH1, PG_SH2, PG_SH3, PG_SH4, PG_SH5, PG_SH6, PG_SH7, PG_SH8, PG_SH9,   /* v2.2.9 SH-101 (SEC_101, after LIVE so no older page number moves) */
       PG_N };
#define PG_PADL (PG_DELAY - 1)                  /* the last GHOST page */
#define TBX_G(f) (TBX_GLEVEL + (f) - 1)
/* v2.2.5 page names (CLARITY.md): goal words, no counters (tb_title adds "n/m" from the section tables), no SEL= text (the hint line says it).
 * PG_SHORT: the name when the plate is crowded (the page counter goes first, then the long name). The hint line (PG_HINT) is drawn under the cells. */
static const char *const PG_NAME[PG_N] = {"303 FILTER", "303 TONE", "DF GRIT", "DF DECAYS", "BASS+MODEL",
                                          "NEW MELODY", "MELODY FEEL", "EVOLVE", "EDIT NOTES",
                                          "BEAT", "BEAT CHANGES", "SWING+FILL", "NEW BEAT", "DRUM PUNCH", "MUTE LANES", "DRUM STEPS", "DRUM SOUND",
                                          "PAD PLAY", "PAD RHYTHM", "PAD MELODY", "PAD TONE",
#if TBG_FULL
                                          "PAD SPACE", "PAD SCENES",
#endif
                                          "DELAY", "REVERB", "EQ LOW", "EQ MID", "EQ HIGH",
                                          "TEMPO+PATTERN", "SETUP", "SYSTEM INFO", "LIVE 303", "LIVE FX",
                                          "101 PLAY", "101 LINE", "101 MIXER", "101 OSC", "101 FILTER", "101 ENV", "101 MOD", "101 GLIDE", "101 GATE"};
static const char *const PG_SHORT[PG_N] = {[PG_GEN2] = "FEEL", [PG_STEP] = "STEP", [PG_DDRIFT] = "CHANGES", [PG_PERF] = "MUTE", [PG_DSTEP] = "STEP", [PG_DLANE] = "DRUM",
                                           [PG_SEQ] = "TEMPO", [PG_SETUP2] = "SYSTEM"};
/* the hint line: what SEL / REC do here (or what the page is for). '~' = the SEL button's printed name (SMK-37: SCALE). Only A-Z 0-9 % - / and spaces:
 * the condensed font has no "=" or "+". NULL: no hint (LIVE has its chips). */
static const char *const PG_HINT[PG_N] = {"CUTOFF AND SQUELCH", "PUNCH PITCH LEVEL", 0, 0, "~ BASS ON OFF",
                                          "~ NEW  REC UNDO", "~ NEW  REC UNDO", 0, 0,
                                          "~ ON OFF REC FILL", "~ DRIFT REC BACK", "~ NEW REC BREAK", "~ NEW BEAT", "KICK PUMPS THE BASS", "~ KEYS MUTE", "~ HIT ACC GHOST", "~ NEXT DRUM",
                                          "~ PAD ON OFF", "~ FREEZE", "~ NEW LINE", "~ MUTATE",
#if TBG_FULL
                                          "~ FREEZE", 0,
#endif
                                          "~ DELAY ON OFF", "~ REVERB ON OFF", "~ EQ ON OFF", "~ EQ ON OFF", "~ EQ ON OFF",
                                          "PATTERN 1 TO 16", "KEYS CLOCK MIDI", "READ ONLY", 0, 0,
                                          "~ 101 ON OFF", "~ NEW LINE", 0, 0, 0, 0, 0, 0, 0};
static const tb_param_t PG_PARAM[PG_N][4] = {
    /* v2.2 (Hans, the section layout): 303 SOUND (HOME / SMK PATCH): the panel, DEVILFISH, BASS */
    {{"CUTOFF", TBK_CUTOFF, 0, 127, FMT_NUM}, {"RESONANCE", TBK_RESO, 0, 127, FMT_NUM}, {"ENV MOD", TBK_ENVMOD, 0, 127, FMT_NUM}, {"DECAY", TBK_DECAY, 0, 127, FMT_NUM}},
    {{"ACCENT", TBK_ACCENT, 0, 127, FMT_NUM}, {"TUNING", TBK_TUNE, 0, 127, FMT_TUNE}, {"WAVEFORM", TBK_WAVE, 0, 1, FMT_WAVE}, {"VOLUME", TBK_VOLUME, 0, 127, FMT_NUM}},
    {{"OVERDRIVE", TBK_DF_DRIVE, 0, 127, FMT_NUM}, {"FILT TRACK", TBK_DF_TRACK, 0, 127, FMT_NUM}, {"SOFT ATTACK", TBK_DF_SOFTATK, 0, 127, FMT_NUM}, {"SLIDE TIME", TBK_DF_SLIDE, 0, 127, FMT_NUM}},
    {{"NORM DECAY", TBK_DF_NDECAY, 0, 127, FMT_NUM}, {"ACC DECAY", TBK_DF_ADECAY, 0, 127, FMT_NUM}, {"SWEEP SPEED", TBK_DF_SWEEP, 0, 2, FMT_SWEEP}, {"MUFFLER", TBK_DF_MUFFLER, 0, 2, FMT_MUF}},
    {{"ACC SW/HI RES", TBK_DF_ACCSW, 0, 2, FMT_ACCSW}, {"MODEL", TBK_MODEL, 0, 1, FMT_MODEL}, {"BASS", TBK_BASS, 0, 127, FMT_BASS}, {0, TBX_NONE, 0, 0, FMT_BLANK}},
    /* 303 PATTERN (SEQ): NEW MELODY (ACID GEN), MELODY FEEL, EVOLVE (+ PAD LINK), then EDIT NOTES (the step editor) */
    {{"SCALE", TBX_GSCALE, 0, TBS_N - 1, FMT_SCALE}, {"ROOT", TBX_GROOT, 0, 11, FMT_ROOT}, {"DENSITY", TBX_GDENS, 0, 100, FMT_PCT}, {"OCTAVES", TBX_GOCT, 0, 100, FMT_PCT}},
    {{"ACCENTS", TBX_GACC, 0, 100, FMT_PCT}, {"SLIDES", TBX_GSLD, 0, 100, FMT_PCT}, {"TIES", TBX_GTIE, 0, 100, FMT_PCT}, {"LENGTH", TBX_GLEN, 1, 16, FMT_NUM}},
    {{"EVOLVE", TBX_EVO, 0, 1, FMT_OFFON}, {"NOTES", TBX_ENOTES, 1, 4, FMT_NOTES}, {"AUTO", TBX_EAUTO, 0, 3, FMT_AUTO}, {"PAD LINK", TBX_EPAD, 0, 1, FMT_OFFON}},
    {{0, TBX_NONE, 0, 0, FMT_BLANK}, {0, TBX_NONE, 0, 0, FMT_BLANK}, {0, TBX_NONE, 0, 0, FMT_BLANK}, {0, TBX_NONE, 0, 0, FMT_BLANK}},
    /* DRUMS (EDIT / SMK PARA), v1.4 (P-Vox's controls; tb303_drums.c) */
    {{"PATTERN", TBX_DPAT, 0, TBD_NPAT - 1, FMT_DPAT}, {"LEVEL", TBX_DLEVEL, 0, 127, FMT_NUM}, {"TUNE", TBX_DTUNE, 0, 24, FMT_SEMI}, {"DECAY", TBX_DDECAY, 0, 127, FMT_DDEC}},
    {{"CHANGE", TBX_DCHANGE, 0, 3, FMT_CHANGE}, {"EVERY", TBX_DEVERY, 0, 5, FMT_EVERY}, {"MUTATE", TBX_DMUTATE, 0, 2, FMT_MUTATE}, {"POOL", TBX_DPOOL, 0, 11, FMT_POOL}},
    {{"SWING", TBX_DSWING, 50, 75, FMT_PCT}, {"HAT BUSY", TBX_DBUSY, 0, 4, FMT_BUSY}, {"FILL", TBX_DFILL, 0, 3, FMT_FILL}, {"KICK DRIVE", TBX_DKDRV, 0, 127, FMT_NUM}},
    {{"STYLE", TBX_DSTYLE, 0, 4, FMT_STYLE}, {"DENSITY", TBX_DDENS, 0, 4, FMT_DENS}, {"SURPRISE", TBX_DSURP, 0, 127, FMT_NUM}, {"LOCK", TBX_DLOCK, 0, 1, FMT_OFFON}},
    {{"DRIVE", TBX_DDRIVE, 0, 127, FMT_NUM}, {"DUCK", TBX_DDUCK, 0, 127, FMT_NUM}, {"GATE", TBX_DGATE, 0, 2, FMT_GATE}, {"PAD DUCK", TBX_DPDUCK, 0, 127, FMT_NUM}},
    {{"LANE", TBX_DLANE, 0, 7, FMT_LANE}, {"STATE", TBX_DLST, 0, 2, FMT_LST}, {"KEYS", TBX_DKEYS, 0, 1, FMT_OFFON}, {0, TBX_NONE, 0, 0, FMT_BLANK}},
    {{"LANE", TBX_DLANE, 0, 7, FMT_LANE}, {"STEP", TBX_DSTEP, 0, 15, FMT_STEP}, {"CHANCE", TBX_DCHANCE, 0, 3, FMT_CHANCE}, {"ONPLAY", TBX_DONPLAY, 0, 1, FMT_OFFON}},
    {{"LEVEL", TBX_DLLEVEL, 0, 127, FMT_NUM}, {"TUNE", TBX_DLTUNE, 0, 24, FMT_SEMI}, {"DECAY", TBX_DLDECAY, 0, 127, FMT_LDEC}, {"SOUND", TBX_DLSMP, 0, TBD_NSMP, FMT_SMP}},
    /* PAD (ARP): v2.1 GHOST: PLAY, TIME, FATE, VOICE; SMK-37 Elite also SPACE and SCENE */
    {{"LEVEL", TBX_G(TBG_LEVEL), 0, 127, FMT_NUM}, {"MOOD", TBX_G(TBG_MOOD), 0, 3, FMT_GLIST}, {"FOLLOW", TBX_G(TBG_FOLLOW), 0, 100, FMT_PCT}, {"COLOR", TBX_G(TBG_COLOR), 0, 5, FMT_GLIST}},
    {{"EVERY", TBX_G(TBG_EVERY), 0, TBP_EV_N - 1, FMT_PEVERY}, {"VOICES", TBX_G(TBG_VOICES), 3, 8, FMT_NUM}, {"SPREAD", TBX_G(TBG_SPREAD), 0, 127, FMT_NUM}, {"LOOPS", TBX_G(TBG_LOOPS), 0, 3, FMT_GLIST}},
    {{"LINE", TBX_G(TBG_LINE), 0, 2, FMT_GLIST}, {"LOCK", TBX_G(TBG_LOCK), 0, 100, FMT_PCT}, {"LENGTH", TBX_G(TBG_LENGTH), 2, 16, FMT_NUM}, {"PULSE", TBX_G(TBG_PULSE), 0, 16, FMT_OFFNUM}},
    {{"TONE", TBX_G(TBG_TONE), 0, 127, FMT_NUM}, {"SHAPE", TBX_G(TBG_SHAPE), 0, 3, FMT_GLIST}, {"MOTION", TBX_G(TBG_MOTION), 0, 127, FMT_NUM}, {"TIDE", TBX_G(TBG_TIDE), 0, 127, FMT_NUM}},
#if TBG_FULL
    {{"ENSEMBLE", TBX_G(TBG_ENS), 0, 127, FMT_NUM}, {"GRAIN", TBX_G(TBG_GRAIN), 0, 127, FMT_NUM}, {"MIDI OUT", TBX_G(TBG_MIDI), 0, 16, FMT_OFFNUM}, {0, TBX_NONE, 0, 0, FMT_BLANK}},
    {{"EDIT", TBX_G(TBG_EDIT), 0, 1, FMT_GLIST}, {"MORPH", TBX_G(TBG_MORPH), 0, 100, FMT_PCT}, {0, TBX_NONE, 0, 0, FMT_BLANK}, {0, TBX_NONE, 0, 0, FMT_BLANK}},
#endif
    /* FX (FX): DELAY, REVERB, the 303 EQ (v2.0: ISO octave bands, -12..+12 dB, 12 = 0 dB; all at 0 dB or EQ OFF = not run) */
    {{"TIME", TBX_DLYTIME, 0, TB_DD_N - 1, FMT_DDIV}, {"FEEDBACK", TBX_DLYFB, 0, 127, FMT_NUM}, {"MIX", TBX_DLYMIX, 0, 127, FMT_NUM}, {"TONE", TBX_DLYTONE, 0, 127, FMT_NUM}},
    {{"SIZE", TBX_RVSIZE, 0, 127, FMT_NUM}, {"DECAY", TBX_RVDECAY, 0, 127, FMT_NUM}, {"303 SEND", TBX_RV303, 0, 127, FMT_NUM}, {"PAD SEND", TBX_RVPAD, 0, 127, FMT_NUM}},
    {{"31 HZ", TBX_EQ0, 0, 24, FMT_DB}, {"62 HZ", TBX_EQ0 + 1, 0, 24, FMT_DB}, {"125 HZ", TBX_EQ0 + 2, 0, 24, FMT_DB}, {"250 HZ", TBX_EQ0 + 3, 0, 24, FMT_DB}},
    {{"500 HZ", TBX_EQ0 + 4, 0, 24, FMT_DB}, {"1 KHZ", TBX_EQ0 + 5, 0, 24, FMT_DB}, {"2 KHZ", TBX_EQ0 + 6, 0, 24, FMT_DB}, {"4 KHZ", TBX_EQ0 + 7, 0, 24, FMT_DB}},
    {{"8 KHZ", TBX_EQ0 + 8, 0, 24, FMT_DB}, {"16 KHZ", TBX_EQ0 + 9, 0, 24, FMT_DB}, {"EQ", TBX_EQON, 0, 1, FMT_OFFON}, {"COMP", TBX_COMP, 0, 1, FMT_OFFON}},
    /* SEQUENCER (ENV / SMK CHORD), SETUP (LFO / SMK NOTE REPEAT) */
    {{"TEMPO", TBX_TEMPO, 0, 0, FMT_BPM}, {"STEPS", TBX_STEPS, 1, 16, FMT_NUM}, {"TRIPLET", TBX_TRIP, 0, 1, FMT_OFFON}, {"PATTERN", TBX_PAT, 0, 15, FMT_PAT}},
    {{"KEY OCTAVE", TBX_KBOCT, 0, 2, FMT_SOCT}, {"LIVE ACCENT", TBX_LIVEACC, 0, 1, FMT_OFFON}, {"CLOCK", TBX_CLOCK, 0, 2, FMT_CLOCK}, {"MIDI CH", TBX_MIDICH, 0, 16, FMT_CH}},
    {{"CPU CORE 0", TBX_CPU0, 0, 0, FMT_RO}, {"CPU CORE 1", TBX_CPU1, 0, 0, FMT_RO}, {"CORES", TBX_CORES, 0, 0, FMT_RO}, {"CLOCK IN", TBX_EXTIN, 0, 0, FMT_RO}},
    /* v2.2 LIVE (GLO long press): knob layer A (the 303's four), layer B (ACCENT, DELAY MIX, REVERB 303 SEND, SWEEP: a cutoff offset, not saved) */
    {{"CUTOFF", TBK_CUTOFF, 0, 127, FMT_NUM}, {"RESONANCE", TBK_RESO, 0, 127, FMT_NUM}, {"ENV MOD", TBK_ENVMOD, 0, 127, FMT_NUM}, {"DECAY", TBK_DECAY, 0, 127, FMT_NUM}},
    {{"ACCENT", TBK_ACCENT, 0, 127, FMT_NUM}, {"DELAY MIX", TBX_DLYMIX, 0, 127, FMT_NUM}, {"REVERB SEND", TBX_RV303, 0, 127, FMT_NUM}, {"SWEEP", TBX_LSWEEP, 0, 127, FMT_SWEEPO}},
    /* v2.2.9 SH-101 voice (SEC_101): PLAY, LINE (the generated step line), MIXER, OSC, FILTER, ENV, MOD (trigger, VCA, LFO), GLIDE (MOD depths, portamento), GATE (lane feel) */
    {{"101", TBX_H0 + 0, 0, 1, FMT_HTXT}, {"LEVEL", TBX_H0 + 1, 0, 127, FMT_NUM}, {"MODE", TBX_H0 + 2, 0, 3, FMT_HTXT}, {"RANGE", TBX_H0 + 3, 0, 3, FMT_HTXT}},
    {{"DENSITY", TBX_H0 + 4, 0, 100, FMT_PCT}, {"TIES", TBX_H0 + 5, 0, 100, FMT_PCT}, {"LENGTH", TBX_H0 + 6, 0, 2, FMT_HTXT}, {"OCTAVES", TBX_H0 + 7, 1, 3, FMT_NUM}},
    {{"PULSE", TBX_H0 + 10, 0, 127, FMT_NUM}, {"SAW", TBX_H0 + 11, 0, 127, FMT_NUM}, {"SUB", TBX_H0 + 12, 0, 127, FMT_NUM}, {"NOISE", TBX_H0 + 13, 0, 127, FMT_NUM}},
    {{"PULSE WIDTH", TBX_H0 + 14, 0, 127, FMT_NUM}, {"PWM SOURCE", TBX_H0 + 15, 0, 2, FMT_HTXT}, {"SUB MODE", TBX_H0 + 16, 0, 2, FMT_HTXT}, {"TUNE", TBX_H0 + 17, 0, 127, FMT_SWEEPO}},
    {{"CUTOFF", TBX_H0 + 18, 0, 127, FMT_NUM}, {"RESONANCE", TBX_H0 + 19, 0, 127, FMT_NUM}, {"ENV DEPTH", TBX_H0 + 20, 0, 127, FMT_NUM}, {"KEY FOLLOW", TBX_H0 + 21, 0, 127, FMT_NUM}},
    {{"ATTACK", TBX_H0 + 22, 0, 127, FMT_NUM}, {"DECAY", TBX_H0 + 23, 0, 127, FMT_NUM}, {"SUSTAIN", TBX_H0 + 24, 0, 127, FMT_NUM}, {"RELEASE", TBX_H0 + 25, 0, 127, FMT_NUM}},
    {{"TRIGGER", TBX_H0 + 26, 0, 2, FMT_HTXT}, {"VCA", TBX_H0 + 27, 0, 1, FMT_HTXT}, {"LFO RATE", TBX_H0 + 28, 0, 127, FMT_NUM}, {"LFO WAVE", TBX_H0 + 29, 0, 3, FMT_HTXT}},
    {{"PITCH MOD", TBX_H0 + 30, 0, 127, FMT_NUM}, {"FILTER MOD", TBX_H0 + 31, 0, 127, FMT_NUM}, {"PORTA TIME", TBX_H0 + 32, 0, 127, FMT_NUM}, {"PORTA MODE", TBX_H0 + 33, 0, 2, FMT_HTXT}},
    {{"GATE LENGTH", TBX_H0 + 8, 10, 100, FMT_PCT}, {"ARP CHORD", TBX_H0 + 9, 0, 1, FMT_HTXT}, {0, TBX_NONE, 0, 0, FMT_BLANK}, {0, TBX_NONE, 0, 0, FMT_BLANK}},
};
/* sections: the button opens the first page, pressed again (or SELECT turned) the next */
/* v2.2 (Hans): one button per instrument: HOME = 303 SOUND, SEQ = 303 PATTERN, EDIT = DRUMS, ARP = PAD, FX = FX; ENV = SEQUENCER, LFO = SETUP */
static const uint8_t SEC_FIRST[] = {PG_PANEL_A, PG_GEN1, PG_DRUMS, PG_PAD1, PG_DELAY, PG_SEQ, PG_SETUP, PG_LIVE_A, PG_SH1};
static const uint8_t SEC_N[] = {5, 4, 8, TBG_NPG, 5, 1, 2, 2, 9};
enum { SEC_PANEL, SEC_PAT, SEC_DRUM, SEC_PAD, SEC_FX, SEC_SEQ, SEC_SETUP, SEC_LIVE, SEC_101 };   /* v2.2.9 SEC_101: the SH-101 pages; reached from SYSTEM INFO by the LFO / NOTE REPEAT button */
_Static_assert(PG_GEN1 == PG_PANEL_A + 5 && PG_STEP == PG_GEN1 + 3 && PG_DRUMS == PG_GEN1 + 4 && PG_PAD1 == PG_DRUMS + 8 && PG_DELAY == PG_PAD1 + TBG_NPG && PG_SEQ == PG_DELAY + 5 && PG_LIVE_A == PG_SETUP + 2, "sections are runs of pages");

#ifdef DINGHY_HOST
static void tb_padcfg(const char *tag);
#endif
#define TB_SAVE_VER 9u                           /* v2.2.8: the ver 8 record + RADIO MIX (4 B at the end) */
#define TB_SAVE_VER8 8u                          /* v2.1: the ver 7 layout with the GHOST record in the pad's place + scene B at the end */
#define TB_SAVE_VER7 7u                          /* v2.0: the ver 6 record + tbfx_set (delay, reverb, EQ; a ver 6 save loads them at their defaults = v1.9 sound) */
#define TB_SAVE_VER6 6u
#define TB_SAVE_VER5 5u
#define TB_SAVE_VER4 4u
#define TB_SAVE_VER3 3u
#define TBK_N_V1 19u                             /* v1.3's knobs (TBK_BASS is new in v1.4) */
typedef struct {                                 /* v1.3 (ver 1): read once, then migrated (tb_load) */
    uint32_t ver;
    uint8_t kn[TBK_N_V1];
    uint8_t kboct, liveacc, pal, midich;
    uint16_t bpm;
    uint8_t pad[2];
    tb_gen_t gen;
    uint32_t seed;
    tb_bank_t bank;
} tb_save_v1_t;
typedef struct {                                 /* v1.4 (ver 2) and v1.5 (ver 3) */
    uint32_t ver;
    uint8_t kn[TBK_N];
    uint8_t kboct, liveacc, pal, midich;
    uint16_t bpm;
    uint8_t clock, bass_on;                      /* (ver 2: pad) */
    tb_gen_t gen;
    uint32_t seed;
    tb_bank_t bank;
    tbd_set_t dset;
    tbd_pat_t duser[16];
    tbd_ch_t duch[16];
    uint8_t dustyle[16];
} tb_save_v3_t;                                  /* v1.4 (ver 2) and v1.5/v1.6 (ver 3): exact size for blob_load */
typedef struct {
    uint32_t ver;
    uint8_t kn[TBK_N];
    uint8_t kboct, liveacc, pal, midich;
    uint16_t bpm;
    uint8_t clock, bass_on;
    tb_gen_t gen;
    uint32_t seed;
    tb_bank_t bank;
    tbd_set_t dset;
    tbd_pat_t duser[16];
    tbd_ch_t duch[16];
    uint8_t dustyle[16];
    tbp_set5_t pad;                              /* v1.7 */
} tb_save_v4_t;                                  /* v1.7 (ver 4): exact size for blob_load */
typedef struct {
    uint32_t ver;
    uint8_t kn[TBK_N];
    uint8_t kboct, liveacc, pal, midich;
    uint16_t bpm;
    uint8_t clock, bass_on;
    tb_gen_t gen;
    uint32_t seed;
    tb_bank_t bank;
    tbd_set_t dset;
    tbd_pat_t duser[16];
    tbd_ch_t duch[16];
    uint8_t dustyle[16];
    tbp_set5_t pad;
    uint8_t evo, evo_notes, evo_auto, evo_pad;   /* v1.8 EVOLVE: on, NOTES 1..4, AUTO 0..3 (evo_pad: reserved, 0) */
} tb_save_v5_t;                                  /* v1.8 (ver 5): exact size for blob_load */
typedef struct {
    uint32_t ver;
    uint8_t kn[TBK_N];
    uint8_t kboct, liveacc, pal, midich;
    uint16_t bpm;
    uint8_t clock, bass_on;
    tb_gen_t gen;
    uint32_t seed;
    tb_bank_t bank;
    tbd_set_t dset;
    tbd_pat_t duser[16];
    tbd_ch_t duch[16];
    uint8_t dustyle[16];
    tbp_set6_t pad;                              /* v1.9: the SCENES settings */
    uint8_t evo, evo_notes, evo_auto, evo_pad;   /* v1.8 EVOLVE; v1.9: evo_pad = PAD LINK */
    uint16_t pseed[16];                          /* v1.9: the scene seed of each pattern slot */
} tb_save_v6_t;                                  /* v1.9 (ver 6): exact size for blob_load */
typedef struct {
    uint32_t ver;
    uint8_t kn[TBK_N];
    uint8_t kboct, liveacc, pal, midich;
    uint16_t bpm;
    uint8_t clock, bass_on;
    tb_gen_t gen;
    uint32_t seed;
    tb_bank_t bank;
    tbd_set_t dset;
    tbd_pat_t duser[16];
    tbd_ch_t duch[16];
    uint8_t dustyle[16];
    tbp_set_t pad;                               /* v2.1: GHOST scene A + globals (ver 7: the v1.9 SCENES record here) */
    uint8_t evo, evo_notes, evo_auto, evo_pad;
    uint16_t pseed[16];
    tbfx_set_t fx;                               /* v2.0: delay, reverb, 303 EQ (20 B) */
    tbp_set_t padb;                              /* v2.1: GHOST scene B (ver 7 ends before it) */
    uint8_t rmix[4];                             /* v2.2.8 RADIO MIX: DRUMS, 303, PAD (64 = 0 dB), v2.2.12: 101 LEVEL (64 = 0 dB, stored | 0x80; the old KICK byte has no bit 7: loads as 64) (ver 8 ends before it) */
} tb_save_t;
_Static_assert(__builtin_offsetof(tb_save_t, rmix) == 1800u && sizeof(tb_save_t) == 1804u, "v2.2.8: ver 9 = the 1800 B ver 8 record + 4 B");
_Static_assert(sizeof(tbfx_set_t) == 20u && TBX_NONE < 255 && __builtin_offsetof(tb_save_t, pad) == __builtin_offsetof(tb_save_v6_t, pad), "v2.0: the ver 7 FX record is 20 B; param ids are bytes");
_Static_assert(TBK_BASS == TBK_N_V1 && TBK_N == TBK_N_V1 + 1u, "v1 -> v2 migration: BASS is the one new knob, last");

static uint8_t kn[TBK_N];
static uint32_t tb_seed = 0x303u, tb_gen_count;
/* v1.8 EVOLVE: default OFF. A queued pattern is swapped in at the cycle end (ISR copies 34 B; the mutate itself is in the main loop). */
static uint8_t tb_evo_on, tb_evo_notes = 2, tb_evo_auto, tb_evo_have_undo, tb_evo_pad;   /* v1.9: tb_evo_pad = PAD LINK */
static volatile uint8_t tb_evo_ready, tb_evo_applied;
static volatile uint32_t tb_evo_wraps;
static tb_pat_t tb_evo_shadow, tb_evo_undo;
static uint8_t ui_page = PG_PANEL_A, ui_sec = SEC_PANEL, ui_cursor, ui_rec, ui_kboct = 1, ui_liveacc, ui_pal, ui_midich;
#ifdef DINGHY_HOST
static void lg_fit_check(void);
#endif
static uint8_t ui_dlane, ui_dstep;              /* v1.4: the drum lane / step the DRUM pages edit */
static uint8_t ui_dirty = 7;                    /* 1 header, 2 body, 4 steps */
#define V22_BSS __attribute__((section(".bss.v22")))   /* v2.2 main-loop state in its own section (as SK_BSS): the audio globals keep their layout and code */
static uint8_t ui_unsaved V22_BSS;                    /* v2.2 (UX5): edits since boot / the last SAVE: the title's P1* */
static char ui_tbuf[16] V22_BSS;                     /* v2.2 (UX4): "TRANSPOSE +3" */
#if TB_KEYS101
static uint8_t ui_keys101 V22_BSS;              /* v2.2.13 FM-1: 1 = the keys and MIDI notes play the 101 (not saved: boots on the 303) */
#endif
static const char *ui_msg;
static uint32_t ui_msg_until, ui_save_armed_until, ui_rec_t0;
static uint8_t ui_shown_step = 0xFF, ui_shown_run;
#if BOARD_SMK37
static uint8_t ui_fader_bank, ui_fader_last[4], ui_fader_init;
#endif
#define TB_NOTE_DEF TBP_MAKE(0, 1, 0, 0)

/* live play: main loop -> audio ISR */
#define TB_LQ 16u
typedef struct { int32_t cv; uint8_t type, acc, slid, pad; } tb_live_t;
static tb_live_t tb_lq[TB_LQ];
static volatile uint32_t tb_lq_w, tb_lq_r;
static void tb_live_put(uint8_t type, int32_t cv, int acc, int slid)
{
    tb_live_t *e = &tb_lq[tb_lq_w % TB_LQ];
    if (tb_lq_w - tb_lq_r >= TB_LQ) return;
    e->type = type; e->cv = cv; e->acc = (uint8_t)(acc != 0); e->slid = (uint8_t)(slid != 0);
    RING_PUBLISH();
    tb_lq_w = tb_lq_w + 1u;
}

/* v2.2 LIVE (tb303_live.c): the mutes (bit 0 the 303, 1 the drums, 2 GHOST), set by the main loop; the audio ramps each part
 * over one block (5.8 ms at 256 frames) before the mix. All unmuted and settled = not run: the output is v2.1.1's, bit for bit.
 * Outside tb303_render (the 590 score); 32-bit only (Q12 gains: |x| < 2^19 x 4096 fits). */
static volatile uint8_t tbl_mute V22_BSS;
#ifdef DINGHY_HOST
static uint32_t tbr_hot_h, tbr_seen_h;          /* host: RADIO's output meter (the firmware reads the I2S half) */
#endif
static struct { uint8_t sec0, pg0, thr, ease, frz, glo_dn, sv[3], set[3]; uint32_t glo_t0, seq_t0, ease_t; } tbl V22_BSS;   /* LIVE (main loop) */
/* v2.2 RADIO -> the screen: the visualizer's input (the animation hooks). One snapshot, written on core 0's main loop only (tb303_radio.c
 * tbr_service, every pass; on / off by tbr_start / tbr_stop). seq is odd while it is written: a reader elsewhere (core 1, see TBR_VIS_C1 in
 * tb303_large.c) copies it and keeps the copy only if seq was even and the same before and after. bar - sbar of slen: where the show is in
 * the section (sec: INTRO BUILD DROP BREAK OUTRO); cnt: the 16th counter (tbd.cnt); df: the model RADIO plays. */
typedef struct { volatile uint8_t seq; uint8_t on, inten, skip, sec, energy, genre, df; uint16_t bar, sbar, slen, cnt; } tbr_vis_t;
static tbr_vis_t tbrv V22_BSS;
static uint8_t tbr_mix V22_BSS, tbr_mixdirty V22_BSS;   /* v2.2.8 RADIO MIX: the page is up (FX in RADIO); a level changed since it was stored */
#ifndef TB_ROBOT
#define TB_ROBOT 1                               /* v2.2 robot DJ: RADIO's screen, both boards (-DTB_ROBOT=0 builds without it) */
#endif
#if TB_ROBOT
#include "tb303_robot.h"                         /* RADIO's screen (tb303_robot.c) */
#endif
static int tbr_title(char *b);
static int tbr_knob(int k, int32_t e);
static int32_t tbl_c[3] V22_BSS;                 /* the cut now (4096 - gain, Q12): 0 = playing */
__attribute__((noinline)) static void tb_live_gain(int32_t *out, uint32_t n)
{
    uint32_t c, i, st, mu = tbl_mute | ((tbl_mute >> 3) & 1u);   /* (v2.2.3: bit 3 = RADIO's 303 rest, the same ramp as LIVE's 303 mute) */
    for (c = 0; c < 3u; c++) {
        int32_t g = 4096 - tbl_c[c], g1 = ((mu >> c) & 1u) ? 0 : 4096, d = (g1 - g) / (int32_t)n, *x;
        if (g == 4096 && g1 == 4096) continue;
        x = c == 0u ? out : c == 1u ? tbd_bus : tbp_bus; st = c ? 1u : 2u;
        for (i = 0; i < n; i++) { g += d; x[i * st] = (x[i * st] * g) >> 12; }
        tbl_c[c] = 4096 - g1;
    }
}
/* ------------------------------------------------------------------ audio (ISR) */
/* noinline: the IRQ's own loop count stays the platform's; tb303_render is the scored synth root (ds-tools/ref_score_tb303.py) */
/* v1.4: the second core (tb303_drums.c drums_mix): 0 none tried, 1 did not start, 2 failed its self-test, 3 running,
 * 4 held (it once ran late: one core from then on) */
enum { TB_C2_NONE, TB_C2_NOSTART, TB_C2_FAILED, TB_C2_OK, TB_C2_HELD };
static uint8_t tb_c2;
static volatile uint32_t tb_c2_late, tb_c1_avg;
static volatile uint8_t tb_drums_c1;            /* this half's drums went to core 1 */
/* v1.4 order (bit-identical 303 to v1.3): the clock's ring, then one plan (stop / start requests, the live notes, the
 * sequencer, internal or following the MIDI clock: the 303's events and the drum hits at their offsets), then core 1
 * renders the drums while core 0 renders the 303, then the mix (DUCK, GATE, + drums, the soft limiter) */
__attribute__((noinline)) static void app_audio(int32_t *out, uint32_t n)
{
    int drums, pads, sh, work, c1 = 0;
    tbc_begin(fm1_ticks(), n);
    tbd_begin();
    tbp_begin();
    t101_begin();
    tb_plan_begin();
    tb_ev_off = 0;
    if (tb_stop_req) { tb_stop_req = 0; tbc.start_pend = tbc.cont_pend = 0; if (tbs.running) tb_seq_stop(); }
    if (tb_run_req) {
        tb_run_req = 0;
        if (tbc_follow()) { tbc.start_pend = 1; tbc.cont_pend = 0; tbc.pend_at = tbc.S; }   /* starts on the next clock */
        else tb_seq_start();
    }
    while (tb_lq_r != tb_lq_w) {
        const tb_live_t *e = &tb_lq[tb_lq_r % TB_LQ];
        if (!tbs.running) {
            if (e->type) tb_sq_note(e->cv, e->acc, e->slid);
            else tb_sq_gate_off();
        }
        tb_lq_r = tb_lq_r + 1u;
    }
    tbc_seq_plan(n);
    tb_plan_end();
    tbp_plan(n);
    drums = tbd_set.on || tbd.nh || tbd_any_voice();
    pads = tbp_active();
    sh = t101_active();
    t101_run = (uint8_t)sh;
    work = drums || pads || sh;
#ifndef DINGHY_HOST
#if TB_ROBOT                                    /* (robot: core 1 also takes the screen's plate rows, after any drums / pad; see tb303_robot.c) */
    rb_c0_done = 0; rb_c1_work = (uint8_t)work;
    if ((work || rb_c1_want) && tb_c2 == TB_C2_OK && fm1_cpu1_idle()) c1 = fm1_cpu1_run(rb_c1_job, n);
#else
    if (work && tb_c2 == TB_C2_OK) c1 = fm1_cpu1_run(tbd_job, n);
#endif
#endif
    tb_block_render(out, n);
#if TB_ROBOT
    rb_c0_done = 1;                             /* (core 1 stops at its next row: the wait below is a row at most) */
#ifdef DINGHY_HOST
    rb_c1_host();
#endif
#endif
#ifndef DINGHY_HOST
    if (c1 && fm1_cpu1_wait() != 0) { c1 = 0; tb_c2 = TB_C2_HELD; tb_c2_late++; }   /* (8 ms: held, one core from now) */
#if TB_ROBOT
    if (c1 && !work) c1 = 0;                    /* (a robot-only job: no drums / pad this block) */
#endif
    if (c1) { tb_c1_avg += ((int32_t)tbd_c1_ticks - (int32_t)tb_c1_avg) / 16; if (tbd_c1_ticks > tbd_c1_max) tbd_c1_max = tbd_c1_ticks; }   /* (v2.2: + the peak) */
#endif
    if (work && !c1) tbd_job(n);              /* drums and/or pads on core 0 (tbd_job is a no-pad drums_mix when pad is off) */
    tb_drums_c1 = (uint8_t)c1;
    if (tbl_mute | tbl_c[0] | tbl_c[1] | tbl_c[2]) tb_live_gain(out, n);   /* v2.2 LIVE mutes (not run when all play) */
    tb_mix(out, tbd_bus, n, drums, pads, sh);
    tbd_end(n);
    t101_end(n);
#ifdef DINGHY_HOST
    { uint32_t i; for (i = 0; i < n; i++) { int32_t o = out[2u * i]; tbr_seen_h++; tbr_hot_h += (o >= 32000 || o <= -32000); } }   /* (RADIO's output meter) */
    tb_host_fr += n;
#endif
}
#ifndef DINGHY_HOST
static volatile uint32_t tb_c2_test;
static void tb_c2_selftest(uint32_t seed) { uint32_t i, x = seed; for (i = 0; i < 1000u; i++) x = x * 1664525u + 1013904223u; tb_c2_test = x; }
/* at power-on, before the audio (platform.c fm1_cstart, APP_CORE2_BOOT; as P-Vox / FORM 1.3): core 1 started with the
 * PC limits open, then a self-test job; anything wrong: one core (the drums on core 0) */
static void tb_core2_boot(void)
{
    uint32_t i, x = 20261126u;
    fm1_guard_pc_open();
    if (fm1_cpu1_start() != 0) { fm1_guard_enable(FM1_GUARD_PC); tb_c2 = TB_C2_NOSTART; return; }
    fm1_guard_enable(FM1_GUARD_PC);
    for (i = 0; i < 1000u; i++) x = x * 1664525u + 1013904223u;
    tb_c2_test = 0;
    if (!fm1_cpu1_run(tb_c2_selftest, 20261126u) || fm1_cpu1_wait() != 0 || tb_c2_test != x) { fm1_cpu1_hold(); tb_c2 = TB_C2_FAILED; return; }
    tb_c2 = TB_C2_OK;
}
#endif

/* ------------------------------------------------------------------ helpers */
static void ui_message(const char *m) { ui_msg = m; ui_msg_until = fm1_ms + 1500u; ui_dirty |= 1;
#ifdef DINGHY_HOST
    printf("ui: %s\n", m);
#endif
}
static uint8_t ui_edit_pat(void) { return tbs.running ? tbs.cur_pat : (tb_bank.cur < TB_NPAT ? tb_bank.cur : 0); }
__attribute__((minsize)) static tb_pat_t *ui_pat(void) { return &tb_bank.pat[ui_edit_pat()]; }
static void ui_pop(uint8_t id);
static int8_t tbl_sw V22_BSS;                    /* v2.2 LIVE B SWEEP (shown 0..127, 64 = none): CUTOFF + tbl_sw on a copy; the saved knob is untouched */
__attribute__((minsize)) static void tb_publish(void)
{
    if (tbl_sw) {
        uint8_t t[TBK_N];
        int c = (int)kn[TBK_CUTOFF] + tbl_sw;
        memcpy(t, kn, sizeof t);
        t[TBK_CUTOFF] = (uint8_t)(c < 0 ? 0 : c > 127 ? 127 : c);
        tb_coef_publish(t);
    } else tb_coef_publish(kn);
    ui_dirty |= 3;
}

static int pitch_ix_of(const tb_pat_t *p, uint32_t step) { return tb_pitch_index(p, step); }
/* step edits keep each step's pitch: a step that becomes a NOTE inserts its entry, one that stops being a NOTE
   removes it (CHOICE: the 303 keeps TIME and PITCH apart; here the editor keeps them in step) */
__attribute__((minsize)) static void step_set_time(tb_pat_t *p, uint32_t step, uint8_t t, uint8_t pe)
{
    ui_unsaved = 1;
    int k;
    uint32_t i;
    if (p->time[step] == t) return;
    if (p->time[step] == TB_NOTE) {             /* remove its pitch */
        k = pitch_ix_of(p, step);
        for (i = (uint32_t)k; i < 15u; i++) p->pitch[i] = p->pitch[i + 1u];
        p->pitch[15] = TB_NOTE_DEF;
    }
    p->time[step] = t;
    if (t == TB_NOTE) {                         /* insert one */
        k = pitch_ix_of(p, step);
        for (i = 15u; i > (uint32_t)k; i--) p->pitch[i] = p->pitch[i - 1u];
        p->pitch[k] = pe;
    }
}
__attribute__((minsize)) static int32_t semis_cv(int32_t s) { if (s < -24) s = -24; if (s > 36) s = 36; return TB_CV_LOWC_Q16 + s * 65536 / 12; }
__attribute__((minsize)) static uint8_t semis_pitch(int32_t s, int acc)
{
    int32_t o, k;
    if (s < -12) s = -12;
    if (s > 24) s = 24;
    o = (s + 12) / 12; k = (s + 12) % 12;
    if (o == 3) { o = 2; k = 12; }
    return TBP_MAKE((uint32_t)k, (uint32_t)o, acc, 0);
}

/* ------------------------------------------------------------------ parameters */
__attribute__((minsize)) static int param_get(uint8_t id)
{
    tb_pat_t *p = ui_pat();
    if (id < TBK_N) return kn[id];
    if (id >= TBX_DLYTIME && id <= TBX_EQ9) return (&tbfx_set.time)[id - TBX_DLYTIME];   /* v2.0: DELAY, REVERB, EQ bands */
    if (id >= TBX_GLEVEL && id <= TBX_GEDIT) return tbp_pget(id - TBX_GLEVEL + 1u);     /* v2.1: GHOST */
    if (id >= TBX_H0 && id <= TBX_HEND) return t101_pget(id - TBX_H0);                  /* v2.2.9: SH-101 */
    switch (id) {
    case TBX_TEMPO: return tb_bpm;
    case TBX_STEPS: return p->len;
    case TBX_TRIP: return p->trip;
    case TBX_PAT: return tb_bank.next < TB_NPAT ? tb_bank.next : ui_edit_pat();
    case TBX_GSCALE: return tb_gen.scale;
    case TBX_GROOT: return tb_gen.root;
    case TBX_GDENS: return tb_gen.dens;
    case TBX_GOCT: return tb_gen.oct;
    case TBX_GACC: return tb_gen.acc;
    case TBX_GSLD: return tb_gen.sld;
    case TBX_GTIE: return tb_gen.tie;
    case TBX_GLEN: return tb_gen.len;
    case TBX_KBOCT: return ui_kboct;
    case TBX_LIVEACC: return ui_liveacc;
    case TBX_PAL: return ui_pal;
    case TBX_EPAD: return tb_evo_pad;
    case TBX_EQON: return tbfx_set.eq_on;
    case TBX_COMP: return tbfx_set.comp;
    case TBX_LSWEEP: return tbl_sw + 64;
    case TBX_EVO: return tb_evo_on;
    case TBX_ENOTES: return tb_evo_notes;
    case TBX_EAUTO: return tb_evo_auto;
    case TBX_MIDICH: return ui_midich;
    /* v1.4 drums */
    case TBX_DPAT: return tbd_set.pat;
    case TBX_DLEVEL: return tbd_set.level;
    case TBX_DTUNE: return tbd_set.tune + 12;
    case TBX_DDECAY: return tbd_set.decay;
    case TBX_DCHANGE: return tbd_set.change;
    case TBX_DEVERY: return tbd_set.every;
    case TBX_DMUTATE: return tbd_set.mutate;
    case TBX_DPOOL: return tbd_set.pool;
    case TBX_DSWING: return tbd_set.swing;
    case TBX_DBUSY: return tbd_set.busy;
    case TBX_DFILL: return tbd_set.fill;
    case TBX_DSTYLE: return tbd_set.style;
    case TBX_DDENS: return tbd_set.dens;
    case TBX_DSURP: return tbd_set.surprise;
    case TBX_DLOCK: return tbd_set.lock;
    case TBX_DDRIVE: return tbd_set.drive;
    case TBX_DDUCK: return tbd_set.duck;
    case TBX_DPDUCK: return tbd_set.pduck;
    case TBX_DKDRV: return tbd_set.kdrv;
    case TBX_DGATE: return tbd_set.gate;
    case TBX_DLANE: return ui_dlane;
    case TBX_DLST: return tbd_set.lst[ui_dlane & 7u];
    case TBX_DKEYS: return tbd_set.perf;
    case TBX_DSTEP: return ui_dstep;
    case TBX_DCHANCE: return tbd_set.pat ? 0 : (int)tbd_cell(tbd_uch[ui_edit_pat()].c[ui_dlane & 7u], ui_dstep & 15u);
    case TBX_DONPLAY: return tbd_set.onplay;
    case TBX_DLLEVEL: return tbd_set.lane[ui_dlane & 7u].level;
    case TBX_DLTUNE: return tbd_set.lane[ui_dlane & 7u].tune + 12;
    case TBX_DLDECAY: return tbd_set.lane[ui_dlane & 7u].decay;
    case TBX_DLSMP: return tbd_set.lane[ui_dlane & 7u].smp;
    case TBX_CLOCK: return tbc_mode;
    }
    return 0;
}
__attribute__((minsize)) static void pattern_select(int v)
{
    if (v < 0) v = 0;
    if (v > (int)TB_NPAT - 1) v = TB_NPAT - 1;
    tb_evo_ready = 0; tb_evo_have_undo = 0;     /* a slot change drops a queued evolve and the undo */
    if (tbs.running) { tb_bank.next = (uint8_t)v == tbs.cur_pat ? 0xFF : (uint8_t)v; ui_message(tb_bank.next == 0xFF ? "QUEUE CLEARED" : "QUEUED: AT PATTERN END"); }
    else { tb_bank.cur = (uint8_t)v; tb_bank.next = 0xFF; }
    ui_dirty |= 7;
}
__attribute__((minsize)) static void param_set(const tb_param_t *pp, int v)
{
    tb_pat_t *p = ui_pat();
    uint8_t id = pp->id;
    ui_pop(id);
    if (id == TBX_TEMPO) { if (v < 40) v = 40; if (v > 300) v = 300; tb_bpm = (uint16_t)v; ui_dirty |= 3; return; }
    if (v < pp->lo) v = pp->lo;
    if (v > pp->hi) v = pp->hi;
    if (id < TBK_N) { kn[id] = (uint8_t)v; tb_publish(); return; }
    if (id >= TBX_DLYTIME && id <= TBX_EQ9) { (&tbfx_set.time)[id - TBX_DLYTIME] = (uint8_t)v; tbfx_dirty = 1; ui_dirty |= 7; return; }   /* v2.0 */
    if (id >= TBX_GLEVEL && id <= TBX_GEDIT) { tbp_pset(id - TBX_GLEVEL + 1u, v); ui_dirty |= 7; return; }   /* v2.1 GHOST */
    if (id >= TBX_H0 && id <= TBX_HEND) { t101_pset(id - TBX_H0, v); ui_unsaved = 1; ui_dirty |= 7; return; }   /* v2.2.9 SH-101 */
    switch (id) {
    case TBX_STEPS: p->len = (uint8_t)v; if (p->trip && p->len > 15u) p->len = 15; break;
    case TBX_TRIP: p->trip = (uint8_t)v; if (p->trip && p->len > 15u) p->len = 15; break;
    case TBX_PAT: pattern_select(v); return;
    case TBX_GSCALE: tb_gen.scale = (uint8_t)v; break;
    case TBX_GROOT: tb_gen.root = (uint8_t)v; break;
    case TBX_GDENS: tb_gen.dens = (uint8_t)v; break;
    case TBX_GOCT: tb_gen.oct = (uint8_t)v; break;
    case TBX_GACC: tb_gen.acc = (uint8_t)v; break;
    case TBX_GSLD: tb_gen.sld = (uint8_t)v; break;
    case TBX_GTIE: tb_gen.tie = (uint8_t)v; break;
    case TBX_GLEN: tb_gen.len = (uint8_t)v; break;
    case TBX_KBOCT: ui_kboct = (uint8_t)v; break;
    case TBX_LIVEACC: ui_liveacc = (uint8_t)v; break;
    case TBX_PAL: ui_pal = (uint8_t)v; palette_set(ui_pal); ui_dirty |= 7; break;
    case TBX_EPAD: tb_evo_pad = (uint8_t)(v != 0); break;
    case TBX_EQON: tbfx_set.eq_on = (uint8_t)v; tbfx_dirty = 1; ui_dirty |= 1; break;
    case TBX_COMP: tbfx_set.comp = (uint8_t)v; ui_dirty |= 1; break;
    case TBX_LSWEEP: tbl_sw = (int8_t)(v - 64); tb_publish(); break;
    case TBX_EVO: tb_evo_on = (uint8_t)(v != 0); tb_evo_wraps = 0; if (!tb_evo_on) tb_evo_ready = 0; ui_dirty |= 1; break;
    case TBX_ENOTES: tb_evo_notes = (uint8_t)(v < 1 ? 1 : v > 4 ? 4 : v); break;
    case TBX_EAUTO: tb_evo_auto = (uint8_t)(v > 3 ? 0 : v); tb_evo_wraps = 0; break;
    case TBX_MIDICH: ui_midich = (uint8_t)v; break;
    /* v1.4 drums: heard from the next beat (PATTERN, as P-Vox) or at once */
    case TBX_DPAT: tbd_set.pat = (uint8_t)v; tbd.wgen = 0; tbd.reload = 1; break;
    case TBX_DLEVEL: tbd_set.level = (uint8_t)v; break;
    case TBX_DTUNE: tbd_set.tune = (int8_t)(v - 12); break;
    case TBX_DDECAY: tbd_set.decay = (uint8_t)v; break;
    case TBX_DCHANGE: tbd_set.change = (uint8_t)v; break;
    case TBX_DEVERY: tbd_set.every = (uint8_t)v; break;
    case TBX_DMUTATE: tbd_set.mutate = (uint8_t)v; break;
    case TBX_DPOOL: tbd_set.pool = (uint8_t)v; break;
    case TBX_DSWING: tbd_set.swing = (uint8_t)v; break;
    case TBX_DBUSY: tbd_set.busy = (uint8_t)v; break;
    case TBX_DFILL: tbd_set.fill = (uint8_t)v; break;
    case TBX_DSTYLE: tbd_set.style = (uint8_t)v; break;
    case TBX_DDENS: tbd_set.dens = (uint8_t)v; break;
    case TBX_DSURP: tbd_set.surprise = (uint8_t)v; break;
    case TBX_DLOCK: tbd_set.lock = (uint8_t)v; break;
    case TBX_DDRIVE: tbd_set.drive = (uint8_t)v; break;
    case TBX_DDUCK: tbd_set.duck = (uint8_t)v; break;
    case TBX_DPDUCK: tbd_set.pduck = (uint8_t)v; break;
    case TBX_DKDRV: tbd_set.kdrv = (uint8_t)v; break;
    case TBX_DGATE: tbd_set.gate = (uint8_t)v; break;
    case TBX_DLANE: ui_dlane = (uint8_t)v; break;
    case TBX_DLST: tbd_set.lst[ui_dlane & 7u] = (uint8_t)v; break;
    case TBX_DKEYS: tbd_set.perf = (uint8_t)v; break;
    case TBX_DSTEP: ui_dstep = (uint8_t)v; break;
    case TBX_DCHANCE: {
        uint32_t pp = ui_edit_pat(), l = ui_dlane & 7u;
        (void)tbd_edit_user(pp);
        tbd_uch[pp].c[l] = tbd_put(tbd_uch[pp].c[l], ui_dstep & 15u, (uint32_t)v);
        tbd_edit_done(pp);
    } break;
    case TBX_DONPLAY: tbd_set.onplay = (uint8_t)v; if (!v) tbd_restore(); break;
    case TBX_DLLEVEL: tbd_set.lane[ui_dlane & 7u].level = (uint8_t)v; break;
    case TBX_DLTUNE: tbd_set.lane[ui_dlane & 7u].tune = (int8_t)(v - 12); break;
    case TBX_DLDECAY: tbd_set.lane[ui_dlane & 7u].decay = (uint8_t)v; break;
    case TBX_DLSMP: tbd_set.lane[ui_dlane & 7u].smp = (uint8_t)v; tbd_audition(ui_dlane & 7u, 2); break;
    case TBX_CLOCK: tbc_mode = (uint8_t)v; break;
    default: return;                            /* (read-only) */
    }
    ui_dirty |= 6;
}
__attribute__((minsize)) static void param_turn(const tb_param_t *pp, int32_t e)
{
    int step = (pp->fmt == FMT_NUM || pp->fmt == FMT_TUNE) && pp->hi > 100 ? 1 : 1;
    if (pp->id == TBX_NONE) return;
    param_set(pp, param_get(pp->id) + e * step);
}
static void sk_cpy(char *d, const char *s, uint32_t n);
__attribute__((minsize)) static void sk_dpat_name(char *b, uint32_t v);
static void tb_ro_text(uint8_t id, char *b);
static const char *const NOTE_NAME[13] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B", "C"};
static void u2s(char *b, int v)                 /* small itoa, signed */
{
    char t[12];
    int n = 0, neg = v < 0;
    uint32_t u = neg ? (uint32_t)-v : (uint32_t)v;
    do { t[n++] = (char)('0' + u % 10u); u /= 10u; } while (u);
    if (neg) *b++ = '-';
    while (n) *b++ = t[--n];
    *b = 0;
}
__attribute__((minsize)) static void param_text(const tb_param_t *pp, char *b)
{
    int v = param_get(pp->id);
    static const char *const MUF[] = {"OFF", "SOFT", "HARD"}, *const SWP[] = {"FAST", "NORMAL", "SLOW"},
                             *const ACS[] = {"OFF+HI RES", "ON+HI RES", "ON NORMAL"};
    b[0] = 0;
    switch (pp->fmt) {
    case FMT_NUM: u2s(b, v); break;
    case FMT_BASS: if (tb_bass_on) u2s(b, v); else { s_cpy(b, "OFF "); u2s(b + 4, v); } break;   /* v1.5: OFF keeps the amount */
    case FMT_WAVE: s_cpy(b, v ? "SQUARE" : "SAW"); break;
    case FMT_OFFON: s_cpy(b, v ? "ON" : "OFF"); break;
    case FMT_MUF: s_cpy(b, MUF[v % 3]); break;
    case FMT_SWEEP: s_cpy(b, SWP[v % 3]); break;
    case FMT_ACCSW: s_cpy(b, ACS[v % 3]); break;
    case FMT_SCALE: s_cpy(b, TB_SCALE_NAME[v % TBS_N]); break;
    case FMT_ROOT: s_cpy(b, NOTE_NAME[v % 12]); break;
    case FMT_PCT: u2s(b, v); s_cat(b, "%"); break;
    case FMT_BPM: u2s(b, v); break;
    case FMT_TUNE: { int c = (v - 64) * 700 / 64; if (c > 0) { b[0] = '+'; u2s(b + 1, c); } else u2s(b, c); s_cat(b, "C"); } break;
    case FMT_MODEL: s_cpy(b, v ? "DEVILFISH" : "ORIGINAL"); break;
    case FMT_PAT: u2s(b, v + 1); if (tb_bank.next < TB_NPAT) s_cat(b, " NEXT"); break;
    case FMT_SOCT: s_cpy(b, v == 0 ? "DOWN" : v == 1 ? "MID" : "UP"); break;
    case FMT_PAL: s_cpy(b, PALETTES[v % NPALETTES].name); break;
    case FMT_CH: if (v) u2s(b, v); else s_cpy(b, "OMNI"); break;
    /* v1.4 */
    case FMT_DPAT:
        if (!v) { s_cpy(b, "USER "); u2s(b + 5, ui_edit_pat() + 1); }
        else sk_dpat_name(b, (uint32_t)v);
        break;
    case FMT_SEMI: if (v > 12) { b[0] = '+'; u2s(b + 1, v - 12); } else u2s(b, v - 12); break;
    case FMT_DDEC: u2s(b, v - 64); if (v == 64) s_cpy(b, "AS SET"); break;
    case FMT_CHANGE: { static const char *const T[] = {"OFF", "NEXT", "RANDOM", "GEN"}; s_cpy(b, T[v & 3]); } break;
    case FMT_EVERY: if (!v) s_cpy(b, "PATTERN"); else { u2s(b, 4 << (v - 1)); s_cat(b, " BARS"); } break;
    case FMT_MUTATE: { static const char *const T[] = {"OFF", "SHIFT", "MORPH"}; s_cpy(b, T[v % 3]); } break;
    case FMT_POOL: if (v >= 11) s_cpy(b, "ALL 48"); else { s_cpy(b, "1-"); u2s(b + 2, v + 2); } break;
    case FMT_BUSY: { static const char *const T[] = {"OFF", "HALF", "AS IS", "8THS", "16THS"}; s_cpy(b, T[v % 5]); } break;
    case FMT_FILL: { static const char *const T[] = {"OFF", "ROLL", "TOMS", "AUTO"}; s_cpy(b, T[v & 3]); } break;
    case FMT_STYLE: if (!v) s_cpy(b, "AUTO"); else s_cpy(b, TBD_GENRE_NAME[(v - 1) & 3]); break;
    case FMT_DENS: { static const char *const T[] = {"SPARSE", "LOW", "MID", "HIGH", "FULL"}; s_cpy(b, T[v % 5]); } break;
    case FMT_GATE: { static const char *const T[] = {"OFF", "1/16", "1/8"}; s_cpy(b, T[v % 3]); } break;
    case FMT_LANE: u2s(b, v + 1); s_cat(b, " "); s_cat(b, TBD_LANE_NAME[v & 7]); break;
    case FMT_LST: { static const char *const T[] = {"PLAY", "MUTE", "SOLO"}; s_cpy(b, T[v % 3]); } break;
    case FMT_STEP: u2s(b, v + 1); break;
    case FMT_CHANCE: { static const char *const T[] = {"100%", "75%", "50%", "25%"}; s_cpy(b, T[v & 3]); } break;
    case FMT_LDEC: if (v >= 127) s_cpy(b, "NATURAL"); else u2s(b, v); break;
    case FMT_SMP:                               /* 0 AUTO (+ the genre's sound now), 1.. a sound */
        if (v == 0 || v > (int)TBD_NSMP) { s_cpy(b, "AUTO "); sk_cpy(b + 5, TBD_SMP[tbd_lane_smp(ui_dlane)].name, 9); }
        else sk_cpy(b, TBD_SMP[v - 1].name, 14);
        break;
    case FMT_CLOCK: { static const char *const T[] = {"INT", "EXT", "AUTO"}; s_cpy(b, T[v % 3]); } break;
    case FMT_RO: tb_ro_text(pp->id, b); break;
    case FMT_GLIST: s_cpy(b, tbp_list(pp->id - TBX_GLEVEL + 1u, v)); break;   /* v2.1 GHOST: MOOD, COLOR, LOOPS, LINE, SHAPE, EDIT */
    case FMT_OFFNUM: if (!v) s_cpy(b, "OFF"); else u2s(b, v); break;
    case FMT_PEVERY: { static const char *const T[] = {"1/8T", "1/8", "1/8.", "1/4T", "1/4", "1/4.", "1/2T", "1/2 BAR", "1/2.", "1 BAR", "2 BARS", "4 BARS"}; s_cpy(b, T[v % TBP_EV_N]); } break;
    case FMT_NOTES: u2s(b, (int)(v < 1u ? 1u : v > 4u ? 4u : v)); break;
    case FMT_AUTO: { static const char *const T[] = {"OFF", "4 BARS", "8 BARS", "16 BARS"}; s_cpy(b, T[v & 3u]); } break;
    case FMT_DDIV: s_cpy(b, TB_DD_NAME[v % TB_DD_N]); break;
    case FMT_DB: if (v > 12) { b[0] = '+'; u2s(b + 1, v - 12); } else u2s(b, v - 12); s_cat(b, " DB"); break;
    case FMT_HTXT: s_cpy(b, t101_text(pp->id - TBX_H0, v)); break;   /* v2.2.9 SH-101 lists */
    case FMT_SWEEPO: if (v > 64) { b[0] = '+'; u2s(b + 1, v - 64); } else u2s(b, v - 64); break;
    default: break;
    }
}

/* ------------------------------------------------------------------ screen: the HV-303 panel skins (tb303_skin.c) */
#include "tb303_skin.c"
static uint8_t ui_pop_id SK_BSS;                 /* (parameter id + 1; 0 = none) */
static uint32_t ui_pop_until SK_BSS;
static void ui_pop(uint8_t id) { ui_pop_id = (uint8_t)(id + 1u); ui_pop_until = fm1_ms + 1200u; }
static const tb_param_t TB_P_TEMPO = {"TEMPO", TBX_TEMPO, 0, 0, FMT_BPM}, TB_P_VOL = {"VOLUME", TBK_VOLUME, 0, 127, FMT_NUM};
static const tb_param_t *param_find(uint8_t id)
{
    uint32_t pg, i;
    if (id == TBX_TEMPO) return &TB_P_TEMPO;
    if (id == TBK_VOLUME) return &TB_P_VOL;
    for (pg = 0; pg < PG_N; pg++)
        for (i = 0; i < 4u; i++)
            if (PG_PARAM[pg][i].id == id) return &PG_PARAM[pg][i];
    return 0;
}
static void sk_cpy(char *d, const char *s, uint32_t n) { uint32_t i = 0; while (s[i] && i + 1u < n) { d[i] = s[i]; i++; } d[i] = 0; }
__attribute__((noinline)) static void sk_dpat_name(char *b, uint32_t v)   /* a factory drum pattern: ACID 1 .. TRANCE 12 */
{
    s_cpy(b, TBD_GENRE_NAME[((v - 1u) / TBD_NFAC) & 3u]); s_cat(b, " "); u2s(b + s_len(b), (int)((v - 1u) % TBD_NFAC) + 1);
}
__attribute__((minsize)) static void u2s_pct(char *b, uint32_t num, uint32_t den) { u2s(b, den ? (int)((num * 100u + den / 2u) / den) : 0); s_cat(b, "%"); }
/* the SYSTEM page: CPU per core (the block timer: the share of the 5.8 ms half), the cores, the clock input */
__attribute__((minsize)) static void tb_ro_text(uint8_t id, char *b)
{
    b[0] = 0;
    switch (id) {
    case TBX_CPU0:
#ifndef DINGHY_HOST
        u2s_pct(b, (uint32_t)bt.avg_all, BT_DEADLINE_US * 24u); s_cat(b, " MAX ");
        u2s_pct(b + s_len(b), bt.max_all, BT_DEADLINE_US * 24u);
#else
        s_cpy(b, "(HOST)");
#endif
        break;
    case TBX_CPU1:
        if (tb_c2 != TB_C2_OK) s_cpy(b, "OFF");
        else if (!tb_drums_c1) s_cpy(b, "IDLE");
        else { u2s_pct(b, tb_c1_avg, BT_DEADLINE_US * 24u); s_cat(b, " MAX "); u2s_pct(b + s_len(b), tbd_c1_max, BT_DEADLINE_US * 24u); }   /* v2.2: core 1's peak too */
        break;
    case TBX_CORES:
        s_cpy(b, tb_c2 == TB_C2_OK ? "2 CORES" : tb_c2 == TB_C2_HELD ? "1 CORE LATE" : tb_c2 == TB_C2_NONE ? "1 CORE" : "1 CORE FAIL");
        break;
    case TBX_EXTIN:
        if (tbc_follow() && tbc.T > 0) { uint32_t x = tbc_bpm_x10(); s_cpy(b, "EXT "); u2s(b + 4, (int)(x / 10u)); s_cat(b, "."); u2s(b + s_len(b), (int)(x % 10u)); }
        else if (tbc_mode == TBC_EXT) s_cpy(b, "EXT: WAITING");
        else s_cpy(b, "INT");
        break;
    }
}
__attribute__((minsize)) static int sk_ext(void) { return tbc_mode != TBC_INT && tbc_follow() && tbc.T > 0; }
__attribute__((minsize)) static uint32_t sk_bpm(void) { return sk_ext() ? (tbc_bpm_x10() + 5u) / 10u : tb_bpm; }
/* the drum grid: the programmed pattern (DRUM STEP: what it edits) or the playing copy; 1 hit, 2 ghost, |4 accent,
 * |8 a chance below 100 % */
__attribute__((minsize)) static void sk_drum_steps(uint8_t *st, int programmed)
{
    uint32_t l = ui_dlane & 7u, i, w, ch = 0;
    if (!programmed) w = tbd.wp.v[l];
    else if (tbd_set.pat) w = TBD_FAC[tbd_set.pat - 1u].v[l];
    else { w = tbd_user[ui_edit_pat()].v[l]; ch = tbd_uch[ui_edit_pat()].c[l]; }
    for (i = 0; i < 16u; i++) {
        uint32_t v = tbd_cell(w, i);
        st[i] = (uint8_t)((v == 1u ? 2u : v ? 1u : 0u) | (v == 3u ? 4u : 0u) | (tbd_cell(ch, i) ? 8u : 0u));
    }
}
__attribute__((minsize)) static void sk_step_code(const tb_pat_t *p, uint32_t i, uint8_t *code, uint8_t *pe_out)
{
    uint8_t t = p->time[i], c = (uint8_t)(t == TB_NOTE ? 1u : t == TB_TIE ? 2u : 0u);
    int k = pitch_ix_of(p, i);
    *pe_out = 0;
    if (t == TB_NOTE && k >= 0) { uint8_t pe = p->pitch[k & 15]; *pe_out = pe; if (pe & TBP_ACC) c |= 4u; if (pe & TBP_SLD) c |= 8u; }
    if (i >= tb_len(p)) c |= 0x80u;
    *code = c;
}
/* the overlay title, fitted to the screen's 23 characters (sk_mid.title[24]; SKF_S is ~9.7 px a character on the
 * 226 px line). v1.4: the suffix (REC/PLAY, the pattern, EXT) is kept whole; to fit, " PLAY" goes first, then a
 * leading "DRUM " (PERFORM: "PERF"), and only then is the page name cut. (v1.3 wrote "SETUP  v1.3-3030 PLAY P16" into a 24-byte buffer:
 * 26 bytes, a 2-byte stack overrun on the SETUP page while playing patterns 10..16; fixed here.) */
/* v2.1: the live chord name for the GHOST title (uppercase font: "-" = minor, "MA7" = major 7th; QUARTAL shows as SUS) */
__attribute__((noinline, minsize)) static void tbp_chord_name(char *b)
{
    uint32_t c = tbg_e.color % 6u, r = tbg_pc(tbg_deg, 0), t = (tbg_pc(tbg_deg, TBG_CS[c][1]) + 12u - r) % 12u;
    s_cpy(b, NOTE_NAME[r]);
    s_cat(b, t == 3u ? "-" : t == 4u ? "" : "SUS");
    if ((0x26u >> c) & 1u) { if ((tbg_pc(tbg_deg, 6) + 12u - r) % 12u == 11u) s_cat(b, "MA"); s_cat(b, c == 1u ? "7" : c == 2u ? "9" : "13"); }
}
#define TB_TITLE_MAX 23u
/* v2.2.5: the page plate = NAME [n/m] [state] SUFFIX, at most TB_TITLE_MAX characters; the suffix is " REC P3" / " PLAY P3" / " P3", then "*" (unsaved) and " EXT".
 * When it is too long, parts go in this order, each whole (nothing is ever cut in the middle of a word):
 *   1. " PLAY P3" -> " P3"   2. the page counter "2/5" (STEP EDIT keeps its step "4/16")   3. the long name -> PG_SHORT   4. " FROZEN" -> " FRZ"
 *   5. the state word (OFF, ON, BREAK, the chord, the SETUP version); the drum lane (MUTE / STEP / DRUM + lane) stays.
 * The longest suffix is " REC P16* EXT" (13), so every name left after step 3 is at most 10 characters (host check: tb_title_check, every page and state). */
static int pg_ctr(uint32_t pg, uint32_t *n, uint32_t *m)   /* the page's place in its section (the five sections that show a counter) */
{
    uint32_t sec;
    for (sec = 0; sec <= SEC_FX; sec++)
        if (pg - SEC_FIRST[sec] < SEC_N[sec]) { *n = pg - SEC_FIRST[sec] + 1u; *m = SEC_N[sec]; return 1; }
    return 0;
}
__attribute__((minsize)) static void tb_title(char *b, int ext)          /* b: 48 bytes; out: <= TB_TITLE_MAX characters */
{
    char ct[12], st[16], suf[20];
    const char *nm = PG_NAME[ui_page];
    uint32_t n, m, lane = ui_page == PG_PERF || ui_page == PG_DSTEP || ui_page == PG_DLANE;
    if (tbr_title(b)) return;                   /* v2.2 "RADIO 3 DROP 5/16" */
    ct[0] = st[0] = 0;
    if (ui_page == PG_STEP) { ct[0] = ' '; u2s(ct + 1, (int)ui_cursor + 1); s_cat(ct, "/"); u2s(ct + s_len(ct), (int)tb_len(ui_pat())); }   /* the step: "EDIT NOTES 4/16" */
    else if (pg_ctr(ui_page, &n, &m)) { ct[0] = ' '; u2s(ct + 1, (int)n); s_cat(ct, "/"); u2s(ct + s_len(ct), (int)m); }
    if (ui_page >= PG_DF1 && ui_page <= PG_DF2 && !kn[TBK_MODEL]) s_cpy(st, " OFF");   /* (ORIGINAL: they act in DEVILFISH only; BASS on the third page acts in both) */
    if (ui_page == PG_DRUMS) s_cpy(st, tbd_set.on ? " ON" : " OFF");
    if (ui_page == PG_DDRIFT) s_cpy(st, tbd_set.drift ? " ON" : " OFF");
    if (ui_page == PG_PAD1) { if (!tbp_set.on) s_cpy(st, " OFF"); else if (tbg_have) { s_cpy(st, " "); tbp_chord_name(st + 1); } }   /* GHOST's live chord: "PAD PLAY 1/4 C-7" */
    if ((ui_page == PG_PAD2 || (TBG_FULL && ui_page == PG_PAD4 + 1)) && tbg_frz) s_cpy(st, " FROZEN");
    if (ui_page >= PG_DELAY && ui_page <= PG_EQ3 && !(ui_page == PG_DELAY ? tbfx_set.mix : ui_page == PG_REVERB ? tbfx_set.s303 | tbfx_set.spad : tbeq_live()))
        s_cpy(st, " OFF");                                         /* v2.0: MIX 0 / both sends 0 / EQ flat or OFF */
    if (ui_page == PG_GROOVE && tbd.brk) s_cpy(st, tbd.brk == 1u ? " BREAK" : " BUILD");
    if (lane) { s_cpy(st, " "); s_cat(st, TBD_LANE_NAME[ui_dlane & 7u]); }
    if (ui_page == PG_SETUP) { s_cpy(st, " v"); s_cat(st, APP_VER); }
    s_cpy(suf, ui_rec ? " REC P" : tbs.running ? " PLAY P" : " P");
    u2s(suf + s_len(suf), ui_edit_pat() + 1);
    if (ui_unsaved) s_cat(suf, "*");
    if (ext) s_cat(suf, " EXT");
#define TB_FIT() (s_len(nm) + s_len(ct) + s_len(st) + s_len(suf) <= TB_TITLE_MAX)
    if (!TB_FIT() && !ui_rec && tbs.running) s_cpy(suf, suf + 5);   /* " PLAY P3" -> " P3" */
    if (!TB_FIT() && ui_page != PG_STEP) ct[0] = 0;
    if (!TB_FIT() && PG_SHORT[ui_page]) nm = PG_SHORT[ui_page];
    if (!TB_FIT() && ui_page == PG_PAD2 && st[1] == 'F') s_cpy(st, " FRZ");
    if (!TB_FIT() && !lane) st[0] = 0;
#undef TB_FIT
    s_cpy(b, nm); s_cat(b, ct); s_cat(b, st); s_cat(b, suf);
}
/* v2.2.5: the hint line under the cells (LARGE skin, the lettering band): what SEL / REC do on this page; b: 32 bytes, "" = none */
__attribute__((minsize)) static void tb_hint(char *b)
{
    const char *h = PG_HINT[ui_page];
    b[0] = 0;
    if (ui_sec == SEC_LIVE || tbrv.on) return;  /* (LIVE and RADIO draw the band themselves) */
#if TB_KEYS101
    if (ui_keys101) h = ui_page == PG_SH1 ? "KEYS 101 ~ ON OFF" : ui_page == PG_SH2 ? "KEYS 101 ~ NEW" : "KEYS 101";   /* v2.2.13: always shown while the keys play the 101 */
    else
#endif
    if (ui_page == PG_DF1 || ui_page == PG_DF2) h = kn[TBK_MODEL] ? "~ ORIGINAL" : "~ DEVILFISH ON";
    else if (ui_page == PG_GEN3) h = tb_evo_on ? (BOARD_SMK37 ? "~ EVOLVE" : "~ EVOLVE  REC UNDO") : "~ NEW  REC UNDO";   /* (SMK-37: SCALE is wider) */
    else if (ui_page == PG_STEP) h = ui_rec ? (BOARD_SMK37 ? "~ REST SEQ TIE" : "KEYS ~ REST SEQ TIE") : "SEQ PAGE REC RECORD";
#if TBG_FULL
    else if (ui_page == PG_PAD6) h = tbp_set.edit ? "~ COPY B TO A" : "~ COPY A TO B";
#endif
    if (!h) return;
    for (; *h; h++) {
        if (*h == '~') s_cat(b, BOARD_SMK37 ? "SCALE" : "SEL");   /* (the SMK-37's SEL button is printed SCALE) */
        else { uint32_t n = s_len(b); b[n] = *h; b[n + 1u] = 0; }
    }
}
#ifdef DINGHY_HOST
/* v2.2.5 host check (TB_TITLE_CHECK=1): every page x stopped / playing / REC x pattern 1..16 x drum lane x EXT x unsaved x on/off/frozen/break/chord states
 * (STEP EDIT: also three cursors and pattern lengths) -> the plate is at most TB_TITLE_MAX characters, begins with the page's whole long or short name,
 * ends with the intact " Pn" suffix (and the "*", " EXT", " REC" it must carry), keeps the lane and the step, and every word of it is a real word (nothing garbled). */
static char tt_chord[16];
static int tt_word(const char *w, uint32_t n, uint32_t pg)
{
    static const char *const FIX[] = {"ON", "OFF", "BREAK", "BUILD", "FROZEN", "FRZ", "REC", "PLAY", "EXT"};
    uint32_t i, k;
    char c[16];
    memcpy(c, w, n); c[n] = 0;
    for (i = 0; i < sizeof FIX / sizeof FIX[0]; i++) if (!strcmp(c, FIX[i])) return 1;
    for (i = 0; i < 8; i++) if (!strcmp(c, TBD_LANE_NAME[i])) return 1;
    if (c[0] == 'P' && c[1] >= '0' && c[1] <= '9') return 1;
    if (c[0] >= '0' && c[0] <= '9' && strchr(c, '/')) return 1;
    if (c[0] == 'v' && !strcmp(c + 1, APP_VER)) return 1;
    if (pg == PG_PAD1 && tt_chord[0] && !strcmp(c, tt_chord)) return 1;       /* the live chord, whole */
    for (i = 0; i < PG_N; i++) {
        const char *src[2] = {PG_NAME[i], PG_SHORT[i]};
        for (k = 0; k < 2; k++) {
            const char *q = src[k];
            while (q && *q) {
                uint32_t l = 0;
                while (q[l] && q[l] != ' ') l++;
                if (l == n && !memcmp(q, w, n)) return 1;
                q += l + (q[l] == ' ');
            }
        }
    }
    return 0;
}
static void tb_title_check(void)
{
    char b[48], worst[48] = "";
    uint8_t sp = ui_page, sr = ui_rec, sl = ui_dlane, so = tbd_set.on, sd = tbd_set.drift, sb = tbd.brk, sm = kn[TBK_MODEL], run = tbs.running;
    uint8_t sc = tb_bank.cur, scp = tbs.cur_pat, spo = tbp_set.on, se = tb_evo_on, sgh = tbg_have, sgf = tbg_frz, sgd = tbg_deg, su = ui_unsaved, scu = ui_cursor;
    uint8_t smix = tbfx_set.mix, s303 = tbfx_set.s303, spad = tbfx_set.spad, seq = tbfx_set.eq_on;
    tbp_set_t sge = tbg_e;
    tb_gen_t sgg = tb_gen;
    tb_pat_t *pt = ui_pat(), spat = *pt;
    uint32_t n = 0, cut = 0, mx = 0, pg, m, pat, l, e, v, u, cu, bad = 0, full = 0, shrunk = 0;
    for (pg = 0; pg < PG_N; pg++) for (m = 0; m < 3; m++) for (pat = 0; pat < 16; pat++) for (l = 0; l < 8; l++) for (e = 0; e < 2; e++) for (v = 0; v < 3; v++) for (u = 0; u < 2; u++) for (cu = 0; cu < (pg == PG_STEP ? 4u : 1u); cu++) {
        uint32_t nl, k, w0, sufn;
        char exp[24];
        ui_page = (uint8_t)pg; ui_rec = m == 2; tbs.running = m >= 1; tb_bank.cur = (uint8_t)pat; tbs.cur_pat = (uint8_t)pat; ui_dlane = (uint8_t)l; ui_unsaved = (uint8_t)u;
        tbd_set.on = tbd_set.drift = (uint8_t)(v & 1); tbd.brk = (uint8_t)v; kn[TBK_MODEL] = (uint8_t)(v & 1); tbp_set.on = (uint8_t)(v & 1);
        tb_evo_on = (uint8_t)(v & 1);
        tbg_have = 1; tbg_frz = (uint8_t)(v == 2u); tbg_e.color = (uint8_t)(pat % 6u); tbg_deg = (uint8_t)l; tb_gen.scale = (uint8_t)((pat + l) % TBS_N); tb_gen.root = (uint8_t)(pat % 12u);   /* v2.1: GHOST chord names, FROZEN */
        tbfx_set.mix = (uint8_t)(v & 1 ? 64 : 0); tbfx_set.s303 = (uint8_t)(v == 2u ? 40 : 0); tbfx_set.spad = 0; tbfx_set.eq_on = (uint8_t)(v & 1);
        pt = ui_pat(); pt->len = (uint8_t)(cu == 0 ? 16 : cu == 1 ? 12 : cu == 2 ? 5 : 1); ui_cursor = (uint8_t)(cu == 0 ? 15 : cu == 1 ? 9 : 0);   /* STEP: 16/16, 10/12, 1/1 */
        tb_title(b, (int)e); n++;
        nl = s_len(b);
        if (nl > mx) { mx = nl; s_cpy(worst, b); }
        if (nl > TB_TITLE_MAX) { cut++; bad++; if (bad < 6) printf("title: FAIL too long \"%s\"\n", b); continue; }
        /* the suffix: " Pn" (n = the pattern), "*", " EXT"; " REC " or " PLAY " must stay when they fit; REC never goes */
        sprintf(exp, " P%u%s%s", (unsigned)pat + 1u, u ? "*" : "", e ? " EXT" : "");
        sufn = s_len(exp);
        if (nl < sufn || strcmp(b + nl - sufn, exp)) { bad++; if (bad < 6) printf("title: FAIL suffix \"%s\" (want ...%s)\n", b, exp); continue; }
        if (m == 2 && !(nl >= sufn + 4u && !memcmp(b + nl - sufn - 4u, " REC", 4))) { bad++; if (bad < 6) printf("title: FAIL REC dropped \"%s\"\n", b); continue; }
        /* the name: the whole long or the whole short name, then a space or the end */
        {
            const char *ln = PG_NAME[pg], *sn = PG_SHORT[pg] ? PG_SHORT[pg] : PG_NAME[pg];
            uint32_t a = s_len(ln), c = s_len(sn);
            int ok = (!strncmp(b, ln, a) && (b[a] == ' ' || !b[a])) || (!strncmp(b, sn, c) && (b[c] == ' ' || !b[c]));
            if (!ok) { bad++; if (bad < 6) printf("title: FAIL name \"%s\" (page %u)\n", b, (unsigned)pg); continue; }
        }
        /* every word is a real word; the chord is the live one */
        tt_chord[0] = 0;
        if (pg == PG_PAD1 && tbp_set.on && tbg_have) tbp_chord_name(tt_chord);
        for (k = 0; k < nl;) {
            while (k < nl && b[k] == ' ') k++;
            w0 = k;
            while (k < nl && b[k] != ' ') k++;
            if (k > w0 && !tt_word(b + w0, k - w0, pg)) { bad++; if (bad < 6) printf("title: FAIL garbled word in \"%s\"\n", b); break; }
        }
        /* what must stay: the lane on the lane pages; the step on STEP EDIT */
        if ((pg == PG_PERF || pg == PG_DSTEP || pg == PG_DLANE) && !strstr(b, TBD_LANE_NAME[l])) { bad++; if (bad < 6) printf("title: FAIL lane lost \"%s\"\n", b); }
        if (pg == PG_STEP) { char cs[12]; sprintf(cs, " %u/%u", (unsigned)ui_cursor + 1u, (unsigned)tb_len(ui_pat())); if (!strstr(b, cs)) { bad++; if (bad < 6) printf("title: FAIL step lost \"%s\" (want%s)\n", b, cs); } }
        if (strchr(b, '/') && pg != PG_STEP) full++;     /* (the counter survived) */
        else if (pg != PG_STEP && pg != PG_SEQ && pg != PG_SETUP && pg != PG_SETUP2 && pg < PG_LIVE_A) shrunk++;
        if (pg == PG_PERF && m == 2 && pat == 15 && l == 4 && e == 1 && v == 0 && u == 1) printf("title: MUTE LANES REC P16* EXT: \"%s\"\n", b);
        if (pg == PG_SETUP && m == 1 && pat == 15 && e == 1 && l == 0 && v == 0 && u == 0) printf("title: SETUP playing P16 EXT: \"%s\"\n", b);
        if (pg == PG_STEP && m == 2 && pat == 15 && e == 1 && u == 1 && cu == 0 && l == 0 && v == 0) printf("title: EDIT NOTES REC P16* EXT 16/16: \"%s\"\n", b);
    }
    printf("title: %u combinations, longest %u chars (\"%s\"), %u over %u, %u other faults, %u kept the page counter, %u dropped it: %s\n", n, mx, worst, cut, TB_TITLE_MAX, bad - cut, full, shrunk, bad ? "FAIL" : "PASS");
    ui_page = sp; ui_rec = sr; ui_dlane = sl; tbd_set.on = so; tbd_set.drift = sd; tbd.brk = sb; kn[TBK_MODEL] = sm; tbs.running = run; tb_bank.cur = sc; tbs.cur_pat = scp; tbp_set.on = spo; tb_evo_on = se;
    tbg_have = sgh; tbg_frz = sgf; tbg_deg = sgd; tbg_e = sge; tb_gen = sgg; ui_unsaved = su; ui_cursor = scu;
    tbfx_set.mix = smix; tbfx_set.s303 = s303; tbfx_set.spad = spad; tbfx_set.eq_on = seq;
    *ui_pat() = spat;
}
#endif
/* v2.2: what the LARGE skin takes from here (the CLASSIC skin's panel / plate views are gone with it): the timeouts of the
 * pop-up and the message, the keyboard LEDs (playing or editing a step: that step's note; stopped: the pattern on keys 1..8) */
__attribute__((noinline, minsize)) static void sk_build(void)
{
    const tb_pat_t *p = ui_pat();
    uint8_t pe = 0, code = 0;
    if (ui_pop_id && (int32_t)(ui_pop_until - fm1_ms) <= 0) ui_pop_id = 0;
    if (ui_msg && (int32_t)(ui_msg_until - fm1_ms) <= 0) ui_msg = 0;
    sk_low.keyled = 0;
    if (tbs.running || ui_page == PG_STEP) {
        uint32_t s = tbs.running ? tbs.play_step : ui_cursor;
        if (s < 16u) {
            sk_step_code(p, s, &code, &pe);
            if ((code & 3u) == 1u) sk_low.keyled = (uint16_t)(1u << (TBP_KEY(pe) % 13u));
        }
    } else sk_low.keyled = (uint16_t)(1u << SK_WHITE_SEMI[ui_edit_pat() & 7u]);
}
/* v2.2.8 RADIO MIX: a level as text: "MUTE", "-3", "+0" (64), "+6"; db: " DB" after it (v2.2.12: all four are levels; the 4th is 101 LEVEL) */
__attribute__((noinline, minsize)) static void tbr_mixt(char *b, uint32_t i, uint32_t v, int db)
{
    int t;
    (void)i;
    if (!v) { s_cpy(b, "MUTE"); return; }
    t = v <= 64u ? (240 * (64 - (int)v) + 31) / 63 : (60 * ((int)v - 64) + 31) / 63;   /* tenths of a dB */
    b[0] = v < 64u ? '-' : '+'; u2s(b + 1, (t + 5) / 10);
    if (db) s_cat(b, " DB");
}
#include "tb303_large.c"         /* v1.6: the LARGE skin */
#if BOARD_SMK37
__attribute__((minsize)) static void pads_update(void)       /* SMK-37 pads: the 16 steps, as before */
{
    const tb_pat_t *p = ui_pat();
    uint32_t i, n = tb_len(p);
    int k = 0;
    if (ui_sec == SEC_DRUM) {           /* v1.4: the lane's steps: dim ghost, lit hit, bright accent; white = the drum position */
        static const uint8_t LC[8][3] = {{90, 20, 0}, {70, 70, 0}, {90, 0, 60}, {0, 70, 70}, {0, 40, 90}, {50, 50, 90}, {0, 90, 20}, {80, 40, 20}};
        uint8_t st[16];
        uint32_t l = ui_dlane & 7u;
        sk_drum_steps(st, 1);
        for (i = 0; i < 16u; i++) {
            uint32_t sh = (st[i] & 3u) == 2u ? 3u : (st[i] & 4u) ? 0u : (st[i] & 3u) ? 1u : 8u;
            uint8_t r = sh < 8u ? (uint8_t)(LC[l][0] >> sh) : 0, g = sh < 8u ? (uint8_t)(LC[l][1] >> sh) : 0, b = sh < 8u ? (uint8_t)(LC[l][2] >> sh) : 0;
            if (tbs.running && tbd.pos == i) { r = 120; g = 120; b = 120; }
            else if (ui_page == PG_DSTEP && ui_dstep == i) { r = (uint8_t)(r | 30); g = (uint8_t)(g | 30); b = (uint8_t)(b | 30); }
            padled_set(i, r, g, b);
        }
        padled_flush();
        return;
    }
    for (i = 0; i < 16u; i++) {
        uint8_t t = p->time[i], r = 0, g = 0, b = 0;
        if (i < n && t == TB_NOTE) { uint8_t pe = p->pitch[k++ & 15]; g = 40; if (pe & TBP_ACC) { r = 90; g = 10; } if (pe & TBP_SLD) b = 70; }
        else if (i < n && t == TB_TIE) { g = 12; b = 12; }
        if (tbs.running && tbs.play_step == i) { r = 120; g = 120; b = 120; }
        else if (ui_page == PG_STEP && ui_cursor == i) { r = r ? r : 30; g = g ? g : 30; b = 60; }
        padled_set(i, r, g, b);
    }
    padled_flush();
}
#endif
__attribute__((minsize)) static void ui_draw(void)
{
#if BOARD_SMK37
    if (ui_dirty & 4) pads_update();
#endif
    sk_build();
#if TB_ROBOT
    if (rb_draw()) { ui_dirty = 0; return; }    /* v2.2 robot: RADIO's screen */
#endif
    lg_build(); lg_present();                   /* v2.2: LARGE only (tb303_large.c; the CLASSIC skin is dropped) */
    ui_dirty = 0;
}

/* ------------------------------------------------------------------ storage */
__attribute__((noinline, minsize)) static void tb_defaults(void)
{
    uint32_t i;
    static const uint8_t KN0[TBK_N] = {
        [TBK_CUTOFF] = 40, [TBK_RESO] = 100, [TBK_ENVMOD] = 70, [TBK_DECAY] = 50, [TBK_ACCENT] = 90, [TBK_TUNE] = 64,
        [TBK_WAVE] = 0, [TBK_VOLUME] = 100,
        /* DEVILFISH defaults: the DFM p.8 "stock sound" settings (overdrive low, tracking 0, soft attack 0 = 0.3 ms,
           slide at the stock time, decays at their stock-like points, muffler off, sweep normal, accent sweep on) */
        [TBK_DF_DRIVE] = 25, [TBK_DF_TRACK] = 0, [TBK_DF_SOFTATK] = 0, [TBK_DF_SLIDE] = 0, [TBK_DF_NDECAY] = 90,
        [TBK_DF_ADECAY] = 60, [TBK_DF_VEGDECAY] = 64, [TBK_DF_MUFFLER] = 0, [TBK_DF_SWEEP] = 1, [TBK_DF_ACCSW] = 2,
        [TBK_MODEL] = 0, [TBK_BASS] = 0};       /* v1.4: BASS 0 = v1.3's sound (Hans) */
    memcpy(kn, KN0, sizeof kn);
    tb_bass_on = 1;                             /* v1.5 CHOICE: a fresh unit has BASS ON (at 0), so the knob acts at once */
    tb_bpm = 125;
    tbc_mode = TBC_AUTO;
    tbd_defaults();
    tbp_defaults();                             /* v1.7: pad OFF */
    tbfx_defaults();                            /* MIX and sends 0: v1.9 sound */
    tb_evo_on = 0; tb_evo_notes = 2; tb_evo_auto = 0; tb_evo_pad = 0; tb_evo_have_undo = 0; tb_evo_ready = 0; tb_evo_applied = 0; tb_evo_wraps = 0;
    for (i = 0; i < TB_NPAT; i++) {             /* factory: 16 generated acid lines, fixed seeds (the same on every unit) */
        tb_gen_t g = tb_gen;
        g.scale = (uint8_t)(i % TBS_N);
        g.root = (uint8_t)((i * 5u) % 12u);
        if (i == 0) { g.scale = TBS_ACID; g.root = 0; }
        tb_generate(&tb_bank.pat[i], &g, 0x303u + i * 7919u);
    }
    tb_bank.cur = 0; tb_bank.next = 0xFF; tb_bank.transpose = 0;
}
#define T101_BLOB 3u    /* v2.2.9 SH-101 settings: blob 3 (P-Vox uses 0, 5, 6, 7; HV-303 2) */
#define TB_BLOB 2u      /* FM-1 0xF6000, SMK 0xA0000: not used by P-Vox (blobs 0, 5, 6, 7 + settings); STORE_MAGIC "T303" */
static tb_save_t tb_sv;
static uint8_t tb_migrated;                     /* loaded an older record (the screen says so once): 1 v1.3, 2 v1.4 */
__attribute__((minsize)) static int tb_load_drums(void)                  /* v2: the drum lane's settings and the 16 USER patterns, checked */
{
    uint32_t l;
    tbd_set = tb_sv.dset;
    if (tbd_set.pat >= TBD_NPAT) tbd_set.pat = 1;
    if (tbd_set.tune < -12 || tbd_set.tune > 12) tbd_set.tune = 0;
    if (tbd_set.change > 3u) tbd_set.change = 0;
    if (tbd_set.every > 5u) tbd_set.every = 2;
    if (tbd_set.mutate > 2u) tbd_set.mutate = 0;
    if (tbd_set.pool > 11u) tbd_set.pool = 10;
    if (tbd_set.swing < 50u || tbd_set.swing > 75u) tbd_set.swing = 50;
    if (tbd_set.busy > 4u) tbd_set.busy = 2;
    if (tbd_set.fill > 3u) tbd_set.fill = TBD_FILL_AUTO;
    if (tbd_set.style > 4u) tbd_set.style = 0;
    if (tbd_set.dens > 4u) tbd_set.dens = 2;
    if (tbd_set.gate > 2u) tbd_set.gate = 0;
    if (tbd_set.pduck > 127u) tbd_set.pduck = 0;   /* v2.2 PAD DUCK (a spare byte before: 0) */
    if (tbd_set.kdrv > 127u) tbd_set.kdrv = 0;     /* v2.2.7 KICK DRIVE (the padding byte before: 0) */
    tbd_set.onplay = 0; tbd_set.perf = 0;       /* (not kept, as P-Vox) */
    for (l = 0; l < TBD_NL; l++) {
        if (tbd_set.lane[l].smp > TBD_NSMP) tbd_set.lane[l].smp = 0;   /* (SOUND AUTO) */
        if (tbd_set.lane[l].tune < -12 || tbd_set.lane[l].tune > 12) tbd_set.lane[l].tune = 0;
        if (tbd_set.lst[l] > 2u) tbd_set.lst[l] = 0;
    }
    memcpy(tbd_user, tb_sv.duser, sizeof tbd_user);
    memcpy(tbd_uch, tb_sv.duch, sizeof tbd_uch);
    for (l = 0; l < 16u; l++) tbd_ustyle[l] = tb_sv.dustyle[l] & 3u;
    tbc_mode = tb_sv.clock < TBC_NMODE ? tb_sv.clock : TBC_AUTO;
    tbd.reload = 1;
    return 0;
}
static const uint8_t TBR_MIXDEF[4] = {64, 64, 64, 64};   /* v2.2.12: DRUMS, 303, PAD, 101 LEVEL (an older record: its 4th byte was KICK DRIVE, 0 = AUTO) */
__attribute__((minsize)) static int tb_load(void)
{
    static uint8_t mixok;
    uint32_t mi;
    tbfx_defaults();                            /* v2.0: every older record loads with delay, reverb and EQ off */
    {
        tb_save_v3_t v3;
        uint32_t old = 0;                       /* v2.0 / v2.1: ver 6 and ver 7 records are the front of ver 8: read them into tb_sv */
        mixok = 0;
        if ((blob_load(TB_BLOB, &tb_sv, sizeof tb_sv) == 0 && tb_sv.ver == TB_SAVE_VER && (mixok = 1u) != 0u) ||
            (blob_load(TB_BLOB, &tb_sv, __builtin_offsetof(tb_save_t, rmix)) == 0 && tb_sv.ver == TB_SAVE_VER8 && (old = 8u) != 0u) ||   /* v2.2.8: ver 8 = ver 9 without RADIO MIX */
            (blob_load(TB_BLOB, &tb_sv, __builtin_offsetof(tb_save_t, padb)) == 0 && tb_sv.ver == TB_SAVE_VER7 && (old = 7u) != 0u) ||
            (blob_load(TB_BLOB, &tb_sv, sizeof(tb_save_v6_t)) == 0 && tb_sv.ver == TB_SAVE_VER6 && (old = 6u) != 0u)) {
            if (old != 6u) { tbfx_set = tb_sv.fx; tbfx_clamp(); }   /* (a v1.9 save: delay, reverb, EQ stay at their defaults, off) */
            tb_load_drums();
            if (old == 8u) {
#ifdef DINGHY_HOST
                printf("save: v2.2.7 record (ver 8, %u B) migrated to ver %u (%u B), RADIO MIX at its defaults\n", (unsigned)__builtin_offsetof(tb_save_t, rmix), (unsigned)TB_SAVE_VER, (unsigned)sizeof tb_sv);
#endif
                tb_sv.ver = TB_SAVE_VER;
            }
            if (old == 6u || old == 7u) {       /* v2.1: the v1.9 SCENES record -> GHOST (tbp_from6); a pad-off save stays off */
                tbp_set6_t o;
                memcpy(&o, &tb_sv.pad, sizeof o);
                tbp_defaults();
                tbp_from6(&o);
#ifdef DINGHY_HOST
                printf("save: v%s record (ver %u, %u B) migrated to ver %u (%u B), SCENES pad mapped to GHOST (pad %s)\n", old == 6u ? "1.9" : "2.0", (unsigned)old,
                       (unsigned)(old == 6u ? sizeof(tb_save_v6_t) : __builtin_offsetof(tb_save_t, padb)), (unsigned)TB_SAVE_VER, (unsigned)sizeof tb_sv, tbp_set.on ? "ON" : "OFF");
#endif
                tb_sv.ver = TB_SAVE_VER;
            } else { tbp_set = tb_sv.pad; tbp_setb = tb_sv.padb; }
            memcpy(tbp_pseed, tb_sv.pseed, sizeof tbp_pseed);
            tbp_clamp_set();
            tbp_publish();
        } else {
        tb_save_v5_t *v5 = (tb_save_v5_t *)&tb_sv;     /* (the v5 record is read into the front of tb_sv: its layout is a prefix of ver 6 up to the pad) */
        tb_save_v4_t v4;
        if (blob_load(TB_BLOB, v5, sizeof *v5) == 0 && v5->ver == TB_SAVE_VER5) {
            tbp_set5_t p5 = v5->pad;
            uint8_t e = v5->evo, en = v5->evo_notes, ea = v5->evo_auto;
            memset((uint8_t *)&tb_sv + __builtin_offsetof(tb_save_v5_t, pad), 0, sizeof tb_sv - __builtin_offsetof(tb_save_v5_t, pad));
            tb_sv.ver = TB_SAVE_VER;
            tb_sv.evo = e; tb_sv.evo_notes = en; tb_sv.evo_auto = ea;   /* PAD LINK (evo_pad) starts OFF */
            tb_load_drums();
            tbp_defaults();                     /* the seeds at their defaults, then the v1.8 pad settings mapped (tbp_from5) */
            tbp_from5(&p5);
            tbp_clamp_set();
            tbp_publish();
#ifdef DINGHY_HOST
            printf("save: v1.8 record (ver 5, %u B) migrated to ver %u, pad settings mapped, PAD LINK OFF\n", (unsigned)sizeof *v5, (unsigned)TB_SAVE_VER);
#endif
        } else
        if (blob_load(TB_BLOB, &v4, sizeof v4) == 0 && v4.ver == TB_SAVE_VER4) {
            memset(&tb_sv, 0, sizeof tb_sv);
            memcpy(&tb_sv, &v4, __builtin_offsetof(tb_save_v4_t, pad));
            tb_sv.ver = TB_SAVE_VER;
            tb_sv.evo = 0; tb_sv.evo_notes = 2; tb_sv.evo_auto = 0;   /* v1.8: older saves load EVOLVE OFF */
            tb_load_drums();
            tbp_defaults();
            tbp_from5(&v4.pad);
            tbp_clamp_set();
            tbp_publish();
#ifdef DINGHY_HOST
            printf("save: v1.7 record (ver 4, %u B) migrated to ver %u, EVOLVE OFF, pad settings mapped\n", (unsigned)sizeof v4, (unsigned)TB_SAVE_VER);
#endif
        } else if (blob_load(TB_BLOB, &v3, sizeof v3) == 0 && (v3.ver == 2u || v3.ver == TB_SAVE_VER3)) {
            memset(&tb_sv, 0, sizeof tb_sv);
            memcpy(&tb_sv, &v3, sizeof v3);     /* prefix is the v3 record */
            if (v3.ver == 2u) {                 /* v1.4: BASS OFF (Hans), the amount kept */
                tb_sv.bass_on = 0; tb_migrated = 2;
#ifdef DINGHY_HOST
                printf("save: v1.4 record (ver 2, %u B) migrated to ver %u, BASS OFF (amount %u kept)\n", (unsigned)sizeof v3, (unsigned)TB_SAVE_VER, (unsigned)tb_sv.kn[TBK_BASS]);
#endif
            }
            tb_sv.ver = TB_SAVE_VER;
            tb_load_drums();
            tbp_defaults();                     /* v1.7: older saves load with the pad OFF */
        } else {                                /* v1.3 (ver 1, a shorter record): migrate, the v1.4 parts at their defaults */
        static tb_save_v1_t v1;
        if (blob_load(TB_BLOB, &v1, sizeof v1) || v1.ver != 1u) return -1;
        memset(&tb_sv, 0, sizeof tb_sv);
        tb_sv.ver = TB_SAVE_VER;
        memcpy(tb_sv.kn, v1.kn, TBK_N_V1);
        tb_sv.kn[TBK_BASS] = 0;                 /* BASS 0: the v1.3 sound */
        tb_sv.kboct = v1.kboct; tb_sv.liveacc = v1.liveacc; tb_sv.pal = v1.pal; tb_sv.midich = v1.midich;
        tb_sv.bpm = v1.bpm; tb_sv.gen = v1.gen; tb_sv.seed = v1.seed; tb_sv.bank = v1.bank;
        tbd_defaults();
        tbc_mode = TBC_AUTO;
        tb_sv.bass_on = 0;                      /* v1.5: BASS OFF, as a v1.4 save */
        tb_migrated = 1;
#ifdef DINGHY_HOST
        printf("save: v1.3 record (ver 1, %u B) migrated to ver %u (%u B), BASS 0, drums at defaults\n", (unsigned)sizeof v1, (unsigned)TB_SAVE_VER, (unsigned)sizeof tb_sv);
#endif
            tbp_defaults();
        }
        }   /* v4 / v3 / v1 */
    }
    memcpy(kn, tb_sv.kn, sizeof kn);
    if (kn[TBK_BASS] > 127u) kn[TBK_BASS] = 0;
    tb_bass_on = tb_sv.bass_on & 1u;
    ui_kboct = tb_sv.kboct > 2u ? 1u : tb_sv.kboct;
    ui_liveacc = tb_sv.liveacc & 1u;
    ui_pal = (uint8_t)((tb_sv.pal & 0x7Fu) % NPALETTES);
    /* (bit 7 of the palette byte was the skin, v1.6-v2.1.1: a CLASSIC save loads in LARGE, the only screen from v2.2) */
    ui_midich = tb_sv.midich > 16u ? 0u : tb_sv.midich;
    tb_bpm = tb_sv.bpm < 40u || tb_sv.bpm > 300u ? 125u : tb_sv.bpm;
    tb_gen = tb_sv.gen;
    tb_seed = tb_sv.seed;
    tb_bank = tb_sv.bank;
    tb_bank.next = 0xFF;
    if (tb_bank.cur >= TB_NPAT) tb_bank.cur = 0;
    tb_evo_on = tb_sv.evo & 1u;
    tb_evo_notes = tb_sv.evo_notes < 1u || tb_sv.evo_notes > 4u ? 2u : tb_sv.evo_notes;
    tb_evo_auto = tb_sv.evo_auto > 3u ? 0u : tb_sv.evo_auto;
    tb_evo_pad = tb_sv.evo_pad & 1u;
    tb_evo_have_undo = 0; tb_evo_ready = 0; tb_evo_applied = 0; tb_evo_wraps = 0;
    for (mi = 0; mi < 3u; mi++) tbr_mixv[mi] = mixok && tb_sv.rmix[mi] <= 127u ? tb_sv.rmix[mi] : TBR_MIXDEF[mi];   /* v2.2.8 (an older record: 64 64 64) */
    tbr_mixv[3] = mixok && (tb_sv.rmix[3] & 0x80u) ? (uint8_t)(tb_sv.rmix[3] & 0x7Fu) : TBR_MIXDEF[3];   /* v2.2.12: 101 LEVEL is stored with bit 7 set; a v2.2.8-v2.2.11 byte (KICK DRIVE, no bit 7) loads as 64 */
#ifdef DINGHY_HOST
    printf("load: RADIO MIX %u %u %u %u\n", (unsigned)tbr_mixv[0], (unsigned)tbr_mixv[1], (unsigned)tbr_mixv[2], (unsigned)tbr_mixv[3]);
#endif
    return 0;
}
__attribute__((noinline, minsize)) static void tbr_mix_pack(void) { memcpy(tb_sv.rmix, tbr_mixv, sizeof tb_sv.rmix); tb_sv.rmix[3] |= 0x80u; }   /* v2.2.12: 101 LEVEL with bit 7 set (marks the new meaning of the byte) */
__attribute__((noinline, minsize)) static int tb_blob_write(void)   /* tb_sv -> blob 2, the output silent while flash is written */
{
    int r;
#ifndef DINGHY_HOST
    {   /* silence first (out_mute.h), as P-Vox does around a flash write */
        uint32_t t0 = fm1_ms;
        out_mute_req = 1u;
        while (out_mute_g != 0 && fm1_ms - t0 < 20u) fm1_wdt_feed();
    }
#endif
    fm1_wdt_feed();
    r = blob_save(TB_BLOB, &tb_sv, sizeof tb_sv);
#ifndef DINGHY_HOST
    out_mute_req = 0u;
#endif
    return r;
}
static t101_save_t t101_sv;
__attribute__((noinline, minsize)) static int t101_blob_write(void)   /* (the output silent while flash is written, as tb_blob_write) */
{
    int r;
    t101_pack(&t101_sv);
#ifdef DINGHY_HOST
    t101_cfg("save");
#endif
#ifndef DINGHY_HOST
    {
        uint32_t t0 = fm1_ms;
        out_mute_req = 1u;
        while (out_mute_g != 0 && fm1_ms - t0 < 20u) fm1_wdt_feed();
    }
#endif
    fm1_wdt_feed();
    r = blob_save(T101_BLOB, &t101_sv, sizeof t101_sv);
#ifndef DINGHY_HOST
    out_mute_req = 0u;
#endif
    return r;
}
__attribute__((minsize)) static void t101_blob_load(void)
{
    if (blob_load(T101_BLOB, &t101_sv, sizeof t101_sv) == 0) (void)t101_unpack(&t101_sv);
}
__attribute__((minsize)) static int tb_save(void)
{
    int r;
    memset(&tb_sv, 0, sizeof tb_sv);
    tb_sv.ver = TB_SAVE_VER;
    memcpy(tb_sv.kn, kn, sizeof kn);
    tb_sv.kboct = ui_kboct; tb_sv.liveacc = ui_liveacc; tb_sv.pal = (uint8_t)(ui_pal | 0x80u);   /* (bit 7 = LARGE: an older firmware loading this save shows LARGE) */
    tb_sv.midich = ui_midich;
    tb_sv.bpm = tb_bpm; tb_sv.gen = tb_gen; tb_sv.seed = tb_seed; tb_sv.bank = tb_bank;
    tb_sv.clock = tbc_mode;
    tb_sv.bass_on = tb_bass_on;
    tb_sv.dset = tbd_set; tb_sv.dset.onplay = 0; tb_sv.dset.perf = 0;
    memcpy(tb_sv.duser, tbd_user, sizeof tb_sv.duser);
    memcpy(tb_sv.duch, tbd_uch, sizeof tb_sv.duch);
    memcpy(tb_sv.dustyle, tbd_ustyle, sizeof tb_sv.dustyle);
    tb_sv.pad = tbp_set;
    tb_sv.padb = tbp_setb;                      /* v2.1: GHOST scene B */
    memcpy(tb_sv.pseed, tbp_pseed, sizeof tbp_pseed);
    tb_sv.evo = tb_evo_on; tb_sv.evo_notes = tb_evo_notes; tb_sv.evo_auto = tb_evo_auto; tb_sv.evo_pad = tb_evo_pad;
    tb_sv.fx = tbfx_set;
    tbr_mix_pack();   /* v2.2.8 */
#ifdef DINGHY_HOST
    tb_padcfg("save");
    tbfx_cfg("save");
    printf("save: ver %u %u B evo %u notes %u auto %u\n", (unsigned)tb_sv.ver, (unsigned)sizeof tb_sv, (unsigned)tb_sv.evo, (unsigned)tb_sv.evo_notes, (unsigned)tb_sv.evo_auto);
    printf("save knobs: CUTOFF %u RESONANCE %u ENVMOD %u DECAY %u\n", (unsigned)kn[TBK_CUTOFF], (unsigned)kn[TBK_RESO], (unsigned)kn[TBK_ENVMOD], (unsigned)kn[TBK_DECAY]);   /* host only (v22_checks: the RADIO hand-back keeps the user's knob) */
#endif
    r = tb_blob_write();
    if (r == 0) tbr_mixdirty = 0;
    if (r == 0) r = t101_blob_write();          /* v2.2.9: the SH-101's settings, their own blob */
    return r;
}
/* v2.2.8: RADIO MIX alone, after RADIO's 2-bar hand-back (tb303_radio.c; never while RADIO plays): the stored record (ver 9, or the ver 8 it extends) with only
 * its 4 RADIO MIX bytes new; the patterns and knobs in flash stay as they were saved. 1: no ver 8 / 9 record (the next SAVE keeps the mix). */
__attribute__((minsize)) static int tb_save_mix(void)
{
    if (blob_load(TB_BLOB, &tb_sv, sizeof tb_sv) == 0 && tb_sv.ver == TB_SAVE_VER) {}
    else if (blob_load(TB_BLOB, &tb_sv, __builtin_offsetof(tb_save_t, rmix)) == 0 && tb_sv.ver == TB_SAVE_VER8) tb_sv.ver = TB_SAVE_VER;
    else return 1;
    tbr_mix_pack();
#ifdef DINGHY_HOST
    printf("save: RADIO MIX %u %u %u %u (ver %u %u B, the rest as stored)\n", (unsigned)tbr_mixv[0], (unsigned)tbr_mixv[1], (unsigned)tbr_mixv[2], (unsigned)tbr_mixv[3], (unsigned)tb_sv.ver, (unsigned)sizeof tb_sv);
#endif
    return tb_blob_write();
}
_Static_assert(sizeof(tb_save_t) <= 4096u - 12u, "save fits one blob");

/* ------------------------------------------------------------------ input */
__attribute__((minsize)) static void open_section(int sec)
{
    if (ui_sec == sec) ui_page = (uint8_t)(SEC_FIRST[sec] + (ui_page - SEC_FIRST[sec] + 1) % SEC_N[sec]);
    else { ui_sec = (uint8_t)sec; ui_page = SEC_FIRST[sec]; }
    ui_dirty |= 7;
}
__attribute__((minsize)) static void cursor_move(int d)
{
    int c = (int)ui_cursor + d, n = (int)tb_len(ui_pat());
    while (c < 0) c += n;
    ui_cursor = (uint8_t)(c % n);
    ui_dirty |= 6;
}
#ifdef DINGHY_HOST
__attribute__((minsize)) static uint32_t tb_evo_hash(const tb_pat_t *p, int time_only)
{
    uint32_t i, h = 2166136261u, n = 0;
    for (i = 0; i < 16u; i++) { h ^= p->time[i]; h *= 16777619u; n += p->time[i] == TB_NOTE; if (!time_only) { h ^= p->pitch[i]; h *= 16777619u; } }
    h ^= p->len; h *= 16777619u; h ^= p->trip; h *= 16777619u;
    return time_only ? h : (h ^ n);
}
#endif
static void tb_evo_on_start(void) { tb_evo_wraps = 0; }
static uint8_t tb_pad_evn;
__attribute__((minsize)) static void tb_pad_evolved(void)                /* PAD LINK: about one evolve in four moves one part of this pattern's scene */
{
    uint32_t p = ui_edit_pat();
    if ((tbp_hash(tbp_pseed[p & 15u], tb_pad_evn++) & 3u) == 0u) tbp_seed_mutate(p);
}
static void tb_evo_on_wrap(void)
{
    if (tb_evo_ready) {
        tb_bank.pat[tbs.cur_pat] = tb_evo_shadow;
        tb_evo_ready = 0;
        tb_evo_applied = 1;
        tb_evo_wraps = 0;
    } else tb_evo_wraps++;
}
__attribute__((minsize)) static void tb_evo_prepare(const tb_pat_t *src, int snap_undo)
{
    tb_pat_t tmp = *src;
    uint32_t n = tb_evo_notes < 1u ? 2u : (tb_evo_notes > 4u ? 4u : tb_evo_notes);
    if (snap_undo && !tb_evo_ready) { tb_evo_undo = *src; tb_evo_have_undo = 1; }
    tb_evolve(&tmp, &tb_gen, n);
    tb_evo_shadow = tmp;
    RING_PUBLISH();
    tb_evo_ready = 1;
}
__attribute__((minsize)) static void evolve_request(void)
{
    tb_pat_t *p = ui_pat();
    if (tbs.running) {
        tb_evo_prepare(tb_evo_ready ? &tb_evo_shadow : p, 1);
        ui_message("QUEUED: EVOLVE AT END");
#ifdef DINGHY_HOST
        printf("evolve request: queued notes %u time %08x pat %08x\n", (unsigned)tb_evo_notes, tb_evo_hash(p, 1), tb_evo_hash(&tb_evo_shadow, 0));
#endif
    } else {
        if (!tb_evo_ready) { tb_evo_undo = *p; tb_evo_have_undo = 1; }
        tb_evo_ready = 0;
        tb_evolve(p, &tb_gen, tb_evo_notes < 1u ? 2u : (tb_evo_notes > 4u ? 4u : tb_evo_notes));
        if (tb_evo_pad) tb_pad_evolved();
        ui_message("MELODY EVOLVED");
#ifdef DINGHY_HOST
        printf("evolve request: now notes %u time %08x pat %08x\n", (unsigned)tb_evo_notes, tb_evo_hash(p, 1), tb_evo_hash(p, 0));
#endif
    }
    ui_dirty |= 7;
}
__attribute__((minsize)) static void evolve_undo(void)
{
    if (tb_evo_ready) {
        tb_evo_ready = 0;
        ui_message("MELODY RESTORED");
#ifdef DINGHY_HOST
        printf("evolve undo: cancelled queue time %08x pat %08x\n", tb_evo_hash(ui_pat(), 1), tb_evo_hash(ui_pat(), 0));
#endif
        ui_dirty |= 7;
        return;
    }
    if (!tb_evo_have_undo) { ui_message("NOTHING TO UNDO"); ui_dirty |= 7; return; }
    if (tbs.running) {
        tb_evo_shadow = tb_evo_undo;
        RING_PUBLISH();
        tb_evo_ready = 1;
        tb_evo_have_undo = 0;
        ui_message("QUEUED: UNDO AT END");
#ifdef DINGHY_HOST
        printf("evolve undo: queued time %08x pat %08x\n", tb_evo_hash(&tb_evo_shadow, 1), tb_evo_hash(&tb_evo_shadow, 0));
#endif
    } else {
        *ui_pat() = tb_evo_undo;
        tb_evo_have_undo = 0;
        ui_message("MELODY RESTORED");
#ifdef DINGHY_HOST
        printf("evolve undo: now time %08x pat %08x\n", tb_evo_hash(ui_pat(), 1), tb_evo_hash(ui_pat(), 0));
#endif
    }
    ui_dirty |= 7;
}
__attribute__((minsize)) static void tb_evo_service(void)
{
    if (tb_evo_applied) {
        tb_evo_applied = 0;
        if (tb_evo_pad) tb_pad_evolved();   /* v1.9 PAD LINK: now and then one part of the scene moves */
        ui_message("MELODY EVOLVED");
        ui_dirty |= 7;
#ifdef DINGHY_HOST
        {
            const tb_pat_t *p = ui_pat();
            uint32_t i, n = 0, h = 2166136261u;
            for (i = 0; i < 16u; i++) { h ^= p->time[i]; h *= 16777619u; h ^= p->pitch[i]; h *= 16777619u; n += p->time[i] == TB_NOTE; }
            printf("evolve applied: notes %u time %08x pat %08x hash %08x\n", n, tb_evo_hash(p, 1), tb_evo_hash(p, 0), h);
        }
#endif
    }
    if (tb_evo_on && tb_evo_auto && tbs.running && !tb_evo_ready) {
        uint32_t nbar = 4u << (tb_evo_auto - 1u);
        uint32_t w = tb_evo_wraps;
        if (nbar && (w + 1u) % nbar == 0u) tb_evo_prepare(ui_pat(), 1);
    }
}
__attribute__((minsize)) static void generate_now(void)
{
    tb_pat_t tmp;
    ui_unsaved = 1;
    if (!tb_evo_ready) { tb_evo_undo = *ui_pat(); tb_evo_have_undo = 1; }
    tb_evo_ready = 0;                           /* a full generate cancels a queued evolve */
    tb_gen_count++;
    tb_seed = tb_seed * 1664525u + 1013904223u + fm1_ms;
    tb_generate(&tmp, &tb_gen, tb_seed);
    *ui_pat() = tmp;
    if (tb_evo_pad) tbp_seed_roll(ui_edit_pat());   /* v1.9 PAD LINK: a new pattern gets a new pad scene */
    ui_message("NEW ACID PATTERN");
    ui_dirty |= 7;
}
__attribute__((minsize)) static void step_knob(int k, int32_t e)
{
    tb_pat_t *p = ui_pat();
    uint32_t s = ui_cursor;
    int ix = pitch_ix_of(p, s);
    if (k == 0) {
        if (ix < 0) { step_set_time(p, s, TB_NOTE, TB_NOTE_DEF); return; }
        {
            uint8_t pe = p->pitch[ix];
            int32_t v = (int32_t)TBP_OCT(pe) * 13 + (int32_t)TBP_KEY(pe) + e;
            if (v < 0) v = 0;
            if (v > 38) v = 38;
            p->pitch[ix] = (uint8_t)((pe & (TBP_ACC | TBP_SLD)) | TBP_MAKE((uint32_t)(v % 13), (uint32_t)(v / 13), 0, 0));
        }
    } else if (k == 1) {
        int t = (int)p->time[s];
        static const uint8_t ORD[3] = {TB_NOTE, TB_TIE, TB_REST};
        int o = t == TB_NOTE ? 0 : t == TB_TIE ? 1 : 2;
        o += e > 0 ? 1 : 2;
        step_set_time(p, s, ORD[o % 3], TB_NOTE_DEF);
    } else if (ix >= 0) {
        uint8_t bit = k == 2 ? TBP_ACC : TBP_SLD;
        if (e > 0) p->pitch[ix] |= bit; else p->pitch[ix] &= (uint8_t)~bit;
    }
    ui_dirty |= 6;
}
static tba_t knob_acc[4] __attribute__((section(".bss.mr")));   /* v1.3: knob acceleration (tb303_knob.h) */
__attribute__((minsize)) static void trans_msg(void)   /* v2.2 (UX4): "TRANSPOSE +3"; the screen keeps a KEY +3 plate while it is not 0 */
{
    int t = tb_bank.transpose;
    ui_unsaved = 1;
    s_cpy(ui_tbuf, t > 0 ? "TRANSPOSE +" : "TRANSPOSE ");
    u2s(ui_tbuf + s_len(ui_tbuf), t);
    ui_message(ui_tbuf);
}
__attribute__((minsize)) static void knob_turn(int k, int32_t e)
{
    if (tbr_knob(k, e)) return;                 /* v2.2 RADIO: K1 (SMK K5) INTENSITY; the others rest */
    ui_unsaved = 1;
    if (ui_page == PG_STEP) step_knob(k, e);
    else {
        const tb_param_t *pp = &PG_PARAM[ui_page][k];
        int32_t range = pp->id == TBX_TEMPO ? 300 - 40 : (int32_t)pp->hi - (int32_t)pp->lo;
        param_turn(pp, tba_accel(&knob_acc[k], e, range, fm1_ms));
    }
}
__attribute__((minsize)) static void rec_write(uint8_t t, int32_t s, int acc)
{
    tb_pat_t *p = ui_pat();
    if (t == TB_NOTE) {
        int ix;
        step_set_time(p, ui_cursor, TB_NOTE, TB_NOTE_DEF);
        ix = pitch_ix_of(p, ui_cursor);
        if (ix >= 0) p->pitch[ix] = semis_pitch(s, acc);
    } else step_set_time(p, ui_cursor, t, TB_NOTE_DEF);
    cursor_move(1);
}

/* keys: semitones from the 303's middle C (the LOWC CV) */
static uint64_t key_prev;
static int32_t key_last = -100;
__attribute__((minsize)) static int key_semis(uint32_t k)
{
#if BOARD_SMK37
    return (int)k - 12 + ((int)ui_kboct - 1) * 12;      /* 37 keys = the 303's three octaves, C to C */
#else
    return (int)k - 7 + ((int)ui_kboct - 1) * 12;       /* bit 7 = C4 = middle C */
#endif
}
__attribute__((minsize)) static int key_accent(uint32_t k)
{
#if BOARD_SMK37
    return fm1_in.key_vel[k] >= 100u || ui_liveacc;     /* CHOICE: velocity >= 100 = accent */
#else
    (void)k;
    return ui_liveacc;
#endif
}
/* ---- v1.4: the drum pages' keys (both boards, by key number from the lowest key): 1-16 = the selected lane's steps
 * (DRUM STEP / DRUM LANE), or with PERFORM KEYS on: 1-8 mute, 9-16 solo; 17-24 = lanes 1-8 (select, play; live REC
 * writes them); 25 FILL (held), 26 RESTORE, 27 NEW BEAT. Elsewhere the keys play the 303 as before. */
static uint8_t ui_fill_key, ui_fill_rec;         /* FILL held: key 25, REC on DRUMS / PERFORM */
static uint8_t ui_drec;                          /* drum live REC (REC on DRUM STEP / LANE / GENERATE / DRUM FX) */
__attribute__((minsize)) static int drum_keys_active(void)
{
    return ui_sec == SEC_DRUM && ui_page <= PG_DLANE && (ui_page == PG_DSTEP || ui_page == PG_DLANE || ui_drec || (ui_page == PG_PERF && tbd_set.perf));
}
__attribute__((noinline, minsize)) static void drum_step_toggle(uint32_t st, uint32_t vel)
{
    ui_unsaved = 1;
    uint32_t pp = ui_edit_pat(), l = ui_dlane & 7u;
    tbd_pat_t *u = tbd_edit_user(pp);
    u->v[l] = tbd_put(u->v[l], st, tbd_cell(u->v[l], st) ? 0u : vel);
    if (l == TBD_OH && tbd_cell(u->v[l], st)) u->v[TBD_CH] = tbd_put(u->v[TBD_CH], st, 0);   /* (as the generator: the open hat's step) */
    tbd_edit_done(pp);
    ui_dstep = (uint8_t)st;
    ui_dirty |= 6;
}
__attribute__((noinline, minsize)) static void drum_lane_hit(uint32_t l, uint32_t vel)
{
    ui_dlane = (uint8_t)l;
    if (ui_drec && tbs.running) {                /* live REC: the nearest step (past half the step: the next one) */
        uint32_t pp = ui_edit_pat(), late = tbs.ht >= tb_ht_per_step(&tb_bank.pat[tbs.cur_pat & 15u]) / 2u;
        uint32_t st = (tbd.pos + late) & 15u;
        tbd_pat_t *u = tbd_edit_user(pp);
        u->v[l] = tbd_put(u->v[l], st, vel);
        tbd_edit_done(pp);
        if (late) { ui_dirty |= 6; return; }     /* (the pattern plays it at the next step: not twice) */
    }
    tbd_audition(l, vel);
    ui_dirty |= 6;
}
__attribute__((minsize)) static void drum_key(uint32_t k, int vel_acc)
{
    uint32_t vel = vel_acc ? 3u : 2u;
    if (k < 16u) {
        if (ui_page == PG_PERF && tbd_set.perf) {
            uint32_t l = k & 7u, solo = k >= 8u;
            tbd_set.lst[l] = (uint8_t)(tbd_set.lst[l] == (solo ? 2u : 1u) ? 0u : solo ? 2u : 1u);
            ui_dlane = (uint8_t)l;
            ui_message(tbd_set.lst[l] == 2u ? "SOLO" : tbd_set.lst[l] == 1u ? "MUTE" : "PLAY");
        } else if (ui_page == PG_DSTEP || ui_page == PG_DLANE) drum_step_toggle(k, vel);
        return;
    }
    if (k < 24u) { drum_lane_hit(k - 16u, vel); return; }
    if (k == 25u) { tbd_restore(); ui_message("DRUMS: RESTORE"); }
    if (k == 26u) ui_message(tbd_generate_user(ui_edit_pat()) ? "NEW BEAT" : "GENERATE LOCKED");
}
static void transport(int on);
static void tbr_skip(void);
static void tbr_genre(int32_t e);
#include "tb303_live.c"          /* v2.2 LIVE */
#include "tb303_radio.c"         /* v2.2 RADIO */
#if TB_ROBOT
#include "tb303_robot.c"         /* v2.2 robot DJ (SMK-37 Elite) */
#endif
#if TB_KEYS101
/* v2.2.13 FM-1: KEYS 303 / 101. OCT+ then OCT- within 0.4 s switches; not saved (every boot starts on the 303). On the 101 the keys and
 * MIDI notes play it live (mono, last key: back to the highest key still held, legato as its PORTA MODE says), playing or stopped. */
static uint8_t k101_on V22_BSS, k101_cur V22_BSS, k303_sec V22_BSS, k303_page V22_BSS;
static uint8_t k101_kn[32] V22_BSS;             /* the note each FM-1 key started (an OCT change while held cannot strand it) */
static uint32_t k101_held[4] V22_BSS;           /* notes held, keys and MIDI (MIDI number: 48 = middle C) */
static uint32_t k_up_t V22_BSS;                 /* a lone OCT+ waiting its 0.4 s */
__attribute__((minsize)) static void k101_press(int n)
{
    if (n < 0) n = 0;
    if (n > 127) n = 127;
    k101_held[n >> 5] |= 1u << (n & 31);
    t101_live_put(1, n - 48, k101_on);          /* (101 note 0 = C3 at 8 FT: middle C plays the 101's own C, CHOICE) */
    k101_on = 1; k101_cur = (uint8_t)n;
}
__attribute__((minsize)) static void k101_release(int n)
{
    int h;
    if (n < 0) n = 0;
    if (n > 127) n = 127;
    k101_held[n >> 5] &= ~(1u << (n & 31));
    if (!k101_on || n != k101_cur) return;
    for (h = 127; h >= 0 && !((k101_held[h >> 5] >> (h & 31)) & 1u); h--) {}
    if (h < 0) { t101_live_put(0, 0, 0); k101_on = 0; }
    else { t101_live_put(1, h - 48, 1); k101_cur = (uint8_t)h; }
}
__attribute__((minsize)) static void k101_all_off(void)
{
    memset(k101_held, 0, sizeof k101_held);
    if (k101_on) t101_live_put(0, 0, 0);
    k101_on = 0;
}
__attribute__((minsize)) static void keys_toggle(void)
{
    if (tbr.on) return;                         /* (RADIO: the keys rest, RADIO plays the 101) */
    k101_all_off();
    if (!tbs.running && key_prev) { tb_live_put(0, 0, 0, 0); key_last = -100; }   /* (a 303 key held: its note ends) */
    ui_keys101 ^= 1u;
    ui_message(ui_keys101 ? "KEYS: 101" : "KEYS: 303");
    ui_dirty |= 7;
    if (ui_sec == SEC_LIVE || drum_keys_active()) return;   /* LIVE and the drum keys keep their page (drum pages: the keys stay the drums until you leave) */
    if (ui_keys101) {
        ui_rec = 0;
        if (ui_sec != SEC_101) { k303_sec = ui_sec; k303_page = ui_page; ui_sec = SEC_101; ui_page = PG_SH1; }
    } else if (ui_sec == SEC_101) { ui_sec = k303_sec; ui_page = k303_page; }   /* back to the 303 page it came from (PANEL at first) */
}
#endif
__attribute__((minsize)) static void keys_service(uint64_t now)
{
    uint64_t on = now & ~key_prev, off = key_prev & ~now;
    uint32_t k;
#if TB_KEYS101
    if (k101_on && (tbr.on || drum_keys_active())) k101_all_off();
#endif
    if (tbr.on) { key_prev = now; return; }     /* v2.2 RADIO: the keys rest */
    if (drum_keys_active() || ((key_prev >> 24) & 1u)) {
        for (k = 0; k < 27u; k++) if ((on >> k) & 1u) drum_key(k, key_accent(k));
        ui_fill_key = (uint8_t)(drum_keys_active() && ((now >> 24) & 1u));      /* key 25: FILL while held */
        key_prev = now;
        return;
    }
#if TB_KEYS101
    if (ui_keys101 && !ui_rec) {                /* v2.2.13: the keys play the 101 (REC still writes the 303's steps) */
        for (k = 0; k < 32u; k++) {
            if ((on >> k) & 1u) { int n = key_semis(k) + 48; k101_kn[k] = (uint8_t)(n < 0 ? 0 : n > 127 ? 127 : n); k101_press(k101_kn[k]); }
        }
        for (k = 0; k < 32u; k++) if ((off >> k) & 1u) k101_release(k101_kn[k]);
        key_prev = now;
        return;
    }
#endif
    for (k = 0; k < 64u; k++) {
        if (!((on >> k) & 1u)) continue;
        if (ui_rec) { rec_write(TB_NOTE, key_semis(k), key_accent(k)); ui_dirty |= 7; continue; }
        if (tbs.running) {                              /* CHOICE: playing, a key transposes from middle C */
            int t = key_semis(k);
            while (t > 12) t -= 12;
            while (t < -12) t += 12;
            tb_bank.transpose = (int8_t)t;
            trans_msg();
            continue;
        }
        tb_live_put(1, semis_cv(key_semis(k)), key_accent(k), (key_prev & ~off) != 0);   /* legato = slide */
        key_last = (int32_t)k;
    }
    if (off && !tbs.running && !ui_rec) {
        uint64_t held = now;
        if (!held) tb_live_put(0, 0, 0, 0);
        else if (key_last >= 0 && ((off >> key_last) & 1u)) {     /* back to the highest key still held, gliding */
            for (k = 63u; k > 0u && !((held >> k) & 1u); k--) {}
            tb_live_put(1, semis_cv(key_semis(k)), 0, 1);
            key_last = (int32_t)k;
        }
    }
    key_prev = now;
}
__attribute__((minsize)) static void midi_service(void)
{
    uint8_t st, d1, d2;
    while (midi_get(&st, &d1, &d2) != 0) {
        uint32_t ty = st & 0xF0u;
#ifdef DINGHY_HOST
        if (st >= 0xF8u || st == 0xF2u) tbc_rx(st, st == 0xF2u ? (uint32_t)d1 | (uint32_t)d2 << 7 : 0u);   /* (host: no TIMER5) */
#endif
        /* v1.4: clock, Start / Continue / Stop and SPP go to tb303_clock.c from the USB / TRS receivers (TIMER5,
           time-stamped); here only CLOCK INT acts on Start / Continue / Stop, as v1.3 did */
        if (tbc_mode == TBC_INT && (st == 0xFAu || st == 0xFBu)) { tb_run_req = 1; ui_dirty |= 7; continue; }
        if (tbc_mode == TBC_INT && st == 0xFCu) { tb_stop_req = 1; ui_dirty |= 7; continue; }
        if (st >= 0xF0u) { if (st == 0xFAu || st == 0xFBu || st == 0xFCu) ui_dirty |= 7; continue; }
        if (ui_midich && (st & 15u) + 1u != ui_midich) continue;
#if TB_KEYS101
        if (ui_keys101 && !tbr.on && (ty == 0x90u || ty == 0x80u)) { if (ty == 0x90u && d2) k101_press(d1 & 127u); else k101_release(d1 & 127u); continue; }   /* v2.2.13 */
#endif
        if (ty == 0x90u && d2) {
            int32_t s = (int32_t)d1 - 48;               /* MIDI C3 (48) = middle C */
            if (tbs.running) { while (s > 12) s -= 12; while (s < -12) s += 12; tb_bank.transpose = (int8_t)s; continue; }
            tb_live_put(1, semis_cv(s), d2 >= 100u || ui_liveacc, key_last == 1000);
            key_last = 1000;                            /* (a MIDI note: legato follows the next one) */
        } else if (ty == 0x80u || (ty == 0x90u && !d2)) {
            if (!tbs.running && key_last == 1000) { tb_live_put(0, 0, 0, 0); key_last = -100; }
        }
    }
}
static uint8_t fx_kept[3] V22_BSS;                     /* v2.2 (UX9): SEL on DELAY / REVERB / 303 EQ = on / off, the amounts kept */
__attribute__((minsize)) static void fx_bypass(void)
{
    if (ui_page == PG_DELAY) {
        if (tbfx_set.mix) { fx_kept[0] = tbfx_set.mix; tbfx_set.mix = 0; } else tbfx_set.mix = fx_kept[0] ? fx_kept[0] : 64;
        ui_message(tbfx_set.mix ? "DELAY ON" : "DELAY OFF (AMOUNT KEPT)");
    } else if (ui_page == PG_REVERB) {
        if (tbfx_set.s303 | tbfx_set.spad) { fx_kept[1] = tbfx_set.s303; fx_kept[2] = tbfx_set.spad; tbfx_set.s303 = tbfx_set.spad = 0; }
        else if (fx_kept[1] | fx_kept[2]) { tbfx_set.s303 = fx_kept[1]; tbfx_set.spad = fx_kept[2]; } else tbfx_set.s303 = 48;
        ui_message((tbfx_set.s303 | tbfx_set.spad) ? "REVERB ON" : "REVERB OFF (AMOUNT KEPT)");
    } else { tbfx_set.eq_on ^= 1u; ui_message(tbfx_set.eq_on ? "EQ ON" : "EQ OFF (BANDS KEPT)"); }
    tbfx_dirty = 1; ui_dirty |= 7;
}
__attribute__((minsize)) static void transport(int on)
{
    if (on) tb_run_req = 1; else tb_stop_req = 1;
    ui_dirty |= 7;
}
__attribute__((minsize)) static void controls(void)
{
    uint32_t b, rel;
    int32_t e;
    int k;
#if BOARD_SMK37
    static const int KN_ENC[4] = {ENC_KNOB1, ENC_KNOB2, ENC_KNOB3, ENC_KNOB4};
#else
    static const int KN_ENC[4] = {ENC_KNOB1, ENC_KNOB2, ENC_KNOB3, ENC_KNOB4};
#endif
    b = fm1_input_edges(&rel);
    if ((b & (1u << BTN_SAVE)) && tbr.on) { ui_message("SAVE: STOP RADIO FIRST"); b &= ~(1u << BTN_SAVE); }   /* v2.2 */
    if (b & (1u << BTN_SAVE)) {
        int r;
        if ((int32_t)(ui_save_armed_until - fm1_ms) > 0) { ui_save_armed_until = fm1_ms; tbl_swap(); if (tbr.rest) tbr_swap(); r = tb_save(); if (tbr.rest) tbr_swap(); tbl_swap(); if (r == 0) { ui_unsaved = 0; ui_message("SAVED"); } else ui_message("SAVE FAILED"); }
        else { ui_save_armed_until = fm1_ms + 3000u; ui_message("SAVE: PRESS SAVE AGAIN"); ui_msg_until = ui_save_armed_until; }   /* v2.2 (UX5): the prompt stays the 3 s SAVE waits */
    }
#if TB_KEYS101
    /* v2.2.13: OCT+ then OCT- within 0.4 s = KEYS 303 / 101 (taken before RADIO's OCT- then OCT+ can see the OCT-) */
    if (k_up_t && (b & (1u << BTN_OCT_DOWN)) && !(b & (1u << BTN_OCT_UP)) && fm1_ms - k_up_t <= 400u) { k_up_t = 0; keys_toggle(); b &= ~(1u << BTN_OCT_DOWN); }
#endif
    if (tbr_oct(b)) b &= ~((1u << BTN_OCT_DOWN) | (1u << BTN_OCT_UP));   /* v2.2 RADIO on / off (LIVE: OCT- then OCT+) */
#if TB_KEYS101
    if (k_up_t && fm1_ms - k_up_t > 400u) { k_up_t = 0; b |= 1u << BTN_OCT_UP; }   /* a lone OCT+: the octave, 0.4 s late */
    else if (!tbr.on && (b & (1u << BTN_OCT_UP)) && !(b & (1u << BTN_OCT_DOWN))) { if (k_up_t) { if (ui_kboct < 2) ui_kboct++; } k_up_t = fm1_ms | 1u; b &= ~(1u << BTN_OCT_UP); }
#endif
    tbl_glo(b, rel);                            /* v2.2 GLO: short = the model (on release), held = LIVE */
    b &= ~(1u << BTN_GLO);
    if (ui_sec == SEC_LIVE) b &= ~tbl_buttons(b, rel);
    if ((b & (1u << BTN_OCT_DOWN)) && (b & (1u << BTN_OCT_UP))) { ui_kboct = 1; ui_message("KEYS: MID"); }
    else if (b & (1u << BTN_OCT_DOWN)) { if (ui_kboct > 0) ui_kboct--; ui_message(ui_kboct == 0 ? "KEYS: DOWN" : "KEYS: MID"); }
    else if (b & (1u << BTN_OCT_UP)) { if (ui_kboct < 2) ui_kboct++; ui_message(ui_kboct == 2 ? "KEYS: UP" : "KEYS: MID"); }
    if (b & (1u << BTN_HOME)) open_section(SEC_PANEL);
#if BOARD_SMK37
    if (b & (1u << BTN_KNOB_BANK)) open_section(SEC_PANEL);
    if (b & (1u << BTN_FADER_BANK)) { ui_fader_bank ^= 1u; ui_message(ui_fader_bank ? "FADERS: ACC TUNE TEMPO VOL" : "FADERS: CUT RES ENV DEC"); }
    if (b & (1u << BTN_LEFT)) { if (ui_page == PG_STEP) cursor_move(-1); else open_section(ui_sec); }
    if (b & (1u << BTN_RIGHT)) { if (ui_page == PG_STEP) cursor_move(1); else open_section(ui_sec); }
#endif
    /* v2.2 sections: HOME/PATCH 303 SOUND, SEQ 303 PATTERN, EDIT/PARA DRUMS, ARP GHOST, FX FX, ENV/CHORD SEQUENCER, LFO/NOTE REPEAT SETUP */
    if (b & (1u << BTN_ENV)) open_section(SEC_SEQ);
    if (b & (1u << BTN_SEQ)) {                  /* v2.2.5: SEQ opens NEW MELODY first (EDIT NOTES is the fourth page); on EDIT NOTES with step-record on it writes a TIE */
        if (ui_rec && ui_page == PG_STEP) rec_write(TB_TIE, 0, 0);
        else { if (ui_rec) { ui_rec = 0; ui_message("STEP REC OFF"); } open_section(SEC_PAT); }   /* (REC lit elsewhere: SEQ ends it and pages on) */
    }
    if (b & (1u << BTN_ARP)) open_section(SEC_PAD);
    if (b & (1u << BTN_FX)) open_section(SEC_FX);
    if (b & (1u << BTN_LFO)) { if (ui_page == PG_SETUP2) open_section(SEC_101); else open_section(SEC_SETUP); }   /* v2.2.9: SETUP, SYSTEM INFO, then the SH-101 pages; LFO again from there: SETUP */
    if (b & (1u << BTN_EDIT)) open_section(SEC_DRUM);
    if (b & (1u << BTN_PLAY)) transport(!tbs.running);
    if (ui_sec == SEC_DRUM) {                   /* v1.4: REC on the drum pages (P-Vox's) */
        int held = (fm1_in.buttons >> BTN_REC) & 1u;
        ui_fill_rec = (uint8_t)((ui_page == PG_DRUMS || ui_page == PG_PERF) && held);   /* FILL while REC is down */
        if (b & (1u << BTN_REC)) {
            if (ui_page == PG_DDRIFT) { tbd_restore(); ui_message("DRUMS: RESTORE"); }
            else if (ui_page == PG_GROOVE) { ui_message(tbd_break_press() ? (tbd.brk ? "BUILD, THEN THE DROP" : "BREAK FROM THE NEXT BAR") : "BREAK: PLAY FIRST"); ui_rec_t0 = fm1_ms; }
            else if (ui_page != PG_DRUMS && ui_page != PG_PERF) { ui_drec ^= 1u; ui_message(ui_drec ? "DRUM REC: LANE KEYS 17-24" : "DRUM REC OFF"); }
            ui_dirty |= 7;
        }
        if (ui_page == PG_GROOVE && held && (tbd.brk || tbd.brk_req) && fm1_ms - ui_rec_t0 >= 600u && ui_rec_t0) { tbd.brk_req = 3; ui_rec_t0 = 0; ui_message("DROP AT THE NEXT BAR"); }
        b &= ~(1u << BTN_REC);
    }
    if ((b & (1u << BTN_REC)) && ui_page >= PG_GEN1 && ui_page <= PG_GEN3) {   /* REC on ACID GEN / EVOLVE = one-step undo (v2.2: all three pages) */
        evolve_undo();
        b &= ~(1u << BTN_REC);
    }
    if (b & (1u << BTN_REC)) {
        ui_rec ^= 1u;
        if (ui_rec) { ui_sec = SEC_PAT; ui_page = PG_STEP; ui_cursor = 0; }
        ui_message(ui_rec ? "REC: KEY/SEL=REST/SEQ=TIE" : "STEP REC OFF");
        ui_dirty |= 7;
    }
    if (b & (1u << BTN_SEL)) {
        if (ui_page > PG_PANEL_B && ui_page != PG_DFX && ui_page != PG_DLANE && ui_page < PG_SEQ) ui_unsaved = 1;   /* (UX5: SEL acts on these pages) */
        if (ui_rec) rec_write(TB_REST, 0, 0);
        else if (ui_page == PG_GEN1 || ui_page == PG_GEN2) generate_now();
        else if (ui_page == PG_GEN3) { if (tb_evo_on) evolve_request(); else generate_now(); }
        else if (ui_page == PG_DF1 || ui_page == PG_DF2) { kn[TBK_MODEL] ^= 1u; tb_publish(); ui_message(kn[TBK_MODEL] ? "MODEL: DEVILFISH" : "MODEL: ORIGINAL"); }   /* v2.2 */
        else if (ui_page == PG_DELAY || ui_page == PG_REVERB || (ui_page >= PG_EQ1 && ui_page <= PG_EQ3)) fx_bypass();   /* v2.2 (UX9) */
        else if (ui_page == PG_DF3) {           /* v1.5: BASS ON/OFF; the knob keeps its amount (ramped in tb303_render) */
            tb_bass_on ^= 1u; tb_publish();
            ui_message(tb_bass_on ? "BASS ON" : "BASS OFF (AMOUNT KEPT)"); ui_dirty |= 7;
        }
        else if (ui_page == PG_DRUMS) { tbd_set.on ^= 1u; ui_message(tbd_set.on ? "DRUMS ON" : "DRUMS OFF"); ui_dirty |= 7; }
        else if (ui_page == PG_PAD1) { tbp_toggle(); ui_message(tbp_set.on ? "GHOST ON" : "GHOST OFF"); ui_dirty |= 7; }   /* v2.1 GHOST */
        else if (ui_page == PG_PAD2 || (TBG_FULL && ui_page == PG_PAD4 + 1)) { tbg_frz ^= 1u; tbp_publish(); ui_message(tbg_frz ? "GHOST FROZEN" : "GHOST MOVES"); ui_dirty |= 7; }
        else if (ui_page == PG_PAD3) { tbp_seed_roll(ui_edit_pat()); ui_message("NEW GHOST SEED"); ui_dirty |= 7; }
        else if (ui_page == PG_PAD4) { tbp_seed_mutate(ui_edit_pat()); ui_message("GHOST MUTATED"); ui_dirty |= 7; }
#if TBG_FULL
        else if (ui_page == PG_PAD6) { tbp_copy_scene(); ui_message(tbp_set.edit ? "SCENE B COPIED TO A" : "SCENE A COPIED TO B"); ui_dirty |= 7; }
#endif
        else if (ui_page == PG_SH1) { t101_pset(T101_ON, !t101_p[T101_ON]); ui_unsaved = 1; ui_message(t101_p[T101_ON] ? "101 ON" : "101 OFF"); ui_dirty |= 7; }   /* v2.2.9 SH-101 */
        else if (ui_page == PG_SH2) { t101_seed_roll(); ui_unsaved = 1; ui_message("NEW 101 LINE"); ui_dirty |= 7; }
        else if (ui_page == PG_DDRIFT) { tbd_set.drift ^= 1u; ui_message(tbd_set.drift ? "DRUM DRIFT ON" : "DRUM DRIFT OFF"); ui_dirty |= 7; }
        else if (ui_page == PG_GROOVE || ui_page == PG_DGEN) { ui_message(tbd_generate_user(ui_edit_pat()) ? "NEW DRUM BEAT (USER)" : "GENERATE LOCKED"); ui_dirty |= 7; }
        else if (ui_page == PG_PERF) { tbd_set.perf ^= 1u; ui_message(tbd_set.perf ? "PERFORM KEYS ON" : "PERFORM KEYS OFF"); ui_dirty |= 7; }
        else if (ui_page == PG_DSTEP) {          /* the cursor step: off, hit, accent, ghost, off */
            static const uint8_t NX[4] = {2, 0, 3, 1};
            uint32_t pp = ui_edit_pat(), l = ui_dlane & 7u;
            tbd_pat_t *u = tbd_edit_user(pp);
            u->v[l] = tbd_put(u->v[l], ui_dstep & 15u, NX[tbd_cell(u->v[l], ui_dstep & 15u)]);
            tbd_edit_done(pp);
            ui_dirty |= 6;
        } else if (ui_page == PG_DLANE) { ui_dlane = (uint8_t)((ui_dlane + 1u) & 7u); tbd_audition(ui_dlane, 2); ui_dirty |= 7; }
        else if (ui_page == PG_STEP) {
            tb_pat_t *p = ui_pat();
            step_set_time(p, ui_cursor, p->time[ui_cursor] == TB_NOTE ? TB_REST : TB_NOTE, TB_NOTE_DEF);
            ui_dirty |= 6;
        }
    }
    e = fm1_enc_take(ENC_SELECT);
    if (e && ui_sec == SEC_LIVE) { if (tbr.on) tbr_genre(e); else tbl_tempo(e); e = 0; }   /* v2.2 LIVE: SELECT = the tempo; v2.2.6 RADIO: GENRE */
    if (e) { if (ui_page == PG_STEP) cursor_move(e); else if (SEC_N[ui_sec] > 1) { ui_page = (uint8_t)(SEC_FIRST[ui_sec] + ((int)(ui_page - SEC_FIRST[ui_sec]) + (e > 0 ? 1 : (int)SEC_N[ui_sec] - 1)) % SEC_N[ui_sec]); ui_dirty |= 7; } }
    e = fm1_enc_take(ENC_PRESETS);
    if (tbr.on) e = 0;                          /* v2.2 RADIO: PRESETS and ALGORITHM rest */
    if (e) pattern_select((tb_bank.next < TB_NPAT ? tb_bank.next : ui_edit_pat()) + e);
    e = fm1_enc_take(ENC_ALGORITHM);
    if (tbr.on) e = 0;
    if (e) { int t = tb_bank.transpose + e; if (t < -12) t = -12; if (t > 12) t = 12; tb_bank.transpose = (int8_t)t; trans_msg(); }
    for (k = 0; k < 4; k++) {
        e = fm1_enc_take((uint32_t)KN_ENC[k]);
        if (e) knob_turn(k, e);
    }
#if BOARD_SMK37
    {   /* faders: a fader that moves takes its parameter over (no jump at boot) */
        static const uint8_t FA[2][4] = {{TBK_CUTOFF, TBK_RESO, TBK_ENVMOD, TBK_DECAY}, {TBK_ACCENT, TBK_TUNE, TBX_TEMPO, TBK_VOLUME}};
        for (k = 0; k < 4; k++) {
            uint8_t v = fm1_in.fader[k];
            if (!ui_fader_init) { ui_fader_last[k] = v; continue; }
            if (v == ui_fader_last[k]) continue;
            ui_fader_last[k] = v;
            if (tbr.on) continue;               /* v2.2 RADIO: the faders rest (taken over at the next move after it) */
            if (ui_sec == SEC_101) { static const uint8_t FH[4] = {T101_CUT, T101_RES, T101_ENVD, T101_D}; t101_pset(FH[k], v); ui_pop((uint8_t)(TBX_H0 + FH[k])); ui_unsaved = 1; ui_dirty |= 7; continue; }   /* v2.2.9: in the 101 pages the faders are its CUTOFF, RESONANCE, ENV DEPTH, DECAY */
            ui_pop(FA[ui_fader_bank][k]);
            if (FA[ui_fader_bank][k] == TBX_TEMPO) { tb_bpm = (uint16_t)(60u + v * 120u / 127u); ui_dirty |= 3; }
            else { kn[FA[ui_fader_bank][k]] = v; tb_publish(); }
        }
        ui_fader_init = 1;
    }
    {   /* pads = the 16 steps: a hit moves the cursor there (and opens STEP); on the cursor it toggles NOTE / REST */
        int32_t pe;
        while ((pe = smk_pad_take()) >= 0) {
            uint32_t pad = (uint32_t)pe >> 8 & 15u;
            if (!(pe & 0x7F) || tbr.on) continue;   /* (v2.2 RADIO: the pads rest) */
            if (ui_sec == SEC_LIVE) { tbl_end(); ui_message("LIVE OFF"); }   /* v2.2: a pad hit opens STEP: LIVE ends */
            if (ui_sec == SEC_DRUM) {           /* v1.4: DRUM STEP / LANE: the lane's 16 steps; else pads 1-8 play lanes 1-8 */
                if (ui_page == PG_DSTEP || ui_page == PG_DLANE) drum_step_toggle(pad, (pe & 0x7F) >= 100 ? 3u : 2u);
                else if (pad < 8u) drum_lane_hit(pad, (pe & 0x7F) >= 100 ? 3u : 2u);
                ui_dirty |= 7;
                continue;
            }
            if (ui_page == PG_STEP && ui_cursor == pad) {
                tb_pat_t *p = ui_pat();
                step_set_time(p, pad, p->time[pad] == TB_NOTE ? TB_REST : TB_NOTE, TB_NOTE_DEF);
            } else { ui_sec = SEC_PAT; ui_page = PG_STEP; ui_cursor = (uint8_t)pad; }
            ui_dirty |= 7;
        }
        while (smk_extkey_take() >= 0) {}
    }
#endif
}
__attribute__((minsize)) static void leds(void)
{
    if (ui_sec == SEC_LIVE) {                   /* v2.2 LIVE: lit = playing; FX = a throw; SEQ = a break / build; LFO = layer B; GLO blinks (RADIO: fast) */
        fm1_led_key(BTN_HOME, !(tbl_mute & 1u));
        fm1_led_key(BTN_ARP, !(tbl_mute & 4u) && tbp_set.on);
        fm1_led_key(BTN_FX, tbl.thr || tbr_mix);   /* (v2.2.8: lit while RADIO MIX is up) */
        fm1_led_key(BTN_SEQ, tbd.brk != 0 || tbrv.skip);
        fm1_led_key(BTN_LFO, ui_page == PG_LIVE_B);
        fm1_led_key(BTN_ENV, 0);
        fm1_led_key(BTN_GLO, (fm1_ms >> (tbrv.on ? 7 : 9)) & 1u);
        fm1_led_key(BTN_PLAY, tbs.running && tbs.ht < 6u);
        fm1_led_key(BTN_REC, ui_fill_rec);
        return;
    }
    fm1_led_key(BTN_HOME, ui_sec == SEC_PANEL);
    fm1_led_key(BTN_ENV, ui_sec == SEC_SEQ);
    fm1_led_key(BTN_SEQ, ui_sec == SEC_PAT);
    fm1_led_key(BTN_ARP, ui_sec == SEC_PAD);
    fm1_led_key(BTN_FX, ui_sec == SEC_FX);
    fm1_led_key(BTN_LFO, ui_sec == SEC_SETUP || ui_sec == SEC_101);
    fm1_led_key(BTN_GLO, kn[TBK_MODEL] != 0);
    fm1_led_key(BTN_PLAY, tbs.running && tbs.ht < 6u);  /* (blinks with the steps) */
    fm1_led_key(BTN_REC, ui_rec);
}

#ifdef DINGHY_HOST
static void tb_padcfg(const char *tag)          /* host tests: the whole GHOST setting (A, then B), as one line */
{
    uint32_t i;
    const uint8_t *a = &tbp_set.on, *b = &tbp_setb.on;
    printf("pad cfg %s: on %u level %u mood %u follow %u color %u every %u voices %u spread %u loops %u line %u lock %u length %u pulse %u tone %u shape %u motion %u tide %u ens %u grain %u midi %u morph %u edit %u link %u B",
           tag, a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9], a[10], a[11], a[12], a[13], a[14], a[15], a[16], a[17], a[18], a[19], a[20], a[21], (unsigned)tb_evo_pad);
    for (i = 1; i <= TBG_TIDE; i++) printf(" %u", b[i]);
    printf(" seeds");
    for (i = 0; i < 16u; i++) printf(" %04x", (unsigned)tbp_pseed[i]);
    printf("\n");
}
#endif
#ifdef DINGHY_HOST
/* host tests only: TB_GEN="scale root" and TB_PAT0="16 tokens" (- rest, ~ tie, K note key 0..12, ^ up, v down, ! accent) set pattern 1 */
static void tb_host_env(void)
{
    const char *g = getenv("TB_GEN"), *s = getenv("TB_PAT0");
    unsigned a, b;
    if (g && sscanf(g, "%u %u", &a, &b) == 2) { tb_gen.scale = (uint8_t)a; tb_gen.root = (uint8_t)b; }
    tbp_host_env();                              /* v2.1: TB_GHOST="on=1 mood=2 ..." (tb303_pad.c) */
    if (getenv("TB_PDUCK")) tbd_set.pduck = (uint8_t)atoi(getenv("TB_PDUCK"));   /* v2.2: PAD DUCK 0-127 */
    if (getenv("TB_DUCK")) tbd_set.duck = (uint8_t)atoi(getenv("TB_DUCK"));
    if (s) {
        tb_pat_t *p = &tb_bank.pat[0];
        uint32_t i = 0, k = 0;
        char tok[16];
        int n;
        memset(p, 0, sizeof *p);
        p->len = 16;
        while (i < 16u && sscanf(s, "%15s%n", tok, &n) == 1) {
            s += n;
            if (tok[0] == '-') p->time[i] = TB_REST;
            else if (tok[0] == '~') p->time[i] = TB_TIE;
            else {
                uint32_t oct = 1, acc = 0, j;
                for (j = 0; tok[j]; j++) { if (tok[j] == '^') oct = 2; if (tok[j] == 'v') oct = 0; if (tok[j] == '!') acc = 1; }
                p->time[i] = TB_NOTE;
                p->pitch[k++ & 15u] = TBP_MAKE((uint32_t)atoi(tok), oct, acc, 0);
            }
            i++;
        }
    }
}
#endif
__attribute__((noinline, minsize)) static void app_main(void)   /* v2.1: noinline (inlined into fm1_cstart it costs 1.3 KB) */
{
    uint32_t last_ms = 0;
#if BOARD_SMK37
    smk_pad_events = 1;         /* the pads are the 16 steps (hardware pad 0..7 top row = steps 1..8, 8..15 = 9..16) */
#endif
    tb_voice_reset();
    tbd.rng = 0x89ABCDEu;                       /* (the drums' own random numbers, never the 303 generator's) */
    t101_defaults();
    if (tb_load() != 0) tb_defaults();
    t101_blob_load();                           /* v2.2.9: the SH-101 settings (blob 3); none stored: its defaults */
#ifdef DINGHY_HOST
    t101_cfg("boot");
#endif
    if (tb_migrated) ui_message(tb_migrated == 2u ? "v1.4 SAVE: BASS OFF" : "v1.3 SAVE: MIGRATED");
#ifdef DINGHY_HOST
    if (getenv("TB_TITLE_CHECK")) tb_title_check();
    if (getenv("TB_FIT_CHECK")) lg_fit_check();
    if (getenv("TB_STEP_LOG")) tb_steplog = fopen(getenv("TB_STEP_LOG"), "w");
    if (getenv("TB_PADONLY")) tb_padonly = 1;
    tb_host_env();
    tbfx_host_env();
#endif
    palette_set(ui_pal);
    tb_coef_publish(kn);
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui_dirty = 7;
#ifdef DINGHY_HOST
    printf("TB-303 app: model %s, pattern %u, %u BPM, skin LARGE (palette byte %u), pad %s, evolve %s\n", kn[TBK_MODEL] ? "DEVILFISH" : "ORIGINAL", tb_bank.cur + 1u, tb_bpm,
           (unsigned)ui_pal, tbp_set.on ? "ON" : "OFF", tb_evo_on ? "ON" : "OFF");
    tb_padcfg("boot");
    tbfx_cfg("boot");
#endif
    for (;;) {
        uint64_t keys;
        platform_poll();
        midi_service();
#if TBG_FULL
        tbp_midi_service();                     /* v2.1: GHOST MIDI OUT (queued by the plan) */
#endif
        if (tbg_chg) { tbg_chg = 0; if (ui_page == PG_PAD1) ui_dirty |= 1; }   /* the live chord in the title */
        controls();
        tb_evo_service();
        tbr_service();                          /* v2.2 RADIO (once per new 16th) */
        tbl_service();                          /* v2.2 LIVE: a throw easing back */
        t101_service();                         /* v2.2.9 SH-101: the lane follows its seed / the 303's scale */
#if BOARD_SMK37
#ifdef DINGHY_HOST
        keys = (uint64_t)fm1_in.notes << SMK_KEY_F3;    /* (the host script sets the 27 FM-1 note bits) */
#else
        keys = fm1_in.keys;
#endif
#else
        keys = fm1_in.notes;
#endif
        keys_service(keys);
        tbd.fill_hold = (uint8_t)(ui_fill_key | ui_fill_rec | tbr.fill);
        if (tbs.running != ui_shown_run) { ui_shown_run = tbs.running; ui_dirty |= 5; }
        if (tbs.running && tbs.play_step != ui_shown_step) { ui_shown_step = tbs.play_step; ui_dirty |= 4; if (tbs.play_step == 0) ui_dirty |= 1; }
        if (ui_msg && (int32_t)(ui_msg_until - fm1_ms) <= 0) ui_dirty |= 1;
        if (fm1_ms - last_ms >= 15u) { last_ms = fm1_ms; ui_draw(); }   /* (sk_present repaints only changed bands) */
        tbm_step();                             /* v1.3: the USB screen mirror sends what changed (tb303_mirror.c) */
        leds();
    }
}
