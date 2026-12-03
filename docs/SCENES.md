# HV-303 v1.9 SCENES — design record

Status: **implemented** in `/workspace/tb303-firmware` (common/tb303_pad.c, tb303_app.c). Built as `v1.9-3030` for FM-1_3030 and
SMK-37 Elite_3030, built separately. Authorised by Hans: "Ok let's not waste time and go with scenes" (t87u), "Yes code it" (t88u).
This file records the decisions made while building. The earlier design report is `PROPOSAL.md` (sections 3-4 for the references).

## 1. What SCENES is

The pad no longer plays a fixed chord pattern. It reads the notes the 303 pattern plays and picks chords that fit them; each of the
16 patterns has a saved 16-bit **scene seed** that sets the chord rhythm, the loop and some tie-breaking; a PAD LINK switch on
ACID GEN 3/3 ties the seed to the generator and EVOLVE.

* Default OFF everywhere. Pad OFF = audio **bit-identical** to v1.8 (the v1.3, v1.4, v1.5, v1.6, v1.7 and v1.8 audio hashes all pass).
* EVOLVE stays OFF until switched on, and PAD LINK is OFF on every fresh unit and every migrated save.
* The drum kit file `common/tb303_drum_samples.h` is byte-for-byte the v1.8 file (436,467 B of samples).

## 2. Decisions

### 2.1 Harmony
* **Key**: ACID GEN SCALE / ROOT plus the TRANSPOSE setting (`tb_gen`, `TB_SCALES`, `tb_bank.transpose`).
* **Chord = scale degree + scale steps stacked on it** (so quality comes from the scale). 3 tones always. Shapes in scale steps
  (n = notes in the scale): TRIAD {0,2,4}; 7TH {0,2,n-1} (255 in the table means n-1, so a 5-note scale does not give a cluster);
  SUS {0,3,4}; QUARTAL {0,3,6}. The earlier `(step*n)/7` scaling gave minor-second clusters in the 5-note default scale and was dropped.
* **STYLE RIFF** (LOF-1 style scoring, our own code): at every chord slot, for each degree d, score = prior(d) + 6 if d is the current
  chord + a seeded bias (hash of the scene seed, slot and d, scaled by `pull = 4 + DRIFT*3/2`) + sum over the 12 pitch classes of
  (weight of that pitch class in the slot: 2, +2 for an accented note, +1 on a downbeat step, the maximum over the slot) x IVS[interval above the chord root] (+2 if it is a voiced chord tone).
  `IVS = {10,-5,0,8,8,2,-3,6,-3,1,4,3}`. Scoring by interval above the root (not by membership) is what stops the picker choosing
  clusters (a membership score ignored the unvoiced fifth). A change must beat the current chord by 6 (a margin), so the pad does not jump.
  The weights are read from the **playing pattern's data** (`tb_bank.pat[]`, times and pitches), per slot, so they follow EVOLVE, ACID GEN
  and any edit with no hook. The slot after the current one is read from `tb_bank.next` at the wrap.
* **STYLE WALK**: only the degrees in a 7x4 "leads to" table (`TBP_NEXT`, e.g. i -> bVI, bVII, iv, v) are candidates, the current degree
  is excluded (it always moves) and the previous degree is -12 (no bouncing). The best fit among those wins, with no margin.
