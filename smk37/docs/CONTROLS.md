# TB-303 firmware: controls

The section buttons follow the earlier VOLT-family firmware layout (as in Hans's earlier builds). HOME is the main page, the section buttons open their pages, pressing a button again (or turning SELECT) steps to the next page, K1–K4 edit the four values on screen, PRESETS picks the slot, SAVE is pressed twice, and OCT−/OCT+ shift the keys.

| Control | FM-1 | SMK-37 Elite | Action |
|---|---|---|---|
| HOME | HOME | HOME (also KNOB BANK) | 303 PANEL 1/2: CUTOFF, RESONANCE, ENV MOD, DECAY. Press again for 2/2: ACCENT, TUNING, WAVEFORM, VOLUME |
| EDIT (v1.4, v1.7) | EDIT | EDIT (printed PARA) | **The drum lane** (8 pages, below) and, after DRUM LANE, the **GHOST** pages (v2.1, replacing the v1.9 SCENES pad pages): FM-1 **GHOST PLAY 1/4**, **TIME 2/4**, **FATE 3/4**, **VOICE 4/4**; SMK-37 Elite the same as 1/6–4/6 plus **SPACE 5/6** and **SCENE 6/6**. Press again or turn SELECT for the next page. (v1.3: a second HOME) |
| ENV | ENV | ENV | SEQUENCER: TEMPO, STEPS (1–16, triplet 1–15), TRIPLET, PATTERN |
| SEQ | SEQ | SEQ | STEP EDIT. K1 pitch (C..C' over 3 octaves), K2 NOTE/TIE/REST, K3 accent, K4 slide. SEL toggles NOTE/REST. SELECT moves the cursor (SMK: LEFT/RIGHT too) |
| ARP | ARP | ARP | ACID GEN 1/2: SCALE, ROOT, DENSITY, OCTAVES. 2/2: ACCENTS %, SLIDES %, TIES %, LENGTH. **3/3 (v1.8): EVOLVE, NOTES, AUTO; v1.9: K4 PAD LINK.** SEL on 1/2 and 2/2 (and on 3/3 when EVOLVE is off) generates a new pattern into the pattern being edited. On 3/3 with EVOLVE on, SEL makes a small change (at the pattern end while playing). REC on 3/3 only is undo |
| FX | FX | FX | DEVILFISH 1/3: OVERDRIVE, FILT TRACK, SOFT ATTACK, SLIDE TIME. 2/3: NORM DECAY, ACC DECAY, SWEEP SPEED, MUFFLER. 3/3: ACC SW/HI RES, MODEL, **BASS** (v1.4, K3; 0..127, default 0 = the v1.3 sound; it gives back the low end that high RESONANCE takes away, in ORIGINAL and DEVILFISH). **v1.5: SEL on 3/3 (SMK: SCALE) = BASS ON/OFF**: the cell shows the amount when ON and "OFF 127" when OFF; OFF is bit-identical to BASS 0 and keeps the amount (the knob still sets it, silently); the change is ramped (≈6 ms one-pole, no click; the knob is ramped the same way now); saved with SAVE; a new unit starts ON, v1.4 / v1.3 saves load OFF. While step REC is on, SEL still writes a REST. The title of 1/3 and 2/3 shows "OFF" while ORIGINAL is selected (3/3 acts in both). **v2.0, after 3/3:** **DELAY** (303 only): TIME (1/16, 1/8T, 1/8, 1/8., 1/4, 1/4., 1/2; tempo-synced, default 1/8.), FEEDBACK (50), MIX (0 = off), TONE (70; high-pass in the echo path). **REVERB**: SIZE (48), DECAY (56), 303 SEND (0), PAD SEND (0; both 0 = off; the drums stay dry). **303 EQ 1/3–3/3**: 31 HZ … 16 KHZ, −12..+12 DB (default 0 = flat), 3/3 K3 EQ ON/OFF (bypass, the bands kept). The EQ sits right after the 303, before the delay and reverb. Off by default; off = the v1.9.1 sound bit for bit; saved with SAVE (save format 7; v1.9 saves load with the effects off). The title ends in "OFF" while the page does nothing |
| GLO | GLO | GLO | **ORIGINAL ↔ DEVILFISH**. The GLO LED is lit in DEVILFISH |
| LFO | LFO | LFO (printed NOTE REPEAT) | SETUP 1/3: KEY OCTAVE, LIVE ACCENT, **CLOCK** (v1.4: INT / EXT / AUTO, default AUTO), MIDI CH (OMNI/1–16). 2/3 **SYSTEM** (v1.4, read-only): CPU CORE 0 (average and MAX share of the 5.8 ms audio block), CPU CORE 1 (the drum job's share; IDLE without drum voices, OFF on one core), CORES (2 CORES; 1 CORE; 1 CORE LATE = core 1 missed its 8 ms wait once and the drums went to core 0 for good; 1 CORE FAIL = core 1's start self-test failed), CLOCK IN (INT, EXT 128.0 = the followed tempo, EXT: WAITING) (v1.1: COLOUR removed; the screen is the HV-303 panel skin, docs/GUI-SKINS.md). 3/3 **DISPLAY** (v1.6): K1 (SMK: K5) **SKIN** = CLASSIC (the v1.5 panel, small text) / LARGE (the page's four controls as big silver knobs, selectors and buttons with large labels and values; DEVILFISH mode: the Devil Fish plate, pots, toggles, MEG and Gate LEDs); global, saved with SAVE (bit 7 of the save's palette byte); a new unit starts LARGE, a save from v1.5 or earlier loads CLASSIC |
| PLAY | PLAY | PLAY | Start / stop (the LED blinks with the steps) |
| REC | REC | REC | Step record. Keys write the cursor step and advance; SEL writes a REST, SEQ writes a TIE |
| SAVE | SAVE | SAVE | Press twice within 3 s: saves the 16 patterns, the knobs and the settings |
| PRESETS turn | PRESETS | PRESETS | Pattern 1–16. While playing it is queued to the pattern end |
| ALGORITHM turn | ALGORITHM | ALGORITHM | Transpose −12..+12 |
| OCT− / OCT+ | yes | yes | Key octave DOWN / MID / UP (press both: MID) |
| Keys | 27 keys, C4 = middle C | 37 keys = the 303's three octaves C..C | Stopped: play live (legato = slide). Playing: transpose from middle C |
| Faders | — | 1–4 | CUTOFF, RESONANCE, ENV MOD, DECAY. FADER BANK: ACCENT, TUNING, TEMPO, VOLUME. A fader acts only once it moves |
| Pads | — | 16 | Steps 1–8 (top row) and 9–16 (bottom row). A hit moves the cursor and opens STEP EDIT; a hit on the cursor step toggles NOTE/REST. Colours: green = note, red = accent, blue = slide, dim = tie, white = playhead |
| MASTER | pot | K1 encoder | Output level (platform) |
| K1–K4 turn speed (v1.3) | yes | K5–K8 | **Knob acceleration.** Slow turns move 1 per detent. In a fast turn the step grows from the 3rd detent on: ×2 below 80 ms a detent, ×4 below 45 ms, ×6 below 30 ms, ×8 below 20 ms (on 0..127; scaled to the range, e.g. TEMPO up to ×16). A quick spin goes 0→127 in 18 detents, under one turn. Ranges of 24 or less (switches, STEPS, PATTERN), STEP EDIT, PRESETS, ALGORITHM, SELECT, MASTER and the SMK faders are not accelerated. Values map to the sound as before |
| MIDI in | USB / TRS | USB | Notes play live, or transpose while playing (velocity ≥ 100 = accent). v1.4: **MIDI clock is followed** (24 PPQN; FM-1 on USB and TRS, SMK-37 on USB): Start = from step 1, Continue = from the Song Position Pointer, Stop, SPP while stopped. CLOCK on SETUP: AUTO (default) follows a clock when one runs and plays on its own after 0.5 s without one; EXT waits for a clock; INT ignores clock, Start/Continue/Stop act as in v1.3. While following, the panel's TEMPO knob is replaced by a red **EXT** and page titles end in EXT. Cubase set-up: below |

Screen: the header shows HV-303, the model and the BPM (v1.4: EXT while a clock is followed); the title line shows the page, PLAY/REC and the pattern (v1.4: and EXT; a long title drops PLAY first, then "DRUM ", to fit 23 characters); below are four value cells and the 16-step strip. In the strip, a filled cell is a NOTE with its note letter (lower case = sharp), a dim cell is a TIE, a dark cell is a REST, "A" marks an accent, an underline marks a slide, a line above a cell means octave up and a line below means octave down, the white bar is the playhead, and the bottom line is the cursor.

## v1.4: the drum lane (EDIT)

Eight lanes, one per sound: 1 KICK, 2 SNARE, 3 CLAP, 4 C-HAT, 5 O-HAT, 6 RIDE, 7 TOM, 8 PERC. The drums follow the 303's
steps (16 a bar; the 303 pattern's length does not change the drum bar) and its transport and clock. **The samples are
Hans Volt's own Roland TR-808 / TR-909 recordings** (26 WAVs, 44.1 kHz). Both devices carry the same 26 sounds (7.08 s, 436,467 B: 20 as 16-bit
PCM, 6 as IMA ADPCM). Re-import with `tools/import_drums.py --wav DIR --map tools/drum_kit_map.txt` (it checks the flash
budget of both devices).

SOUND (DRUM LANE K4) is **AUTO** by default: the lane plays its genre's sound, shown as "AUTO <name>". The genre is STYLE's,
or with STYLE AUTO the playing pattern's (stopped: the programmed PATTERN's). 909 for ACID / TECHNO / TRANCE, 808 for
HOUSE (reasons in tools/drum_kit_map.txt):

| Lane | ACID | HOUSE | TECHNO | TRANCE | Other choices |
|---|---|---|---|---|---|
| KICK | BD909A | BD808-3 | BD909B | BD909-5 | BD808-1, BD808-2, BD808-4 |
| SNARE | SD909A | SD808-1 | SD909A | SD909B | SD808-15 |
| CLAP | CP909 | CP808 | CP909 | CP909 | |
| C-HAT | CH909A | CH808 | CH909A | CH909A | HH909B |
| O-HAT | OH909C | OH808 | OH909C | OH909C | |
| RIDE | RIDE909 | RIDE909 (no 808 ride in the kit) | RIDE909 | RIDE909 | |
| TOM | TOM909 | HT808 | TOM909 | TOM909 | LT808 |
| PERC | RIM909 | CL808 (claves) | RIM909 | RIM909 | CB808 (cowbell), LC808 (conga) |

Any lane can pick any of the 26 sounds by hand (SOUND 1..26); turning back to 0 returns to AUTO.

The controls follow P-Vox's drum lane; the genres are ACID, HOUSE, TECHNO, TRANCE (12 factory patterns each, 48;
research and sources in tb303-research/drum-genre-research.md).

