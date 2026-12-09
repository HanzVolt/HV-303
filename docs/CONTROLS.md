# HV-303 / TB-303 firmware v2.2: controls

**v2.2 layout (Hans): one button per instrument.** HOME is the 303 sound, SEQ the 303 pattern, EDIT the drums, ARP GHOST, FX the effects, ENV the sequencer, LFO setup. Pressing a section button again (or turning SELECT) steps to the next page of that section. K1–K4 edit the four values on screen (SMK-37 Elite: K5–K8), PRESETS picks the pattern, SAVE is pressed twice, OCT−/OCT+ shift the keys. The screen is the LARGE skin only (CLASSIC and the DISPLAY page are gone; a save made with CLASSIC loads LARGE).

| Control | FM-1 | SMK-37 Elite | Action |
|---|---|---|---|
| HOME | HOME | HOME (printed PATCH; KNOB BANK too) | **303 SOUND and DEVILFISH, 5 pages.** 303 FILTER 1/5: CUTOFF, RESONANCE, ENV MOD, DECAY. 2/5: ACCENT, TUNING, WAVEFORM, VOLUME. DF GRIT 3/5: OVERDRIVE, FILT TRACK, SOFT ATTACK, SLIDE TIME. 4/5: NORM DECAY, ACC DECAY, SWEEP SPEED, MUFFLER. 5/5: ACC SW/HI RES, MODEL, **BASS** (K3; 0..127, default 0), SEL = BASS ON/OFF. **SEL on 3/5 and 4/5 = the model (ORIGINAL ↔ DEVILFISH).** The DEVILFISH titles end in "OFF" while ORIGINAL is selected (BASS acts in both) |
| SEQ | SEQ | SEQ | **303 PATTERN, 4 pages; the first press opens NEW MELODY (v2.2.5), EDIT NOTES is the 4th page and SEQ from it wraps to NEW MELODY.** NEW MELODY 1/4: SCALE, ROOT, DENSITY, OCTAVES. MELODY FEEL 2/4: ACCENTS %, SLIDES %, TIES %, LENGTH. EVOLVE 3/4: EVOLVE, NOTES, AUTO, PAD LINK. EDIT NOTES n/16 (K1 pitch C..C' over 3 octaves, K2 NOTE/TIE/REST, K3 accent, K4 slide; SEL toggles NOTE/REST; SELECT moves the cursor, SMK: LEFT/RIGHT too; the K labels are printed on the page). SEL on NEW MELODY / MELODY FEEL generates a new pattern into the one being edited; on EVOLVE with EVOLVE on, SEL makes a small change (at the pattern end while playing). **REC on the three NEW MELODY / EVOLVE pages = one-step undo** |
| EDIT | EDIT | EDIT (printed PARA) | **The drums, 8 pages** (below): DRUMS, BEAT CHANGES, SWING+FILL, NEW BEAT, DRUM PUNCH, MUTE LANES, DRUM STEPS, DRUM SOUND. **DRUM PUNCH K4 = PAD DUCK (v2.2)** |
| ARP | ARP | ARP | **GHOST, the generative pad:** FM-1 PAD PLAY 1/4, TIME 2/4, FATE 3/4, VOICE 4/4; SMK-37 Elite the same as 1/6–4/6 plus SPACE 5/6 and SCENE 6/6 (section below) |
| FX | FX | FX | **Effects, 5 pages (303 only):** DELAY 1/5: TIME (1/16, 1/8T, 1/8, 1/8., 1/4, 1/4., 1/2; tempo-synced, default 1/8.), FEEDBACK (50), MIX (0 = off), TONE (70). REVERB 2/5: SIZE (48), DECAY (56), 303 SEND (0), PAD SEND (0). EQ LOW 3/5–5/5: 31 HZ … 16 KHZ, −12..+12 DB (default 0 = flat), 5/5 K3 EQ ON/OFF, **K4 COMP (v2.2.1: the 303 compressor, OFF / ON, default OFF; see below)**. **SEL on any of them = that effect on/off with its amounts kept (v2.2).** The EQ sits right after the 303, before the delay and reverb. Off = the v1.9.1 sound bit for bit. Saved with SAVE |
| ENV | ENV | ENV (printed CHORD) | TEMPO+PATTERN: TEMPO, STEPS (1–16, triplet 1–15), TRIPLET, PATTERN |
| LFO | LFO | LFO (printed NOTE REPEAT) | SETUP: KEY OCTAVE, LIVE ACCENT, **CLOCK** (INT / EXT / AUTO, default AUTO), MIDI CH (OMNI/1–16). Press again: **SYSTEM INFO** (read-only): CPU CORE 0 (average and MAX share of the 5.8 ms audio block), CPU CORE 1 (the drum job's share and **MAX** (v2.2); IDLE without drum voices, OFF on one core), CORES (2 CORES; 1 CORE; 1 CORE LATE; 1 CORE FAIL), CLOCK IN (INT, EXT 128.0, EXT: WAITING) |
| GLO | GLO | GLO (printed GLOBE) | **Short press: ORIGINAL ↔ DEVILFISH** (v2.2: on release). **Held 450 ms: LIVE on / off** (section below). The GLO LED is lit in DEVILFISH |
| PLAY | PLAY | PLAY | Start / stop (the LED blinks with the steps) |
| REC | REC | REC | Step record. Keys write the cursor step and advance; SEL writes a REST, SEQ writes a TIE (on EDIT NOTES; with REC lit on any other page SEQ ends step-record and pages on). On the drum pages and NEW MELODY / EVOLVE REC has the jobs named there |
| SAVE | SAVE | SAVE | Press twice within 3 s (the page says "SAVE: PRESS SAVE AGAIN" for those 3 s): saves the 16 patterns, the knobs and the settings. The page title shows **P1\*** while there are unsaved edits (v2.2) |
| PRESETS turn | PRESETS | PRESETS | Pattern 1–16. While playing it is queued to the pattern end |
| ALGORITHM turn | ALGORITHM | ALGORITHM | Transpose −12..+12. The page shows "TRANSPOSE +3" and the screen keeps a **KEY +3** plate while it is not 0 (v2.2) |
| OCT− / OCT+ | yes | yes | Key octave DOWN / MID / UP (press both: MID). **On any section, page or screen, OCT− then OCT+ within 0.4 s starts / stops RADIO** (v2.2.1; a single OCT press, or the two keys further apart than 0.4 s, are the key octave as before; the octave is put back when the pair starts RADIO) <br>**v2.2.13, FM-1 only: OCT+ then OCT− within 0.4 s switches KEYS 303 / 101** ("KEYS: 101" / "KEYS: 303"; the hint line shows KEYS 101 while it is on). On the 101 the keys and MIDI notes (USB and TRS) play the HV-101 live: mono, the last key wins and letting it go returns to the highest key still held, legato glides as PORTA MODE says (AUTO = legato only), no accent; it sounds with 101 ON off, stopped or playing; while PLAY runs a held key takes the 101 over and its own line comes back when you let go. The switch opens the nine HV-101 pages (K1–K4 + SELECT: all 34 settings) and back goes to the 303 page you came from (LIVE and the drum-key pages keep their page; on the drum pages the keys stay the drums until you leave). A lone OCT+ moves the octave 0.4 s late. In RADIO the switch does nothing. Not saved: every boot starts on the 303. SMK-37 Elite: unchanged (v2.2.12) |
| Keys | 27 keys, C4 = middle C | 37 keys = the 303's three octaves C..C | Stopped: play live (legato = slide). Playing: transpose from middle C |
| Faders | — | 1–4 | CUTOFF, RESONANCE, ENV MOD, DECAY. FADER BANK: ACCENT, TUNING, TEMPO, VOLUME. A fader acts only once it moves |
| Pads | — | 16 | Steps 1–8 (top row) and 9–16 (bottom row). A hit moves the cursor and opens EDIT NOTES (and ends LIVE); a hit on the cursor step toggles NOTE/REST. Colours: green = note, red = accent, blue = slide, dim = tie, white = playhead |
| MASTER | pot | K1 encoder | Output level (platform) |
| K1–K4 turn speed | yes | K5–K8 | **Knob acceleration.** Slow turns move 1 per detent. In a fast turn the step grows from the 3rd detent on: ×2 below 80 ms a detent, ×4 below 45 ms, ×6 below 30 ms, ×8 below 20 ms (on 0..127; scaled to the range, e.g. TEMPO up to ×16). Ranges of 24 or less, EDIT NOTES, PRESETS, ALGORITHM, SELECT, MASTER and the SMK faders are not accelerated |
| MIDI in | USB / TRS | USB | Notes play live, or transpose while playing (velocity ≥ 100 = accent). **MIDI clock is followed** (24 PPQN; FM-1 on USB and TRS, SMK-37 on USB): Start = from step 1, Continue = from the Song Position Pointer, Stop, SPP while stopped. CLOCK on SETUP: AUTO follows a clock when one runs and plays on its own after 0.5 s without one; EXT waits for a clock; INT ignores clock. While following, the TEMPO knob is replaced by a red **EXT** and page titles end in EXT. Cubase set-up: below |

**Where v2.1.1 pages went:** the old FX button's DEVILFISH 1/3–3/3 are now **HOME** pages 3/5–5/5; the old ARP button's ACID GEN 1/2, 2/2 and EVOLVE are now **SEQ** pages NEW MELODY 1/4, MELODY FEEL 2/4 and EVOLVE 3/4; the GHOST pages moved from the end of EDIT to **ARP**; FX now holds only DELAY, REVERB and the 303 EQ; SEQ opens NEW MELODY first (v2.2.5; EDIT NOTES is the 4th page); DISPLAY is gone. The knobs, ranges and saves are unchanged.

Screen: the header shows HV-303, the model and the BPM (EXT while a clock is followed); the title line shows the page name, its counter (n/N), the state (ON/OFF, lane, chord), PLAY/REC and the pattern (and EXT); a long title is shortened in a fixed order (PLAY, counter, short page name) so that it fits 23 characters and never cuts a word. v2.2.5: a one-line hint (for example SEL NEW REC UNDO; SMK: SCALE NEW REC UNDO) sits in the band below the knobs where the old subtitle was, and never names a control's value; below are four value cells and the 16-step strip. In the strip, a filled cell is a NOTE with its note letter (lower case = sharp), a dim cell is a TIE, a dark cell is a REST, "A" marks an accent, an underline marks a slide, a line above a cell means octave up and a line below means octave down, the white bar is the playhead, and the bottom line is the cursor. v2.2: the pattern row of the keyboard shows the pattern number when stopped (UX1).

## The drum lane (EDIT; v1.4)

Eight lanes, one per sound: 1 KICK, 2 SNARE, 3 CLAP, 4 C-HAT, 5 O-HAT, 6 RIDE, 7 TOM, 8 PERC. The drums follow the 303's
steps (16 a bar; the 303 pattern's length does not change the drum bar) and its transport and clock. **The samples are
Hans Volt's own Roland TR-808 / TR-909 recordings** (26 WAVs, 44.1 kHz). Both devices carry the same 26 sounds (7.08 s, 436,467 B: 20 as 16-bit
PCM, 6 as IMA ADPCM). Re-import with `tools/import_drums.py --wav DIR --map tools/drum_kit_map.txt` (it checks the flash
budget of both devices).

SOUND (DRUM SOUND K4) is **AUTO** by default: the lane plays its genre's sound, shown as "AUTO <name>". The genre is STYLE's,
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
| BEAT CHANGES | CHANGE (OFF/NEXT/RANDOM/GEN) | EVERY (PATTERN, 4..128 BARS) | MUTATE (OFF/SHIFT/MORPH) | POOL (1-2..1-12 of the genre, ALL 48) | DRIFT ON/OFF | RESTORE (back to the programmed pattern) |
| SWING+FILL | SWING 50..75 % (odd 16ths, not the kick; not in triplet mode) | HAT BUSY (OFF/HALF/AS IS/8THS/16THS) | FILL (OFF/ROLL/TOMS/AUTO) | **KICK DRIVE** 0..127 (v2.2.7; 0 = the clean kick, default; saved) | NEW BEAT (USER) | BREAK, press again: BUILD; hold 0.6 s: DROP at the next bar |
| NEW BEAT | STYLE (AUTO = the pattern's genre, or ACID/HOUSE/TECHNO/TRANCE) | DENSITY (SPARSE..FULL) | SURPRISE 0..127 | LOCK | NEW BEAT (USER) | live REC on/off |
| DRUM PUNCH | DRIVE | DUCK (the 303 under the kick) | GATE (OFF, 1/16, 1/8; while playing) | **PAD DUCK** (v2.2; 0 = off) | — | live REC on/off |
| MUTE LANES | LANE | STATE (PLAY/MUTE/SOLO) | KEYS (PERFORM KEYS) | — | PERFORM KEYS on/off | FILL while held |
| DRUM STEPS | LANE | STEP (cursor) | CHANCE (100/75/50/25 %) | ONPLAY (fresh pattern at PLAY; off = restore) | the cursor step: off → hit → accent → ghost → off | live REC on/off |
| DRUM SOUND | LEVEL | TUNE ±12 | DECAY (127 = NATURAL) | SOUND (AUTO = the genre's, or 1 of 26) | next lane (and hear it) | live REC on/off |

Keys on the drum pages, counted from the lowest key (both boards; the FM-1's 27 keys cover them all):
- **1–16**: on DRUM STEPS and DRUM SOUND, the lane's 16 steps (a key toggles the step; with LIVE ACCENT / velocity ≥ 100 it
  writes an accent). On MUTE LANES with PERFORM KEYS on: 1–8 mute lanes 1–8, 9–16 solo them (press again: play).
- **17–24**: lanes 1–8: select and hear; with live REC on and playing, write the hit to the nearest step.
- **25** FILL while held, **26** RESTORE, **27** NEW BEAT (a generated USER pattern; LOCK refuses).
- Elsewhere (and on the other drum pages without REC/PERFORM KEYS) the keys play the 303 as before.

Editing a factory pattern first copies it into USER for the current 303 pattern (as P-Vox). The 16 USER patterns, their
chances, and all drum settings (but not ONPLAY and PERFORM KEYS) are saved with SAVE. SMK-37 Elite: on DRUM STEPS and
DRUM SOUND the 16 pads are the lane's steps; on the other drum pages pads 1–8 play lanes 1–8; the pad colours show the
lanes. The step strip shows the lane's steps (dim = ghost, lit = hit, bright = accent; white = the drum position).


## GHOST, the generative pad (ARP; v2.1, moved to ARP in v2.2)

Up to 8 voices x 2 oscillators. Each chord slot (EVERY) every scale degree is scored: the MOOD table, how the coming 303
notes sit on it (FOLLOW), seeded noise (less as FOLLOW rises) and the voice-leading cost; a change needs a margin. COLOR stacks
scale steps; voiced root in the bass, least motion, the top at E6 or under. FATE: a 16-bit looping shift register (LOCK,
LENGTH) plays the LINE and a Euclidean PULSE. Each voice breathes on its own loop (LOOPS). It starts **OFF**; with GHOST
OFF the audio is bit-identical to v2.0 (host model), apart from the v2.1.1 fix (the tone after accented notes is gone). REVERB PAD SEND feeds GHOST. Save format 8. Details: the manual, section 9.

| Page (FM-1 / SMK-37 Elite) | K1 / K5 | K2 / K6 | K3 / K7 | K4 / K8 | SEL / SCALE |
|---|---|---|---|---|---|
| PAD PLAY 1/4 (1/6) | LEVEL (80) | MOOD (HOME / WANDER / DARK / FLOAT) | FOLLOW (0–100 %, 70) | COLOR (TRIAD / 7TH / 9TH / SUS / QUARTAL / CLOUD, 7TH) | GHOST ON / OFF |
| PAD RHYTHM 2/4 (2/6) | EVERY (1/8T … 4 BARS, 1 BAR) | VOICES (3–8, 6) | SPREAD (0–127, 40) | LOOPS (TIGHT / EVEN / ODD / PRIME, PRIME) | FREEZE |
| PAD MELODY 3/4 (3/6) | LINE (OFF / SPARSE / BUSY) | LOCK (0–100 %, 70) | LENGTH (2–16, 8) | PULSE (OFF / 1–16) | new seed for this pattern |
| PAD TONE 4/4 (4/6) | TONE (40) | SHAPE (SAW / WIDE / PULSE / SOFT) | MOTION (30) | TIDE (25) | mutate the seed (one bit) |
| PAD SPACE 5/6 (SMK only) | ENSEMBLE (0–127, 0) | GRAIN (0–127, 0) | MIDI OUT (OFF / 1–16) | — | FREEZE |
| PAD SCENES 6/6 (SMK only) | EDIT (A / B) | MORPH (0–100 %) | — | — | copy the edited scene onto the other |

The SMK-37 Elite has four page knobs (K5–K8; K1–K4 are MASTER, SELECT, ALGORITHM, PRESETS), so its extras are two more
pages. Titles: PAD1 shows OFF or the live chord ("GHOST 1/4 A-7"); frozen: "GHOST 2/4 FROZEN". STOP: GHOST lets go
unless frozen; a live key blooms a chord for about 1.2 s while stopped. PAD LINK (NEW MELODY 3/3) rolls / mutates the seed.
v1.9 / v2.0 saves (ver 6 / 7): ON, LEVEL, TONE, EVERY kept; LFO DEPTH -> MOTION; CHORD -> COLOR; STYLE -> MOOD; FEEL STAB /
COMP -> PULSE (HITS or 5), STRUM / ARP -> LINE SPARSE / BUSY; LOCK ALL -> 100 %; DRIFT -> FOLLOW 70 - DRIFT / 2; seeds kept;
scene B = A. A pad that was OFF stays OFF. MIDI OUT (SMK): the chord and the line as notes, only while GHOST sounds, every
note-off sent. Runs on core 1 after the drums; mixed on core 0.

## v1.9: SCENES, the pad / chord synth (until v2.0; replaced by GHOST in v2.1)

A 6-oscillator pad (v1.7 engine) whose chords are chosen from the notes the 303 plays, mixed under the 303 and the drums.
It starts **OFF**; with the pad OFF the audio is bit-identical to v1.8. The chords are scale-stacked (NEW MELODY SCALE / ROOT
and TRANSPOSE), 3 tones, smooth voice leading. Each of the 16 patterns has a 16-bit scene seed (rotation 4 bits, hits 3,
loop 3, salt 6), saved. Both skins draw the pages. Save format 6. Details: the manual, section 9.

| Page | K1 | K2 | K3 | K4 | SEL |
|---|---|---|---|---|---|
| PAD HARMONY 1/3 | LEVEL (default 80) | STYLE (RIFF / WALK / LOOP / HOLD, default RIFF) | EVERY (1/8T, 1/8, 1/8., 1/4T, 1/4, 1/4., 1/2T, 1/2 BAR, 1/2., 1 BAR, 2 BARS, 4 BARS; default 1 BAR; T triplet, . dotted; v1.9.1) | CHORD (TRIAD / 7TH / SUS / QUARTAL, default TRIAD) | pad ON/OFF |
| PAD PLAY 2/3 (title SEL=NEW) | FEEL (PAD / STAB / STRUM / ARP / BREATH / COMP, default PAD) | HITS (SCENE, 1–16: COMP always, other feels when 1–16: stab or pump) | CHANCE (0–100 %, default 80: the chance of each hit) | DRIFT (0–100, default 0) | new scene seed for this pattern |
| PAD SND 3/3 (title SEL=GEN) | TONE (40) | LFO RATE (30) | LFO DEPTH (25) | LOCK (OFF / SOUND / ALL) | NEW BEAT a new timbre (SOUND LOCKED if LOCK is not OFF) |
| NEW MELODY 3/3 | EVOLVE | NOTES | AUTO | **PAD LINK** (OFF / ON, default OFF) | evolve / generate |

On the SMK-37 the knobs are K5 / K6 / K7 / K8. STYLE RIFF scores each scale degree against the notes the playing pattern has in
the slot (so it follows EVOLVE, NEW MELODY and edits); WALK moves only to a degree that leads from the current one; LOOP is a
4-chord loop picked by the pattern's seed; HOLD is the tonic. PAD LINK ON: a new acid pattern rolls the pattern's seed; an
evolve moves one part of it about one time in four. STOP releases the pad (v1.8 kept droning); a live key blooms a chord for
about 1.2 s while stopped. LOCK ALL freezes notes and timbre. If DRUM PUNCH DUCK is up, the pad ducks under the kick.
v1.8 saves map CHORD (AUTO / MIN / MAJ -> TRIAD, 5TH / SUS2 / SUS4 -> SUS, MIN7 / 7TH -> 7TH) and FOLLOW (NOTE / 1/8 -> RIFF 1/8,
1/4 -> RIFF 1/4, BAR -> RIFF 1 BAR, HOLD -> HOLD, PROG -> LOOP). Runs on core 1 after the drums; mixed on core 0.
USB MIDI out of the chords is not in this version.

## EVOLVE (SEQ, page 4/4; v1.8)

A slow change to the current 303 melody, added alongside the full random generate (which is unchanged). EVOLVE is
always **OFF** on a new unit and when a save from v1.7 or earlier (ver ≤ 4) is loaded. The save version was 5 in v1.8 and is 6 in v1.9 (the pad settings and the 16 scene seeds are added).

| Page | FM-1 | SMK-37 Elite | Meaning |
|---|---|---|---|
| NEW MELODY 3/3 | K1 EVOLVE OFF/ON (default OFF), K2 NOTES 1–4 (default 2), K3 AUTO OFF/4/8/16 BARS (default OFF) | K5 / K6 / K7 | Same |
| SEL on 3/3 | SEL | SCALE | EVOLVE on: move NOTES sounding pitches by one scale neighbour (and occasionally one accent, slide or octave). The TIME row is kept. Stopped: at once. Playing: at the pattern end. EVOLVE off: the usual immediate full generate |
| SEL on 1/2 and 2/2 | SEL | SCALE | Always the usual immediate full generate, even if EVOLVE is on |
| REC on NEW MELODY 1/4, 3/4 and EVOLVE 3/4 | REC | SEQ REC | One-step undo (MELODY RESTORED). Elsewhere REC is still step record |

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
(release/logs/test-clock.txt, and the whole app with tests-host/cubase_clock.txt in release/logs/v22-checks.txt).


## v2.2: LIVE (GLO held 450 ms)

A performance page set over the normal pages. **Hold GLO 450 ms** to enter (message "LIVE: HOLD GLO TO LEAVE"), hold it again to leave; a pad hit (EDIT NOTES) also ends it. Two pages, **LIVE 303** (CUTOFF, RESONANCE, ENV MOD, DECAY) and **LIVE FX** (ACCENT, DELAY MIX, REVERB SEND, **SWEEP**: a CUTOFF offset that is not saved). While LIVE is on the section buttons are performance buttons:

| Control | Action in LIVE |
|---|---|
| HOME (SMK PATCH) | Mute / unmute the 303 (ramped over one audio block, no click) |
| EDIT (SMK PARA) | Mute / unmute the drums |
| ARP | Mute / unmute GHOST |
| FX held | **Throw:** delay MIX ≥ 85, FEEDBACK ≥ 82, reverb 303 SEND 100; released, they ease back over about 0.4 s to what they were (a hand on a knob takes over; SAVE during a throw stores the values from before) |
| SEQ | BREAK; pressed again BUILD; **held 0.6 s: the DROP** (as on the SWING+FILL page's REC) |
| LFO (SMK NOTE REPEAT) | Knob layer A / B |
| SEL (SMK SCALE) | GHOST FREEZE on / off |
| REC held | A drum FILL |
| SELECT | The tempo (in RADIO: **GENRE**, v2.2.6) |
| OCT− then OCT+ within 0.4 s | **RADIO** (below) |

Leaving LIVE: mutes off, a throw ends, FREEZE and SWEEP end. GLO's short press (ORIGINAL ↔ DEVILFISH) works as before outside LIVE.

## v2.2: RADIO (any screen: OCT− then OCT+)

An autonomous show director: it plays a whole track by itself (INTRO, BUILD, DROP, BREAK, OUTRO; 52–112 bars; ACID / HOUSE / TECHNO / TRANCE / GOA styles, 118–146 BPM; v2.2.5: GOA = 143–146 BPM, PHRYGIAN or ACID on C / E / F, 70–85 % density, 12–25 % accents, 16-bar filter rides; the tempo glides 2 BPM a bar into or out of GOA; v2.2.6: GOA also 24-bar rides and 5–7 min arcs, PHRYG DOM on a locked-GOA SCALE AUTO, SELECT is GENRE, 8-bar skip/genre mixes, DJ joins, auto and lively pad feels, a RADIO-only drum boost) by driving the same knobs, NEW MELODY / EVOLVE, patterns, drum BREAK / BUILD / DROP / FILL and GHOST as you would. The title reads "RADIO 3 DROP 5/16" (track, section, bar). **K1 (SMK K5) = INTENSITY** (0–127, default 64: how often, how far and how fast things happen); **K2 (SMK K6) = KEY** (AUTO, C … B), **K3 (SMK K7) = SCALE** (AUTO, MIN PENT, MINOR, PHRYGIAN, DORIAN, BLUES, ACID, PHRYG DOM): a lock re-keys the playing line at once and holds for the new tracks (v2.2.3), **K4 (SMK K8) = PAD ROLL**: every click rerolls the GHOST pad (new sound and feel, faded in and out, level-matched; "PAD 7 SOFT SLOW"; v2.2.4: it also brings back a pad that is sitting out). v2.2.4: RADIO's pad is calm (long chords, 3–5 voices from about C4 up, rootless, a low cut, slow fades; fewer notes when the 303 is busy and on drops) and takes pad-free stretches (about 2 in 7 tracks, some sections and phrases; never a breakdown), all three reset to AUTO / un-rolled at each RADIO start; The RADIO screen shows a robot DJ (v2.2.4) that moves through 12 poses as one whole figure (a short crossfade from one pose to the next): hands on the knob RADIO is turning, keys during fills, a fist pump on a drop, and a rest when the 303 drops out. **SELECT is GENRE** (AUTO, ACID, HOUSE, TECHNO, TRANCE, GOA; not saved, AUTO at each start; a lock or **SEQ** skip is an 8-bar mix). **v2.2.8: FX = RADIO MIX** (FX lit): the four knobs become **DRUMS, 303, PAD** (0 = mute, 1–63 = −24..0 dB, 64 = 0 dB = v2.2.7, 127 = +6 dB; ramped over one block) and **101 LEVEL** (v2.2.12, RADIO's own HV-101 part: 0 = mute, 64 = as balanced, 127 = +6 dB; the kick is always AUTO, the song's own); title "RADIO MIX DROP 5/16"; FX again = back to INTENSITY / KEY / SCALE / PAD ROLL; the mix is stored (save ver 9) only after the 2-bar hand-back, never while RADIO plays (no save yet: SAVE keeps it). **SEQ skips to the next track**; OCT− then OCT+ again stops it. **v2.2.1: the pair works from every section and page (HOME, SEQ incl. EDIT NOTES, EDIT drums, ARP GHOST, FX, ENV, LFO / SETUP, LIVE).** RADIO shows its own LIVE screen; a REC in progress ends and an armed SAVE is dropped when it starts. **Stopping returns to the section and page it was started from** (if you are still on RADIO's screen; if you went elsewhere meanwhile you stay there). Your patterns and GHOST seeds are put back as before; the sound settings RADIO moved (CUTOFF, effects, GHOST on/off …) stay as they are, so the music plays on (hand-back, below).

- **Your patterns are never written.** Every RADIO line plays from the scratch patterns 15 and 16 (saved at the start, put back after playback has left them or when the transport stops). SAVE waits while RADIO runs.
- **Resonance:** at most 63 (a BUILD ramps to 70, back to 59 or less by the drop's downbeat).
- **Excursions** (docs/RADIO-ZONES.md): at musical points (a build's last 4 bars, a fill, a phrase end) RADIO may glide into one of the measured "extreme-good" squelch corners (RESONANCE above 63 with a low CUTOFF), hold up to a bar and glide back out; it leaves at once if the sound turns harsh.
- **Tweaks (the moves real 303 players make):** a phrase-long CUTOFF ride (closed → open, then snap shut or fall back) with RESONANCE and ENV MOD riding against it; sparse accents before beats, an accent pair or run into the drop, slides stripped in breaks; 1–2 bar beat-locked CUTOFF / ENV MOD / DECAY twists; a 2-bar decay swell before a phrase; in DEVILFISH, SWEEP SPEED by section and ACC DECAY long in builds, short in drops.
- **Hand-back:** leaving RADIO keeps what is playing; RADIO-only moves ease back over 2 bars. A knob, fader or CC you move during the hand-back is yours (your RESONANCE 127 stays).
- PAD DUCK is one of its lanes (v2.2.1: 15–45, deeper with the energy). **GHOST (v2.2.1):** its LEVEL lane is 85–120 on the SMK-37 Elite and 100–127 on the FM-1 (was 45–105), and the pad is in on every drop, so the pad sits about 8.5 LU (FM-1) / 11 LU (SMK-37 Elite) under the 303 when it plays (v2.2.2: the SMK's scene B is +1 over A, was +10).
- **Builds (v2.2.2):** RADIO's BUILD is one of 8 snare-build variants (classic 16th roll, sparse quarter → 8th → 16th, half-time then double, skipped / ghosted hits, flams, toms + clap, clap-led, short with a gap before the drop): weighted random, never the same twice in a row, the full 16th roll in a minority; a manual BUILD stays the classic one.
- **House (v2.2.3):** fills on phrase ends by size (4 bars: last beat, 8: one beat, 16: half a bar, a drop's end: a bar; 16 fills, never twice in a row, crash after the bigger ones, INTENSITY scales how often); drum groups in / out through intros and outros (every quarter of the section), build 2nd half + open hat / ride / toms, first drop ride / perc after 8 bars, some breaks hats only; the 303 rests the first quarter of 16+ bar intros, the last quarter of outros, the first half of some breaks; builds end in an 8- then 4-step loop; one drop switch-up per 8 bars (octave lift, beat out, sparse accents); some second drops a new riff. Rests use LIVE's 303 mute ramp; VOLUME / COMP untouched.
- **The 303 comp is always on in RADIO** (whatever the COMP setting says; hand-back returns to your setting), plus a slow level ride that lifts a 303 that has gone quiet (a closed filter, a build) by up to 6 dB, never above the comp. **The 303 comes back at its level on the drop's downbeat** (it climbed from a muted half bar over about 4 s before), and the DEVILFISH level guard is a quarter of what it was now that the auto-gain does the matching.

## v2.2.1: COMP, the 303 compressor (FX 3/3 K4; RADIO: always on)

- **COMP** (FX page 5/5 K4, SMK K8; OFF / ON, default **OFF**, saved in the FX record's spare byte: every earlier save loads OFF and sounds exactly as before). It works on the **303 only**: a peak follower (≈1 ms attack) into a soft-knee 3:1 compressor above −6 dBFS (1-octave knee), gain smoothed 3 ms down / 93 ms up, right after the EQ and before the kick DUCK, the pad, the FX and the drums. **It never touches the drums:** with COMP on, what is left of the ceiling after the drums goes to the 303 side (a soft knee, then a hold at −1.74 dBFS sample peak, about −1.2 dBTP measured). The drums are added after that, as the drum bus made them. With COMP off the old shared soft limiter (tb_limit on the 303 + drums sum, ceiling 0 dBFS) is unchanged, bit for bit.
- **RADIO forces COMP on** for the whole show and adds a slow 303 level ride (mean |303| over 0.75 s steered toward −17.5 dBFS, +6 dB at most, 1.5 s steps, held in rests). The hand-back switches both off and your COMP setting applies again.
- Measured: RADIO 303 short-term loudness within ±3 LU of its median for 97–98 % of the show (before 65–72 %); final output true peak −1.2 dBTP (before +0.1).

## v2.2: PAD DUCK, louder GHOST, auto-gain

- **PAD DUCK** (DRUM PUNCH K4, SMK K8; 0 = off, default 0; saved): GHOST drops under the 303 (follower after EQ / duck / gate, before FX; 5.8 ms attack, 149 ms release; 0 / −3 / −6 / −9 / −12 dB along the knob, full depth once the 303's level follower reaches 16384). The kick DUCK now ducks the pad as deeply as the 303 (was 1.5×).
- **GHOST LEVEL** 0–80 is unchanged; 80–127 is lifted smoothly to +9 dB at 127, with a soft limit on the pad bus above 80.
- **Auto-gain** (303 voice, ORIGINAL and DEVILFISH, manual play and RADIO): a measured 7 × 5 × 9 table (model/drive × CUTOFF × RESONANCE, 315 B) keeps the level steady as you turn the knobs, applied before the limiter, smoothed over about 15 ms, bilinear in dB, 32-bit integer maths. OVERDRIVE (drive 25 → 127) now adds only about +3 to +4 dB (was +12 to +17); RESONANCE 0 with a high CUTOFF is at most about +3 dB over RESONANCE 20 (was +6 to +19, up to 25 % of samples in the limiter); the gentle +3 dB rise as the CUTOFF opens stays; **RESONANCE 127 / CUTOFF 0 is untouched** (gain 0); the factory ORIGINAL setting has gain 0. DEVILFISH OVERDRIVE 0 is silent as before. Accent dynamics are unchanged.
- **Other v2.2:** the pattern row (UX1), KEY +n plate and TRANSPOSE +n (UX4), P1\* and the 3 s SAVE prompt (UX5), K labels on EDIT NOTES (UX7), SEL on FX pages = on/off (UX9), SYSTEM INFO shows core 1's MAX.