* **STYLE LOOP**: a 4-chord loop from 8 (`TBP_LOOPS`, e.g. i bVI III bVII), chosen by bits 7-9 of the pattern's scene seed.
* **STYLE HOLD**: the tonic.
* **EVERY**: 1/8T, 1/8, 1/8., 1/4T, 1/4, 1/4., 1/2T, 1/2 BAR, 1/2., 1 BAR, 2 BARS, 4 BARS (v1.9.1: stored 6 0 7 8 1 9 10 2 11 3 4 5 in knob order; the stored values 0..5 are v1.9's); a "bar" is one pass of the 303 pattern (its own length), not a fixed 16 steps.
* **Voice leading** (Tymoczko): of the 3 inversions x 3 octaves, the voicing with the smallest summed movement from the last chord
  (x4) + inversion penalty + off-centre octave penalty + a centring cost on the register (this fixed a slow drift up to G5); a note the new
  chord shares with the old one stays in its voice. Range G3..G5 (outside costs +200).
* **BREATH** (AMB-1 idea): each tone has its own phase and rate, ratio 256 : 310 : 366 (1 : 1.21 : 1.43) of the chord-slot length (at least
  one pattern cycle); gain is a swell and fall per tone. Only breath gains run in the audio path.
* **COMP**: a Euclidean pattern (Toussaint) of HITS (SCENE = 3 + bits 4-6 of the seed, so 3..10) in 16 steps, rotated by bits 0-3 of the seed;
  each hit plays if `hash(seed, slot, step, cycle) % 100 < CHANCE`. A deterministic hash, not `tb_rand`: the generator's RNG and
  reproducibility are untouched, and a scene replays the same way every time.
* **DRIFT**: the filter wanders to a new target each slot (~3 s smoothing), and the seed's pull on the chord choice grows (`pull` above).

### 2.2 Scene seeds
One `uint16_t` per pattern slot (`tbp_pseed[16]`): bits 0-3 rotation, 4-6 hits, 7-9 loop, 10-15 salt (salt feeds the tie-break hash).
Defaults: `hash(i)` per slot (e.g. P1 = fb03). `SEL` on PAD PLAY 2/3 rolls the seed of the pattern being edited ("NEW PAD SCENE").
PAD LINK ON: a full ACID GEN generate rolls the pattern's seed; an evolve (SEL or AUTO) mutates **one** of the four fields about one
time in four (`(hash(seed, counter) & 3) == 0`). Verified: exactly one field changes.

### 2.3 STOP
v1.8 kept sounding after STOP (measured: 1,066 RMS 8-12 s after STOP; the pad-OFF level is 67). v1.9: while stopped the pad is released
(no re-trigger, the envelope falls), and a live key blooms a chord for 52,920 samples (1.2 s). Measured after STOP: 67 = pad OFF.
In the pad-alone render the tail reaches 0 in about 0.75 s in PAD, STRUM, ARP and BREATH.

### 2.4 STAB and COMP (a v1.8 bug found on the way)
The v1.8 STAB envelope was a per-sample multiply `env = env * kenv >> 16` with `kenv = 64000 - dec*80`: a time constant of about one
millisecond, i.e. a click, in v1.8 too (measured: peak 1,476, RMS ~0 in 0.25 s windows). v1.9 sets `kenv = 65536 - 65536/tau` with
`tau = 3000 + dec*150` samples (a few tens of ms to ~0.5 s). Measured pad-alone: STAB peak RMS 1,058, COMP 929, dying to 0 between hits and after STOP.
This changes STAB in v1.9 (v1.8's STAB was close to silent); pad OFF is unaffected.

### 2.5 STAB, v1.9.1 (a hardware report: "stab doesn't work, it never has")
Traced end to end (page value -> FEEL -> `tbp_set.mode` -> `tbp_publish` -> `tbpv.mode`/`kenv` -> trigger in `tbp_plan` on core 0 -> `tbp_mix` on core 1 -> `tb_mix` on core 0).
* v1.7 / v1.8: the envelope decayed with a time constant of about 2 ms (`kenv = 64000 - dec*80`, a multiply per sample): a click, not a chord. That is why STAB "never worked".
* v1.9: the trigger, the data hand-over (core 0 writes `tbpv.env` before it starts core 1, reads after `fm1_cpu1_wait`, `csync` around each, shared caches) and the knob mapping have no device-only difference from the host build; the host and the device run the same `tbp_mix`.
  What v1.9 left was loudness: pad alone, STAB's RMS was 366 against the PAD mode's 1,161 (and the pad sits ~16 dB under a full mix), with the stab's filter at the pad's TONE (about 700 Hz at the default): a dull thump 10 dB under the sustained pad.
* v1.9.1: `tbp_mix` opens the filter on a stab (+6000 on the coefficient at full envelope, falling with the envelope) and runs the stab 6 dB hotter (`esh` 14 instead of 15). Pad alone, final v1.9.1 build: STAB RMS 956 over 13 s, loudest 0.1 s window 3,402 (the sustained PAD is 1,427 RMS with the two-pole filter), peak 10,881, a 0.3-0.5 s ring, dead between hits and after STOP; COMP 1,290 RMS. Only STAB and COMP change; every other FEEL and pad OFF are bit-identical to v1.9.
* Not verified: how it sounds on the device. The host tests measure level and length only.

### 2.6 v1.9.1: HITS / CHANCE / DRIFT, the LFO, EVERY (hardware reports)
* **HITS, CHANCE (cause):** the code read both only in the COMP branch of `tbp_plan` (`mode == COMP && comp_hit && hash < chance`), so in PAD / STAB / STRUM / ARP / BREATH they could not do anything, and the manual said "for COMP only". In COMP the knobs did reach the engine on the host (HITS 3 -> 6 -> 10 gave 3.1 -> 5.4 stabs a bar), but the COMP stab was 10 dB under the PAD level and dark (section 2.5), and CHANCE 80 against 100 drops one hit in five.
  **Fix:** a HITS value 1..16 plays the same rhythm in the other feels: STAB adds a stab on each hit, the others pump (`tbpv.dip`, a 90 % level dip with a 0.7 ms attack and a ~0.1 s release). SCENE in those feels = no rhythm, so v1.9 settings sound as before. CHANCE decides each hit.
* **DRIFT (cause):** it added `+-64 * DRIFT` to the cutoff coefficient (TONE 40 = 3400): at 100 the filter closed to silence (24.8 dB level swing, an on/off wobble), at 25 it was hidden under the LFO, and the 3 s smoothing was longer than a 1-bar chord slot, so it only ever got half way to each target.
  **Fix:** the wander is upward from TONE (x1 .. x4 of the coefficient, up to two octaves), so the level stays put; the smoothing is ~0.75 s.
* **LFO (cause):** it added `+-80 * DEPTH` to the cutoff coefficient of a one-pole low-pass at a dark TONE: the cutoff swept down through the chord's fundamentals (a pad of 262-392 Hz at a 300 Hz cutoff) and the level moved with it (5 dB at depth 25, 24.5 dB at depth 50, 19 dB at TONE 10). **Fix:** the LFO opens the cutoff from TONE up (x2 at depth 25, x5 at 100), the filter has two poles (steeper, so the sweep is heard as brightness) each opened 1.5x to keep TONE's old brightness and level. The (inaudible, +-0.001 Hz) detune LFO is unchanged.
* **EVERY:** + 1/8T 1/8. 1/4T 1/4. 1/2T 1/2. Stored 6..11 (v1.9's 0..5 unchanged); the knob steps through 6 0 7 8 1 9 10 2 11 3 4 5. A twelfths-of-a-step clock (`tbp_acc`) fires a chord on the first 303 step at or after each boundary.
* Host measurements: `tests-host/v191_checks.sh`.

### 2.5 Controls (both boards)
Pad pages come after DRUM LANE in the EDIT (SMK: PARA) section (`SEC_N` = 11). Titles: `PAD HARMONY 1/3`, `PAD PLAY 2/3 SEL=NEW`, `PAD SND 3/3 SEL=GEN`
("SND" because "PAD SOUND 3/3 SEL=GEN" was cut by the title plate to "SEL=GE"). A pattern number (P1..P16) is appended by the plate.

| Page | FM-1 K1..K4 (SMK K5..K8) | SEL (SMK SCALE) |
|---|---|---|
| PAD HARMONY 1/3 | LEVEL 0-127 (80), STYLE RIFF/WALK/LOOP/HOLD (RIFF), EVERY 1/8..4 BARS (1 BAR), CHORD TRIAD/7TH/SUS/QUARTAL (TRIAD) | pad ON/OFF |
| PAD PLAY 2/3 | FEEL PAD/STAB/STRUM/ARP/BREATH/COMP (PAD), HITS SCENE,1-16 (SCENE), CHANCE 0-100 (80), DRIFT 0-100 (0) | new scene for this pattern |
| PAD SND 3/3 | TONE (40), LFO RATE (30), LFO DEPTH (25), LOCK OFF/SOUND/ALL (OFF) | GENERATE a new sound |
| ACID GEN 3/3 | EVOLVE, NOTES, AUTO, **PAD LINK** OFF/ON (OFF) | evolve / generate |

HITS and CHANCE act on FEEL COMP only. Screenshots (LARGE, 3x): `final/*-large-pad1-off|on, pad2, pad3` and ACID GEN 3/3 `*-large-evolve-*`
for both boards; the CLASSIC-skin pages are in `final/classic-skin-pad-pages-...png`.

## 3. Save format 6

`tb_save_t` (ver 6) = the ver 5 record up to `pad`, then the new `tbp_set_t pad` (adds style, every, hits, chance, drift, res), `evo, evo_notes,
evo_auto, evo_pad` (evo_pad = PAD LINK, reserved 0 in v1.8), then `uint16_t pseed[16]`. 1,756 B (v1.8: 1,720 B). Loading:
* ver 6: as saved (`tbp_clamp_set` bounds every field).
* ver 5: read into the front of the ver 6 buffer (a prefix up to `pad`, by `__builtin_offsetof`), the rest zeroed, seeds at their defaults,
  PAD LINK OFF, pad settings mapped (below). EVOLVE on/notes/auto kept.
* ver 4: the same, with EVOLVE OFF (as v1.8 did). ver 2/3 and ver 1: the pad at its defaults (OFF), as v1.8 did.

**Exact v5 (v1.7/v1.8) -> v6 mapping** (`tbp_from5`):

| v1.8 field | v1.9 |
|---|---|
| on, level, tone, lfo_rate, lfo_depth, lock, wave, mode (now FEEL), detune, pwm, atk, dec, seed | copied as is |
| chord AUTO(0), MIN(2), MAJ(3) | CHORD TRIAD |
| chord 5TH(1), SUS2(4), SUS4(5) | CHORD SUS |
| chord MIN7(6), 7TH(7) | CHORD 7TH |
| follow NOTE(0), 1/8(1) | STYLE RIFF, EVERY 1/8 |
| follow 1/4(2) | STYLE RIFF, EVERY 1/4 |
| follow BAR(3) | STYLE RIFF, EVERY 1 BAR |
| follow HOLD(4) | STYLE HOLD, EVERY 1 BAR |
| follow PROG(5) | STYLE LOOP, EVERY 1 BAR |
| (new) | HITS SCENE, CHANCE 80, DRIFT 0, res 0, 16 seeds default, PAD LINK OFF |

Not 1:1 musically: v1.8 chord qualities (5TH, MIN, MAJ) have no direct equivalent, because v1.9 chords come from the scale; PROG's fixed
i-bVII-bVI-bVII becomes a LOOP picked by the scene (it may be a different four chords). Everything audible about the sound (timbre, level,
LFO, lock, FEEL) is unchanged. Tested against a real v1.8 save made by the v1.8 build (`tests-host/fixtures/v18-store-*.bin.gz`, with every field
off its default) and the v1.7 fixture; the oracle reads the 24 tail bytes of the stored record independently of the firmware.

## 4. Flash and score (measured)

| | FM-1_3030 | SMK-37 Elite_3030 |
|---|---|---|
| v1.8 image | 580,028 B | 582,948 B |
| v1.9 image | **580,028 B** | **582,784 B** |
| slot | 581,564 B | 619,520 B |
| reserve (Hans) | 1,536 B (kept exactly) | 7,168 B (kept) |
| `import_drums --check` | FITS, 436,467 B kit, 1,536 B reserve kept | FITS, 7,168 B reserve kept |
| score (limit 590) | **574** = 24 + 11 + 539 | **573** = 24 + 11 + 538 |
| v1.8 score | 574 | 573 |

The FM-1 image has **no spare bytes beyond the reserve** (580,028 B = slot - reserve). The new engine needed about 400 B more than the budget, so
I applied `__attribute__((minsize))` per function (clang 4.0.1 has no `#pragma clang attribute`) to cold code only: UI drawing (`lg_*`, `sk_*`, `ui_draw`),
save/load, EVOLVE preparation, drum key handling, `tb_coef_make`, the pad's planning functions. Hot code (IRQ, USB, `tb303_render`, `tb_mix`, drums,
`tbp_mix`) is unchanged, which is why the score did not move. Global -Oz was rejected: it changes the loader and the hot code, and `build.py` records that -O2 broke USB-MIDI IN on the device.
`tbp_plan`/`tbp_pick`/`tbp_voice` run once per audio block on core 0, outside the score subtree; their device cost is **not measured** (the static estimate is a few thousand instructions per chord slot against a ~139k-cycle block budget).
No feature was cut. Any further change to the FM-1 build must be checked against 580,028 B.

## 5. Tests (all pass; logs in release/logs)
DSP 42/42; knob 44/44; mirror 935/935 (+ mirror.sh both boards); clock 30/30; host-app, gui; v14 (40), v15 (10), v16 (15), v17 (16), v18 (23), **v19 (SCENES, 22 per board)**; headless flash pages 23/23 simulations per page.
v19 covers: fresh defaults; pad OFF audio hash = v1.7/v1.8; v1.8 and v1.7 save mapping exact; older saves; ver 6 round trip incl. seeds and PAD LINK; resave unchanged;
RIFF follows the 303 per half bar (i iv i iv; bVI bVII bVI bVII) from notes set through a host-only pattern hook; voice leading <= 5 semitones; RIFF follows EVOLVE (identical before the
first evolve, different after) and ACID GEN; HOLD / LOOP / WALK; PAD LINK on and off (exactly one seed field mutates); STOP silence = pad OFF level; STAB / COMP / BREATH audible and silent after STOP.
Host-only hooks (compiled out of the device build by `#ifdef DINGHY_HOST`): `TB_PADONLY`, `TB_PAT0`, `TB_GEN`, and the `pad cfg` / `scene seed` log lines.

## 6. Defaults and off-state
Fresh unit: pad OFF, LEVEL 80, STYLE RIFF, EVERY 1 BAR, CHORD TRIAD, FEEL PAD, HITS SCENE, CHANCE 80, DRIFT 0, TONE 40, LFO 30/25, LOCK OFF, PAD LINK OFF.
EVOLVE OFF. A pad that was OFF in the save stays OFF.

## 7. Credits and licence
HV-303 is GPL-3.0-only. AMB-1 (https://github.com/charlesvestal/fm1-amb) is MPL-2.0: ideas only (scale-stacked chords, voice leading, a weighted degree walk, unequal breathing
cycles, shared tones keeping their voice, Euclidean pulse, evolve mutating one plan element); **no code copied**, written fresh. HYP-1 / LOF-1 (GPL-3.0): scoring chords against the line, off-beat stabs.
Tymoczko (voice leading), Toussaint (Euclidean rhythms). Credited in the manual (section 9.7) and in NOTICE.txt.

## 8. Not verified / risks
* **No hardware test.** Neither v1.9 image has been flashed. Everything above is the host simulator (same C sources, host HAL) and the static build/score tools.
* Core-0 time of the planner and core-1 time of `tbp_mix` with BREATH on the real chip: not measured (the static score excludes them; `tbp_mix` line unchanged at 272).
* How the chords **sound** (taste of the IVS table, WALK/LOOP tables, DRIFT range, STAB decay range, BREATH ratios): chosen by reasoning and measured structurally, not judged by ear on a speaker.
* STAB sounds different from v1.8 (it was nearly silent). That is a fix, but it is a change.
* FM-1 has 0 B of slack above the 1,536 B reserve; the next feature there needs more trimming.
* CLASSIC skin: the "PAD ON" message overlay briefly covers the STYLE value after SEL (same behaviour as v1.8's pad pages).
* SMK-37 image not flashed on a real SMK-37 Elite (as before).
