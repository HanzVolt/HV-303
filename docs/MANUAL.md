<div class="cover" markdown="1">

# HV-303 / TB-303 firmware

<p class="cover-sub">Circuit-modelled acid bass line with an 808/909 drum lane, GHOST, a generative pad, RADIO and the HV-101 voice</p>

<p class="cover-ver">User manual · firmware v2.2.14-3030 (FM-1)</p>

<p class="cover-dev"><b>M-VAVE FM-1</b> (build FM-1_3030, v2.2.14) &nbsp;·&nbsp; <b>M-VAVE SMK-37 Elite</b> (build SMK-37 Elite_3030, stays on v2.2.8)</p>

<p class="cover-by">Firmware by Hanz Volt</p>

</div>

## Contents

1. [Before you start](#1-before-you-start)
2. [Quick start](#2-quick-start)
3. [The sound](#3-the-sound)
4. [The sequencer and step editing](#4-the-sequencer-and-step-editing)
5. [NEW MELODY: the pattern generator](#5-new-melody-the-pattern-generator)
6. [The FX pages (DEVILFISH, DELAY, REVERB, 303 EQ)](#6-the-fx-pages-devilfish-delay-reverb-303-eq)
7. [SETUP and SYSTEM INFO](#7-setup-and-system)
8. [The drum lane](#8-the-drum-lane)
9. [GHOST — the generative pad (v2.1)](#9-ghost--the-generative-pad-v21)
10. [Patterns, presets and saving](#10-patterns-presets-and-saving)
11. [MIDI and Cubase clock](#11-midi-and-cubase-clock)
12. [Screen mirror](#12-screen-mirror)
13. [Troubleshooting and FAQ](#13-troubleshooting-and-faq)
14. [LIVE and RADIO (v2.2)](#14-live-and-radio-v22)
15. [The HV-101 voice (v2.2.9 to v2.2.14)](#15-the-hv-101-voice-v229-to-v2214)
16. [Cheat sheet](#16-cheat-sheet)

---

## 1. Before you start

The HV-303 / TB-303 firmware turns your keyboard into a TB-303-style bass line machine. It has a 303 sound with two
models (ORIGINAL and DEVILFISH), a 16-pattern step sequencer, an acid pattern generator, an 8-lane drum machine
that uses Hanz Volt's own TR-808 and TR-909 recordings, (v1.7) a pad / chord synth that plays under the 303 to fill
out the track, (v1.8) EVOLVE, a slow change to the melody, (v1.9) SCENES, a pad that played chords chosen from your own bass line, (v2.0) a **303 EQ**, a tempo-synced **delay** and a **reverb**, and (v2.1) **GHOST**, a generative pad that listens to the 303 and replaces SCENES. v2.2 adds **LIVE** (a performance mode), **RADIO** (a show director that plays a whole track by itself), **PAD DUCK**, a louder GHOST, and an **auto-gain** that keeps the 303 level steady. v2.2.9 to v2.2.14 add the **HV-101**, a second voice modelled on the Roland SH-101 circuit that plays its own line, plays live from the keys and joins every RADIO song (section 15).

**What's new in v2.2.14 for the FM-1 (read this if you know v2.2.8):**

- **The HV-101 voice (v2.2.9, section 15).** A second voice next to the 303, modelled on the Roland SH-101 circuit: its own step line or arpeggio in time with the 303, nine pages with **34 settings** (press LFO three times), and SAVE keeps them. It starts OFF.
- **The HV-101 panel (v2.2.10).** The nine 101 pages are drawn as the SH-101's dark panel with sliders, slide switches and the printed legends.
- **RADIO plays the HV-101 in every song (v2.2.11).** A bass or stab part written for each song's key, scale, tempo and sections: an octave bass for ACID, a deep bass for HOUSE, stabs for TECHNO, an offbeat bass for TRANCE, a rolling bass for GOA.
- **101 LEVEL in RADIO MIX (v2.2.12).** The fourth RADIO MIX knob (FX while RADIO plays) is now **101 LEVEL**. RADIO's kick is always AUTO, the song's own kick. (The KICK DRIVE knob on SWING+FILL 3/8 is unchanged outside RADIO.)
- **KEYS 303 / 101 (v2.2.13, FM-1).** Press **OCT+ then OCT−** within 0.4 s: the keys and MIDI notes play the HV-101 live. The screen says "KEYS: 101", the hint line shows KEYS 101, and the knobs open the nine 101 pages. Do it again to go back. The FM-1 always starts on the 303.
- **Three roles for the 101 in RADIO (v2.2.14, FM-1).** Each song gives the 101 a role: QUIET in the background, SUPPORT, or FEATURED, where the 101 takes the break and the build after it while the 303 steps back, then hands back on the drop. Each genre has its own movement, and some songs add half-time or triplet runs (section 15.4).
- **The SMK-37 Elite is not part of this release.** Its published build stays on v2.2.8, so the HV-101, 101 LEVEL, the keys switch and the three roles are FM-1 features. Everything else in this manual applies to both devices.

**What changed in v2.2 (read this if you know v2.1.1):**

- **New layout, one button per instrument.** HOME is the 303 sound (303 FILTER 1/5 and 2/5, then the three DEVILFISH pages 3/5–5/5), SEQ the 303 pattern (EDIT NOTES, NEW MELODY, EVOLVE), EDIT the drums, ARP GHOST, FX the effects (DELAY, REVERB, 303 EQ), ENV the sequencer, LFO setup. The table in section 1.3 lists where every old page went. All knobs, ranges and saves are unchanged; a v2.1.1 save loads as it was saved.
- **LIVE:** hold **GLO** for half a second. The section buttons become mutes, a delay / reverb throw, break / build / drop and more. **RADIO:** from any screen, press OCT− then OCT+ (within 0.4 s): the device plays a whole show by itself (section 14).
- **PAD DUCK** (DRUM PUNCH K4): GHOST ducks under the 303; the kick duck now ducks GHOST as deep as the 303. **GHOST LEVEL** above 80 is louder.
- **Auto-gain:** turning OVERDRIVE up, or RESONANCE to 0 with the CUTOFF open, keeps a steady level (section 3.9).
- **Smaller changes:** SEL on DF GRIT 3/5 and 4/5 switches the model; SEL on DELAY, REVERB and the 303 EQ switches that effect on or off; REC on NEW MELODY / EVOLVE undoes the last change; the title shows **P1\*** when there are unsaved edits and the SAVE prompt stays on screen for the 3 seconds it waits; the screen shows a **KEY +3** plate while the transpose is not 0; EDIT NOTES prints the K labels; SYSTEM INFO shows core 1's peak.
- **Removed:** the CLASSIC screen skin and the DISPLAY page. LARGE is the only look; a save made with CLASSIC loads with LARGE.

**What changed in v2.2.4** (this is the first published release after v2.1.1; it also includes v2.2 through v2.2.3, which were never published on their own):

- **Robot DJ (RADIO):** the RADIO screen shows a robot DJ taken from Hanz Volt's picture. It moves through 12 poses as one whole figure, with a short crossfade from one pose to the next. Its hands go to the knob RADIO is turning, it plays the keys during fills, it pumps a fist when a drop hits, and it rests when the 303 drops out.
- **Calmer pads:** in RADIO the pad holds long chords and stays out of the 303's register, with a gentle low cut. When the 303 gets busy, the pad plays fewer notes rather than getting louder. About 2 in 7 tracks have no pads, and other tracks drop them for some intros, builds, drops or outros.
- **House song structure (v2.2.3):** RADIO arranges like a club track, with fills at phrase ends, drums that enter and leave by section, and 303 rests and switch-ups (section 14.2).
- **Eight snare builds (v2.2.2):** RADIO's BUILD is one of eight variants, not always a snare on every 16th.
- **SMK pad level (v2.2.2):** on the SMK-37 Elite, GHOST scene B is only a little louder than scene A, so the pad sits lower under the 303.
- **RADIO MIX (v2.2.8):** in RADIO press FX: the four knobs set DRUMS, 303, PAD and 101 LEVEL (v2.2.12, FM-1; the SMK-37 Elite has KICK DRIVE; section 14.2); FX again goes back.
- **RADIO snare rolls (v2.2.8):** in RADIO a snare roll only comes as the build into a drop or as a short fill at the end of a phrase or section, never as the beat of a whole section, and never longer than 4 bars.
- **RADIO knobs (v2.2.3):** K2 / K6 = KEY, K3 / K7 = SCALE, K4 / K8 = pad reroll (a new pad sound and feel on every click).

There are two builds, one for each keyboard. They work the same way. Only some button names and knob numbers differ.

| | M-VAVE FM-1 | M-VAVE SMK-37 Elite |
|---|---|---|
| Build | FM-1_3030 | SMK-37 Elite_3030 |
| Keys | 27 keys | 37 keys (the 303's three octaves, C to C) |
| Faders and pads | none | 4 faders, 16 pads |
| MIDI in | USB and TRS jack | USB |

> **Flashing:** use the flash page for your device from the GitHub release (FM-1: HV-303-Flash-FM1-3030-v2.2.14.html). Open it in desktop Chrome or Edge,
> connect the device by USB, wait for the offline simulations to pass, tick the confirmation box, press the flash button and allow MIDI SysEx when the browser asks.
> You can also install the matching .fwsc package directly. The SMK-37 Elite flash page is the v2.2.8 one.

### 1.1 Button names on each device

This manual uses the FM-1 button names. On the SMK-37 Elite, many buttons have other names printed on them.
Use this table to find them.

| What it does | FM-1 | SMK-37 Elite (printed name) |
|---|---|---|
| 303 SOUND and DEVILFISH pages | **HOME** | **PATCH** (KNOB BANK does the same) |
| 303 PATTERN: EDIT NOTES, NEW MELODY, EVOLVE | **SEQ** | **SEQ** |
| Drum pages | **EDIT** | **PARA** |
| GHOST pages | **ARP** | **ARP** |
| Effects: DELAY, REVERB, 303 EQ | **FX** | **FX** |
| TEMPO+PATTERN page (tempo, length) | **ENV** | **CHORD** |
| SETUP / SYSTEM INFO pages | **LFO** | **NOTE REPEAT** |
| ORIGINAL / DEVILFISH (short press), LIVE (hold) | **GLO** | **GLOBE** |
| Select / action button | **SEL** | **SCALE** |
| Start / stop | **PLAY** | **SEQ PLAY** |
| Record | **REC** | **SEQ REC** |
| Save | **SAVE** | **BT** |
| Key octave | **OCT− / OCT+** | **OCTAVE− / OCTAVE+** |
| Next page / move the cursor | (turn SELECT) | **<** and **>** too |
| Fader bank switch | — | **FADER BANK** |

### 1.2 Knobs on each device

Every page shows **four values**. You change them with four knobs. On the FM-1 these are **K1–K4**. On the SMK-37
Elite they are **K5–K8**, because K1–K4 on the SMK have other jobs.

| Job | FM-1 | SMK-37 Elite |
|---|---|---|
| Value 1 (top left on screen) | **K1** | **K5** |
| Value 2 (top right) | **K2** | **K6** |
| Value 3 (bottom left) | **K3** | **K7** |
| Value 4 (bottom right) | **K4** | **K8** |
| Next page in a section, or move the step cursor | **SELECT** | **K2** (SELECT) |
| Transpose −12…+12 | **ALGORITHM** | **K3** (ALGORITHM) |
| Pattern 1–16 | **PRESETS** | **K4** (PRESETS) |
| Output level | **MASTER** pot | **K1** (MASTER) |

> **In this manual**, a knob is written like this: **K3 / K7** = K3 on the FM-1, K7 on the SMK-37 Elite.
>
> **Good to know (SMK-37):** the EDIT NOTES screen prints "K1 PITCH", "K2 TIME" and "K3 ACC K4 SLIDE". On the SMK, turn
> **K5, K6, K7 and K8** for these.

**Fast turning.** The value knobs speed up when you spin them fast. Slow turns move 1 step per click. A quick spin
goes from 0 to 127 in less than one turn. Small ranges (switches, STEPS, PATTERN), EDIT NOTES, PRESETS, ALGORITHM,
SELECT, MASTER and the SMK faders always move one step at a time.

### 1.3 How pages work

- Press a **section button** (HOME, SEQ, EDIT, ARP, FX, ENV, LFO) to open its first page.
- Press the **same button again**, or turn **SELECT**, to go to the next page of that section.
  On the SMK, **<** and **>** also step to the next page.
- The four value knobs change the four values on the page.

| Section button (FM-1 / SMK) | Pages |
|---|---|
| HOME / PATCH | 303 FILTER 1/5, 303 TONE 2/5, **DF GRIT 3/5, DF DECAYS 4/5, BASS+MODEL 5/5** |
| SEQ / SEQ | **NEW MELODY 1/4** (the first press), MELODY FEEL 2/4, **EVOLVE 3/4**, **EDIT NOTES** (the 4th page; step 1/16) |
| EDIT / PARA | BEAT 1/8, BEAT CHANGES 2/8, SWING+FILL 3/8, NEW BEAT 4/8, DRUM PUNCH 5/8, MUTE LANES 6/8, DRUM STEPS 7/8, DRUM SOUND 8/8 |
| ARP / ARP | **GHOST pad:** PAD PLAY 1/4, PAD RHYTHM 2/4, PAD MELODY 3/4, PAD TONE 4/4 (SMK-37 Elite: 1/6–6/6, with PAD SPACE 5/6 and PAD SCENES 6/6) |
| FX / FX | DELAY 1/5, REVERB 2/5, EQ LOW 3/5, EQ MID 4/5, EQ HIGH 5/5 |
| ENV / CHORD | TEMPO+PATTERN |
| LFO / NOTE REPEAT | SETUP, SYSTEM INFO, then the nine HV-101 pages (section 15) |
| GLO held / GLOBE held | LIVE 303, LIVE FX (section 14) |

**Where the v2.1.1 pages went:**

| In v2.1.1 | In v2.2 |
|---|---|
| FX: DEVILFISH 1/3, 2/3, 3/3 | HOME: DF GRIT 3/5, DF DECAYS 4/5, BASS+MODEL 5/5 |
| ARP: ACID GEN 1/2, 2/2, 3/3 (EVOLVE) | SEQ: NEW MELODY 1/4, MELODY FEEL 2/4, EVOLVE 3/4 |
| SEQ: STEP EDIT | SEQ: EDIT NOTES (now the 4th page; SEQ first opens NEW MELODY) |
| EDIT: the drum pages, then GHOST | EDIT: the drum pages; ARP: the PAD pages |
| FX: DELAY, REVERB, 303 EQ 1/3–3/3 | FX: DELAY 1/5, REVERB 2/5, EQ LOW 3/5, EQ MID 4/5, EQ HIGH 5/5 |
| LFO: SETUP, SYSTEM, DISPLAY | LFO: SETUP, SYSTEM INFO (DISPLAY is gone) |

**New page names in v2.2.5.** Every page title now says what the page is for, and the second text line on the panel (where it used to say
"Computer Controlled") is a short **hint** that never repeats the knob names. The pages themselves did not move, except SEQ (see 4.4).

| Before (v2.2.4) | Now | | Before (v2.2.4) | Now |
|---|---|---|---|---|
| 303 SOUND 1/5, 2/5 | 303 FILTER 1/5, 303 TONE 2/5 | | DRUM DRIFT | BEAT CHANGES 2/8 |
| DEVILFISH 3/5, 4/5, 5/5 | DF GRIT 3/5, DF DECAYS 4/5, BASS+MODEL 5/5 | | GROOVE | SWING+FILL 3/8 |
| STEP EDIT | EDIT NOTES (n/16 = the step) | | GENERATE | NEW BEAT 4/8 |
| ACID GEN 2/4, 3/4 | NEW MELODY 1/4, MELODY FEEL 2/4 | | DRUM FX | DRUM PUNCH 5/8 |
| EVOLVE 4/4 | EVOLVE 3/4 | | PERFORM | MUTE LANES 6/8 |
| DRUMS | BEAT 1/8 | | DRUM STEP, DRUM LANE | DRUM STEPS 7/8, DRUM SOUND 8/8 |
| GHOST PLAY, TIME, FATE, VOICE | PAD PLAY, PAD RHYTHM, PAD MELODY, PAD TONE | | GHOST SPACE, SCENE (SMK) | PAD SPACE 5/6, PAD SCENES 6/6 |
| 303 EQ 3/5, 4/5, 5/5 | EQ LOW, EQ MID, EQ HIGH | | SEQUENCER, SYSTEM | TEMPO+PATTERN, SYSTEM INFO |
| LIVE A, LIVE B | LIVE 303, LIVE FX | | | |

The title also shows the state: the page counter (n/N), then ON / OFF, the lane (KICK, SNARE...), the chord (PAD), REC, PLAY, the pattern (P1..P16) and `*` for unsaved changes. A name is never cut in the middle of a word.
The **hint** is one line. **SEL** is written SEL on the FM-1 and SCALE on the SMK-37 Elite. Two examples: NEW MELODY says "SEL NEW REC UNDO" (SEL makes a new melody, REC undoes it); EDIT NOTES says "SEQ PAGE REC RECORD", and with step-record on it says "KEYS SEL REST SEQ TIE".
In the DEVILFISH model the hint sits in the Devil Fish plate; if the KEY plate is showing (a transposed pattern) the hint is hidden.

### 1.4 The screen (LARGE skin)

The screen is a TB-303-style silver panel with big, easy-to-read text. Since v2.2 this is the only look: the small CLASSIC
skin and the DISPLAY page were removed. A save made with CLASSIC loads with this look.

<div class="figrow" markdown="1">
<figure><img src="manual-img/large-home.png" alt="HOME, 303 FILTER 1/5"><figcaption>303 FILTER 1/5 (ORIGINAL): the page's four values as big silver knobs.</figcaption></figure>
<figure><img src="manual-img/large-devilfish.png" alt="LARGE skin, DEVILFISH"><figcaption>LARGE skin in DEVILFISH mode: the "Devil Fish" lettering with its Gate LED in the "e".</figcaption></figure>
</div>

**Reading the screen, from top to bottom:**

- **Page plate** (black, top left): the page name, PLAY or REC, the pattern P1–P16, and EXT when following MIDI
  clock. "Bass Line" is printed at the top right when there is room. It is left out in DEVILFISH mode.
- **The four controls:** one for each value knob K1–K4 (SMK-37: K5–K8), from left to right. Each one has its name
  on top, a control in the middle and the value underneath in large figures.
  - **Silver knob:** values with a range (CUTOFF, LEVEL …). The pointer shows where the value sits in its range.
  - **Selector with dots:** settings with two to four choices (WAVEFORM, ON/OFF, CLOCK …). The big dot is the
    choice that is set.
  - **Button with a red LED:** on/off switches. ACCENT and SLIDE on EDIT NOTES, and SEL BASS on BASS+MODEL 5/5.
  - The BASS knob has a small red LED: lit when BASS is ON.
- **Lettering band:** the model (ORIGINAL / DEVILFISH), the TEMPO, and "HV-303 Computer Controlled". When the
  device follows MIDI clock, a red **EXT** shows in place of TEMPO, next to the host's tempo.
- **Keyboard row:** the 303 keys with their LEDs. While playing, the note being played
  lights; when stopped, the white-key LED shows the pattern number. On the eight drum pages the row shows the
  selected lane's **16 steps** instead: a bright LED is a hit or an accent, a dim red one a ghost note, orange the play
  position, and on DRUM STEPS a frame marks the step you are editing.
- **Messages and value pop-ups:** a message (SAVED, QUEUED …) appears in a black box over the lettering band for
  about 1.5 seconds. If you turn a control that is not on the page (an SMK-37 fader, for example), its name and value
  show there for about a second.

**DEVILFISH mode:** the lettering band shows the Devil Fish plate ("Devil Fish", "HV-303
BassLine"). Its **Gate LED** in the "e" lights while a note (or a tie) step plays. On the three DEVILFISH pages (3/5–5/5) the controls sit
on a Devil Fish sub-panel: small black pots with a 0–8 scale, chrome toggle switches (lever up, centre or down;
the dots beside them show the positions), and the labels are written as on the Devil Fish panel ("Norm Decay").
On DF DECAYS 4/5 the two **MEG LEDs** next to Norm Decay and Acc Decay show which decay the playing step uses:
the Norm Decay LED for a normal note, the Acc Decay LED for an accented one.

<figure><img src="manual-img/large-devilfish-1.png" alt="DF GRIT 3/5"><figcaption>DF GRIT 3/5 while playing: black pots on the Devil Fish sub-panel.</figcaption></figure>

### 1.5 The page title and the step strip

<figure class="small"><img src="manual-img/step-edit.png" alt="Step edit page"><figcaption>An editor page (here EDIT NOTES): the title, four values and the 16-step strip.</figcaption></figure>

- **Title:** the page, PLAY or REC, the pattern P1–P16 (with a **\*** after it while there are unsaved edits), and EXT when
  following MIDI clock. A long title drops PLAY first, then "DRUM ", then the page counter.
- **KEY plate:** while the transpose (ALGORITHM) is not 0, a **KEY +3** plate stays on the screen.
- **The step strip:** a filled cell = NOTE (with its note letter; lower case = sharp), a dim cell = TIE, a dark cell =
  REST. "A" or red = accent, an underline or orange = slide. A line above a cell = octave up, below = octave down. The
  white bar is the play position, the line at the bottom is the cursor.
- **Messages** (QUEUED, TRANSPOSE +3, SAVED …) appear in a small box for about 1.5 seconds.

---

## 2. Quick start

### 2.1 Power on

1. Connect the keyboard by USB and switch it on.
2. The HV-303 panel appears. Your last **saved** patterns and sound load automatically.
3. Turn up **MASTER** (FM-1: MASTER pot · SMK: K1).

> Do **not** hold OCT− while powering on. That starts the update mode (no sound).

### 2.2 Play a note

1. Make sure the sequencer is stopped (the PLAY LED is off).
2. Play a key. You hear the 303.
3. Hold one key and press another: the note **slides** (legato = slide, as on a real 303).
4. Use **OCT− / OCT+** to move the keys down or up an octave. Press both for the middle.

### 2.3 Change the waveform

1. Press **HOME** (SMK: PATCH) **once more** to open **303 TONE 2/5**.
2. Turn **K3 / K7** (WAVEFORM): **SAW** or **SQUARE**.
3. Press **HOME** again to go on to the DEVILFISH pages; after 5/5 it wraps back to 303 FILTER 1/5 (CUTOFF, RESONANCE, ENV MOD, DECAY).

### 2.4 Start the sequencer

1. Press **PLAY** (SMK: SEQ PLAY). Pattern 1 plays and the PLAY LED blinks with the steps.
2. Turn **PRESETS** (SMK: K4) to choose another pattern (1–16). While playing, the change waits for the end of the
   pattern.
3. Play a key while it runs: the pattern is **transposed** from middle C.
4. Press **PLAY** again to stop.

### 2.5 Turn the drums on

The drums are **on** by default with pattern **ACID 1**. They play whenever the sequencer plays.

1. Press **EDIT** (SMK: PARA). The page **DRUMS** opens. Its title shows **ON** or **OFF**.
2. Press **SEL** (SMK: SCALE) to switch the drums on or off.
3. Turn **K1 / K5** (PATTERN) to choose a beat: ACID 1–12, HOUSE 1–12, TECHNO 1–12, TRANCE 1–12, or USER.
4. Turn **K2 / K6** (LEVEL) for the drum volume.

### 2.6 Add GHOST under the bass (v2.1)

GHOST is a generative pad. It is **off** until you turn it on. It listens to the notes your 303 plays and picks its own
chords in the key of NEW MELODY, so the track sounds fuller and keeps moving.

1. Press **ARP**. **PAD PLAY 1/4** opens (SMK: 1/6).
2. Press **SEL** (SMK: SCALE) to switch GHOST **ON**. The title shows **OFF**, or the chord it is playing.
3. Press **PLAY**. You should hear GHOST under the bass and drums. It fades out after STOP.
4. On **PAD RHYTHM 2/4**, press **SEL** to **FREEZE** the chord you like (again to let it move).
5. On **PAD MELODY 3/4**, press **SEL** for a **new seed** (GHOST plays this pattern a different way); on **PAD TONE 4/4**, **SEL** **mutates** it a little.

Full details: [section 9](#9-ghost--the-generative-pad-v21).

### 2.7 Sync to Cubase

1. Connect by USB. Leave **CLOCK** on **AUTO** (default; page SETUP, press LFO / NOTE REPEAT).
2. In Cubase: **Transport > Project Synchronization Setup…**, page **Destinations**:
   tick your keyboard's MIDI port under **MIDI Clock Destinations**.
3. Tick **MIDI Clock Follows Project Position**. Leave **Always Send Start Message** **off**.
4. Press Play in Cubase. The panel shows a red **EXT**, and the 303 and drums follow Cubase.

Full details: [section 11](#11-midi-and-cubase-clock).

---

## 3. The sound

### 3.1 303 SOUND pages (HOME)

Press **HOME** (SMK: PATCH or KNOB BANK). Press again for page 2/5; pages 3/5–5/5 are DEVILFISH (section 6).

**303 FILTER 1/5**

| FM-1 | SMK-37 | Value | Range | Default | What it does |
|---|---|---|---|---|---|
| K1 | K5 | **CUTOFF** | 0–127 | 40 | Filter brightness. Low = dark and round, high = bright. |
| K2 | K6 | **RESONANCE** | 0–127 | 100 | Filter "squelch". High values give the classic acid ring. |
| K3 | K7 | **ENV MOD** | 0–127 | 70 | How far each note opens the filter. |
| K4 | K8 | **DECAY** | 0–127 | 50 | How long the filter sweep lasts (ORIGINAL). In DEVILFISH it sets the note's volume decay. |

**303 TONE 2/5**

| FM-1 | SMK-37 | Value | Range | Default | What it does |
|---|---|---|---|---|---|
| K1 | K5 | **ACCENT** | 0–127 | 90 | How strong accented notes are (louder, with an extra filter "wow"). |
| K2 | K6 | **TUNING** | about −700…+700 cents | 0 C | Fine and coarse tuning of the oscillator. Shown in cents ("C"). |
| K3 | K7 | **WAVEFORM** | SAW / SQUARE | SAW | The oscillator shape. |
| K4 | K8 | **VOLUME** | 0–127 | 100 | The 303's level (the drums have their own LEVEL). |

### 3.2 The oscillator (VCO)

The 303 has one oscillator with two shapes:

- **SAW**: bright and buzzy. The classic acid sound.
- **SQUARE**: hollow and woody.

**TUNING** shifts the pitch. It does not move the filter.

### 3.3 The filter

The filter is a 4-pole (24 dB/oct) diode ladder, modelled on the 303 circuit.

- **CUTOFF** sets where the filter sits.
- **RESONANCE** adds the ringing peak. In ORIGINAL, full resonance rings long but does not keep oscillating on its own.
- **ENV MOD** sets how much the filter envelope opens the filter on each note.
- **DECAY** sets how fast that filter sweep closes (ORIGINAL).
- **ACCENT** makes accented notes louder and adds an extra filter sweep. The sweep builds up when several accents come
  close together, and the RESONANCE knob shapes it. That is the famous "wow" of a 303 line.

> **Tip:** Start with low CUTOFF, high RESONANCE and medium ENV MOD, then slowly turn CUTOFF and ENV MOD while the
> pattern plays.

### 3.4 BASS (resonance bass)

High RESONANCE takes away low end. **BASS** gives it back.

- Where: **HOME → BASS+MODEL 5/5**, knob **K3 / K7**.
- Range 0–127. Default **0** (= exactly the v1.3 sound).
- Works in **both** ORIGINAL and DEVILFISH.
- **ON / OFF (v1.5):** on BASS+MODEL 5/5, press **SEL** (SMK: **SCALE**) to switch BASS on or off. The BASS cell shows
  the amount when ON (e.g. **127**) and **OFF 127** when OFF. The screen says "BASS ON" or "BASS OFF (AMOUNT KEPT)".
  - OFF sounds exactly like BASS 0, but the knob keeps its amount: switch ON again and the bass is back.
  - You can turn the knob while OFF. The amount changes (you see it in the cell), the sound stays as BASS 0.
  - The switch fades in and out over a few milliseconds, so there is no click.
  - SAVE stores the switch. A new unit starts with BASS ON at 0; a save from v1.4 or v1.3 loads with BASS **OFF**.

> **Tip:** use SEL as an A/B button: play the pattern, set BASS, and press SEL to compare with and without it.

> **Careful:** BASS at 127 with full RESONANCE is much louder and can push the output into its limiter. Lower VOLUME or
> MASTER, or use less BASS.

### 3.5 Accent and slide

These are the two "secret ingredients" of a 303 line. Each note in a pattern can have both.

- **Accent**: the note is louder and the filter jumps open more (amount set by ACCENT).
- **Slide**: the note holds on into the next note and **glides** to its pitch, with no new attack.
  A slide into a REST does nothing.

You set them per step in EDIT NOTES (section 4.4). When playing live:

| Live accent | FM-1 | SMK-37 Elite |
|---|---|---|
| How | Turn **LIVE ACCENT** on in SETUP: then every key note is accented. | Play hard: **velocity 100 or more** = accent. LIVE ACCENT on = every note accented. |

Live **slide**: play legato (hold one key, press the next). When you let go of a key while others are held, the note
glides back to the highest key still held.

### 3.6 ORIGINAL and DEVILFISH (GLO)

Give **GLO** (SMK: GLOBE) a **short press** to switch the model (it switches when you let go; holding it for half a second opens LIVE instead, section 14). The screen says "MODEL: ORIGINAL" or "MODEL: DEVILFISH". The **GLO LED
is lit in DEVILFISH**, and the panel changes to the Devil Fish look.

| | ORIGINAL | DEVILFISH |
|---|---|---|
| Sound | The stock TB-303 | The Devil Fish modified 303 |
| DECAY knob | Filter sweep decay | The note's volume decay. The top half of the knob adds sustain, up to endless sustain at full |
| Filter decays | Fixed accent decay | NORM DECAY and ACC DECAY knobs (DF DECAYS 4/5) |
| Extra controls | — | Overdrive, filter tracking, soft attack, slide time, sweep speed, muffler, Hi-Res |
| Cutoff and ENV MOD range | Stock | Wider (ENV MOD can go to zero) |
| Low end | Stock | Deeper bass |

You can also switch the model with **SEL** on DF GRIT 3/5 or 4/5, or with **MODEL** on BASS+MODEL 5/5 (K2 / K6).

### 3.7 Playing live with the keys

| | FM-1 | SMK-37 Elite |
|---|---|---|
| Keys | 27 keys. C4 = middle C (key octave MID). | 37 keys = the 303's three octaves, C to C. |
| Octave | OCT− / OCT+ (DOWN, MID, UP; both = MID) | OCTAVE− / OCTAVE+ (same) |
| Velocity | — (use LIVE ACCENT) | Velocity ≥ 100 = accent |

- **Sequencer stopped:** the keys play the 303.
- **Sequencer playing:** the keys **transpose** the pattern from middle C (message "TRANSPOSE").
- On some drum pages the keys play drums instead (section 8.5).

### 3.8 SMK-37 Elite faders

The four faders control the main sound knobs. Press **FADER BANK** to switch between two banks.

| Fader | Bank 1 (default) | Bank 2 (FADER BANK) |
|---|---|---|
| 1 | CUTOFF | ACCENT |
| 2 | RESONANCE | TUNING |
| 3 | ENV MOD | TEMPO (60–180 BPM) |
| 4 | DECAY | VOLUME |

- A fader acts **only once you move it**. At power-on nothing jumps.
- When you move a fader, the value jumps to the fader's position.
- The screen confirms the bank: "FADERS: CUT RES ENV DEC" or "FADERS: ACC TUNE TEMPO VOL".

---

### 3.9 Level matching: auto-gain (v2.2)

The 303's level stays steady as you turn OVERDRIVE up (DEVILFISH) or take RESONANCE to 0 with the CUTOFF open. It is a **partial** correction
on purpose, so that pushing the drive still feels like pushing a pedal.

| What you do | Level change |
|---|---|
| OVERDRIVE 25 (default) → 127 | about +3 to +4 dB |
| RESONANCE 0 with a high CUTOFF, against RESONANCE 20 at the same CUTOFF | at most about +3 dB; limiter at most 2.8 % |
| CUTOFF opening | about +3 dB |
| RESONANCE 127 with CUTOFF 0 | no change |
| Factory ORIGINAL setting | no change |

- It works in ORIGINAL and DEVILFISH, when you play and in RADIO, and it is applied before the output limiter. The gain follows
  your knobs smoothly (about 15 ms), so there are no zipper clicks. Accent dynamics are unchanged.
- **DEVILFISH OVERDRIVE 0 is silent.** This matches a real Devil Fish, whose Overdrive pot sets the oscillator level into the filter "between none, through normal to heavy overdrive (66.6 times normal)" (Devil Fish manual, R. Whittle, 2019, p. 4). One difference: on the real unit, with the filter switched to high resonance, the filter can keep oscillating by itself at Overdrive 0 (manual p. 5); here OVERDRIVE 0 is silence.
- The numbers come from a measured grid (loudness per model, OVERDRIVE, CUTOFF and RESONANCE on the host model); the table is 315 bytes
  and costs one addition per sample. See tools/agc/README.md in the source.

## 4. The sequencer and step editing

### 4.1 Patterns

- There are **16 patterns** (P1–P16). Patterns 1–8 are section **A**, 9–16 are section **B**.
- A pattern has up to 16 steps. Each step is a **NOTE**, a **TIE** (holds the previous note longer) or a **REST**.
- Each NOTE has a pitch (over three octaves), and can have **accent** and **slide**.
- The factory patterns are 16 generated acid lines. They are the same on every unit until you save your own.

### 4.2 TEMPO+PATTERN page (ENV)

Press **ENV** (SMK: CHORD).

| FM-1 | SMK-37 | Value | Range | Default | What it does |
|---|---|---|---|---|---|
| K1 | K5 | **TEMPO** | 40–300 BPM | 125 | The internal tempo. While MIDI clock is followed, the tempo comes from the clock (the panel shows **EXT**). |
| K2 | K6 | **STEPS** | 1–16 (triplet: 1–15) | 16 | Length of this pattern. |
| K3 | K7 | **TRIPLET** | OFF / ON | OFF | Triplet timing for this pattern. |
| K4 | K8 | **PATTERN** | 1–16 | 1 | Which pattern plays / is edited (same as PRESETS). |

### 4.3 Play, choose and transpose

| Action | How |
|---|---|
| Start / stop | **PLAY** (SMK: SEQ PLAY). The LED blinks with the steps. |
| Choose a pattern | Turn **PRESETS** (SMK: K4), or PATTERN on the TEMPO+PATTERN page. |
| Change pattern while playing | The new pattern is **queued** and starts at the end of the current one ("QUEUED: AT PATTERN END", PATTERN shows "NEXT"). Turn back to the playing pattern to cancel ("QUEUE CLEARED"). |
| Transpose with a knob | Turn **ALGORITHM** (SMK: K3): −12 to +12 semitones. |
| Transpose with the keys | While playing, press a key: the pattern is transposed from middle C. |

### 4.4 EDIT NOTES (SEQ)

Press **SEQ** until you reach **EDIT NOTES**: it is the **4th page** of the SEQ section (the first press of SEQ opens NEW MELODY, section 5). From EDIT NOTES another press of SEQ wraps round to NEW MELODY. The page shows the cursor step, its type, pitch, accent and slide. The title counts the steps: EDIT NOTES 3/16 is step 3. On this page SELECT moves the step cursor (it does not turn pages).

> **Why SEQ no longer opens here (v2.2.5).** The most common thing to do on SEQ is to make a new melody, so the first press now opens **NEW MELODY**, where SEL makes one at once. Single-note editing is still one press away: SEQ, SEQ, SEQ, SEQ.

| Control | FM-1 | SMK-37 Elite | What it does |
|---|---|---|---|
| Move the cursor | turn **SELECT** | **K2** (SELECT), **<** / **>**, or tap a **pad** | Choose the step to edit. |
| Pitch | **K1** | **K5** | C (down) up to C (up), over three octaves. Turning it on a rest/tie makes the step a NOTE. |
| Step type | **K2** | **K6** | NOTE → TIE → REST. |
| Accent | **K3** | **K7** | Turn right = on, left = off. |
| Slide | **K4** | **K8** | Turn right = on, left = off. |
| NOTE ↔ REST | **SEL** | **SCALE**, or tap the pad of the cursor step | Quick toggle. |

The screen labels read "K1 PITCH", "K2 TIME", "K3 ACC K4 SLIDE" on both devices. On the SMK use K5–K8.

Pitch names show "DOWN" or "UP" for the low and high octave. The top C of an octave is marked with a "+".

<figure class="small"><img src="manual-img/step-edit.png" alt="EDIT NOTES"><figcaption>EDIT NOTES in DEVILFISH mode: cursor 1/16, a NOTE G with accent.</figcaption></figure>

### 4.5 Step record (REC)

Step record is the fastest way to type in a line.

1. Be on a **non-drum** page (REC does other things on the drum pages).
2. Press **REC** (SMK: SEQ REC). EDIT NOTES opens with the cursor on step 1. The screen says "REC: KEY/SEL=REST/SEQ=TIE", and the hint line on the panel says "KEYS SEL REST SEQ TIE" (SMK: SCALE).
3. Play a **key**: it writes that note to the cursor step and moves on.
   Accent: LIVE ACCENT on (FM-1), or play hard (SMK, velocity ≥ 100).
4. Press **SEL** (SMK: SCALE) to write a **REST**. Press **SEQ** to write a **TIE**.
5. Press **REC** again to stop ("STEP REC OFF").

**SEQ while step-record is on.** Writing a TIE is a SEQ job only while you are on EDIT NOTES with REC lit (that is where step-record happens). If REC is lit and you are on any other page, SEQ does not write a tie: it **ends step-record** ("STEP REC OFF") and moves on to the next SEQ page, so a stray SEQ press can never put a tie into your line unseen. To record a tie, be on EDIT NOTES (the hint says "SEQ TIE").

> Slides are not recorded by REC. Add them afterwards in EDIT NOTES with K4 / K8.

### 4.6 SMK-37 Elite pads

The 16 pads are the 16 steps: **top row = steps 1–8, bottom row = steps 9–16**.

- Tap a pad: the cursor moves there and EDIT NOTES opens.
- Tap the pad of the cursor step: it toggles NOTE / REST.
- Pad colours: **green** = note, **red** = accent, **blue** = slide, **dim** = tie, **white** = play position.

---

## 5. NEW MELODY: the pattern generator

Press **SEQ**: the first page is **NEW MELODY 1/4**. Press SEQ again (or turn SELECT) for **MELODY FEEL 2/4**, then **EVOLVE 3/4**, then **EDIT NOTES** (section 4.4, one more press; after it SEQ wraps back to NEW MELODY). Press **SEL** (SMK: SCALE) on **NEW MELODY** or **MELODY FEEL** to **generate a new pattern** at once.
Page **3/4** is **EVOLVE** (section 5.1): a small change to the melody, or the same full generate if EVOLVE is off.

> **SEL overwrites** the pattern you are editing (the playing pattern while playing, otherwise the selected one). A
> full generate says "NEW ACID PATTERN". If you liked the old one and have saved it, power off and on to get it back.
> On these three pages, REC (SMK: SEQ REC) takes back the last change (v2.2: on all three; before, only on EVOLVE).

**NEW MELODY 1/4** (hint: "SEL NEW REC UNDO")

| FM-1 | SMK-37 | Value | Range | Default | What it does |
|---|---|---|---|---|---|
| K1 | K5 | **SCALE** | MIN PENT, MINOR, PHRYGIAN, DORIAN, BLUES, ACID | ACID | The notes it may use. ACID = root, b2, b3, 5, b7. |
| K2 | K6 | **ROOT** | C … B | C | The key. |
| K3 | K7 | **DENSITY** | 0–100 % | 55 % | How many steps are notes. |
| K4 | K8 | **OCTAVES** | 0–100 % | 20 % | How often notes jump an octave up (and sometimes down). |

**MELODY FEEL 2/4** (same hint)

| FM-1 | SMK-37 | Value | Range | Default | What it does |
|---|---|---|---|---|---|
| K1 | K5 | **ACCENTS** | 0–100 % | 30 % | How many notes get an accent. |
| K2 | K6 | **SLIDES** | 0–100 % | 25 % | How many notes slide. |
| K3 | K7 | **TIES** | 0–100 % | 15 % | How many silent steps become ties instead of rests. |
| K4 | K8 | **LENGTH** | 1–16 | 16 | Pattern length. |

How the generator thinks, in short:

- Step 1 is always a note. Notes favour the 8th-note grid. Never more than 3 silent steps in a row.
- The root note comes most often, then the fifth.
- Half the time the second half answers the first half (call and answer).
- Accents like the beat. Slides like octave jumps. Never 3 accents or 3 slides in a row.

> **Tip:** Generate while the pattern plays. Keep pressing SEL until a line grabs you, then press **SAVE** twice.

### 5.1 EVOLVE — a slow change to the melody (v1.8)

EVOLVE is for a line that wanders a little, instead of jumping to a brand-new random pattern. The usual full random
generate is still there: it is not replaced.

Press **SEQ** until you see **EVOLVE 3/4**.

<div class="figrow" markdown="1">
<figure><img src="manual-img/large-evolve-off.png" alt="EVOLVE 3/4, EVOLVE off"><figcaption>EVOLVE 3/4, EVOLVE OFF (the default).</figcaption></figure>
<figure><img src="manual-img/large-evolve-on.png" alt="EVOLVE 3/4, EVOLVE on"><figcaption>EVOLVE ON: NOTES (how many notes move) and AUTO (hands-free, still off here).</figcaption></figure>
</div>

<figure class="small"><img src="manual-img/large-evolve-auto8.png" alt="EVOLVE 3/4, AUTO 8 BARS"><figcaption>AUTO set to 8 BARS: the melody takes a small step on its own every 8 times the pattern plays.</figcaption></figure>

**EVOLVE 3/4**

| FM-1 | SMK-37 | Value | Range | Default | What it does |
|---|---|---|---|---|---|
| K1 | K5 | **EVOLVE** | OFF / ON | OFF | ON = SEL makes a small change. OFF = SEL is the usual full random generate. |
| K2 | K6 | **NOTES** | 1–4 | 2 | How many sounding notes move each time. |
| K3 | K7 | **AUTO** | OFF / 4 BARS / 8 BARS / 16 BARS | OFF | When ON, do that small change by itself every N times the pattern plays. |
| K4 | K8 | **PAD LINK** | OFF / ON | OFF | ON = a new acid pattern gives GHOST a new seed for that pattern; about one evolve in four mutates it (section 9.7). |
| SEL | SCALE | **evolve** or **generate** | | | EVOLVE ON: a small change. EVOLVE OFF: a new random pattern. |
| REC | SEQ REC | **undo** | | | Take back the last evolve (or the last full generate from this page). |

How to use it:

1. Turn **EVOLVE** to **ON**. It always starts **OFF**, on a new unit and when you load a save from v1.7 or earlier.
2. Press **SEL** (SMK: SCALE). A few notes move to a nearby note in the same scale and key. The rhythm stays put: the
   notes, ties and rests keep their places. Now and then one note also gains or loses an accent or a slide, or jumps an
   octave.
3. While the pattern is **playing**, the change waits until the pattern ends, then the screen says **MELODY EVOLVED**.
   If you are **stopped**, it happens at once.
4. Press **SEL** again when you want the next small step.

GHOST follows the new notes: its next chords are chosen from the evolved pattern (section 9).

**Full random is unchanged.** On **NEW MELODY 1/4** and **MELODY FEEL 2/4**, SEL still writes a brand-new pattern at once, even if EVOLVE
is on. That change does not wait for the pattern end.

**AUTO** is the hands-free version of the same small change. A "bar" here is one play-through of your 303 pattern (so a
12-step pattern counts as one bar), not a fixed 16-step drum bar. AUTO also waits for the pattern end.

**REC** on **this page only** takes back one step (the screen says **MELODY RESTORED**). Press again and it says
**NOTHING TO UNDO**. If an evolve is waiting for the pattern end, REC cancels it at once. On every other page, REC
still starts step record, as before.

Undo is only kept in memory. It is cleared when you change pattern slot, load a save, or switch the device off.

---

## 6. The FX pages (DEVILFISH, DELAY, REVERB, 303 EQ)

The **DEVILFISH pages 3/5, 4/5 and 5/5** are on **HOME** (press HOME past 303 TONE 2/5). The **FX** button opens the effects: **DELAY 1/5**, **REVERB 2/5** and **EQ LOW 3/5, 4/5, 5/5** (section 6.1); press FX again, or turn SELECT, for the next page. DF GRIT 3/5 and 4/5 only act in **DEVILFISH** mode:
in ORIGINAL their title ends in "OFF". Press **GLO** (SMK: GLOBE) briefly, or **SEL** on those pages, to hear them.

<div class="figrow" markdown="1">
<figure><img src="manual-img/bass-onoff.png" alt="BASS+MODEL 5/5 page, BASS ON and OFF"><figcaption>BASS+MODEL 5/5: ACC SW/HI RES, MODEL and BASS. Left BASS ON, right after SEL: OFF (the amount is kept).</figcaption></figure>
</div>

**DF GRIT 3/5**

| FM-1 | SMK-37 | Value | Range | Default | What it does |
|---|---|---|---|---|---|
| K1 | K5 | **OVERDRIVE** | 0–127 | 25 | Drives the filter input: from clean to heavy distortion. |
| K2 | K6 | **FILT TRACK** | 0–127 | 0 | Higher notes open the filter more. |
| K3 | K7 | **SOFT ATTACK** | 0–127 | 0 | Softer start on non-accented notes. Accented notes stay sharp. |
| K4 | K8 | **SLIDE TIME** | 0–127 | 0 | Slide speed: 0 = stock speed, higher = slower glide. |

**DF DECAYS 4/5**

| FM-1 | SMK-37 | Value | Range | Default | What it does |
|---|---|---|---|---|---|
| K1 | K5 | **NORM DECAY** | 0–127 | 90 | Filter sweep decay of normal notes. |
| K2 | K6 | **ACC DECAY** | 0–127 | 60 | Filter sweep decay of accented notes. |
| K3 | K7 | **SWEEP SPEED** | FAST / NORMAL / SLOW | NORMAL | How fast the accent sweep builds and falls. |
| K4 | K8 | **MUFFLER** | OFF / SOFT / HARD | OFF | Clips the highs and keeps the bass. HARD gives a square-wave buzz. |

**BASS+MODEL 5/5**

| FM-1 | SMK-37 | Value | Range | Default | What it does |
|---|---|---|---|---|---|
| K1 | K5 | **ACC SW/HI RES** | ON NORMAL / ON+HI RES / OFF+HI RES | ON NORMAL | Accent sweep on/off and Hi-Res (double resonance, can self-oscillate). Acts in DEVILFISH. |
| K2 | K6 | **MODEL** | ORIGINAL / DEVILFISH | ORIGINAL | Same as a short press of GLO (and SEL on 3/5 and 4/5). |
| K3 | K7 | **BASS** | 0–127 | 0 | Brings back low end lost at high RESONANCE. Acts in **both** models (section 3.4). |
| K4 | K8 | — | | | |
| SEL | SCALE | **BASS ON / OFF** | ON / OFF | ON | OFF = the BASS 0 sound, the amount kept (section 3.4). |

> In DEVILFISH, the **DECAY** knob on 303 FILTER 1/5 sets the volume decay of each note. Turn it past half way for
> sustain, and fully up for endless sustain.

### 6.1 DELAY, REVERB and the 303 EQ (v2.0)

The signal path: **303 → 303 EQ → (drum DUCK / GATE) → DELAY → REVERB**. The pad goes only to the reverb (its
PAD SEND), never to the delay. The **drums stay dry**. All three start **off**: delay MIX 0, both reverb sends 0 and
every EQ band at 0 dB. **SEL (v2.2)** on DELAY, REVERB or a 303 EQ page switches that effect on or off and keeps its amounts. While they are off the sound is exactly v1.9.1's, bit for bit. A page's title ends in "OFF"
while it does nothing (DELAY: MIX 0; REVERB: both sends 0; 303 EQ: EQ OFF or every band at 0 dB).

<div class="figrow" markdown="1">
<figure><img src="manual-img/large-delay.png" alt="DELAY page"><figcaption>DELAY: 1/8., FEEDBACK 56, MIX 114, TONE 70.</figcaption></figure>
<figure><img src="manual-img/large-reverb.png" alt="REVERB page"><figcaption>REVERB: SIZE 48, DECAY 56, 303 SEND 50, PAD SEND 12.</figcaption></figure>
</div>

**DELAY** (the 303 only)

| FM-1 | SMK-37 | Value | Range | Default | What it does |
|---|---|---|---|---|---|
| K1 | K5 | **TIME** | 1/16, 1/8T, 1/8, **1/8.**, 1/4, 1/4., 1/2 | 1/8. | The echo time as a note value. It follows the tempo, also the EXT tempo from Cubase. The longest echo is 1.79 s: at very slow tempos (1/2 below 67 BPM, 1/4. below 51 BPM) it stops at 1.79 s. |
| K2 | K6 | **FEEDBACK** | 0–127 | 50 | How many repeats. 0 = one echo; 127 = a long trail (it always dies away). |
| K3 | K7 | **MIX** | 0–127 | 0 | The echo level (up to 0.7 of the 303). **0 = delay off.** |
| K4 | K8 | **TONE** | 0–127 | 70 | Thins the repeats: a high-pass in the echo path, from about 6 Hz (0, full echoes) to about 1.4 kHz (127, thin echoes). Each repeat is also a little darker than the last. |

**REVERB** (a small room / plate: 4 combs and 2 allpasses, Freeverb-style, mono)

| FM-1 | SMK-37 | Value | Range | Default | What it does |
|---|---|---|---|---|---|
| K1 | K5 | **SIZE** | 0–127 | 48 | The room size. Turning it clears the reverb for a moment (the room is rebuilt from silence). |
| K2 | K6 | **DECAY** | 0–127 | 56 | How long it rings, and how dark: from about 0.2 s to several seconds. |
| K3 | K7 | **303 SEND** | 0–127 | 0 | How much of the 303 (after the delay, so the echoes are in the room too) goes in. |
| K4 | K8 | **PAD SEND** | 0–127 | 0 | How much of the pad goes in. Both sends 0 = reverb off. |

When you turn MIX or both sends to 0 the effect does not cut off: the echoes and the room ring out, then the effect
stops by itself once it has been silent for a moment.

**303 EQ** (ten bands on the 303 only, before the delay and reverb)

<div class="figrow" markdown="1">
<figure><img src="manual-img/large-eq1.png" alt="EQ LOW 3/5"><figcaption>EQ LOW 3/5: 31, 62, 125, 250 Hz.</figcaption></figure>
<figure><img src="manual-img/large-eq3.png" alt="EQ HIGH 5/5"><figcaption>EQ HIGH 5/5: 8 and 16 kHz, EQ ON / OFF.</figcaption></figure>
</div>

| Page | K1 (SMK: K5) | K2 (K6) | K3 (K7) | K4 (K8) |
|---|---|---|---|---|
| EQ LOW 3/5 | 31 HZ | 62 HZ | 125 HZ | 250 HZ |
| EQ MID 4/5 | 500 HZ | 1 KHZ | 2 KHZ | 4 KHZ |
| EQ HIGH 5/5 | 8 KHZ | 16 KHZ | **EQ** ON / OFF | **COMP** OFF / ON (section 6.2) |

Each band is −12 to +12 dB in 1 dB steps, default 0 DB. The middle eight are one-octave bells at the standard (ISO)
centres; 31 Hz is a low shelf and 16 kHz a high shelf. **EQ OFF** bypasses all ten and keeps your settings, to compare.
A band at 0 dB costs nothing. Boosting many bands at once can make the 303 louder: the output limiter keeps it from
clipping, so turn VOLUME down a little if it starts to squash.

DELAY, REVERB, the EQ and COMP are saved with SAVE (section 10). The EQ follows the design of the FORM firmware's 10-band EQ
(Hanz Volt, GPL-3.0).

### 6.2 COMP, the 303 compressor (v2.2.1)

**COMP** (FX page 5/5, K4 / SMK K8, OFF / ON, default **OFF**) keeps a loud 303 from clipping your audio interface and evens out the 303's level, **without touching the drums**.

- **Where it sits:** on the 303 only, right after the EQ, before the kick DUCK, the pad, the delay / reverb and the drums. A peak follower (about 1 ms attack) drives a soft-knee 3:1 compressor above −6 dBFS (a one-octave knee); the gain moves down in 3 ms and back up over about 93 ms.
- **The ceiling:** with COMP on, whatever room the drums leave below −1.74 dBFS goes to the 303 side (a soft knee, then a hold). The drums are added afterwards exactly as the drum bus made them, so a loud 303 can never pull them down. The output's true peak measured −1.2 dBTP at the worst knob settings (DEVILFISH drive 127, RESONANCE 0, CUTOFF 127, ACCENT / ENV MOD / VOLUME 127: −1.4 dBTP; the unprotected output reaches +0.3 dBTP there).
- **COMP off** is the old output, bit for bit: the soft limiter on the 303 + drums sum, which starts bending at −2.5 dBFS and holds at 0 dBFS (so a loud 303 at max knobs does reach 0 dBFS and the limiter then lowers the drums with it).
- **RADIO** switches COMP on for the whole show whatever the setting says, adds a slow level ride (up to +6 dB for a 303 that has gone quiet), and puts your setting back on hand-back.
- Saved with SAVE in the FX block (a spare byte: older saves load OFF and sound as before).

---

## 7. SETUP and SYSTEM INFO

Press **LFO** (SMK: NOTE REPEAT). Press again for SYSTEM INFO; a third press opens the HV-101 pages (section 15). (The DISPLAY page of v1.6–v2.1.1 is gone: the screen has one look.)

### 7.1 SETUP

| FM-1 | SMK-37 | Value | Range | Default | What it does |
|---|---|---|---|---|---|
| K1 | K5 | **KEY OCTAVE** | DOWN / MID / UP | MID | The keyboard octave. Same as OCT− / OCT+. |
| K2 | K6 | **LIVE ACCENT** | OFF / ON | OFF | ON = every note you play or step-record is accented. |
| K3 | K7 | **CLOCK** | INT / EXT / AUTO | AUTO | Follow MIDI clock or not (section 11). |
| K4 | K8 | **MIDI CH** | OMNI / 1–16 | OMNI | The MIDI channel for incoming notes. |

### 7.2 SYSTEM INFO (read only)

SYSTEM INFO shows how the device is running. You cannot change anything here.

| Value | What you may see | Meaning |
|---|---|---|
| **CPU CORE 0** | "xx% MAX yy%" | How busy the main processor core is (average and peak). |
| **CPU CORE 1** | "xx% MAX yy%", **IDLE**, or **OFF** | How busy the second core is with the drums (average and, since v2.2, its peak). IDLE = no drums playing. OFF = running on one core. |
| **CORES** | **2 CORES** | Normal: the drums run on the second core. |
| | **1 CORE** | Only one core is in use. |
| | **1 CORE LATE** | The second core was late once, so the drums moved to the main core until you power off. |
| | **1 CORE FAIL** | The second core failed its start-up check. The drums run on the main core. |
| **CLOCK IN** | **INT** | Using the internal tempo. |
| | **EXT 128.0** | Following MIDI clock at that tempo. |
| | **EXT: WAITING** | CLOCK = EXT and no clock is coming in. |

---

## 8. The drum lane

The drum lane is an 8-sound drum machine that plays along with the 303. It uses **Hanz Volt's own TR-808 and TR-909
recordings** (26 sounds, 44.1 kHz). Both devices have the same sounds.

- **8 lanes:** 1 KICK, 2 SNARE, 3 CLAP, 4 C-HAT (closed hat), 5 O-HAT (open hat), 6 RIDE, 7 TOM, 8 PERC.
- **16 steps a bar.** The drums follow the 303's clock, PLAY/stop and MIDI clock. The 303 pattern's length does not
  change the drum bar.
- **Patterns:** 48 factory beats (ACID, HOUSE, TECHNO, TRANCE, 12 each) and 16 **USER** beats, one for each 303
  pattern.
- Each step can be off, a **ghost** (soft), a **hit** or an **accent** (loud).
- A new drum PATTERN starts on the next beat.

Press **EDIT** (SMK: **PARA**) for the drum pages. Press it again (or turn SELECT, or SMK < >) for the next page.

<figure><img src="manual-img/drum-pages.png" alt="The eight drum pages"><figcaption>The eight drum pages, in order: DRUMS, BEAT CHANGES, SWING+FILL, NEW BEAT, DRUM PUNCH, MUTE LANES, DRUM STEPS, DRUM SOUND.</figcaption></figure>

### 8.1 The eight pages at a glance

Knobs: FM-1 **K1 K2 K3 K4** = SMK-37 **K5 K6 K7 K8**. SEL = SMK **SCALE**. REC = SMK **SEQ REC**.

| Page | K1 / K5 | K2 / K6 | K3 / K7 | K4 / K8 | SEL | REC |
|---|---|---|---|---|---|---|
| **DRUMS** | PATTERN | LEVEL | TUNE | DECAY | drums ON/OFF | FILL while held |
| **BEAT CHANGES** | CHANGE | EVERY | MUTATE | POOL | DRIFT ON/OFF | RESTORE |
| **SWING+FILL** | SWING | HAT BUSY | FILL | KICK DRIVE | NEW BEAT | BREAK → BUILD; hold = DROP |
| **NEW BEAT** | STYLE | DENSITY | SURPRISE | LOCK | NEW BEAT | live REC on/off |
| **DRUM PUNCH** | DRIVE | DUCK | GATE | — | — | live REC on/off |
| **MUTE LANES** | LANE | STATE | KEYS | — | PERFORM KEYS on/off | FILL while held |
| **DRUM STEPS** | LANE | STEP | CHANCE | ONPLAY | step: off → hit → accent → ghost | live REC on/off |
| **DRUM SOUND** | LEVEL | TUNE | DECAY | SOUND | next lane (and hear it) | live REC on/off |

### 8.2 Page by page

#### DRUMS (title "DRUMS ON" / "DRUMS OFF")

| Knob | Value | Range | Default | What it does |
|---|---|---|---|---|
| K1 / K5 | **PATTERN** | USER n, ACID 1 … TRANCE 12 | ACID 1 | The beat. USER = this 303 pattern's own beat. |
| K2 / K6 | **LEVEL** | 0–127 | 90 | Drum volume (90 ≈ −6 dB). |
| K3 / K7 | **TUNE** | −12…+12 | 0 | Pitch of all drums. |
| K4 / K8 | **DECAY** | −64…+63 | AS SET | Shortens or lengthens all drums. AS SET = each lane's own decay. |

- **SEL**: drums on / off ("DRUMS ON", "DRUMS OFF").
- **REC (hold)**: a drum fill (snare roll) while you hold it.

#### BEAT CHANGES (title "BEAT CHANGES ON/OFF")

Drift makes the beat change by itself over time. Press **SEL** to switch drift on.

| Knob | Value | Range | Default | What it does |
|---|---|---|---|---|
| K1 / K5 | **CHANGE** | OFF / NEXT / RANDOM / GEN | OFF | What happens at each change: nothing, the next beat of the pool, a random other beat of the pool, or a freshly generated beat. |
| K2 / K6 | **EVERY** | PATTERN, 4, 8, 16, 32, 64 BARS | 8 BARS | When it changes. PATTERN = when the 303 pattern changes. |
| K3 / K7 | **MUTATE** | OFF / SHIFT / MORPH | OFF | At each change, small edits: SHIFT moves a hit by one step; MORPH can also add or remove a hit. The kick, the clap and the backbeat snares never move. |
| K4 / K8 | **POOL** | 1-2 … 1-12, ALL 48 | 1-12 | Which beats NEXT / RANDOM choose from: the first 2…12 beats of the genre, or all 48. |

- **SEL**: drift on / off.
- **REC**: **RESTORE**, back to your programmed beat ("DRUMS: RESTORE").
- With CHANGE and FILL on, a fill plays in the bar before each change, and the new beat starts with a ride accent.

#### SWING+FILL (title "SWING+FILL", plus "BREAK" or "BUILD" while active)

| Knob | Value | Range | Default | What it does |
|---|---|---|---|---|
| K1 / K5 | **SWING** | 50–75 % | 50 % | Delays the in-between 16ths (steps 2, 4, 6 …). 50 % = straight. The kick is never swung. Not in triplet mode. |
| K2 / K6 | **HAT BUSY** | OFF / HALF / AS IS / 8THS / 16THS | AS IS | Thins out or fills in the closed hat. OFF removes it, HALF keeps the 8ths, 8THS / 16THS fill in more. |
| K3 / K7 | **FILL** | OFF / ROLL / TOMS / AUTO | AUTO | Which fill drift plays before a change. AUTO picks the genre's own fill. |
| K4 / K8 | **KICK DRIVE** (v2.2.7) | 0–127 | 0 | A dark drive on the kick only. 0 is the clean kick, exactly as before. Turning up drives the kick's body and click; the sub under about 180 Hz stays clean and the driven part is low-passed at 2.2 kHz, so it gets thicker and louder, not fizzy. 127 is the heaviest setting. Saved with SAVE like the other drum settings. |

- **SEL**: **NEW BEAT**, a new generated USER beat (see NEW BEAT).
- **REC** (while playing):
  1. Press once: **BREAK**, the drums drop out from the next bar ("BREAK FROM THE NEXT BAR").
  2. Press again: **BUILD**, 4 bars with no kick, hats coming in and a snare roll speeding up, then the beat **drops**
     back in with a ride accent ("BUILD, THEN THE DROP").
  3. Hold REC for 0.6 s: **DROP** at the next bar ("DROP AT THE NEXT BAR").

#### NEW BEAT

| Knob | Value | Range | Default | What it does |
|---|---|---|---|---|
| K1 / K5 | **STYLE** | AUTO / ACID / HOUSE / TECHNO / TRANCE | AUTO | The genre for new beats. AUTO = the current pattern's genre. |
| K2 / K6 | **DENSITY** | SPARSE / LOW / MID / HIGH / FULL | MID | How busy new beats are. The genre's core hits always stay. |
| K3 / K7 | **SURPRISE** | 0–127 | 0 | Chance of a surprise at each drift change: a kick turnaround at the bar end, a doubled open hat, a lane muted for a bar, or a moved tom. |
| K4 / K8 | **LOCK** | OFF / ON | OFF | ON freezes the beat: no drift changes, no auto fills, no new beats ("GENERATE LOCKED"). |

- **SEL**: **NEW BEAT**: generates a beat into this 303 pattern's **USER** slot and switches PATTERN to USER
  ("NEW DRUM BEAT (USER)"). It replaces the USER beat that was there.
- **REC**: live drum record on / off (section 8.5).

#### DRUM PUNCH

| Knob | Value | Range | Default | What it does |
|---|---|---|---|---|
| K1 / K5 | **DRIVE** | 0–127 | 0 | Saturation on the drums. |
| K2 / K6 | **DUCK** | 0–127 | 0 | Pushes the 303 down under each kick (side-chain pumping). |
| K3 / K7 | **GATE** | OFF / 1/16 / 1/8 | OFF | Chops the 303 in rhythm while playing. |
| K4 / K8 | **PAD DUCK** (v2.2) | 0–127 | 0 | Pushes GHOST down under the 303: 0 = off, then about −3 / −6 / −9 / −12 dB along the knob (full depth once the 303 is clearly playing; it comes back over about 150 ms). The kick DUCK now ducks GHOST as deep as it ducks the 303. |

- **REC**: live drum record on / off.

#### MUTE LANES (title "MUTE LANES" + the lane)

| Knob | Value | Range | Default | What it does |
|---|---|---|---|---|
| K1 / K5 | **LANE** | 1 KICK … 8 PERC | 1 KICK | The lane to set. |
| K2 / K6 | **STATE** | PLAY / MUTE / SOLO | PLAY | Mute or solo that lane. |
| K3 / K7 | **KEYS** | OFF / ON | OFF | PERFORM KEYS: mute and solo from the keyboard. |

- **SEL**: PERFORM KEYS on / off.
- **REC (hold)**: fill while held.
- With PERFORM KEYS on: keys **1–8 mute** lanes 1–8, keys **9–16 solo** them. Press again to play the lane normally.

#### DRUM STEPS (title "DRUM STEPS" + the lane)

Program a beat step by step.

| Knob | Value | Range | Default | What it does |
|---|---|---|---|---|
| K1 / K5 | **LANE** | 1 KICK … 8 PERC | 1 KICK | The lane you edit. |
| K2 / K6 | **STEP** | 1–16 | 1 | The step cursor. |
| K3 / K7 | **CHANCE** | 100 / 75 / 50 / 25 % | 100 % | How often this step plays (USER beats). |
| K4 / K8 | **ONPLAY** | OFF / ON | OFF | ON = a fresh generated beat every time you press PLAY. OFF = back to your programmed beat. |

- **SEL**: changes the cursor step: off → hit → accent → ghost → off.
- **Keys 1–16** (and on the SMK the **16 pads**) switch the lane's 16 steps on and off.
- **REC**: live drum record on / off.

#### DRUM SOUND (title "DRUM SOUND" + the lane)

| Knob | Value | Range | Default | What it does |
|---|---|---|---|---|
| K1 / K5 | **LEVEL** | 0–127 | KICK 120, SNARE 100, CLAP 100, C-HAT 90, O-HAT 90, RIDE 80, TOM 100, PERC 95 | This lane's volume. |
| K2 / K6 | **TUNE** | −12…+12 | 0 | This lane's pitch. |
| K3 / K7 | **DECAY** | 0–127 | 127 = NATURAL | Shortens the sound. 127 = the full sample. |
| K4 / K8 | **SOUND** | AUTO, or 1–26 | AUTO | The sample for this lane. AUTO plays the genre's sound ("AUTO BD909A"). Turn back to 0 for AUTO. |

- **SEL**: next lane, and you hear it.
- **Keys 1–16** (SMK: pads) edit the lane's steps, as on DRUM STEPS.
- **REC**: live drum record on / off.

### 8.3 Sounds and genres

With SOUND = **AUTO** (the default), each lane plays the right sound for the genre: **909 for ACID, TECHNO and TRANCE,
808 for HOUSE**. The genre comes from STYLE, or with STYLE AUTO from the playing pattern.

| Lane | ACID | HOUSE | TECHNO | TRANCE | Other choices |
|---|---|---|---|---|---|
| KICK | BD909A | BD808-3 | BD909B | BD909-5 | BD808-1, BD808-2, BD808-4 |
| SNARE | SD909A | SD808-1 | SD909A | SD909B | SD808-15 |
| CLAP | CP909 | CP808 | CP909 | CP909 | |
| C-HAT | CH909A | CH808 | CH909A | CH909A | HH909B |
| O-HAT | OH909C | OH808 | OH909C | OH909C | |
| RIDE | RIDE909 | RIDE909 | RIDE909 | RIDE909 | |
| TOM | TOM909 | HT808 | TOM909 | TOM909 | LT808 |
| PERC | RIM909 | CL808 (claves) | RIM909 | RIM909 | CB808 (cowbell), LC808 (conga) |

**SOUND numbers 1–26:**

| # | Sound | # | Sound | # | Sound | # | Sound |
|---|---|---|---|---|---|---|---|
| 1 | BD909A | 8 | SD909A | 15 | HH909B | 22 | LT808 |
| 2 | BD909B | 9 | SD909B | 16 | CH808 | 23 | RIM909 |
| 3 | BD909-5 | 10 | SD808-1 | 17 | OH909C | 24 | CL808 |
| 4 | BD808-1 | 11 | SD808-15 | 18 | OH808 | 25 | CB808 |
| 5 | BD808-2 | 12 | CP909 | 19 | RIDE909 | 26 | LC808 |
| 6 | BD808-3 | 13 | CP808 | 20 | TOM909 | | |
| 7 | BD808-4 | 14 | CH909A | 21 | HT808 | | |

### 8.4 The four genres

| Genre | What the drums do | Its AUTO fill | Typical tempo |
|---|---|---|---|
| **ACID** | Four-on-the-floor 909 kick, busy 909 hats with the open hat on the off-beats, a rimshot filling the gaps. Chicago acid house to acid techno. | A clap roll at the end of the bar | 120–145 BPM |
| **HOUSE** | 808 kick on every beat, clap on 2 and 4, open hat between the kicks, sparse ghost snares and percussion. | A 16th-note snare roll | 115–130 BPM |
| **TECHNO** | Driving 909 kick, layered closed hats with varied velocity, rides on 8ths or 16ths, quiet rim and percussion on the off-beats. | A tom on the last off-beats and a double hit | 120–150 BPM |
| **TRANCE** | Straight 909 kick on every beat, clap/snare on 2 and 4, open hat on every off-beat. Simple and straight (no ghost snares). | A snare roll building in velocity | 132–140 BPM |

The device does not change the tempo when you pick a beat. Set TEMPO yourself.

> **Swing tips from the genre research:** Chicago house and techno grooves often use about 55–60 % swing. Trance is
> straight (50 %).

**The 48 factory beats** (the screen shows them as ACID 1 … TRANCE 12):

| # | ACID | HOUSE | TECHNO | TRANCE |
|---|---|---|---|---|
| 1 | Armando 151 | PO House | PO Techno | Zyn Trance |
| 2 | Acid Techno Grid | PO House 2 | Belleville | MR Trance |
| 3 | Acid Techno Pyramid | Brit House | Belleville Double | Classic Drive |
| 4 | Squat | French House | Thumping | Trance Ride |
| 5 | PO Techno | Dirty House | Thumping Var | Frantic 16 |
| 6 | PO House | Deep House | Driven Ride | Prog Trance |
| 7 | PO House 2 | Deeper House | Rumble Ride | Drive Ride |
| 8 | Chicago 707 | Slow Deep House | Progressive | Uplift |
| 9 | Chicago Turn | MR House | MR Perc Techno | Roll 16ths (fill) |
| 10 | Armando Clap Bar | NY Jackin | Detroit Accent | Roll Accent 4 (fill) |
| 11 | Jack Ghosts | Jersey 909 | Mute Bar | Roll Speed-Up (fill) |
| 12 | Acperience Roll (fill) | Chicago 21C | Techno 16 Roll (fill) | Build No Kick (fill) |

### 8.5 Keys and pads on the drum pages

The keys are counted **from the lowest key** on both keyboards. The FM-1's 27 keys cover all of them.

| Keys | What they do |
|---|---|
| **1–16** | On DRUM STEPS and DRUM SOUND: the selected lane's 16 steps (toggle on/off; accent with LIVE ACCENT, or SMK velocity ≥ 100). On MUTE LANES with PERFORM KEYS on: 1–8 mute lanes 1–8, 9–16 solo them. |
| **17–24** | Lanes 1–8: select and hear. With live REC on and playing: record the hit to the nearest step. |
| **25** | FILL while held |
| **26** | RESTORE (back to the programmed beat) |
| **27** | NEW BEAT (a generated USER beat; LOCK refuses) |

The keys work as drum keys on **DRUM STEPS**, **DRUM SOUND**, on **MUTE LANES** with PERFORM KEYS on, and on any drum page
while **live REC** is on. Everywhere else they play the 303 as normal.

**SMK-37 Elite pads on the drum pages**

| Page | Pads |
|---|---|
| DRUM STEPS, DRUM SOUND | The 16 pads are the lane's 16 steps (hard hit = accent). |
| Other drum pages | Pads 1–8 play lanes 1–8 (and record them with live REC on). |

Pad colours show the lane's colour: **dim = ghost, lit = hit, bright = accent, white = the drum play position**.

**Live drum recording**

1. Go to NEW BEAT, DRUM PUNCH, DRUM STEPS or DRUM SOUND and press **REC**. The screen says "DRUM REC: LANE KEYS 17-24".
2. Press **PLAY**.
3. Play keys **17–24** (SMK: also pads 1–8). Each hit lands on the nearest step.
4. Press **REC** again to stop ("DRUM REC OFF").

### 8.6 USER beats, editing and saving

- Every 303 pattern has its own **USER** beat. PATTERN = USER n plays the beat of 303 pattern n.
- **Editing a factory beat** (on DRUM STEPS, DRUM SOUND or with live REC) first **copies it into USER** for the current
  303 pattern. The factory beat itself never changes.
- **CHANCE** per step works on USER beats.
- **SAVE** (twice) stores the 16 USER beats, their chances and all drum settings.
  **ONPLAY** and **PERFORM KEYS** are not saved; they are off after power-on.

### 8.7 The generative features in one place

| Feature | Where | What it does |
|---|---|---|
| NEW BEAT | SEL on SWING+FILL or NEW BEAT, key 27 | Generates a new USER beat in the chosen STYLE and DENSITY. |
| DRIFT | BEAT CHANGES (SEL) | Changes the beat every N bars or with each 303 pattern change. |
| MUTATE | BEAT CHANGES K3 / K7 | Small edits at each drift change. |
| SURPRISE | NEW BEAT K3 / K7 | A chance of a surprise variation at each drift change. |
| FILL | SWING+FILL K3 / K7 | A fill in the bar before each drift change (CHANGE must not be OFF). |
| ONPLAY | DRUM STEPS K4 / K8 | A fresh beat every time you press PLAY. |
| BREAK / BUILD / DROP | REC on SWING+FILL | Live arrangement moves. |
| CHANCE | DRUM STEPS K3 / K7 | Steps that play only sometimes. |
| LOCK | NEW BEAT K4 / K8 | Stops all of the above from changing the beat. |

**Drum defaults** (after a fresh start): drums ON, PATTERN ACID 1, LEVEL 90, TUNE 0, DECAY AS SET, DRIFT OFF, CHANGE OFF,
EVERY 8 BARS, MUTATE OFF, POOL 1-12, SWING 50 %, HAT BUSY AS IS, FILL AUTO, STYLE AUTO, DENSITY MID, SURPRISE 0,
LOCK OFF, DRIVE 0, DUCK 0, GATE OFF, all lanes PLAY, SOUND AUTO, lane DECAY NATURAL.

---


## 9. GHOST — the generative pad (v2.1)

GHOST is a pad that **listens to your 303 and decides for itself** what to play under it. It replaces the SCENES pad of
v1.9 / v2.0. Every chord slot it looks at the notes the 303 is about to play, scores every chord of your scale against
them, against its own MOOD and against a seeded random wish, and moves to the winner with the least movement of the
voices. A looping random pattern (FATE) adds a plucked LINE and rhythmic stabs (PULSE), and up to eight voices breathe in
and out on loops of different lengths, so the pad keeps changing without you touching it.

**It starts OFF.** With GHOST OFF the 303, the drums, the delay, the reverb, the EQ and the sequencer give exactly the same
sound as v2.0, bit for bit (checked on the host model). After an accented note the 303 falls silent after STOP.

The GHOST pages are on the **ARP** button (since v2.2; before they sat after DRUM SOUND on EDIT). Press **ARP**, and press it again or turn **SELECT** for the next page. The two builds differ here:

| | M-VAVE FM-1 | M-VAVE SMK-37 Elite |
|---|---|---|
| Pages | 4: PLAY, TIME, FATE, VOICE | 6: PLAY, TIME, FATE, VOICE, **SPACE**, **SCENE** |
| Knobs | K1–K4 | K5–K8 (the four page knobs; K1–K4 stay MASTER, SELECT, ALGORITHM, PRESETS) |
| Page button | SEL | SCALE |
| Extras | — | ENSEMBLE (chorus), GRAIN (granular FREEZE), MIDI OUT, scenes A / B with MORPH |

The SMK-37 Elite has the same four page knobs as on every other page, so its extra controls are two more pages, not
more knobs on the same page.

<div class="figrow" markdown="1">
<figure><img src="manual-img/ghost1-off.png" alt="PAD PLAY 1/4 off"><figcaption>PAD PLAY 1/4 in the LARGE skin, GHOST OFF (the default). SEL turns it on.</figcaption></figure>
<figure><img src="manual-img/ghost1-on.png" alt="PAD PLAY 1/4 on, playing"><figcaption>GHOST ON and playing: the title shows the chord GHOST is playing (here G sus 7).</figcaption></figure>
</div>

<div class="figrow" markdown="1">
<figure><img src="manual-img/ghost2.png" alt="PAD RHYTHM 2/4"><figcaption>PAD RHYTHM 2/4: EVERY, VOICES, SPREAD, LOOPS. SEL = FREEZE.</figcaption></figure>
<figure><img src="manual-img/ghost2-frozen.png" alt="GHOST 2/4 FROZEN"><figcaption>FREEZE on: the title says FROZEN and the chord stays.</figcaption></figure>
</div>

<div class="figrow" markdown="1">
<figure><img src="manual-img/ghost3.png" alt="PAD MELODY 3/4"><figcaption>PAD MELODY 3/4: LINE, LOCK, LENGTH, PULSE. SEL = a new seed.</figcaption></figure>
<figure><img src="manual-img/ghost4.png" alt="PAD TONE 4/4"><figcaption>PAD TONE 4/4: TONE, SHAPE, MOTION, TIDE. SEL = mutate.</figcaption></figure>
</div>

When the title is too long for the screen, it is shortened in a fixed order (PLAY, then the page counter, then the page name to a short form such as PAD RHYTHM → RHYTHM, FROZEN → FRZ); a word is never cut in the middle. On the SMK-37 Elite the page numbers read 1/6 to 6/6.

### 9.1 PAD PLAY 1/4 — what it plays

Press **SEL** (SMK: SCALE) to switch GHOST **ON** or **OFF** (the screen says GHOST ON / GHOST OFF). While GHOST is on, the
title shows the chord it is playing: for example **GHOST 1/4 A-7** (A minor seventh), **C** (C major), **DSUS** or **FMA9**.

| Knob | FM-1 | SMK-37 | Values | Default | What it does |
|---|---|---|---|---|---|
| LEVEL | K1 | K5 | 0–127 | 80 | How loud GHOST is. |
| MOOD | K2 | K6 | **HOME** / WANDER / DARK / FLOAT | HOME | Which chord moves it likes. HOME comes back to the home chord (cadences); WANDER goes anywhere but where it is; DARK leans to the flat sixth, flat seventh and fourth; FLOAT moves a third away. |
| FOLLOW | K3 | K7 | 0–100 % | 70 % | How much it listens to the 303. 100 %: the chord the 303's notes fit best (accents and downbeats count more). 0 %: MOOD and the seed decide alone. |
| COLOR | K4 | K8 | TRIAD / **7TH** / 9TH / SUS / QUARTAL / CLOUD | 7TH | The kind of chord: stacked scale steps (3 to 7 different notes). CLOUD is a wide, open stack. |

The chords are built from **your scale**: key and scale come from **NEW MELODY** (SCALE and ROOT, plus TRANSPOSE), so GHOST
is always in the same key as the 303.

### 9.2 PAD RHYTHM 2/4 — when and how wide

| Knob | FM-1 | SMK-37 | Values | Default | What it does |
|---|---|---|---|---|---|
| EVERY | K1 | K5 | 1/8T … **1 BAR** … 4 BARS | 1 BAR | How often GHOST may move to a new chord (the same 12 values as before, triplets and dotted included). A "bar" is one play-through of your 303 pattern. It only moves when the new chord wins clearly. |
| VOICES | K2 | K6 | 3–8 | 6 | How many voices play the chord. The lowest is always the chord's root, in the bass. |
| SPREAD | K3 | K7 | 0–127 | 40 | Close (0) to wide (127) voicing. The top voice never goes above E6; with many voices and a wide spread GHOST closes the voicing up to stay under it. |
| LOOPS | K4 | K8 | TIGHT / EVEN / ODD / **PRIME** | PRIME | Each voice swells and fades on its own loop. The loop lengths (in steps) are close together (TIGHT), even, odd, or prime numbers (PRIME), so the voices rarely line up again, like Brian Eno's tape loops. |

**SEL = FREEZE.** The chord, the voices and the line stop changing (the title shows FROZEN: PAD RHYTHM 2/4 FROZEN). Press SEL again to let it
move (GHOST MOVES). Frozen, GHOST also keeps sounding after STOP, as a drone, until you press SEL again or turn it off.

### 9.3 PAD MELODY 3/4 — the line and the pulse

FATE is a 16-step looping random pattern (a "shift register", after Tom Whitwell's Turing Machine). Each step a bit comes
round again, and LOCK decides how often it flips.

| Knob | FM-1 | SMK-37 | Values | Default | What it does |
|---|---|---|---|---|---|
| LINE | K1 | K5 | **OFF** / SPARSE / BUSY | OFF | A plucked voice that plays chord notes an octave up when FATE says so: about one step in four (SPARSE) or one in two (BUSY). |
| LOCK | K2 | K6 | 0–100 % | 70 % | 100 %: the line and the pulse repeat exactly. Lower: they slip, a little at a time. 0 %: they change all the time. |
| LENGTH | K3 | K7 | 2–16 steps | 8 | How long FATE's loop is. |
| PULSE | K4 | K8 | **OFF** / 1–16 | OFF | OFF: the chord is held. 1–16: the chord is played as that many stabs, spread evenly over 16 steps (a Euclidean rhythm, after Godfried Toussaint), with an extra half-step stab now and then. |

**SEL = NEW SEED.** Each of the 16 patterns has its own seed; SEL gives the pattern you are editing a new one (NEW GHOST
SEED). The seed sets FATE's pattern and GHOST's random wishes, so a pattern always plays its own way. The seeds are saved.

### 9.4 PAD TONE 4/4 — the sound

| Knob | FM-1 | SMK-37 | Values | Default | What it does |
|---|---|---|---|---|---|
| TONE | K1 | K5 | 0–127 | 40 | Dark to bright (a soft low-pass filter). Accented 303 notes brighten it for a moment; how much follows FOLLOW. |
| SHAPE | K2 | K6 | **SAW** / WIDE / PULSE / SOFT | SAW | The oscillators: two per voice. WIDE detunes them more. |
| MOTION | K3 | K7 | 0–127 | 30 | A sweep of the tone. Higher MOTION sweeps deeper and faster: from about 12 s per cycle to about 2 s. 0 = no sweep. |
| TIDE | K4 | K8 | 0–127 | 25 | A very slow ebb and flow (about 3 minutes a cycle) that darkens the tone by up to half at its low point. 0 = off. |

**SEL = MUTATE.** One bit of the pattern's seed changes (GHOST MUTATED): the same character, a little different.

### 9.5 SMK-37 Elite: PAD SPACE 5/6 and PAD SCENES 6/6

<div class="figrow" markdown="1">
<figure><img src="manual-img/ghost-smk-5.png" alt="PAD SPACE 5/6"><figcaption>SMK-37 Elite, PAD SPACE 5/6: ENSEMBLE, GRAIN, MIDI OUT. SEL = FREEZE.</figcaption></figure>
<figure><img src="manual-img/ghost-smk-6.png" alt="PAD SCENES 6/6"><figcaption>SMK-37 Elite, PAD SCENES 6/6: EDIT (A / B) and MORPH. SEL copies the scene.</figcaption></figure>
</div>

**PAD SPACE 5/6**

| Knob | SMK-37 | Values | Default | What it does |
|---|---|---|---|---|
| ENSEMBLE | K5 | 0–127 | 0 | A slow two-voice chorus on GHOST. 0 = off. |
| GRAIN | K6 | 0–127 | 0 | How FREEZE sounds. 0: the frozen chord keeps playing. Higher: FREEZE plays overlapping grains of the last 0.37 s of GHOST instead. |
| MIDI OUT | K7 | **OFF** / 1–16 | OFF | Sends GHOST's chord (and LINE notes) as MIDI notes on this channel over USB, so a DAW or another synth can play along. Notes are only sent while GHOST sounds; every note gets its note-off when GHOST stops, is turned off or the channel changes. |

**SEL = FREEZE** (the same as on PAD RHYTHM 2/6).

**PAD SCENES 6/6 — two scenes and a MORPH**

GHOST has two complete sets of the PLAY, TIME, FATE and VOICE settings, **scene A** and **scene B**.

| Knob | SMK-37 | Values | Default | What it does |
|---|---|---|---|---|
| EDIT | K5 | **A** / B | A | Which scene the knobs on pages 1–4 change. |
| MORPH | K6 | 0–100 % | 0 % | 0 %: scene A plays. 100 %: scene B plays. In between, the knob values glide from A to B; the list settings (MOOD, COLOR, LOOPS, LINE, SHAPE) switch at 50 %. |

**SEL** copies the scene you are editing onto the other one (SCENE A COPIED TO B, or B TO A while editing B; the title
says SEL=A>B or SEL=B>A). A good start: copy A to B, edit B, then sweep MORPH.

### 9.6 When you press STOP

GHOST fades out within about a second and a half after STOP, unless it is **frozen** (then it keeps playing as a drone). While stopped,
play a key: GHOST picks a chord for that note and lets it **bloom** for about a second.

### 9.7 PAD LINK — let GHOST change with the pattern

**PAD LINK** is on **EVOLVE 3/4** (K4, SMK: K8), OFF by default. When it is ON, a new acid pattern gives that pattern a
new GHOST seed, and about one evolve in four mutates it, so GHOST changes along with the melody.

### 9.8 Mixing, CPU, saving and defaults

- GHOST goes into the mix after the 303. The drum kick ducks it as deeply as it ducks the 303 (v2.2), and **PAD DUCK** (DRUM PUNCH K4) ducks it under the 303 itself.
- **Louder at the top (v2.2):** LEVEL 0–80 is as before; from 80 to 127 it is lifted smoothly up to +9 dB, and the pad bus is soft-limited above 80. LEVEL 127 puts GHOST about 1 dB louder than the 303 at its factory setting (measured on the host model).
- **REVERB → PAD SEND** now sends GHOST to the reverb (section 6.1). The delay stays on the 303 only.
- GHOST is drawn on the second core after the drums and added on the first core, as the pad was; it is not part of the
  303's timing budget. Its CPU load has been estimated from the code, **not measured on a device**.
- **SAVE** (pressed twice) keeps every GHOST setting, the 16 seeds and, on the SMK-37 Elite, scene B, SPACE and SCENE
  (save format 8).
- **Defaults:** OFF; LEVEL 80, MOOD HOME, FOLLOW 70 %, COLOR 7TH, EVERY 1 BAR, VOICES 6, SPREAD 40, LOOPS PRIME, LINE OFF,
  LOCK 70 %, LENGTH 8, PULSE OFF, TONE 40, SHAPE SAW, MOTION 30, TIDE 25; SMK-37 Elite: ENSEMBLE 0, GRAIN 0, MIDI OUT OFF,
  EDIT A, MORPH 0 %, scene B = scene A.
- Old saves: see sections 10.8 and 10.9.

### 9.9 Credits

GHOST is new code, written for HV-303 (GPL-3.0-only). Ideas, not code, come from:

- **Tom Whitwell, Music Thing Modular Turing Machine** (*Random Sequencer documentation v2.1*, 2012): the looping shift
  register behind FATE and LOCK; also Mutable Instruments Marbles.
- **Godfried Toussaint**, "The Euclidean Algorithm Generates Traditional Musical Rhythms" (Bridges 2005): PULSE.
- **Dmitri Tymoczko**, "The Geometry of Musical Chords" (*Science* 313, 2006): voicing by the least movement.
- **Charles Ames**, "The Markov Process as a Compositional Model" (*Leonardo* 22, 1989): the MOOD tables.
- **Brian Eno**, *Music for Airports* (tape loops of unequal length): LOOPS.
- **AMB-1** (Charles Vestal), **SAMSARA** and **POND** (FM-1 firmware, MPL-2.0): breathing voices, tide, freeze and a
  screen that shows the generative state. Only their manuals were read; no code was read or copied.
- **MAKU**, **HYP-1 / LOF-1**, **Jangada**, **Polly** (FM-1 firmware, GPL-3.0): ideas from their manuals (moves, chord
  following, Euclid and chance). Nothing was copied.
- The reverb that GHOST is sent to: J. Dattorro, "Effect Design, Part 1" (JAES 1997), as in v2.0.

---


## 10. Patterns, presets and saving

- **PRESETS** (SMK: K4) chooses the **pattern** (1–16). There are no separate sound presets: one sound setting is
  shared by all patterns.
- Nothing is stored until you **SAVE**.

### 10.1 Save

1. Press **SAVE** (SMK: **BT**). The screen says "SAVE: PRESS SAVE AGAIN".
2. Press **SAVE** again **within 3 seconds**. The screen says "SAVED".

The sound pauses for a moment while saving.

**What SAVE stores:**

- all 16 patterns (notes, ties, rests, accents, slides, lengths, triplet)
- all sound knobs (303 PANEL, DEVILFISH, BASS, MODEL) and the BASS ON / OFF switch
- tempo, transpose and the NEW MELODY settings
- SETUP: KEY OCTAVE, LIVE ACCENT, CLOCK, MIDI CH
- the drum lane: all drum settings, the 16 USER beats and their chances (not ONPLAY or PERFORM KEYS)
- GHOST (v2.1): on/off, every knob on its pages, the **16 seeds** (one per pattern) and, on the SMK-37 Elite, scene B, SPACE and SCENE
- EVOLVE (v1.8): on/off, NOTES and AUTO (not the one-step undo, which is only in memory); PAD LINK (v1.9)
- DELAY, REVERB and the 303 EQ (v2.0): every value and EQ ON / OFF
- PAD DUCK (v2.2), with the drum settings
- HV-101 (v2.2.9): all 34 settings and the 16 line seeds, in their own flash sector, written by the same two SAVE presses. The 101 always starts OFF; RADIO's 101 part is never stored (your own settings come back when RADIO stops)
- RADIO MIX (v2.2.8): DRUMS, 303, PAD and (v2.2.12) 101 LEVEL (save format 9; a v2.2.7 save, format 8, loads with 64 / 64 / 64 / 64; the fourth byte was KICK DRIVE up to v2.2.11 and is read as 101 LEVEL 64 unless it was stored by v2.2.12 or later)

**RADIO MIX stores itself (v2.2.8):** if you changed the RADIO MIX levels, the device writes them once, about 2 bars after you stop RADIO ("RADIO MIX STORED"; the sound pauses for a moment). Only those four values change in the stored save; your patterns and settings stay as you last saved them, so the undo trick below still works for them. Nothing is written while RADIO plays. With no save on the device yet it says "SAVE TO KEEP THE MIX": press SAVE twice to keep it.


**Undo trick:** if you have not saved yet, switching the device off and on brings back your last save.

### 10.2 Coming from v1.3

A save from v1.3 loads with all its patterns and knobs. BASS is set to 0 (the v1.3 sound), the drums start at their
defaults and CLOCK at AUTO, BASS switched OFF. The screen shows "v1.3 SAVE: MIGRATED" once. Press SAVE twice to store
it in the new format.

### 10.3 Coming from v1.4

A save from v1.4 loads with everything as saved, but with **BASS switched OFF**: your BASS amount is kept, and you hear
the BASS 0 sound until you press SEL (SMK: SCALE) on BASS+MODEL 5/5. The screen shows "v1.4 SAVE: BASS OFF" once. Press
SAVE twice to store it in the new format.

### 10.4 Coming from v1.5

A save from v1.5 loads with everything as saved. The screen is LARGE (the CLASSIC skin is gone since v2.2). Saves from v1.4 and v1.3 load the same way. The pad is **OFF**.

### 10.5 Coming from v1.6

A save from v1.6 loads with everything as saved, including the screen skin. The **pad starts OFF**. Turn it on on
PAD HARMONY 1/3 if you want it, then press SAVE twice to store it in the new format.

### 10.6 Coming from v1.7

A save from v1.7 loads with everything as saved, including the pad (its settings are mapped to the v1.9 names, section 10.7). **EVOLVE starts OFF** and AUTO is OFF, so SEL on
NEW MELODY still does a full random generate, as in v1.7. Turn EVOLVE on on EVOLVE 3/4 (SEQ) when you want it, then press SAVE
twice to store it in the new format. Saves from earlier versions also start with EVOLVE off.

### 10.7 Coming from v1.8 (save format 6)

A save from v1.8 (or v1.7) loads with everything as saved, and the pad's settings are **mapped one for one**. Your sound,
level, tone, LFO, lock and FEEL (v1.8's MODE) are kept exactly. Two settings changed meaning:

| v1.8 | v1.9 |
|---|---|
| CHORD AUTO, MIN, MAJ | CHORD **TRIAD** |
| CHORD 5TH, SUS2, SUS4 | CHORD **SUS** |
| CHORD MIN7, 7TH | CHORD **7TH** |
| FOLLOW NOTE, 1/8 | STYLE **RIFF**, EVERY **1/8** |
| FOLLOW 1/4 | STYLE RIFF, EVERY **1/4** |
| FOLLOW BAR | STYLE RIFF, EVERY **1 BAR** |
| FOLLOW HOLD | STYLE **HOLD**, EVERY 1 BAR |
| FOLLOW PROG | STYLE **LOOP**, EVERY 1 BAR |

The new settings start at HITS SCENE, CHANCE 80, DRIFT 0, and the 16 scene seeds at their defaults. **PAD LINK starts OFF.**
A pad that was OFF stays OFF. Press SAVE twice to store it in the new format. The 303, the drums and EVOLVE are unchanged.
Saves from v1.7 map the same way; saves from v1.6 and earlier start with the pad at its defaults (OFF). (In v2.1 the pad is GHOST: these settings carry on to it as in section 10.9.)

### 10.8 Coming from v1.9 / v1.9.1 (save format 7)

A save from v1.9 or v1.9.1 loads with everything else as saved. DELAY, REVERB and the 303 EQ start at their defaults
(all off). The SCENES pad becomes GHOST as described in 10.9.

### 10.9 Coming from v2.0 (save format 8)

A save from v2.0 loads with the 303, the patterns, the drums, EVOLVE, PAD LINK, DELAY, REVERB and the 303 EQ **exactly as
saved**. The SCENES pad no longer exists; its settings are carried over to GHOST:

| v1.9 / v2.0 SCENES | v2.1 GHOST |
|---|---|
| pad ON / OFF | ON / OFF (**a pad that was OFF stays OFF**, so the save sounds exactly as in v2.0) |
| LEVEL, TONE, EVERY | LEVEL, TONE, EVERY (the same values) |
| LFO DEPTH | MOTION |
| CHORD TRIAD / 7TH / SUS / QUARTAL | COLOR TRIAD / 7TH / SUS / QUARTAL |
| STYLE RIFF / WALK / LOOP / HOLD | MOOD HOME / WANDER / FLOAT / HOME |
| the generated pad sound's wave (1st to 4th kind) | SHAPE SAW / PULSE / WIDE / SAW |
| FEEL STAB or COMP | PULSE = HITS (or 5 when HITS was SCENE) |
| FEEL STRUM / ARP | LINE SPARSE / BUSY |
| LOCK ALL | LOCK 100 % |
| DRIFT | FOLLOW 70 % − DRIFT / 2 |
| the 16 scene seeds | the 16 GHOST seeds (unchanged) |

Everything else starts at the GHOST defaults; on the SMK-37 Elite scene B starts as a copy of scene A. A pad that was ON
**sounds different** (GHOST is a new instrument). Press SAVE twice to store the save in the new format (save format 8).
Saves from v1.8 and v1.7 bring over ON / OFF, LEVEL, TONE, LFO DEPTH (as MOTION) and CHORD (as COLOR); older saves start
with GHOST OFF.

### 10.10 Coming from v2.1 / v2.1.1 (save format 8, unchanged)

A v2.1 or v2.1.1 save loads as saved (v2.2.1: COMP starts OFF): patterns, knobs, FX, GHOST, drums. What is new: PAD DUCK starts at 0 (off), the skin is LARGE
(a CLASSIC save loads LARGE), and the pages sit under different buttons (section 1.3). The 303 sounds the same except for the
auto-gain (section 3.9): at the factory settings it is identical, and high OVERDRIVE or RESONANCE 0 with an open CUTOFF is now
quieter than before. Nothing is written until you SAVE twice.

### 10.11 Coming from v2.2.8 and later (save format 9, unchanged)

A v2.2.8 save loads exactly as saved. The HV-101 starts on its defaults until you SAVE its settings. The fourth RADIO MIX value is 101 LEVEL: a save from before v2.2.12 loads it at 64. Keys always start on the 303.

---


## 11. MIDI and Cubase clock

### 11.1 MIDI in

| | FM-1 | SMK-37 Elite |
|---|---|---|
| Notes and clock in | USB and TRS MIDI jack | USB |

- **Notes:** when stopped, MIDI notes play the 303 live (legato = slide). When playing, they transpose the pattern.
  MIDI note 48 = middle C.
- **Accent:** velocity 100 or more (or LIVE ACCENT on).
- **FM-1, KEYS 101 (v2.2.13):** with the keys switched to the HV-101 (section 15.3), incoming notes from USB and the TRS jack play the HV-101 instead of the 303. The 101 has no accent, so velocity does nothing there.
- **Channel:** set **MIDI CH** in SETUP (OMNI = all channels).

### 11.2 CLOCK modes (SETUP, K3 / K7)

| Mode | What it does |
|---|---|
| **AUTO** (default) | Follows MIDI clock when one is running. If the clock stops for 0.5 s while playing, the device carries on at the last tempo on its own clock. Without clock, PLAY works as normal. |
| **EXT** | Waits for MIDI clock. PLAY waits for the host. SYSTEM INFO shows "EXT: WAITING" when no clock comes. |
| **INT** | Ignores MIDI clock and uses TEMPO. MIDI Start / Continue / Stop still start and stop the sequencer. |

While following a clock:

- The panel's TEMPO knob is replaced by a red **EXT**, and page titles end in **EXT**.
- **Start** = play from step 1. **Continue** = play from the song position. **Stop** = stop.
- Both the 303 and the drums follow.

<figure class="small"><img src="manual-img/large-ext.png" alt="EXT on the panel"><figcaption>Following MIDI clock: a red EXT replaces the TEMPO knob.</figcaption></figure>

### 11.3 Cubase set-up

1. Connect the FM-1 or SMK-37 Elite by **USB** (the FM-1 can also take clock on its TRS MIDI input).
2. In Cubase open **Transport > Project Synchronization Setup…** and go to the **Destinations** page.
3. Under **MIDI Clock Destinations**, tick the keyboard's MIDI port.
4. Tick **MIDI Clock Follows Project Position**.
5. Leave **Always Send Start Message** **OFF**.
   - OFF: pressing Play in the middle of the project starts the pattern and drums on the right 16th.
   - ON: every Play starts from step 1.
6. **Send MIDI Clock in Stop Mode** can be on or off. A clock while stopped only sets the tempo (the screen shows EXT).
7. On the device: SETUP → **CLOCK = AUTO** (default) or **EXT**.
8. Press Play in Cubase. The panel shows **EXT**. Stop in Cubase stops the device.

---

## 12. Screen mirror

You can show the HV-303 screen live on an iPhone, iPad or computer over the USB cable. It works the same on both
devices.

- **iPhone / iPad:** connect with a USB-C cable (Lightning: Apple's Lightning to USB 3 Camera Adapter) and open the
  **FM1Mirror** app. It finds the device by its USB name **"Felucca"**. Tap **Mirror**. If the keyboard does not power up
  from the phone, use the camera adapter's power input or a powered USB-C hub.
- **Computer:** fm1-base's `tools/fm1_mirror.py` or its web mirror page (Chrome or Edge).

The mirror shows the screen only. It cannot control the device. The music always has priority over the mirror.

---

## 13. Troubleshooting and FAQ

**I hear nothing.**
Turn up MASTER (SMK: K1) and VOLUME (303 TONE 2/5). For drums: check DRUMS is ON, LEVEL is up, and no lane is muted
or soloed on MUTE LANES.

**I press PLAY and nothing starts.**
CLOCK is probably on **EXT** and no MIDI clock is coming in (SYSTEM INFO shows "EXT: WAITING"). Start your DAW or set CLOCK
to AUTO or INT.

**The keys transpose instead of playing notes.**
The sequencer is running. Stop it to play the 303 live.

**The keys play drums instead of the 303.**
You are on DRUM STEPS or DRUM SOUND, PERFORM KEYS is on, or live drum REC is on. Leave the drum pages, or switch these off.

**REC does something strange on the drum pages.**
On the drum pages REC has drum jobs (fill, restore, break, live drum record). For 303 step record, go to a non-drum
page (for example HOME) first.

**My new pattern doesn't start right away.**
While playing, pattern changes wait for the end of the current pattern. That is normal, as on a real 303.

**The DEVILFISH pages say "OFF".**
You are in ORIGINAL mode. Press GLO (SMK: GLOBE).

**ACC SW/HI RES does nothing.**
It only acts in DEVILFISH mode.

**My changes were gone after power off.**
Press SAVE **twice within 3 seconds**. The screen must say "SAVED".

**I pressed SEL on NEW MELODY and lost my pattern.**
SEL on NEW MELODY 1/4 or MELODY FEEL 2/4 overwrites the current pattern with a new random one. If you saved it before, switch off and on to
get the saved version back, or press **REC** (SMK: SEQ REC) on that page straight away to take the change back (v2.2). On **EVOLVE 3/4**, with EVOLVE on, SEL only moves a few notes; REC takes the last change back there too.

**NEW BEAT says "GENERATE LOCKED".**
LOCK is ON on the NEW BEAT page. Turn it off.

**The drums never change, even with DRIFT on.**
Set CHANGE to NEXT, RANDOM or GEN, and check that LOCK is OFF.

**Cubase restarts the pattern from step 1 every time.**
Turn **Always Send Start Message** off in Project Synchronization Setup.

**The panel shows a red EXT instead of the TEMPO knob, and TEMPO has no effect.**
The device is following MIDI clock. Change the tempo in your DAW, or set CLOCK to INT.

**The BASS knob does nothing.**
BASS is switched OFF: the cell reads "OFF" and the amount. Press SEL (SMK: SCALE) on BASS+MODEL 5/5 (HOME, page 5). A save from v1.4
loads with BASS OFF.

**The sound distorts with high RESONANCE and BASS.**
BASS adds a lot of low end. Lower VOLUME or MASTER, or use less BASS.

**The 303 and drums together sound squashed.**
Lower the drum LEVEL a little (for example to 80), or lower the 303 VOLUME.

**SYSTEM INFO shows "1 CORE LATE".**
The drums moved to the main core. Everything keeps playing. Switch off and on to use both cores again.

**SMK-37: a fader does nothing.**
Faders act only when moved. Check FADER BANK: bank 1 is CUTOFF, RESONANCE, ENV MOD, DECAY. Bank 2 is ACCENT, TUNING,
TEMPO, VOLUME.

**SMK-37: the screen says K1 PITCH but K1 changes the volume.**
On the SMK the value knobs are K5–K8. K1 is MASTER.

**I want the small old screen back.**
It was removed in v2.2. The screen has one look (LARGE) and the DISPLAY page is gone.

**I can't find a page I used in v2.1.1.**
The buttons were regrouped in v2.2: see the table "Where the v2.1.1 pages went" in section 1.3. DEVILFISH is on HOME (3/5–5/5), NEW MELODY and EVOLVE on SEQ, GHOST on ARP, and FX holds DELAY, REVERB and the 303 EQ.

**The device starts with no sound, only the updater.**
OCT− was held at power-on. Switch off and on without holding it.


**I don't hear GHOST (the pad).**
GHOST starts **OFF**. Press ARP to open PAD PLAY 1/4 (SMK: 1/6), then press SEL (SMK: SCALE) to
turn it on, and press PLAY. Turn LEVEL up if it is still quiet, and TONE up if it is too dark. GHOST fades out after STOP unless it is
frozen; while stopped, play a key and it blooms a chord for about a second.

**My old save has no pad sound after the update.**
Saves from v1.6 and earlier load with the pad OFF, so your 303 and drums sound as they did. A v1.7 to v2.0 save loads with its pad settings mapped to GHOST
(sections 10.7 and 10.9); a pad that was ON now plays GHOST, which sounds different from the old pad. Turn GHOST on when you want it, then SAVE twice.

**The screen said "v1.3 SAVE: MIGRATED".**
Your v1.3 save was loaded into v1.9. Press SAVE twice to keep it in the new format.

**EVOLVE did nothing when I pressed SEL.**
EVOLVE starts **OFF**. Go to **EVOLVE 3/4** (SEQ), turn EVOLVE to ON, then press SEL. On NEW MELODY 1/4 and MELODY FEEL 2/4, SEL is always
the full random generate, even if EVOLVE is on.

**The evolve waited until the pattern finished.**
That is normal while playing. Stop the sequencer and SEL on EVOLVE 3/4 changes the melody at once.

**My old save has EVOLVE off after the update.**
Saves from v1.7 and earlier always load with EVOLVE off, so your patterns play as they did. Turn it on when you want
it, then SAVE twice.

**The keys play a different sound after I pressed OCT+ then OCT−.**
That pair switches the keys to the HV-101 (the screen says "KEYS: 101"). Press OCT+ then OCT− again for the 303 ("KEYS: 303"). The FM-1 always starts on the 303.

**A lone OCT+ moves the octave a moment late.**
On the FM-1, OCT+ waits 0.4 s to see whether OCT− follows (the KEYS switch). Press the two keys together for MID as before.

**The keys do nothing in RADIO.**
The keys rest while RADIO plays, and the KEYS switch does nothing. RADIO plays the 101 itself. Stop RADIO (OCT− then OCT+) to play.

**The 101 is silent with the sequencer playing.**
The 101 line plays only when the 101 is ON (101 PLAY, K1 or SEL). A held key always plays the 101 when KEYS is 101, with 101 ON or OFF.

**A key on the 101 does not get louder when I play harder.**
Like the SH-101, the HV-101 has no accent: velocity does nothing on it.

---

## 14. LIVE and RADIO (v2.2)

### 14.1 LIVE

LIVE turns the section buttons into performance buttons. **Hold GLO (SMK: GLOBE) for half a second** to enter ("LIVE: HOLD
GLO TO LEAVE"); hold it again to leave. A short press of GLO still switches ORIGINAL / DEVILFISH outside LIVE. Hitting a pad on the SMK-37
Elite (which opens EDIT NOTES) also ends LIVE.

<div class="figrow" markdown="1">
<figure><img src="manual-img/live-a.png" alt="LIVE 303"><figcaption>LIVE 303: CUTOFF, RESONANCE, ENV MOD, DECAY.</figcaption></figure>
<figure><img src="manual-img/live-b.png" alt="LIVE FX"><figcaption>LIVE FX: ACCENT, DELAY MIX, REVERB SEND, SWEEP.</figcaption></figure>
</div>

| Control (FM-1 / SMK) | What it does in LIVE |
|---|---|
| **HOME / PATCH** | Mute or unmute the 303. It fades over one audio block, so there is no click. |
| **EDIT / PARA** | Mute or unmute the drums. |
| **ARP** | Mute or unmute GHOST. |
| **FX** (hold) | **Throw:** the delay (MIX 85 or more, FEEDBACK 82 or more) and the reverb (303 SEND 100) open up. Let go and they ease back to what they were over about 0.4 s. Turning one of those knobs meanwhile takes it over. SAVE during a throw stores the values from before. |
| **SEQ** | **BREAK**; press again for **BUILD**; **hold 0.6 s for the DROP** (as the REC button on the SWING+FILL page). |
| **LFO / NOTE REPEAT** | Switch the four knobs between layer **A** (CUTOFF, RESONANCE, ENV MOD, DECAY) and layer **B** (ACCENT, DELAY MIX, REVERB SEND, **SWEEP**). SWEEP is an offset on the CUTOFF that is not saved. |
| **SEL / SCALE** | GHOST FREEZE on / off. |
| **REC** (hold) | A drum FILL while it is down. |
| **SELECT** | The tempo (in RADIO, v2.2.6: **GENRE** — AUTO, ACID, HOUSE, TECHNO, TRANCE, GOA). |
| **OCT− then OCT+** (within 0.4 s) | Start or stop **RADIO** (v2.2.1: this works on every screen, not only in LIVE). |

When you leave LIVE the mutes end, a throw ends, and FREEZE and SWEEP are switched off.

### 14.2 RADIO

RADIO is a show director: it plays a whole track on its own and moves the knobs the way a performer would. Start it **on any screen** (v2.2.1: any section and page, EDIT NOTES and the drum pages included)
with **OCT− then OCT+** (within 0.4 s); the title reads "RADIO 3 DROP 5/16" (track, section, bar in the section). Press the same two keys to stop: **you land on the screen you started from** (if you are still on RADIO's screen; a REC in progress ends when RADIO starts, an armed SAVE is dropped).
A single OCT press, or the two keys more than 0.4 s apart, is the key octave as before.

<figure class="small"><img src="manual-img/radio.png" alt="RADIO"><figcaption>RADIO running: the title shows the track and section; K1 INTENSITY, K2 KEY, K3 SCALE, K4 pad roll (SMK K5 to K8).</figcaption></figure>

- **The robot DJ** (v2.2.4): the RADIO screen shows a robot DJ taken from Hanz Volt's picture. It moves through 12 poses as one whole figure, with a short crossfade from one pose to the next. Its hands go to the knob RADIO is turning, it plays the keys during fills, it pumps a fist when a drop hits, and it rests when the 303 drops out.
- **What it plays.** A track of 52 to 112 bars in sections: INTRO, BUILD, DROP, BREAK, OUTRO, in ACID, HOUSE, TECHNO, TRANCE or **GOA** style at
  118 to 146 BPM (GOA is new in v2.2.5, see below). It makes the 303 line with NEW MELODY and EVOLVE, picks drum patterns and sounds, uses the drum BREAK / BUILD / DROP and
  FILL, and moves GHOST, DELAY, REVERB, the 303 EQ and PAD DUCK. Tracks follow one another until you stop it.
- **GOA (v2.2.5).** The fifth style. RADIO draws it with the other four (a new style on half of the track changes, each of the five equally likely). A GOA track is **143 to 146 BPM**, in **PHRYGIAN or ACID** on **C, E or F**, with a rolling 303 line (density 70 to 85 %, accents 12 to 25 % of the notes, as in Goa and acid-trance records), the TRANCE drum pack (four on the floor, claps on 2 and 4, an open hat on every off-beat), and the filter ride in the drops lasts **16 bars** (the other styles: 8). A KEY or SCALE lock (K2 / K3) still wins: a locked GOA track plays in the locked key and scale. The screen shows "GOA" when the track starts, as it shows the other style names.
- **v2.2.14 (FM-1): the 101 in three roles** (details in section 15.4). Each RADIO song gives the HV-101 one role, drawn at the song start: **QUIET** (about 5 dB lower, a darker filter, fewer notes, no movement), **SUPPORT** (the v2.2.12 part, its filter opened a step at each drop and held there, with the genre's movement kept gentle) or **FEATURED** (in one window, the break and its build or the middle of the second drop, the 101 comes forward about 2.5 dB with bold moves while the 303 steps back about 1.25 dB and a little darker; over the window's last bar everything glides back, landing on the drop). Per genre QUIET / SUPPORT / FEATURED: ACID 20 / 55 / 25 %, HOUSE 40 / 50 / 10 %, TECHNO 25 / 55 / 20 %, TRANCE 25 / 60 / 15 %, GOA 10 / 55 / 35 %; never FEATURED two songs in a row. The movement: ACID a slow PWM sweep, HOUSE PWM breathing over 8 bars, TECHNO filter and resonance rides on the stabs, TRANCE a filter counter-ride to the 303 and decay swells, GOA PWM on a filtered square bass; the 101 holds still in a bar where the 303 snaps or twists. Some songs play the break in half-time (held notes; HOUSE and TRANCE also the outro); some add 1-bar triplet runs at the end of 16-bar lines (GOA: an 8-bar triplet roll, kick-bass-bass, in its second drop), always landing back on the bar line. The SMK-37 Elite is unchanged (v2.2.8).
- **v2.2.12: RADIO MIX 101 LEVEL.** The fourth knob of the FM-1's RADIO MIX page (FX while RADIO plays; K4) is now **101 LEVEL**, the level of RADIO's own HV-101 part: 64 (the default) = the level it was balanced at, 0 = muted, 127 = +6 dB, the same law as DRUMS, 303 and PAD. It replaces KICK DRIVE on that page: RADIO's kick is always **AUTO** (the song's own kick, as before). The level is held across songs and stored with the other three after the hand-back; an older save loads with 101 LEVEL 64. Left at 64, RADIO sounds exactly as v2.2.11 did.
- **v2.2.11 (FM-1): RADIO's HV-101 part.** Every RADIO song plays an HV-101 part next to the 303, written for that song from its key, scale, tempo and sections. ACID: an octave bass under the 303; HOUSE: a deep sub bass off the kick; TECHNO: short stabs above the 303; TRANCE: an offbeat bass (the double offbeat when INTENSITY is up); GOA: a rolling bass of three 16ths after each kick. It is silent in the intro, enters in the build, plays fully in the drops and thins in the break; the last 8 bars of an outro are silent. KEY / SCALE locks and INTENSITY apply to it; SEQ skip and the genre mix carry it into the next song. RADIO's controls and pages are unchanged. Your own 101 settings come back when RADIO stops.
- **v2.2.8: RADIO MIX.** While RADIO plays, press **FX**: the robot steps aside for the RADIO MIX page (title "RADIO MIX DROP 5/16": section, bar) and the FX light comes on. The four knobs (FM-1 K1–K4, SMK-37 Elite K5–K8) become **DRUMS, 303, PAD** and a fourth knob: **101 LEVEL** on the FM-1 (v2.2.12; RADIO leaves its kick on AUTO) and **KICK DRIVE** on the SMK-37 Elite. DRUMS, 303, PAD and 101 LEVEL: 0 = mute, 64 (the default) = RADIO's own level as in v2.2.7 (0 dB), 127 = +6 dB; between 1 and 63 the level runs from −24 dB to 0 dB. A change glides over one audio block (about 6 ms), so no clicks or zipper. With DRUMS muted the kick no longer ducks the pad. **101 LEVEL** is the level of RADIO's own HV-101 part (v2.2.11): 64 = the level the part was balanced at, 0 = RADIO's 101 is muted, 127 = +6 dB. RADIO's kick is always AUTO (each song draws its own kick, as in v2.2.7); the KICK DRIVE of the DRUMS page still works outside RADIO. The footer shows each turn ("DRUMS −3", "PAD MUTE", "101 +2"). Press **FX** again for the robot and RADIO's own knobs (INTENSITY, KEY, SCALE, PAD ROLL). The mix is kept across RADIO shows and saved in the save record (ver 9; a v2.2.7 save loads with 64 / 64 / 64 / 64): it is written to flash only after you stop RADIO and its 2-bar hand-back ends ("RADIO MIX STORED"), never while RADIO plays. On a device with no save yet the footer says "SAVE TO KEEP THE MIX" and SAVE stores it with everything else.
- **v2.2.7.** RADIO's mix puts the drums up front: the drum bus is 6 dB louder with a soft clip at the ceiling, the 303 is 4 dB lower and the pad sits behind it (5 dB lower; the EARLY pad 9 dB lower, darker and wetter; the ARP pad 8 dB lower), and the ceiling has 4500 of headroom in every style. RADIO's pad uses the v2.2.2 pad sound again, with a pad style picked for each genre. **Every song gets its own kick**, kept for the whole song and never the same as the last song's: CLEAN +1 dB, CLEAN +2 dB, LIGHT DRIVE or HEAVY DRIVE (ACID and TECHNO lean to the driven kicks, HOUSE and TRANCE to the clean ones, GOA in between). Outside RADIO the only change is the new **KICK DRIVE** knob (SWING+FILL 3/8, K4 / K8); at 0 normal play sounds exactly as before.
- **v2.2.6.** **SELECT** in RADIO is **GENRE** (AUTO, ACID, HOUSE, TECHNO, TRANCE, GOA). It is not saved; each start is AUTO. A lock takes effect at the next 4-bar phrase as an **8-bar mix** (kick, hats and clap hold, the tempo glides, the outgoing 303 is filtered down, the new track lands at the end). **SEQ / SKIP** uses the same mix. The footer shows **GEN:**, yellow when locked. GOA drop rides are **16 or 24 bars**, arcs last **5 to 7 minutes**, and Plastikman-style layer dropouts never mute the 303. Locked GOA with SCALE AUTO may draw **PHRYGIAN DOMINANT** (also on the SCALE list as PHRYG DOM). Each track draws an auto pad feel from its own stream and shows it at the start; some padded tracks are lively (a per-style bag). Intros and outros are at least 16 bars, with a drum bed and an energy floor through the join. RADIO's drum LEVEL is a little louder (LEVEL 100–112) with matching limiter headroom; normal play is unchanged.
  **Tempo into and out of GOA.** For the four older styles a new track may change the tempo by at most 6 BPM, and the tempo glides 1 BPM a bar. GOA is 20 to 28 BPM above HOUSE, so for a track that starts or ends a GOA run RADIO takes the whole step, and glides at **2 BPM a bar** while it is more than 8 BPM away and 1 BPM a bar after that. HOUSE (about 120) to GOA (about 145) takes 15 to 17 bars, inside the intro and build; there is no jump. (On external MIDI clock RADIO never moves the tempo, as before.)
- **K1 (SMK K5) = INTENSITY**, 0–127, default 64: how often things happen, how far the knobs move and how fast.
- **K2 (SMK K6) = KEY** (v2.2.3): AUTO, then C, C#, D … B, one step a click. AUTO is RADIO's own choice, a new key for every track. A key you lock takes the line that is playing into that key
  at once (the bar in play finishes, the new line starts on the next bar; every note keeps its place, octave, accent and slide, and the root stays the root), and every new track is made in it.
  The screen reads "KEY F". Back to AUTO ("KEY AUTO") and the next track picks its own key again.
- **K3 (SMK K7) = SCALE** (v2.2.3): AUTO, MIN PENT, MINOR, PHRYGIAN, DORIAN, BLUES, ACID. It works like KEY: a locked scale re-tunes the playing line (each note moves to the nearest note of the scale)
  and holds for the new tracks. The screen reads "SCALE DORIAN". KEY and SCALE can be locked together.
- **K4 (SMK K8) = PAD ROLL** (v2.2.3): every click rerolls the GHOST pad: a new sound and a new feel, one of eight (SOFT SLOW, HARD HITS, CALM BED, SPARSE, WIDE DREAM, PLUCKY, DARK SWELL, BRIGHT STAB; v2.2.4: CALM BED replaces BUSY, PLUCKY and BRIGHT STAB are sparse),
  never the same one twice in a row. The screen reads "PAD 7 SOFT SLOW" (the number counts the rolls). The pad fades out for a moment (about a quarter of a second), changes while it is quiet and swells back in,
  so there is no click, and its level stays where RADIO keeps it under the 303 (the feels are level-matched within about 1 dB). The feel stays until the next click. Turn either way: each click is a new pad.
  If the pad is out at that moment (a pad-free stretch, below), the click brings it back for the rest of the track.
- **The calm pad** (v2.2.4, RADIO only): RADIO's pad sits under and above the 303 rather than in its way. Chords last 2 bars or more, 3 to 5 voices,
  voiced from about C4 up without the root (the 303 has it), a gentle low cut on the pad, slow fades in and out, plucks and pulses rare and soft.
  When the 303 gets busy (lots of notes or accents) and on drops, the pad plays fewer notes and voices rather than getting quieter. The pad also
  takes breaks: about 2 in 7 tracks have none, and in the others it sits out some intros, builds, drops, outros or an 8-bar phrase of a drop, always
  fading on a phrase line, never in a breakdown. Stopping RADIO while the pad is out leaves GHOST off. GHOST played by hand, and LIVE, are as before.
- KEY, SCALE and the pad roll belong to RADIO. They start every time RADIO starts at AUTO / un-rolled and are not saved; the other knobs rest while RADIO runs.
- **SEQ** skips to the next track.
- **Your patterns are safe.** RADIO plays its lines from the scratch patterns 15 and 16; yours are put back when it stops. SAVE waits while RADIO runs.
- **Your sound is yours after it stops.** On stop the music plays on as it is and RADIO's own moves ease back over 2 bars. A knob, fader or
  MIDI control you touch during that time stays where you put it (RESONANCE 127 stays 127).
- **Resonance.** RESONANCE stays at 63 or below; a BUILD may climb to 70 and is back to 59 or less by the downbeat of the drop.
- **Excursions.** At musical points (the last 4 bars of a build, a fill, the end of a phrase) RADIO may glide into a measured
  "great extreme": RESONANCE above 63 with a low CUTOFF (the squelch corner), hold it for up to a bar, and glide out. It leaves at once if the sound turns harsh.
  The zones come from a 15,840-render measurement (docs/RADIO-ZONES.md).
- **The moves of a real player.** A phrase-long CUTOFF ride (closed to open, then snap shut or fall back) with RESONANCE and ENV MOD
  moving against it; accents placed before the beat, an accent pair or run into the drop, slides taken out in breaks; short beat-locked twists of CUTOFF,
  ENV MOD and DECAY; a decay swell before a phrase; in DEVILFISH, SWEEP SPEED by section and ACC DECAY long in builds and short in drops.
- **Builds (v2.2.2).** RADIO's BUILD is not always a snare hit on every 16th. Each build is one of eight: the classic roll, a sparse quarter → 8th → 16th roll, half-time then double, skipped and ghosted hits, flams and accents, toms with a clap mixed in, a clap-led build, and a short one that stops a beat before the drop. They are picked at random (same seed, same builds), never the same one twice in a row, and the full 16th roll is a minority (about 1 build in 10 to 25). A BUILD you start by hand is still the classic one.
- **House structure (v2.2.3).** RADIO now arranges like a club track, in 4-, 8- and 16-bar phrases. **Fills** land on the last bar of a phrase and get bigger at bigger boundaries: the last beat after 4 bars, one beat after 8, half a bar after 16, and a whole bar at the end of a drop. There are 16 fills: pickups, open hats, kick drop-outs, clap doubles, snare builds, falling toms, 3+3+2 accents, half-bar rolls, clap rolls, a whole bar without the kick, a tom roll, "stab and stop", and a roll into a gap. The same fill never comes twice in a row, the bigger ones land with a ride crash on the next downbeat, and INTENSITY sets how often fills come. **Drums** enter in groups through the intro (every 8 bars in a 32-bar intro) and leave the same way in the outro. In a build, the open hat, ride and toms join for the second half. The first drop holds back the ride and percussion for 8 bars. Some breaks are "kick out, hats only". **The 303** waits out the first quarter of a 16-bar or longer intro and leaves for the last quarter of an outro, so tracks meet over drums. In some breakdowns it rests for the first half while the pad plays. The last 2 bars of a build loop it half a bar, then a quarter bar ("repeat and shorten"). Each 8-bar phrase of a drop gets one switch-up: an octave lift for its last 2 bars, the last beat out, or sparse accents. Some second drops bring a new riff in the same key and scale. A rest ramps like LIVE's 303 mute, and the 303 comes back at its own level (VOLUME and COMP are not touched).
- **Level (v2.2.1).** The 303 comp (section 6.2) is **always on in RADIO**, whatever the COMP setting is, with a slow level ride that lifts a quiet 303 (a closed filter, a build) by up to 6 dB. The 303's three-second loudness stays within ±3 LU of its median for about 97 % of the show, with no loud jumps; the output's true peak stays at about −1.2 dBTP. The 303 comes back at its level on the drop's downbeat.
  The auto-gain (section 3.9) does the level matching.
- **The pad (v2.2.1).** GHOST is in on every drop, its LEVEL lane is 85–120 (SMK-37 Elite) / 100–127 (FM-1) and PAD DUCK 15–45, so the pad sits about 8.5 LU (FM-1) / 11 LU (SMK-37 Elite, v2.2.2: its scene B is only +1 over A) under the 303 where it plays.

---

## 15. The HV-101 voice (v2.2.9 to v2.2.14)

The HV-101 is a second voice next to the 303. It is a model of the Roland SH-101 circuit: a VCO with saw, pulse and pulse-width modulation, a sub-oscillator, noise, a four-slider mixer, a four-pole IR3109-style filter that can self-oscillate, an envelope, a VCA, an LFO and portamento. It plays one note at a time, with glide, like the real SH-101. **It has no accent:** key velocity does nothing on it. The HV-101 is in the **FM-1** build; the SMK-37 Elite release (v2.2.8) does not have it.

You can use it three ways:

1. **Its own line.** Turn the 101 ON and it plays a step line or an arpeggio in time with the 303 and the drums (sections 15.1 and 15.2).
2. **Live from the keys (FM-1, v2.2.13).** Switch the keys to the 101 and play it yourself (section 15.3).
3. **In RADIO.** Every RADIO song writes its own HV-101 part (section 15.4).

### 15.1 Opening the HV-101 pages

- Press **LFO** for SETUP, again for SYSTEM INFO, and once more for **101 PLAY**. Turn **SELECT** to step through the nine pages. Press **LFO** to go back to SETUP.
- The KEYS switch (section 15.3) also opens the nine pages, and switching back returns you to the page you came from.
- Each page shows four values, set by K1–K4.
- The pages are drawn as the SH-101's dark panel (HV-101 wordmark top right): black sliders with 0–10 scales, 4-position slide switches for RANGE and LFO WAVE, and the panel's own legends (FREQ, RES, ENV, KYBD, A D S R, LFO/CLK RATE, WAVE FORM, PWM MODE, SUB OSC, GATE+TRIG / GATE / LFO, PORTAMENTO).
- **SAVE** (twice) keeps all 34 settings and the 16 line seeds. The 101 always starts OFF after power on.

### 15.2 The nine pages and their 34 settings

| Page | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| **101 PLAY** | **101** OFF / ON (also **SEL**). Default OFF | **LEVEL** 0–127 (48) | **MODE** SEQ, ARP UP, ARP DOWN, ARP UP-DN (SEQ) | **RANGE** 16 FT, 8 FT, 4 FT, 2 FT (8 FT) |
| **101 LINE** | **DENSITY** 0–100 % (75) | **TIES** 0–100 % (20) | **LENGTH** 8, 16 or 32 STEPS (16) | **OCTAVES** 1–3 (2). **SEL** = a new line |
| **101 MIXER** | **PULSE** 0–127 (0) | **SAW** 0–127 (110) | **SUB** 0–127 (90) | **NOISE** 0–127 (0) |
| **101 OSC** | **PULSE WIDTH** 0–127 (30) | **PWM SOURCE** MANUAL, LFO, ENV (MANUAL) | **SUB MODE** -1 OCT, -2 OCT, -2 OCT 25% (-1 OCT) | **TUNE** ±50 cent (centre) |
| **101 FILTER** | **CUTOFF** 0–127 (52) | **RESONANCE** 0–127 (45). Self-oscillates at the top | **ENV DEPTH** 0–127 (70) | **KEY FOLLOW** 0–127 (127) |
| **101 ENV** | **ATTACK** 0–127 (0) | **DECAY** 0–127 (30) | **SUSTAIN** 0–127 (0) | **RELEASE** 0–127 (20) |
| **101 MOD** | **TRIGGER** GATE, GATE TRIG, LFO (GATE TRIG) | **VCA** ENV, GATE (ENV) | **LFO RATE** 0–127 (60) | **LFO WAVE** TRI, SQUARE, RANDOM, NOISE (TRI) |
| **101 GLIDE** | **PITCH MOD** 0–127 (0) | **FILTER MOD** 0–127 (0) | **PORTA TIME** 0–127 (40) | **PORTA MODE** OFF, ON, AUTO (AUTO) |
| **101 GATE** | **GATE LENGTH** 10–100 % (60) | **ARP CHORD** HOME, MOVE (HOME) | not used | not used |

Defaults are in brackets. In all, the nine pages hold **34 settings**.

- **The line.** In SEQ mode the 101 plays an 8-, 16- or 32-step line made from the 303's scale and key and follows the 303's transpose. DENSITY is how many steps play, TIES how many notes are held into the next (legato), OCTAVES the range. Each of the 16 patterns has its own line; **SEL on 101 LINE** makes a new one. In an ARP mode it plays an arpeggio of the chord root, third, fifth and octave of the scale; with ARP CHORD on MOVE the chord's root moves to other notes of the scale. RANGE is the SH-101's 16', 8', 4' or 2'.
- **GATE LENGTH** is the share of a 16th that each note is held.
- **TRIGGER:** with GATE a tied note does not retrigger the envelope; with GATE TRIG it does; LFO triggers the envelope from the LFO.
- **PORTA MODE:** OFF never glides, ON always glides, AUTO glides only into tied or legato notes.
- **LEVEL** sets how loud the 101 sits under the 303. It ducks under the kick like the pad, with the drum DUCK setting.
- The 101 line follows the 303's sequencer, MIDI clock and song position, so it stays in time with the 303 and the drums. Its sound runs on the second core with the drums; with the 101 OFF the 303, drums, pad and effects are unchanged.

### 15.3 KEYS 303 / 101 (v2.2.13)

Press **OCT+ then OCT−** within 0.4 s (from any page or section) to switch the keys and incoming MIDI notes between the 303 and the HV-101.

- The screen says **KEYS: 101** (or **KEYS: 303**), and while the keys are on the 101 the hint line shows **KEYS 101**.
- **The keys play the 101 live**, from the FM-1's keys or from MIDI notes on USB or the TRS jack (set MIDI CH in SETUP). It plays one note at a time: the last key wins, and when you let go it returns to the highest key still held. Middle C plays the 101's own C. OCT− / OCT+ move the keys' octave as on the 303.
- It sounds with the 101 ON or OFF, with the sequencer stopped or playing. While PLAY runs, a held key takes the voice over the pattern's 101 line, and the line comes back at its next note when you let go.
- **Glide:** hold one key and press another. PORTA MODE decides: AUTO glides only between keys held together (legato), ON always glides, OFF never.
- **No accent:** velocity does nothing on the 101.
- **The nine 101 pages open** when you switch, so K1–K4 and SELECT reach all 34 settings while you play. On 101 PLAY the hint reads "KEYS 101 ~ ON OFF" (SEL = 101 on / off); on 101 LINE it reads "KEYS 101 ~ NEW". Switching back returns to the 303 page you came from. LIVE and the drum-key pages keep their page; on the drum pages the keys stay the drums until you leave.
- **REC** still writes the 303's steps while the keys are on the 101.
- **A lone OCT+** moves the octave 0.4 s late, because the firmware waits to see whether OCT− follows. Pressing both together still means MID.
- **RADIO:** the switch does nothing while RADIO plays; the keys rest and RADIO plays the 101 itself.
- The switch is not saved: every start is KEYS 303.

### 15.4 RADIO's HV-101 part (v2.2.11 to v2.2.14)

Every RADIO song writes its own HV-101 part from that song's key, scale, tempo and sections. Nothing is saved or reused, and the 303, drums and pad play the same show with or without it. KEY and SCALE locks, INTENSITY, SEQ skips and GENRE mixes all apply to the 101 too. Your own 101 settings come back exactly when RADIO stops.

| Genre | The 101's part |
|---|---|
| **ACID** | Octave bass: snaking 16ths with octave jumps, the 303 above it as the counter riff |
| **HOUSE** | Deep bass: a syncopated sub line off the kick |
| **TECHNO** | Short resonant stabs, three or four a bar, one moved every two bars |
| **TRANCE** | Offbeat bass, one note on each offbeat 8th (the double offbeat at high INTENSITY) |
| **GOA** | Rolling bass: the three 16ths after each kick |

By section: silent in the INTRO; it enters thin in the BUILD and grows to full while its filter opens; full in the DROPs; thinned in the BREAK; about 60 % in the OUTRO and silent for the outro's last 8 bars.

**101 LEVEL (v2.2.12).** While RADIO plays, press **FX**: the four knobs are DRUMS, 303, PAD and **101 LEVEL**. 64 is the level it was balanced at, 0 mutes RADIO's 101, 127 is +6 dB (the same law as the other three). The kick stays on AUTO. Press FX again for INTENSITY, KEY, SCALE and PAD ROLL.

**Three roles (v2.2.14).** Each song, RADIO draws one role for the 101 at the start. It never picks FEATURED two songs in a row.

| Genre | QUIET | SUPPORT | FEATURED |
|---|---|---|---|
| ACID | 20 % | 55 % | 25 % |
| HOUSE | 40 % | 50 % | 10 % |
| TECHNO | 25 % | 55 % | 20 % |
| TRANCE | 25 % | 60 % | 15 % |
| GOA | 10 % | 55 % | 35 % |

- **QUIET:** about 5 dB lower, a darker filter, about 60 % of the notes, no movement.
- **SUPPORT:** the part above, with its filter opened a step at each drop and held there (the first drop a little, later drops more), and the genre's movement kept gentle in the drops.
- **FEATURED:** in one window the 101 comes forward by about 2.5 dB with a more open, more resonant filter and at least 75 % of the notes, with bold movement. The window is the **break and the build after it, landing on the drop**, or the **middle 8 bars of the second drop** (where a song has both, it picks one). Meanwhile the **303 steps back about 1.25 dB and gets a little darker**. In the window's last bar everything glides back so that it lands on the drop's downbeat.

**Movement** (a slow 8-bar rise and fall, offset from the 303's own filter ride): ACID a slow pulse-width sweep; HOUSE pulse-width breathing; TECHNO filter and resonance rides on the stabs; TRANCE a filter counter-ride against the 303 and decay swells on alternate phrases; GOA pulse width on a lightly filtered square. The 101 holds still in a bar where the 303 snaps or twists, so the two never make a big move in the same bar.

**Half-time and triplets.** Some songs play the break in half-time (a note every second step, held over the next; HOUSE and TRANCE also play the outro that way): about 15 % of ACID songs, 25 % HOUSE, 10 % TECHNO, 20 % TRANCE and 5 % GOA. Songs other than QUIET ones may add triplet runs: a one-bar run of eighth-note triplets on the last bar of a 16-bar line and of each drop; GOA adds an 8-bar triplet roll (kick, bass, bass) in its second drop; FEATURED TECHNO and GOA songs add one bar of sixteenth-note triplets two bars before the hand-back. Every run lands back on the bar line.


<div class="cheat" markdown="1">

## 16. Cheat sheet

<div class="cheat-grid" markdown="1">
<div markdown="1">

**Buttons**

| Job | FM-1 | SMK-37 |
|---|---|---|
| 303 sound + DEVILFISH | HOME | PATCH / KNOB BANK |
| 303 pattern: step edit, acid gen, evolve | SEQ | SEQ |
| Drums | EDIT | PARA |
| GHOST pad | ARP | ARP |
| Delay, reverb, 303 EQ | FX | FX |
| Tempo, length | ENV | CHORD |
| Setup, system | LFO | NOTE REPEAT |
| Model (short) / LIVE (hold) | GLO | GLOBE |
| Action | SEL | SCALE |
| Play / stop | PLAY | SEQ PLAY |
| Record | REC | SEQ REC |
| Save (×2 in 3 s) | SAVE | BT |
| Octave (OCT− then OCT+ anywhere: RADIO) | OCT−/+ | OCTAVE−/+ |

**Knobs**

| Job | FM-1 | SMK-37 |
|---|---|---|
| Values 1–4 | K1–K4 | K5–K8 |
| Next page / cursor | SELECT | K2, < > |
| Transpose | ALGORITHM | K3 |
| Pattern 1–16 | PRESETS | K4 |
| Output | MASTER | K1 |

**Keys:** stopped = play · playing = transpose · legato = slide

**LIVE (hold GLO):** HOME mute 303 · EDIT mute drums · ARP mute GHOST · FX hold = throw · SEQ break / build / hold = drop · LFO layer A/B · SEL freeze · REC hold = fill · SELECT tempo · OCT− then OCT+ = RADIO (also outside LIVE) (K1 = INTENSITY, K2 = KEY, K3 = SCALE, K4 = pad roll, SEQ = next track)

</div>
<div markdown="1">

**Pages (values 1 · 2 · 3 · 4)**

| Page | Values |
|---|---|
| 303 FILTER 1/5 | CUTOFF · RESO · ENV MOD · DECAY |
| 303 TONE 2/5 | ACCENT · TUNING · WAVE · VOLUME |
| DF GRIT 3/5 | OVERDRIVE · FILT TRACK · SOFT ATK · SLIDE TIME (SEL = model) |
| DF DECAYS 4/5 | NORM DEC · ACC DEC · SWEEP · MUFFLER (SEL = model) |
| BASS+MODEL 5/5 | ACC SW/HI RES · MODEL · **BASS** · — (SEL = BASS on/off) |
| EDIT NOTES n/16 (4th SEQ page) | PITCH · NOTE/TIE/REST · ACC · SLIDE |
| NEW MELODY 1/4 | SCALE · ROOT · DENSITY · OCTAVES |
| MELODY FEEL 2/4 | ACCENTS · SLIDES · TIES · LENGTH |
| EVOLVE 3/4 | EVOLVE · NOTES · AUTO · PAD LINK |
| BEAT 1/8 | PATTERN · LEVEL · TUNE · DECAY |
| BEAT CHANGES 2/8 | CHANGE · EVERY · MUTATE · POOL |
| SWING+FILL 3/8 | SWING · HAT BUSY · FILL · **KICK DRIVE** |
| NEW BEAT 4/8 | STYLE · DENSITY · SURPRISE · LOCK |
| DRUM PUNCH 5/8 | DRIVE · DUCK · GATE · **PAD DUCK** |
| MUTE LANES 6/8 | LANE · STATE · KEYS · — |
| DRUM STEPS 7/8 | LANE · STEP · CHANCE · ONPLAY |
| DRUM SOUND 8/8 | LEVEL · TUNE · DECAY · SOUND |
| PAD PLAY 1/4 | LEVEL · MOOD · FOLLOW · COLOR (SEL = on/off) |
| PAD RHYTHM 2/4 | EVERY · VOICES · SPREAD · LOOPS (SEL = freeze) |
| PAD MELODY 3/4 | LINE · LOCK · LENGTH · PULSE (SEL = new seed) |
| PAD TONE 4/4 | TONE · SHAPE · MOTION · TIDE (SEL = mutate) |
| PAD SPACE 5/6 (SMK) | ENSEMBLE · GRAIN · MIDI OUT · — (SEL = freeze) |
| PAD SCENES 6/6 (SMK) | EDIT A/B · MORPH · — · — (SEL = copy scene) |
| DELAY 1/5 | TIME · FEEDBACK · MIX · TONE (SEL = on/off) |
| REVERB 2/5 | SIZE · DECAY · 303 SEND · PAD SEND (SEL = on/off) |
| EQ LOW 3/5, EQ MID 4/5, EQ HIGH 5/5 | 31 · 62 · 125 · 250 / 500 · 1K · 2K · 4K / 8K · 16K · EQ · — (SEL = on/off) |
| TEMPO+PATTERN | TEMPO · STEPS · TRIPLET · PATTERN |
| SETUP | KEY OCT · LIVE ACC · CLOCK · MIDI CH |
| SYSTEM INFO | CPU 0 · CPU 1 · CORES · CLOCK IN |
| LIVE 303 / LIVE FX | CUTOFF · RESO · ENV MOD · DECAY / ACCENT · DELAY MIX · REVERB SEND · SWEEP |

**SEL:** EDIT NOTES = note/rest · NEW MELODY 1/4, MELODY FEEL 2/4 = new pattern · EVOLVE 3/4 = evolve (or new pattern if EVOLVE is off) · DF GRIT 3/5, DF DECAYS 4/5 = model · BASS+MODEL 5/5 = BASS on/off · BEAT = on/off · BEAT CHANGES = on/off · SWING+FILL, NEW BEAT = new beat ·
MUTE LANES = keys · DRUM STEPS = cycle step · DRUM SOUND = next lane · PAD PLAY = on/off · PAD RHYTHM, SPACE = freeze · PAD MELODY = new seed · PAD TONE = mutate · PAD SCENES = copy scene · DELAY, REVERB, EQ = on/off

**REC:** NEW MELODY, MELODY FEEL, EVOLVE = undo · BEAT, MUTE LANES = fill (hold) · BEAT CHANGES = restore · SWING+FILL = break → build, hold = drop · other drum pages = live REC · elsewhere = step record

**Drum keys:** 1–16 steps / mute+solo · 17–24 lanes · 25 fill · 26 restore · 27 new beat

**Cubase:** Destinations → tick port · Follows Project Position ON · Always Send Start OFF · CLOCK AUTO

**Quick moves**

| To … | Do this |
|---|---|
| Step-record a line | REC → keys (SEL = rest, SEQ = tie, on EDIT NOTES) → REC |
| New acid line | SEQ (it opens NEW MELODY 1/4) → SEL (REC = undo) |
| New drum beat | EDIT → NEW BEAT → SEL |
| Drums on / off | EDIT → BEAT 1/8 → SEL |
| GHOST pad on / off | ARP → SEL |
| Freeze GHOST | ARP → PAD RHYTHM → SEL |
| New GHOST seed | ARP → PAD MELODY → SEL |
| Switch model | GLO (short) |
| Perform | hold GLO |
| Let it play a show | OCT− then OCT+ (any screen) |
| Keys play the HV-101 (FM-1) | OCT+ then OCT− (again = back to the 303) |
| HV-101 pages (FM-1) | LFO three times (SELECT = next page) |
| HV-101 on / off (FM-1) | 101 PLAY → K1 or SEL |
| RADIO: 101 level (FM-1) | FX in RADIO → K4 = 101 LEVEL |
| Accent live | FM-1: LIVE ACCENT · SMK: play hard |
| Save everything | SAVE, SAVE (within 3 s) |

</div>
</div>

</div>