| Page | K1 | K2 | K3 | K4 | SEL | REC |
|---|---|---|---|---|---|---|
| DRUMS | PATTERN (USER = this 303 pattern's own; ACID 1..TRANCE 12) | LEVEL (default 90 ≈ −6 dB) | TUNE ±12 | DECAY (64 = as set) | drums ON/OFF | FILL while held |
| DRUM DRIFT | CHANGE (OFF/NEXT/RANDOM/GEN) | EVERY (PATTERN, 4..128 BARS) | MUTATE (OFF/SHIFT/MORPH) | POOL (1-2..1-12 of the genre, ALL 48) | DRIFT ON/OFF | RESTORE (back to the programmed pattern) |
| GROOVE | SWING 50..75 % (odd 16ths, not the kick; not in triplet mode) | HAT BUSY (OFF/HALF/AS IS/8THS/16THS) | FILL (OFF/ROLL/TOMS/AUTO) | — | NEW BEAT (USER) | BREAK, press again: BUILD; hold 0.6 s: DROP at the next bar |
| GENERATE | STYLE (AUTO = the pattern's genre, or ACID/HOUSE/TECHNO/TRANCE) | DENSITY (SPARSE..FULL) | SURPRISE 0..127 | LOCK | NEW BEAT (USER) | live REC on/off |
| DRUM FX | DRIVE | DUCK (the 303 under the kick) | GATE (OFF, 1/16, 1/8; while playing) | — | — | live REC on/off |
| PERFORM | LANE | STATE (PLAY/MUTE/SOLO) | KEYS (PERFORM KEYS) | — | PERFORM KEYS on/off | FILL while held |
| DRUM STEP | LANE | STEP (cursor) | CHANCE (100/75/50/25 %) | ONPLAY (fresh pattern at PLAY; off = restore) | the cursor step: off → hit → accent → ghost → off | live REC on/off |
| DRUM LANE | LEVEL | TUNE ±12 | DECAY (127 = NATURAL) | SOUND (AUTO = the genre's, or 1 of 26) | next lane (and hear it) | live REC on/off |

Keys on the drum pages, counted from the lowest key (both boards; the FM-1's 27 keys cover them all):
- **1–16**: on DRUM STEP and DRUM LANE, the lane's 16 steps (a key toggles the step; with LIVE ACCENT / velocity ≥ 100 it
  writes an accent). On PERFORM with PERFORM KEYS on: 1–8 mute lanes 1–8, 9–16 solo them (press again: play).
- **17–24**: lanes 1–8: select and hear; with live REC on and playing, write the hit to the nearest step.
- **25** FILL while held, **26** RESTORE, **27** NEW BEAT (a generated USER pattern; LOCK refuses).
- Elsewhere (and on the other drum pages without REC/PERFORM KEYS) the keys play the 303 as before.

Editing a factory pattern first copies it into USER for the current 303 pattern (as P-Vox). The 16 USER patterns, their
chances, and all drum settings (but not ONPLAY and PERFORM KEYS) are saved with SAVE. SMK-37 Elite: on DRUM STEP and
DRUM LANE the 16 pads are the lane's steps; on the other drum pages pads 1–8 play lanes 1–8; the pad colours show the
lanes. The step strip shows the lane's steps (dim = ghost, lit = hit, bright = accent; white = the drum position).


## v2.1: GHOST, the generative pad (EDIT, after DRUM LANE; replaces SCENES)

Up to 8 voices x 2 oscillators. Each chord slot (EVERY) every scale degree is scored: the MOOD table, how the coming 303
notes sit on it (FOLLOW), seeded noise (less as FOLLOW rises) and the voice-leading cost; a change needs a margin. COLOR stacks
scale steps; voiced root in the bass, least motion, the top at E6 or under. FATE: a 16-bit looping shift register (LOCK,
LENGTH) plays the LINE and a Euclidean PULSE. Each voice breathes on its own loop (LOOPS). It starts **OFF**; with GHOST
OFF the audio is bit-identical to v2.0 (host model), apart from the v2.1.1 fix (the tone after accented notes is gone). REVERB PAD SEND feeds GHOST. Save format 8. Details: the manual, section 9.

| Page (FM-1 / SMK-37 Elite) | K1 / K5 | K2 / K6 | K3 / K7 | K4 / K8 | SEL / SCALE |
|---|---|---|---|---|---|
| GHOST PLAY 1/4 (1/6) | LEVEL (80) | MOOD (HOME / WANDER / DARK / FLOAT) | FOLLOW (0–100 %, 70) | COLOR (TRIAD / 7TH / 9TH / SUS / QUARTAL / CLOUD, 7TH) | GHOST ON / OFF |
| GHOST TIME 2/4 (2/6) | EVERY (1/8T … 4 BARS, 1 BAR) | VOICES (3–8, 6) | SPREAD (0–127, 40) | LOOPS (TIGHT / EVEN / ODD / PRIME, PRIME) | FREEZE |
| GHOST FATE 3/4 (3/6) | LINE (OFF / SPARSE / BUSY) | LOCK (0–100 %, 70) | LENGTH (2–16, 8) | PULSE (OFF / 1–16) | new seed for this pattern |
| GHOST VOICE 4/4 (4/6) | TONE (40) | SHAPE (SAW / WIDE / PULSE / SOFT) | MOTION (30) | TIDE (25) | mutate the seed (one bit) |
| GHOST SPACE 5/6 (SMK only) | ENSEMBLE (0–127, 0) | GRAIN (0–127, 0) | MIDI OUT (OFF / 1–16) | — | FREEZE |
| GHOST SCENE 6/6 (SMK only) | EDIT (A / B) | MORPH (0–100 %) | — | — | copy the edited scene onto the other |

The SMK-37 Elite has four page knobs (K5–K8; K1–K4 are MASTER, SELECT, ALGORITHM, PRESETS), so its extras are two more
pages. Titles: PAD1 shows OFF or the live chord ("GHOST 1/4 A-7"); frozen: "GHOST 2/4 FROZEN". STOP: GHOST lets go
unless frozen; a live key blooms a chord for about 1.2 s while stopped. PAD LINK (ACID GEN 3/3) rolls / mutates the seed.
v1.9 / v2.0 saves (ver 6 / 7): ON, LEVEL, TONE, EVERY kept; LFO DEPTH -> MOTION; CHORD -> COLOR; STYLE -> MOOD; FEEL STAB /
COMP -> PULSE (HITS or 5), STRUM / ARP -> LINE SPARSE / BUSY; LOCK ALL -> 100 %; DRIFT -> FOLLOW 70 - DRIFT / 2; seeds kept;
scene B = A. A pad that was OFF stays OFF. MIDI OUT (SMK): the chord and the line as notes, only while GHOST sounds, every
note-off sent. Runs on core 1 after the drums; mixed on core 0.

## v1.9: SCENES, the pad / chord synth (until v2.0; replaced by GHOST in v2.1)

A 6-oscillator pad (v1.7 engine) whose chords are chosen from the notes the 303 plays, mixed under the 303 and the drums.
It starts **OFF**; with the pad OFF the audio is bit-identical to v1.8. The chords are scale-stacked (ACID GEN SCALE / ROOT
and TRANSPOSE), 3 tones, smooth voice leading. Each of the 16 patterns has a 16-bit scene seed (rotation 4 bits, hits 3,
loop 3, salt 6), saved. Both skins draw the pages. Save format 6. Details: the manual, section 9.

| Page | K1 | K2 | K3 | K4 | SEL |
|---|---|---|---|---|---|
| PAD HARMONY 1/3 | LEVEL (default 80) | STYLE (RIFF / WALK / LOOP / HOLD, default RIFF) | EVERY (1/8T, 1/8, 1/8., 1/4T, 1/4, 1/4., 1/2T, 1/2 BAR, 1/2., 1 BAR, 2 BARS, 4 BARS; default 1 BAR; T triplet, . dotted; v1.9.1) | CHORD (TRIAD / 7TH / SUS / QUARTAL, default TRIAD) | pad ON/OFF |
| PAD PLAY 2/3 (title SEL=NEW) | FEEL (PAD / STAB / STRUM / ARP / BREATH / COMP, default PAD) | HITS (SCENE, 1–16: COMP always, other feels when 1–16: stab or pump) | CHANCE (0–100 %, default 80: the chance of each hit) | DRIFT (0–100, default 0) | new scene seed for this pattern |
| PAD SND 3/3 (title SEL=GEN) | TONE (40) | LFO RATE (30) | LFO DEPTH (25) | LOCK (OFF / SOUND / ALL) | GENERATE a new timbre (SOUND LOCKED if LOCK is not OFF) |
| ACID GEN 3/3 | EVOLVE | NOTES | AUTO | **PAD LINK** (OFF / ON, default OFF) | evolve / generate |

On the SMK-37 the knobs are K5 / K6 / K7 / K8. STYLE RIFF scores each scale degree against the notes the playing pattern has in
the slot (so it follows EVOLVE, ACID GEN and edits); WALK moves only to a degree that leads from the current one; LOOP is a
4-chord loop picked by the pattern's seed; HOLD is the tonic. PAD LINK ON: a new acid pattern rolls the pattern's seed; an
evolve moves one part of it about one time in four. STOP releases the pad (v1.8 kept droning); a live key blooms a chord for
about 1.2 s while stopped. LOCK ALL freezes notes and timbre. If DRUM FX DUCK is up, the pad ducks under the kick.
v1.8 saves map CHORD (AUTO / MIN / MAJ -> TRIAD, 5TH / SUS2 / SUS4 -> SUS, MIN7 / 7TH -> 7TH) and FOLLOW (NOTE / 1/8 -> RIFF 1/8,
1/4 -> RIFF 1/4, BAR -> RIFF 1 BAR, HOLD -> HOLD, PROG -> LOOP). Runs on core 1 after the drums; mixed on core 0.
USB MIDI out of the chords is not in this version.

## v1.8: EVOLVE (ACID GEN 3/3)

A slow change to the current 303 melody, added alongside the full random generate (which is unchanged). EVOLVE is
always **OFF** on a new unit and when a save from v1.7 or earlier (ver ≤ 4) is loaded. The save version was 5 in v1.8 and is 6 in v1.9 (the pad settings and the 16 scene seeds are added).

| Page | FM-1 | SMK-37 Elite | Meaning |
|---|---|---|---|
| ACID GEN 3/3 | K1 EVOLVE OFF/ON (default OFF), K2 NOTES 1–4 (default 2), K3 AUTO OFF/4/8/16 BARS (default OFF) | K5 / K6 / K7 | Same |
| SEL on 3/3 | SEL | SCALE | EVOLVE on: move NOTES sounding pitches by one scale neighbour (and occasionally one accent, slide or octave). The TIME row is kept. Stopped: at once. Playing: at the pattern end. EVOLVE off: the usual immediate full generate |
| SEL on 1/2 and 2/2 | SEL | SCALE | Always the usual immediate full generate, even if EVOLVE is on |
| REC on 3/3 only | REC | SEQ REC | One-step undo (MELODY RESTORED). Elsewhere REC is still step record |

AUTO counts 303 pattern cycles, not a fixed 16-step drum bar. The pad follows the new notes. With EVOLVE off, audio and
pattern output are the same as v1.7.

## v1.4: MIDI clock from Cubase

Sources (read 26 Nov 2026): Steinberg, Cubase 15 help, Project Synchronization Setup, **Destinations page**
(https://www.steinberg.help/r/cubase-artist/15.0/en/cubase_nuendo/topics/synchronization/synchronization_setup_sync_outputs_r.html):
MIDI Clock Destinations, MIDI Clock Follows Project Position, Always Send Start Message ("activate this if a MIDI
device does not recognize the continue command"), Send MIDI Clock in Stop Mode. Steinberg forum posts
(https://forums.steinberg.net/t/ju-06a-sequencer-starts-when-transport-plays/693919,
https://forums.steinberg.net/t/midi-song-position-pointer-messages/980561,
https://forums.steinberg.net/t/latency-issue-with-external-midi-devices/595561): Follows Project Position sends SPP when
Cubase locates and when the transport starts; Always Send Start replaces Continue with Start, and with it on Cubase
sends no SPP; since Cubase 11 clock sent to an External Instrument is latency-compensated. MIDI 1.0: SPP counts 16ths
(6 clocks), https://midi.org/summary-of-midi-1-0-messages.

1. Connect the FM-1 / SMK-37 by USB (the FM-1 also takes clock on its TRS MIDI input).
2. Cubase: **Transport > Project Synchronization Setup…**, **Destinations** page: under **MIDI Clock Destinations**
   tick the device's MIDI port (or, Cubase 11 and later, set the device up as an External Instrument and send the
   clock to it, for latency compensation; forum source, not tested here).
3. Tick **MIDI Clock Follows Project Position**, leave **Always Send Start Message** OFF: then Play from the middle of
   the project sends SPP + Continue and the pattern and the drums land on the right 16th. With it ON, every Play is a
   Start and the device starts from step 1. **Send MIDI Clock in Stop Mode** may be on or off: a clock while stopped
   only sets the tempo (the screen shows EXT).
4. On the device: SETUP (LFO) → CLOCK = AUTO (default) or EXT. Press Play in Cubase: the panel shows EXT and both the
   303 and the drums follow; Stop in Cubase stops them. In AUTO, if the clock stops for 0.5 s while playing, the device
   carries on at the last external tempo on its own clock. INT ignores the clock.

Hardware use with Cubase is **not tested** (no device or DAW on the build box); the clock was tested in simulation
(release/logs/test-clock.txt, and the whole app with tests-host/cubase_clock.txt in release/logs/v14-checks.txt).
