<div class="cover" markdown="1">

# HV-303 / TB-303 firmware

<p class="cover-sub">Circuit-modelled acid bass line with an 808/909 drum lane and a pad / chord synth</p>

<p class="cover-ver">User manual · firmware v1.9-3030</p>

<p class="cover-dev"><b>M-VAVE FM-1</b> (build FM-1_3030) &nbsp;·&nbsp; <b>M-VAVE SMK-37 Elite</b> (build SMK-37 Elite_3030)</p>

<p class="cover-by">Firmware by Hans Volt</p>

</div>

## Contents

1. [Before you start](#1-before-you-start)
2. [Quick start](#2-quick-start)
3. [The sound](#3-the-sound)
4. [The sequencer and step editing](#4-the-sequencer-and-step-editing)
5. [ACID GEN: the pattern generator](#5-acid-gen-the-pattern-generator)
6. [The FX pages (DEVILFISH)](#6-the-fx-pages-devilfish)
7. [SETUP, SYSTEM and DISPLAY](#7-setup-system-and-display)
8. [The drum lane](#8-the-drum-lane)
9. [The pad / chord synth — SCENES](#9-the-pad--chord-synth--scenes)
10. [Patterns, presets and saving](#10-patterns-presets-and-saving)
11. [MIDI and Cubase clock](#11-midi-and-cubase-clock)
12. [Screen mirror](#12-screen-mirror)
13. [Troubleshooting and FAQ](#13-troubleshooting-and-faq)
14. [Cheat sheet](#14-cheat-sheet)

---

## 1. Before you start

The HV-303 / TB-303 firmware turns your keyboard into a TB-303-style bass line machine. It has a 303 sound with two
models (ORIGINAL and DEVILFISH), a 16-pattern step sequencer, an acid pattern generator, an 8-lane drum machine
that uses Hans Volt's own TR-808 and TR-909 recordings, (v1.7) a pad / chord synth that plays under the 303 to fill
out the track, (v1.8) EVOLVE, a slow change to the melody, and (v1.9) **SCENES**, a pad that plays chords chosen from your own bass line.

There are two builds, one for each keyboard. They work the same way. Only some button names and knob numbers differ.

| | M-VAVE FM-1 | M-VAVE SMK-37 Elite |
|---|---|---|
| Build | FM-1_3030 | SMK-37 Elite_3030 |
| Keys | 27 keys | 37 keys (the 303's three octaves, C to C) |
| Faders and pads | none | 4 faders, 16 pads |
| MIDI in | USB and TRS jack | USB |

> **Flashing:** use the flash page for your device in `release/fm1/` or `release/smk37/`
> (TB303-Flash-…-v1.9-….html).

### 1.1 Button names on each device

This manual uses the FM-1 button names. On the SMK-37 Elite, many buttons have other names printed on them.
Use this table to find them.

| What it does | FM-1 | SMK-37 Elite (printed name) |
|---|---|---|
| 303 PANEL (the sound knobs) | **HOME** | **PATCH** (KNOB BANK does the same) |
| Drum lane pages | **EDIT** | **PARA** |
| SEQUENCER page (tempo, length) | **ENV** | **CHORD** |
| STEP EDIT page | **SEQ** | **SEQ** |
| ACID GEN pages | **ARP** | **ARP** |
| DEVILFISH (FX) pages | **FX** | **FX** |
| ORIGINAL / DEVILFISH switch | **GLO** | **GLOBE** |
| SETUP / SYSTEM / DISPLAY pages | **LFO** | **NOTE REPEAT** |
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
> **Good to know (SMK-37):** the STEP EDIT screen prints "K1 PITCH", "K2 TIME" and "K3 ACC K4 SLIDE". On the SMK, turn
> **K5, K6, K7 and K8** for these.

**Fast turning.** The value knobs speed up when you spin them fast. Slow turns move 1 step per click. A quick spin
goes from 0 to 127 in less than one turn. Small ranges (switches, STEPS, PATTERN), STEP EDIT, PRESETS, ALGORITHM,
SELECT, MASTER and the SMK faders always move one step at a time.

### 1.3 How pages work

- Press a **section button** (HOME, EDIT, ENV, SEQ, ARP, FX, LFO) to open its first page.
- Press the **same button again**, or turn **SELECT**, to go to the next page of that section.
  On the SMK, **<** and **>** also step to the next page.
- The four value knobs change the four values on the page.

| Section button (FM-1 / SMK) | Pages |
|---|---|
| HOME / PATCH | 303 PANEL 1/2, 303 PANEL 2/2 |
| ENV / CHORD | SEQUENCER |
| SEQ / SEQ | STEP EDIT |
| ARP / ARP | ACID GEN 1/2, ACID GEN 2/2, **ACID GEN 3/3 EVOLVE** (v1.8) |
| FX / FX | DEVILFISH 1/3, 2/3, 3/3 |
| LFO / NOTE REPEAT | SETUP, SYSTEM, DISPLAY |
| EDIT / PARA | DRUMS, DRUM DRIFT, GROOVE, GENERATE, DRUM FX, PERFORM, DRUM STEP, DRUM LANE, **PAD HARMONY 1/3**, **PAD PLAY 2/3**, **PAD SND 3/3** (v1.7, SCENES in v1.9) |

### 1.4 The two screen looks (v1.6)

The screen has two looks, called **skins**. You choose one on the **DISPLAY** page (section 7.3).

- **LARGE** (new in v1.6): big, easy-to-read text on a TB-303-style silver panel. This is the default on a new unit.
- **CLASSIC**: the whole HV-303 panel with small text, as in v1.5. A unit updated from v1.5 or earlier keeps
  CLASSIC until you change it.

Both skins show the same pages and values, and all buttons and knobs work the same way in both.

<div class="figrow" markdown="1">
<figure><img src="manual-img/large-home.png" alt="LARGE skin, HOME"><figcaption>LARGE skin, 303 PANEL 1/2 (ORIGINAL): the page's four values as big silver knobs.</figcaption></figure>
<figure><img src="manual-img/large-devilfish.png" alt="LARGE skin, DEVILFISH"><figcaption>LARGE skin in DEVILFISH mode: the "Devil Fish" lettering with its Gate LED in the "e".</figcaption></figure>
</div>

**Reading the LARGE skin, from top to bottom:**

- **Page plate** (black, top left): the page name, PLAY or REC, the pattern P1–P16, and EXT when following MIDI
  clock. "Bass Line" is printed at the top right when there is room. It is left out in DEVILFISH mode.
- **The four controls:** one for each value knob K1–K4 (SMK-37: K5–K8), from left to right. Each one has its name
  on top, a control in the middle and the value underneath in large figures.
  - **Silver knob:** values with a range (CUTOFF, LEVEL …). The pointer shows where the value sits in its range.
  - **Selector with dots:** settings with two to four choices (WAVEFORM, ON/OFF, CLOCK …). The big dot is the
    choice that is set.
  - **Button with a red LED:** on/off switches. ACCENT and SLIDE on STEP EDIT, and SEL BASS on DEVILFISH 3/3.
  - The BASS knob has a small red LED: lit when BASS is ON.
- **Lettering band:** the model (ORIGINAL / DEVILFISH), the TEMPO, and "HV-303 Computer Controlled". When the
  device follows MIDI clock, a red **EXT** shows in place of TEMPO, next to the host's tempo.
- **Keyboard row:** the 303 keys with their LEDs. The LEDs work as in CLASSIC: while playing, the note being played
  lights; when stopped, the white-key LED shows the pattern number. On the eight drum pages the row shows the
  selected lane's **16 steps** instead: a bright LED is a hit or an accent, a dim red one a ghost note, orange the play
  position, and on DRUM STEP a frame marks the step you are editing.
- **Messages and value pop-ups:** a message (SAVED, QUEUED …) appears in a black box over the lettering band for
  about 1.5 seconds. If you turn a control that is not on the page (an SMK-37 fader, for example), its name and value
  show there for about a second.

**DEVILFISH mode in the LARGE skin:** the lettering band shows the Devil Fish plate ("Devil Fish", "HV-303
BassLine"). Its **Gate LED** in the "e" lights while a note (or a tie) step plays. On the three DEVILFISH pages the controls sit
on a Devil Fish sub-panel: small black pots with a 0–8 scale, chrome toggle switches (lever up, centre or down;
the dots beside them show the positions), and the labels are written as on the Devil Fish panel ("Norm Decay").
On DEVILFISH 2/3 the two **MEG LEDs** next to Norm Decay and Acc Decay show which decay the playing step uses:
the Norm Decay LED for a normal note, the Acc Decay LED for an accented one.

<figure><img src="manual-img/large-devilfish-1.png" alt="LARGE skin, DEVILFISH 1/3"><figcaption>LARGE skin, DEVILFISH 1/3 while playing: black pots on the Devil Fish sub-panel.</figcaption></figure>

### 1.5 Reading the screen (CLASSIC skin)

<div class="figrow" markdown="1">
<figure><img src="manual-img/home-panel.png" alt="HV-303 panel, ORIGINAL"><figcaption>The HOME screen: the HV-303 panel (ORIGINAL model). Red bars mark the four knobs you are editing.</figcaption></figure>
<figure><img src="manual-img/step-edit.png" alt="Step edit page"><figcaption>An editor page (here STEP EDIT): the title, four values and the 16-step strip.</figcaption></figure>
</div>

- **Header:** "HV-303" and the panel. In DEVILFISH mode the panel changes to the Devil Fish look.
- **Panel knobs:** TUNING, CUT OFF FREQ, RESONANCE, ENV MOD, DECAY, ACCENT, TEMPO and VOLUME move with your settings.
  The four knobs you are editing get a **red mark**. When you turn a knob, its value pops up for about a second.
- **Editor pages** show a black plate with: the **title** (page name, PLAY or REC, the pattern P1–P16, and EXT when
  following MIDI clock), the **four values**, and the **16-step strip**.
- **The step strip:** a filled cell = NOTE (with its note letter; lower case = sharp), a dim cell = TIE, a dark cell =
  REST. "A" or red = accent, an underline or orange = slide. A line above a cell = octave up, below = octave down. The
  white bar is the play position, the line at the bottom is the cursor.
- **Keyboard LEDs on the panel:** while playing, the LED of the current note lights (plus UP/DOWN, ACCENT, SLIDE).
  When stopped, they show the pattern number (1–8) and section A (patterns 1–8) or B (9–16).
- **Messages** (QUEUED, TRANSPOSE, SAVED …) appear in a small box for about 1.5 seconds.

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

1. Press **HOME** (SMK: PATCH) **twice** to open **303 PANEL 2/2**.
2. Turn **K3 / K7** (WAVEFORM): **SAW** or **SQUARE**.
3. Press **HOME** again to go back to page 1/2 (CUTOFF, RESONANCE, ENV MOD, DECAY).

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

### 2.6 Add a pad under the bass (v1.7, SCENES in v1.9)

The pad is **off** until you turn it on. It plays soft chords **chosen from the notes your 303 plays**, in the key of ACID GEN, so the track sounds fuller.

1. Press **EDIT** (SMK: PARA) and keep pressing it (or turn **SELECT**) until you pass **DRUM LANE** and reach **PAD HARMONY 1/3**.
2. Press **SEL** (SMK: SCALE) to switch the pad **ON**. The title shows **ON** or **OFF**.
3. Press **PLAY**. You should hear a pad under the bass and drums. It stops when you press STOP.
4. On **PAD SND 3/3**, press **SEL** to **GENERATE** a new pad sound. To keep a sound you like, turn **LOCK** to **SOUND**.
5. On **PAD PLAY 2/3**, press **SEL** to roll a new **scene** for the current pattern (a different chord rhythm and loop).

Full details: [section 9](#9-the-pad--chord-synth--scenes).

### 2.7 Sync to Cubase

1. Connect by USB. Leave **CLOCK** on **AUTO** (default; page SETUP, press LFO / NOTE REPEAT).
2. In Cubase: **Transport > Project Synchronization Setup…**, page **Destinations**:
   tick your keyboard's MIDI port under **MIDI Clock Destinations**.
3. Tick **MIDI Clock Follows Project Position**. Leave **Always Send Start Message** **off**.
4. Press Play in Cubase. The panel shows a red **EXT**, and the 303 and drums follow Cubase.

Full details: [section 11](#11-midi-and-cubase-clock).

---

## 3. The sound

### 3.1 303 PANEL pages (HOME)

Press **HOME** (SMK: PATCH or KNOB BANK). Press again for page 2/2.

**303 PANEL 1/2**

| FM-1 | SMK-37 | Value | Range | Default | What it does |
|---|---|---|---|---|---|
| K1 | K5 | **CUTOFF** | 0–127 | 40 | Filter brightness. Low = dark and round, high = bright. |
| K2 | K6 | **RESONANCE** | 0–127 | 100 | Filter "squelch". High values give the classic acid ring. |
| K3 | K7 | **ENV MOD** | 0–127 | 70 | How far each note opens the filter. |
| K4 | K8 | **DECAY** | 0–127 | 50 | How long the filter sweep lasts (ORIGINAL). In DEVILFISH it sets the note's volume decay. |

**303 PANEL 2/2**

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

- Where: **FX → DEVILFISH 3/3**, knob **K3 / K7**.
- Range 0–127. Default **0** (= exactly the v1.3 sound).
- Works in **both** ORIGINAL and DEVILFISH.
- **ON / OFF (v1.5):** on DEVILFISH 3/3, press **SEL** (SMK: **SCALE**) to switch BASS on or off. The BASS cell shows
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

You set them per step in STEP EDIT (section 4.4). When playing live:

| Live accent | FM-1 | SMK-37 Elite |
|---|---|---|
| How | Turn **LIVE ACCENT** on in SETUP: then every key note is accented. | Play hard: **velocity 100 or more** = accent. LIVE ACCENT on = every note accented. |

Live **slide**: play legato (hold one key, press the next). When you let go of a key while others are held, the note
glides back to the highest key still held.

### 3.6 ORIGINAL and DEVILFISH (GLO)

Press **GLO** (SMK: GLOBE) to switch the model. The screen says "MODEL: ORIGINAL" or "MODEL: DEVILFISH". The **GLO LED
is lit in DEVILFISH**, and the panel changes to the Devil Fish look.

| | ORIGINAL | DEVILFISH |
|---|---|---|
| Sound | The stock TB-303 | The Devil Fish modified 303 |
| DECAY knob | Filter sweep decay | The note's volume decay. The top half of the knob adds sustain, up to endless sustain at full |
| Filter decays | Fixed accent decay | NORM DECAY and ACC DECAY knobs (FX page 2/3) |
| Extra controls | — | Overdrive, filter tracking, soft attack, slide time, sweep speed, muffler, Hi-Res |
| Cutoff and ENV MOD range | Stock | Wider (ENV MOD can go to zero) |
| Low end | Stock | Deeper bass |

You can also switch the model with **MODEL** on DEVILFISH 3/3 (K2 / K6).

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

## 4. The sequencer and step editing

### 4.1 Patterns

- There are **16 patterns** (P1–P16). Patterns 1–8 are section **A**, 9–16 are section **B**.
- A pattern has up to 16 steps. Each step is a **NOTE**, a **TIE** (holds the previous note longer) or a **REST**.
- Each NOTE has a pitch (over three octaves), and can have **accent** and **slide**.
- The factory patterns are 16 generated acid lines. They are the same on every unit until you save your own.

### 4.2 SEQUENCER page (ENV)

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
| Choose a pattern | Turn **PRESETS** (SMK: K4), or PATTERN on the SEQUENCER page. |
| Change pattern while playing | The new pattern is **queued** and starts at the end of the current one ("QUEUED: AT PATTERN END", PATTERN shows "NEXT"). Turn back to the playing pattern to cancel ("QUEUE CLEARED"). |
| Transpose with a knob | Turn **ALGORITHM** (SMK: K3): −12 to +12 semitones. |
| Transpose with the keys | While playing, press a key: the pattern is transposed from middle C. |

### 4.4 STEP EDIT (SEQ)

Press **SEQ**. The page shows the cursor step, its type, pitch, accent and slide.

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

<figure class="small"><img src="manual-img/step-edit.png" alt="STEP EDIT"><figcaption>STEP EDIT in DEVILFISH mode: cursor 1/16, a NOTE G with accent.</figcaption></figure>

### 4.5 Step record (REC)

Step record is the fastest way to type in a line.

1. Be on a **non-drum** page (REC does other things on the drum pages).
2. Press **REC** (SMK: SEQ REC). STEP EDIT opens with the cursor on step 1. The screen says "REC: KEY/SEL=REST/SEQ=TIE".
3. Play a **key**: it writes that note to the cursor step and moves on.
   Accent: LIVE ACCENT on (FM-1), or play hard (SMK, velocity ≥ 100).
4. Press **SEL** (SMK: SCALE) to write a **REST**. Press **SEQ** to write a **TIE**.
5. Press **REC** again to stop ("STEP REC OFF").

> Slides are not recorded by REC. Add them afterwards in STEP EDIT with K4 / K8.

### 4.6 SMK-37 Elite pads

The 16 pads are the 16 steps: **top row = steps 1–8, bottom row = steps 9–16**.

- Tap a pad: the cursor moves there and STEP EDIT opens.
- Tap the pad of the cursor step: it toggles NOTE / REST.
- Pad colours: **green** = note, **red** = accent, **blue** = slide, **dim** = tie, **white** = play position.

---

## 5. ACID GEN: the pattern generator

Press **ARP**. Three pages. Press **SEL** (SMK: SCALE) on **1/2** or **2/2** to **generate a new pattern** at once.
Page **3/3** is **EVOLVE** (section 5.1): a small change to the melody, or the same full generate if EVOLVE is off.

> **SEL overwrites** the pattern you are editing (the playing pattern while playing, otherwise the selected one). A
> full generate says "NEW ACID PATTERN". If you liked the old one and have saved it, power off and on to get it back.
> On 3/3, REC (SMK: SEQ REC) can also take back the last change.

**ACID GEN 1/2**

| FM-1 | SMK-37 | Value | Range | Default | What it does |
|---|---|---|---|---|---|
| K1 | K5 | **SCALE** | MIN PENT, MINOR, PHRYGIAN, DORIAN, BLUES, ACID | ACID | The notes it may use. ACID = root, b2, b3, 5, b7. |
| K2 | K6 | **ROOT** | C … B | C | The key. |
| K3 | K7 | **DENSITY** | 0–100 % | 55 % | How many steps are notes. |
| K4 | K8 | **OCTAVES** | 0–100 % | 20 % | How often notes jump an octave up (and sometimes down). |

**ACID GEN 2/2**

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

Press **ARP**, then press it again (or turn **SELECT**) until you see **ACID GEN 3/3**.

<div class="figrow" markdown="1">
<figure><img src="manual-img/large-evolve-off.png" alt="ACID GEN 3/3, EVOLVE off"><figcaption>ACID GEN 3/3 in the LARGE skin, EVOLVE OFF (the default).</figcaption></figure>
<figure><img src="manual-img/large-evolve-on.png" alt="ACID GEN 3/3, EVOLVE on"><figcaption>EVOLVE ON: NOTES (how many notes move) and AUTO (hands-free, still off here).</figcaption></figure>
</div>

<figure class="small"><img src="manual-img/large-evolve-auto8.png" alt="ACID GEN 3/3, AUTO 8 BARS"><figcaption>AUTO set to 8 BARS: the melody takes a small step on its own every 8 times the pattern plays.</figcaption></figure>

**ACID GEN 3/3**

| FM-1 | SMK-37 | Value | Range | Default | What it does |
|---|---|---|---|---|---|
| K1 | K5 | **EVOLVE** | OFF / ON | OFF | ON = SEL makes a small change. OFF = SEL is the usual full random generate. |
| K2 | K6 | **NOTES** | 1–4 | 2 | How many sounding notes move each time. |
| K3 | K7 | **AUTO** | OFF / 4 BARS / 8 BARS / 16 BARS | OFF | When ON, do that small change by itself every N times the pattern plays. |
| K4 | K8 | **PAD LINK** | OFF / ON | OFF | ON = a new acid pattern gives the pad a new scene; an evolve now and then moves one part of it (section 9.5). |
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

The pad chords follow the new notes: with STYLE RIFF the next chords are chosen from the evolved pattern (section 9).

**Full random is unchanged.** On pages **1/2** and **2/2**, SEL still writes a brand-new pattern at once, even if EVOLVE
is on. That change does not wait for the pattern end.

**AUTO** is the hands-free version of the same small change. A "bar" here is one play-through of your 303 pattern (so a
12-step pattern counts as one bar), not a fixed 16-step drum bar. AUTO also waits for the pattern end.

**REC** on **this page only** takes back one step (the screen says **MELODY RESTORED**). Press again and it says
**NOTHING TO UNDO**. If an evolve is waiting for the pattern end, REC cancels it at once. On every other page, REC
still starts step record, as before.

Undo is only kept in memory. It is cleared when you change pattern slot, load a save, or switch the device off.

---

## 6. The FX pages (DEVILFISH)

Press **FX**. Three pages. Pages 1/3 and 2/3 only act in **DEVILFISH** mode: in ORIGINAL their title ends in "OFF".
Press **GLO** (SMK: GLOBE) to hear them.

<div class="figrow" markdown="1">
<figure><img src="manual-img/devilfish-panel.png" alt="Devil Fish panel"><figcaption>The Devil Fish panel (DEVILFISH mode, GLO lit).</figcaption></figure>
<figure><img src="manual-img/bass-onoff.png" alt="DEVILFISH 3/3 page, BASS ON and OFF"><figcaption>DEVILFISH 3/3: ACC SW/HI RES, MODEL and BASS. Left BASS ON (127), right after SEL: OFF 127.</figcaption></figure>
</div>

**DEVILFISH 1/3**

| FM-1 | SMK-37 | Value | Range | Default | What it does |
|---|---|---|---|---|---|
| K1 | K5 | **OVERDRIVE** | 0–127 | 25 | Drives the filter input: from clean to heavy distortion. |
| K2 | K6 | **FILT TRACK** | 0–127 | 0 | Higher notes open the filter more. |
| K3 | K7 | **SOFT ATTACK** | 0–127 | 0 | Softer start on non-accented notes. Accented notes stay sharp. |
| K4 | K8 | **SLIDE TIME** | 0–127 | 0 | Slide speed: 0 = stock speed, higher = slower glide. |

**DEVILFISH 2/3**

| FM-1 | SMK-37 | Value | Range | Default | What it does |
|---|---|---|---|---|---|
| K1 | K5 | **NORM DECAY** | 0–127 | 90 | Filter sweep decay of normal notes. |
| K2 | K6 | **ACC DECAY** | 0–127 | 60 | Filter sweep decay of accented notes. |
| K3 | K7 | **SWEEP SPEED** | FAST / NORMAL / SLOW | NORMAL | How fast the accent sweep builds and falls. |
| K4 | K8 | **MUFFLER** | OFF / SOFT / HARD | OFF | Clips the highs and keeps the bass. HARD gives a square-wave buzz. |

**DEVILFISH 3/3**

| FM-1 | SMK-37 | Value | Range | Default | What it does |
|---|---|---|---|---|---|
| K1 | K5 | **ACC SW/HI RES** | ON NORMAL / ON+HI RES / OFF+HI RES | ON NORMAL | Accent sweep on/off and Hi-Res (double resonance, can self-oscillate). Acts in DEVILFISH. |
| K2 | K6 | **MODEL** | ORIGINAL / DEVILFISH | ORIGINAL | Same as the GLO button. |
| K3 | K7 | **BASS** | 0–127 | 0 | Brings back low end lost at high RESONANCE. Acts in **both** models (section 3.4). |
| K4 | K8 | — | | | |
| SEL | SCALE | **BASS ON / OFF** | ON / OFF | ON | OFF = the BASS 0 sound, the amount kept (section 3.4). |

> In DEVILFISH, the **DECAY** knob on 303 PANEL 1/2 sets the volume decay of each note. Turn it past half way for
> sustain, and fully up for endless sustain.

---

## 7. SETUP, SYSTEM and DISPLAY

Press **LFO** (SMK: NOTE REPEAT). Press again for SYSTEM, and a third time for DISPLAY.

### 7.1 SETUP (title "SETUP v1.9-3030")

| FM-1 | SMK-37 | Value | Range | Default | What it does |
|---|---|---|---|---|---|
| K1 | K5 | **KEY OCTAVE** | DOWN / MID / UP | MID | The keyboard octave. Same as OCT− / OCT+. |
| K2 | K6 | **LIVE ACCENT** | OFF / ON | OFF | ON = every note you play or step-record is accented. |
| K3 | K7 | **CLOCK** | INT / EXT / AUTO | AUTO | Follow MIDI clock or not (section 11). |
| K4 | K8 | **MIDI CH** | OMNI / 1–16 | OMNI | The MIDI channel for incoming notes. |

### 7.2 SYSTEM (read only)

SYSTEM shows how the device is running. You cannot change anything here.

| Value | What you may see | Meaning |
|---|---|---|
| **CPU CORE 0** | "xx% MAX yy%" | How busy the main processor core is (average and peak). |
| **CPU CORE 1** | a %, **IDLE**, or **OFF** | How busy the second core is with the drums. IDLE = no drums playing. OFF = running on one core. |
| **CORES** | **2 CORES** | Normal: the drums run on the second core. |
| | **1 CORE** | Only one core is in use. |
| | **1 CORE LATE** | The second core was late once, so the drums moved to the main core until you power off. |
| | **1 CORE FAIL** | The second core failed its start-up check. The drums run on the main core. |
| **CLOCK IN** | **INT** | Using the internal tempo. |
| | **EXT 128.0** | Following MIDI clock at that tempo. |
| | **EXT: WAITING** | CLOCK = EXT and no clock is coming in. |

### 7.3 DISPLAY (title "DISPLAY", v1.6)

| FM-1 | SMK-37 | Value | Range | Default | What it does |
|---|---|---|---|---|---|
| K1 | K5 | **SKIN** | CLASSIC / LARGE | LARGE (new unit) | The screen look (section 1.4). The screen changes at once. |
| K2–K4 | K6–K8 | — | | | Not used. |

- SKIN is one setting for the whole device, not one per pattern.
- **SAVE** stores it (press SAVE twice). If you do not save, the device starts in the skin it had at the last save.
- A **new unit** (nothing saved yet) starts in **LARGE**. A unit with a save from **v1.5 or earlier** starts in
  **CLASSIC**, the look it had before. Change it here and save.

<figure class="small"><img src="manual-img/large-display.png" alt="The DISPLAY page"><figcaption>The DISPLAY page (LARGE skin): K1 sets SKIN.</figcaption></figure>

---

## 8. The drum lane

The drum lane is an 8-sound drum machine that plays along with the 303. It uses **Hans Volt's own TR-808 and TR-909
recordings** (26 sounds, 44.1 kHz). Both devices have the same sounds.

- **8 lanes:** 1 KICK, 2 SNARE, 3 CLAP, 4 C-HAT (closed hat), 5 O-HAT (open hat), 6 RIDE, 7 TOM, 8 PERC.
- **16 steps a bar.** The drums follow the 303's clock, PLAY/stop and MIDI clock. The 303 pattern's length does not
  change the drum bar.
- **Patterns:** 48 factory beats (ACID, HOUSE, TECHNO, TRANCE, 12 each) and 16 **USER** beats, one for each 303
  pattern.
- Each step can be off, a **ghost** (soft), a **hit** or an **accent** (loud).
- A new drum PATTERN starts on the next beat.

Press **EDIT** (SMK: **PARA**) for the drum pages. Press it again (or turn SELECT, or SMK < >) for the next page.

<figure><img src="manual-img/drum-pages.png" alt="The eight drum pages"><figcaption>The eight drum pages, in order: DRUMS, DRUM DRIFT, GROOVE, GENERATE, DRUM FX, PERFORM, DRUM STEP, DRUM LANE.</figcaption></figure>

### 8.1 The eight pages at a glance

Knobs: FM-1 **K1 K2 K3 K4** = SMK-37 **K5 K6 K7 K8**. SEL = SMK **SCALE**. REC = SMK **SEQ REC**.

| Page | K1 / K5 | K2 / K6 | K3 / K7 | K4 / K8 | SEL | REC |
|---|---|---|---|---|---|---|
| **DRUMS** | PATTERN | LEVEL | TUNE | DECAY | drums ON/OFF | FILL while held |
| **DRUM DRIFT** | CHANGE | EVERY | MUTATE | POOL | DRIFT ON/OFF | RESTORE |
| **GROOVE** | SWING | HAT BUSY | FILL | — | NEW BEAT | BREAK → BUILD; hold = DROP |
| **GENERATE** | STYLE | DENSITY | SURPRISE | LOCK | NEW BEAT | live REC on/off |
| **DRUM FX** | DRIVE | DUCK | GATE | — | — | live REC on/off |
| **PERFORM** | LANE | STATE | KEYS | — | PERFORM KEYS on/off | FILL while held |
| **DRUM STEP** | LANE | STEP | CHANCE | ONPLAY | step: off → hit → accent → ghost | live REC on/off |
| **DRUM LANE** | LEVEL | TUNE | DECAY | SOUND | next lane (and hear it) | live REC on/off |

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

#### DRUM DRIFT (title "DRUM DRIFT ON/OFF")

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

#### GROOVE (title "GROOVE", plus "BREAK" or "BUILD" while active)

| Knob | Value | Range | Default | What it does |
|---|---|---|---|---|
| K1 / K5 | **SWING** | 50–75 % | 50 % | Delays the in-between 16ths (steps 2, 4, 6 …). 50 % = straight. The kick is never swung. Not in triplet mode. |
| K2 / K6 | **HAT BUSY** | OFF / HALF / AS IS / 8THS / 16THS | AS IS | Thins out or fills in the closed hat. OFF removes it, HALF keeps the 8ths, 8THS / 16THS fill in more. |
| K3 / K7 | **FILL** | OFF / ROLL / TOMS / AUTO | AUTO | Which fill drift plays before a change. AUTO picks the genre's own fill. |

- **SEL**: **NEW BEAT**, a new generated USER beat (see GENERATE).
- **REC** (while playing):
  1. Press once: **BREAK**, the drums drop out from the next bar ("BREAK FROM THE NEXT BAR").
  2. Press again: **BUILD**, 4 bars with no kick, hats coming in and a snare roll speeding up, then the beat **drops**
     back in with a ride accent ("BUILD, THEN THE DROP").
  3. Hold REC for 0.6 s: **DROP** at the next bar ("DROP AT THE NEXT BAR").

#### GENERATE

| Knob | Value | Range | Default | What it does |
|---|---|---|---|---|
| K1 / K5 | **STYLE** | AUTO / ACID / HOUSE / TECHNO / TRANCE | AUTO | The genre for new beats. AUTO = the current pattern's genre. |
| K2 / K6 | **DENSITY** | SPARSE / LOW / MID / HIGH / FULL | MID | How busy new beats are. The genre's core hits always stay. |
| K3 / K7 | **SURPRISE** | 0–127 | 0 | Chance of a surprise at each drift change: a kick turnaround at the bar end, a doubled open hat, a lane muted for a bar, or a moved tom. |
| K4 / K8 | **LOCK** | OFF / ON | OFF | ON freezes the beat: no drift changes, no auto fills, no new beats ("GENERATE LOCKED"). |

- **SEL**: **NEW BEAT**: generates a beat into this 303 pattern's **USER** slot and switches PATTERN to USER
  ("NEW DRUM BEAT (USER)"). It replaces the USER beat that was there.
- **REC**: live drum record on / off (section 8.5).

#### DRUM FX

| Knob | Value | Range | Default | What it does |
|---|---|---|---|---|
| K1 / K5 | **DRIVE** | 0–127 | 0 | Saturation on the drums. |
| K2 / K6 | **DUCK** | 0–127 | 0 | Pushes the 303 down under each kick (side-chain pumping). |
| K3 / K7 | **GATE** | OFF / 1/16 / 1/8 | OFF | Chops the 303 in rhythm while playing. |

- **REC**: live drum record on / off.

#### PERFORM (title "PERFORM" + the lane)

| Knob | Value | Range | Default | What it does |
|---|---|---|---|---|
| K1 / K5 | **LANE** | 1 KICK … 8 PERC | 1 KICK | The lane to set. |
| K2 / K6 | **STATE** | PLAY / MUTE / SOLO | PLAY | Mute or solo that lane. |
| K3 / K7 | **KEYS** | OFF / ON | OFF | PERFORM KEYS: mute and solo from the keyboard. |

- **SEL**: PERFORM KEYS on / off.
- **REC (hold)**: fill while held.
- With PERFORM KEYS on: keys **1–8 mute** lanes 1–8, keys **9–16 solo** them. Press again to play the lane normally.

#### DRUM STEP (title "DRUM STEP" + the lane)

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

#### DRUM LANE (title "DRUM LANE" + the lane)

| Knob | Value | Range | Default | What it does |
|---|---|---|---|---|
| K1 / K5 | **LEVEL** | 0–127 | KICK 120, SNARE 100, CLAP 100, C-HAT 90, O-HAT 90, RIDE 80, TOM 100, PERC 95 | This lane's volume. |
| K2 / K6 | **TUNE** | −12…+12 | 0 | This lane's pitch. |
| K3 / K7 | **DECAY** | 0–127 | 127 = NATURAL | Shortens the sound. 127 = the full sample. |
| K4 / K8 | **SOUND** | AUTO, or 1–26 | AUTO | The sample for this lane. AUTO plays the genre's sound ("AUTO BD909A"). Turn back to 0 for AUTO. |

- **SEL**: next lane, and you hear it.
- **Keys 1–16** (SMK: pads) edit the lane's steps, as on DRUM STEP.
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
| **1–16** | On DRUM STEP and DRUM LANE: the selected lane's 16 steps (toggle on/off; accent with LIVE ACCENT, or SMK velocity ≥ 100). On PERFORM with PERFORM KEYS on: 1–8 mute lanes 1–8, 9–16 solo them. |
| **17–24** | Lanes 1–8: select and hear. With live REC on and playing: record the hit to the nearest step. |
| **25** | FILL while held |
| **26** | RESTORE (back to the programmed beat) |
| **27** | NEW BEAT (a generated USER beat; LOCK refuses) |

The keys work as drum keys on **DRUM STEP**, **DRUM LANE**, on **PERFORM** with PERFORM KEYS on, and on any drum page
while **live REC** is on. Everywhere else they play the 303 as normal.

**SMK-37 Elite pads on the drum pages**

| Page | Pads |
|---|---|
| DRUM STEP, DRUM LANE | The 16 pads are the lane's 16 steps (hard hit = accent). |
| Other drum pages | Pads 1–8 play lanes 1–8 (and record them with live REC on). |

Pad colours show the lane's colour: **dim = ghost, lit = hit, bright = accent, white = the drum play position**.

**Live drum recording**

1. Go to GENERATE, DRUM FX, DRUM STEP or DRUM LANE and press **REC**. The screen says "DRUM REC: LANE KEYS 17-24".
2. Press **PLAY**.
3. Play keys **17–24** (SMK: also pads 1–8). Each hit lands on the nearest step.
4. Press **REC** again to stop ("DRUM REC OFF").

### 8.6 USER beats, editing and saving

- Every 303 pattern has its own **USER** beat. PATTERN = USER n plays the beat of 303 pattern n.
- **Editing a factory beat** (on DRUM STEP, DRUM LANE or with live REC) first **copies it into USER** for the current
  303 pattern. The factory beat itself never changes.
- **CHANCE** per step works on USER beats.
- **SAVE** (twice) stores the 16 USER beats, their chances and all drum settings.
  **ONPLAY** and **PERFORM KEYS** are not saved; they are off after power-on.

### 8.7 The generative features in one place

| Feature | Where | What it does |
|---|---|---|
| NEW BEAT | SEL on GROOVE or GENERATE, key 27 | Generates a new USER beat in the chosen STYLE and DENSITY. |
| DRIFT | DRUM DRIFT (SEL) | Changes the beat every N bars or with each 303 pattern change. |
| MUTATE | DRUM DRIFT K3 / K7 | Small edits at each drift change. |
| SURPRISE | GENERATE K3 / K7 | A chance of a surprise variation at each drift change. |
| FILL | GROOVE K3 / K7 | A fill in the bar before each drift change (CHANGE must not be OFF). |
| ONPLAY | DRUM STEP K4 / K8 | A fresh beat every time you press PLAY. |
| BREAK / BUILD / DROP | REC on GROOVE | Live arrangement moves. |
| CHANCE | DRUM STEP K3 / K7 | Steps that play only sometimes. |
| LOCK | GENERATE K4 / K8 | Stops all of the above from changing the beat. |

**Drum defaults** (after a fresh start): drums ON, PATTERN ACID 1, LEVEL 90, TUNE 0, DECAY AS SET, DRIFT OFF, CHANGE OFF,
EVERY 8 BARS, MUTATE OFF, POOL 1-12, SWING 50 %, HAT BUSY AS IS, FILL AUTO, STYLE AUTO, DENSITY MID, SURPRISE 0,
LOCK OFF, DRIVE 0, DUCK 0, GATE OFF, all lanes PLAY, SOUND AUTO, lane DECAY NATURAL.

---


## 9. The pad / chord synth — SCENES

The pad is a soft chord sound that sits under the 303 and the drums. In v1.9 it no longer plays a fixed pattern of chords:
it **listens to the notes your 303 plays** and picks the chords that fit them. Change the melody (EVOLVE, ACID GEN, or
by hand) and the chords change with it. Each of the 16 patterns also has its own **scene**: a small saved seed that
decides the chord rhythm and the loop, so pattern 1 and pattern 2 do not play the same chords.

**It starts OFF.** Your 303 and drums sound exactly as they did in v1.6, v1.7 and v1.8 until you turn the pad on. With
the pad OFF the sound is bit-for-bit the same as before.

The three pad pages are at the end of the EDIT / PARA section, just after **DRUM LANE**. Press **EDIT** (SMK: PARA)
repeatedly, or turn **SELECT**, until you see **PAD HARMONY 1/3**, **PAD PLAY 2/3** or **PAD SND 3/3** (SND = sound; the
short name makes the title fit the screen).

<div class="figrow" markdown="1">
<figure><img src="manual-img/large-pad1-off.png" alt="PAD HARMONY 1/3 off"><figcaption>PAD HARMONY 1/3 in the LARGE skin, pad OFF (the default).</figcaption></figure>
<figure><img src="manual-img/large-pad1-on.png" alt="PAD HARMONY 1/3 on"><figcaption>PAD HARMONY 1/3, pad ON: LEVEL, STYLE, EVERY and CHORD.</figcaption></figure>
</div>

<div class="figrow" markdown="1">
<figure><img src="manual-img/large-pad2.png" alt="PAD PLAY 2/3"><figcaption>PAD PLAY 2/3: FEEL, HITS, CHANCE and DRIFT. SEL rolls a new scene for this pattern.</figcaption></figure>
<figure><img src="manual-img/large-pad3.png" alt="PAD SND 3/3"><figcaption>PAD SND 3/3: TONE, LFO RATE, LFO DEPTH and LOCK. SEL generates a new sound.</figcaption></figure>
</div>

### 9.1 PAD HARMONY 1/3 — which chords

Press **SEL** (SMK: SCALE) to switch the pad **ON** or **OFF**. The title shows which, and the pattern (P1–P16) whose scene is
playing. The knobs:

| Knob | FM-1 | SMK-37 | Values | What it does |
|---|---|---|---|---|
| LEVEL | K1 | K5 | 0–127 | How loud the pad is (default 80). |
| STYLE | K2 | K6 | **RIFF** / WALK / LOOP / HOLD | How the next chord is chosen (below). Default **RIFF**. |
| EVERY | K3 | K7 | 1/8, 1/4, 1/2 BAR, **1 BAR**, 2 BARS, 4 BARS | How often a new chord may start. A "bar" is one play-through of your 303 pattern. |
| CHORD | K4 | K8 | **TRIAD** / 7TH / SUS / QUARTAL | The chord shape (below). |

The chords are built from **your scale**: the key and scale come from **ACID GEN** (SCALE and ROOT, plus the TRANSPOSE
setting). A chord is a step of that scale with other scale notes stacked on it, so in a minor key you get the minor key's
own chords, and in the default MIN PENT scale you get open, pentatonic chords. The chord always has three tones.

**STYLE:**

| STYLE | What happens |
|---|---|
| **RIFF** | The pad looks at the notes the 303 plays during the chord's slot, scores every chord of the scale against them (a note on a chord tone counts, a clashing note costs), and plays the best fit. A new chord needs to win by a margin, so it does not jump about. |
| **WALK** | Like RIFF, but it always moves on, and only to a chord that sounds right after the current one (for example i goes to iv, v, bVI or bVII). It will not bounce straight back. |
| **LOOP** | A four-chord loop (such as i – bVI – III – bVII), one of eight picked by this pattern's scene. The 303 does not change it. |
| **HOLD** | One chord, the tonic of the key. |

**CHORD:** **TRIAD** (root, third, fifth of the scale), **7TH** (root, third, seventh), **SUS** (root, fourth, fifth) and
**QUARTAL** (root, fourth, seventh).

**Smooth voices.** The pad does not jump to a new chord shape. It chooses the inversion and the octave that moves each
voice the least, and a note two chords share stays in the same voice. The pad stays in the middle of the range.

### 9.2 PAD PLAY 2/3 — how the chords are played

The title says **SEL=NEW**: **SEL** (SMK: SCALE) rolls a **new scene** for the pattern you are on (a new seed: a different
chord rhythm and loop). It does not change the sound.

| Knob | FM-1 | SMK-37 | Values | What it does |
|---|---|---|---|---|
| FEEL | K1 | K5 | **PAD** / STAB / STRUM / ARP / BREATH / COMP | How the chords sound (below). Default **PAD**. This was MODE in v1.8. |
| HITS | K2 | K6 | **SCENE**, 1–16 | For COMP only: how many hits in the 16 steps. SCENE lets the scene decide (3 to 10). |
| CHANCE | K3 | K7 | 0–100 %, default 80 | For COMP only: how likely each hit is to play. |
| DRIFT | K4 | K8 | 0–100, default 0 | Slow wander: the filter moves, and the scene's seed pulls the chord choice a little away from the pure fit. 0 = no wander. |

**FEEL:**

| FEEL | What you hear |
|---|---|
| **PAD** | A held pad that fades in and sits under the line. |
| **STAB** | A short chord on each change. It rings for a moment and dies away (from a few tens of milliseconds to about half a second, set by the sound's decay). |
| **STRUM** | The three tones roll in one after another. |
| **ARP** | The chord is walked, one tone at a time, on each 16th. |
| **BREATH** | A held pad where each of the three tones swells and falls on its **own cycle** (each a little longer than the last), so the chord is always changing a little. |
| **COMP** | Chord stabs on a rhythm: a Euclidean pattern of HITS in 16 steps, turned by the scene, each hit played with probability CHANCE. The same pattern plays every time (the dice are fixed by the scene), so it grooves. |

### 9.3 PAD SND 3/3 — the sound

Press **SEL** (SMK: SCALE) to **GENERATE** a new pad sound: a new wave, detune, filter, LFO and envelope, made on the spot. If
you like one, turn **LOCK** to **SOUND**; GENERATE then says SOUND LOCKED and keeps it.

| Knob | FM-1 | SMK-37 | What it does |
|---|---|---|---|
| TONE | K1 | K5 | How bright the pad is (the filter). Default 40. |
| LFO RATE | K2 | K6 | How fast the movement is. Default 30. |
| LFO DEPTH | K3 | K7 | How much the filter and the detune move. 0 = still. Default 25. |
| LOCK | K4 | K8 | **OFF**, **SOUND** or **ALL**. |

| LOCK | What it does |
|---|---|
| **OFF** | The chords follow the 303, and SEL generates a new sound (the default). |
| **SOUND** | Keep this timbre. The chords still follow the 303. |
| **ALL** | Freeze the sound and the chord. The chord no longer follows the 303. |

### 9.4 When you press STOP

In v1.8 the pad kept sounding after STOP. In v1.9 it **fades out in under a second** and stays silent. While the sequencer is
stopped, **hold a key** and the pad blooms a chord for about a second, so you can still hear the pad.

### 9.5 PAD LINK — let the pad change with the pattern

**ACID GEN 3/3, K4 (SMK: K8) PAD LINK**, default **OFF**. When ON:

- a **new random pattern** (SEL on ACID GEN 1/2 or 2/2) also rolls a **new scene** for that pattern;
- an **evolve** (by SEL on 3/3, or by AUTO) now and then (about one in four) moves **one part** of that pattern's scene: the
  rotation, the hit count, the loop or the salt of the seed, one at a time.

With PAD LINK OFF the scenes only change when you press SEL on PAD PLAY. The chords still follow the new notes either way,
because the pad reads the playing pattern.

### 9.6 Ducking, saving and defaults

If you turn up **DUCK** on **DRUM FX**, the pad also dips under the kick, a little more than the 303 does.

**SAVE** (twice) stores the pad: on/off, all the knobs, the generated sound, the lock, PAD LINK, and the **16 scene seeds**
(save format 6). Saves from v1.8 and v1.7 load with the pad settings mapped (section 10.7); saves from v1.6 and earlier load
with the pad **OFF**. A new unit starts with the pad OFF.

**Defaults** (fresh start): pad OFF, LEVEL 80, STYLE RIFF, EVERY 1 BAR, CHORD TRIAD, FEEL PAD, HITS SCENE, CHANCE 80,
DRIFT 0, TONE 40, LFO RATE 30, LFO DEPTH 25, LOCK OFF, PAD LINK OFF. EVOLVE stays OFF until you switch it on.

USB MIDI out of the pad chords is not in this version.

### 9.7 Credits

The ideas behind SCENES come from other people's open work. The code is new, written for the HV-303 (GPL-3.0-only); none of
it is copied.
**AMB-1** (Charles Vestal, MPL-2.0): chords stacked from the scale's own notes, voice leading, a weighted walk through the
degrees, voices that breathe on unequal cycles, shared tones staying in their voice, a Euclidean pulse, and an evolve that
mutates one element of the plan. **HYP-1 and LOF-1** (GPL-3.0): the idea of choosing the chord by how well it fits the notes
of the line, and off-beat chord stabs. **Dmitri Tymoczko**: voice leading by smallest movement.
**Godfried Toussaint**: Euclidean rhythms.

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
- tempo, transpose and the ACID GEN settings
- SETUP: KEY OCTAVE, LIVE ACCENT, CLOCK, MIDI CH
- DISPLAY: SKIN (v1.6)
- the drum lane: all drum settings, the 16 USER beats and their chances (not ONPLAY or PERFORM KEYS)
- the pad / chord synth (v1.7, SCENES v1.9): on/off, all the knobs, the generated timbre, the lock, and the **16 scene seeds** (one per pattern)
- EVOLVE (v1.8): on/off, NOTES and AUTO (not the one-step undo, which is only in memory); PAD LINK (v1.9)


**Undo trick:** if you have not saved yet, switching the device off and on brings back your last save.

### 10.2 Coming from v1.3

A save from v1.3 loads with all its patterns and knobs. BASS is set to 0 (the v1.3 sound), the drums start at their
defaults and CLOCK at AUTO, BASS switched OFF. The screen shows "v1.3 SAVE: MIGRATED" once. Press SAVE twice to store
it in the new format.

### 10.3 Coming from v1.4

A save from v1.4 loads with everything as saved, but with **BASS switched OFF**: your BASS amount is kept, and you hear
the BASS 0 sound until you press SEL (SMK: SCALE) on DEVILFISH 3/3. The screen shows "v1.4 SAVE: BASS OFF" once. Press
SAVE twice to store it in the new format.

### 10.4 Coming from v1.5

A save from v1.5 loads with everything as saved. The screen starts in the **CLASSIC** skin, the look you had in
v1.5. To use the new LARGE skin, go to DISPLAY (press LFO / NOTE REPEAT three times), turn K1 (SMK: K5) to LARGE
and press SAVE twice. Saves from v1.4 and v1.3 also start in CLASSIC. The pad is **OFF**.

### 10.5 Coming from v1.6

A save from v1.6 loads with everything as saved, including the screen skin. The **pad starts OFF**. Turn it on on
PAD HARMONY 1/3 if you want it, then press SAVE twice to store it in the new format.

### 10.6 Coming from v1.7

A save from v1.7 loads with everything as saved, including the pad (its settings are mapped to the v1.9 names, section 10.7). **EVOLVE starts OFF** and AUTO is OFF, so SEL on
ACID GEN still does a full random generate, as in v1.7. Turn EVOLVE on on page 3/3 when you want it, then press SAVE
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
Saves from v1.7 map the same way; saves from v1.6 and earlier start with the pad at its defaults (OFF).

---


## 11. MIDI and Cubase clock

### 11.1 MIDI in

| | FM-1 | SMK-37 Elite |
|---|---|---|
| Notes and clock in | USB and TRS MIDI jack | USB |

- **Notes:** when stopped, MIDI notes play the 303 live (legato = slide). When playing, they transpose the pattern.
  MIDI note 48 = middle C.
- **Accent:** velocity 100 or more (or LIVE ACCENT on).
- **Channel:** set **MIDI CH** in SETUP (OMNI = all channels).

### 11.2 CLOCK modes (SETUP, K3 / K7)

| Mode | What it does |
|---|---|
| **AUTO** (default) | Follows MIDI clock when one is running. If the clock stops for 0.5 s while playing, the device carries on at the last tempo on its own clock. Without clock, PLAY works as normal. |
| **EXT** | Waits for MIDI clock. PLAY waits for the host. SYSTEM shows "EXT: WAITING" when no clock comes. |
| **INT** | Ignores MIDI clock and uses TEMPO. MIDI Start / Continue / Stop still start and stop the sequencer. |

While following a clock:

- The panel's TEMPO knob is replaced by a red **EXT**, and page titles end in **EXT**.
- **Start** = play from step 1. **Continue** = play from the song position. **Stop** = stop.
- Both the 303 and the drums follow.

<figure class="small"><img src="manual-img/ext-panel.png" alt="EXT on the panel"><figcaption>Following MIDI clock: a red EXT replaces the TEMPO knob.</figcaption></figure>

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
Turn up MASTER (SMK: K1) and VOLUME (303 PANEL 2/2). For drums: check DRUMS is ON, LEVEL is up, and no lane is muted
or soloed on PERFORM.

**I press PLAY and nothing starts.**
CLOCK is probably on **EXT** and no MIDI clock is coming in (SYSTEM shows "EXT: WAITING"). Start your DAW or set CLOCK
to AUTO or INT.

**The keys transpose instead of playing notes.**
The sequencer is running. Stop it to play the 303 live.

**The keys play drums instead of the 303.**
You are on DRUM STEP or DRUM LANE, PERFORM KEYS is on, or live drum REC is on. Leave the drum pages, or switch these off.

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

**I pressed SEL on ACID GEN and lost my pattern.**
SEL on 1/2 or 2/2 overwrites the current pattern with a new random one. If you saved it before, switch off and on to
get the saved version back. On **3/3**, with EVOLVE on, SEL only moves a few notes; press **REC** (SMK: SEQ REC) on
that page to take the last change back.

**NEW BEAT says "GENERATE LOCKED".**
LOCK is ON on the GENERATE page. Turn it off.

**The drums never change, even with DRIFT on.**
Set CHANGE to NEXT, RANDOM or GEN, and check that LOCK is OFF.

**Cubase restarts the pattern from step 1 every time.**
Turn **Always Send Start Message** off in Project Synchronization Setup.

**The panel shows a red EXT instead of the TEMPO knob, and TEMPO has no effect.**
The device is following MIDI clock. Change the tempo in your DAW, or set CLOCK to INT.

**The BASS knob does nothing.**
BASS is switched OFF: the cell reads "OFF" and the amount. Press SEL (SMK: SCALE) on DEVILFISH 3/3. A save from v1.4
loads with BASS OFF.

**The sound distorts with high RESONANCE and BASS.**
BASS adds a lot of low end. Lower VOLUME or MASTER, or use less BASS.

**The 303 and drums together sound squashed.**
Lower the drum LEVEL a little (for example to 80), or lower the 303 VOLUME.

**SYSTEM shows "1 CORE LATE".**
The drums moved to the main core. Everything keeps playing. Switch off and on to use both cores again.

**SMK-37: a fader does nothing.**
Faders act only when moved. Check FADER BANK: bank 1 is CUTOFF, RESONANCE, ENV MOD, DECAY. Bank 2 is ACCENT, TUNING,
TEMPO, VOLUME.

**SMK-37: the screen says K1 PITCH but K1 changes the volume.**
On the SMK the value knobs are K5–K8. K1 is MASTER.

**After the update the screen still has the small v1.5 look.**
Your save is from v1.5 or earlier, so the device keeps the CLASSIC skin. Choose LARGE on DISPLAY (LFO / NOTE REPEAT
three times, K1 / K5) and press SAVE twice. A new unit starts in LARGE.

**I want the old screen back.**
DISPLAY → SKIN = CLASSIC, then SAVE twice.

**The device starts with no sound, only the updater.**
OCT− was held at power-on. Switch off and on without holding it.


**I don't hear the pad.**
The pad starts **OFF**. Press EDIT / PARA until you pass DRUM LANE and reach PAD HARMONY 1/3, then press SEL (SMK: SCALE) to
turn it on, and press PLAY. Turn LEVEL up if it is still quiet. SEL on PAD SND 3/3 picks a new sound. The pad is silent when the
sequencer is stopped (v1.9); hold a key for a moment and it blooms a chord.

**My old save has no pad sound after the update.**
Saves from v1.6 and earlier load with the pad OFF, so your 303 and drums sound as they did. A v1.7 or v1.8 save loads with its pad settings mapped (section 10.7). Turn the pad on when you
want it, then SAVE twice.

**The screen said "v1.3 SAVE: MIGRATED".**
Your v1.3 save was loaded into v1.9. Press SAVE twice to keep it in the new format.

**EVOLVE did nothing when I pressed SEL.**
EVOLVE starts **OFF**. Go to **ACID GEN 3/3**, turn EVOLVE to ON, then press SEL. On pages 1/2 and 2/2, SEL is always
the full random generate, even if EVOLVE is on.

**The evolve waited until the pattern finished.**
That is normal while playing. Stop the sequencer and SEL on 3/3 changes the melody at once.

**My old save has EVOLVE off after the update.**
Saves from v1.7 and earlier always load with EVOLVE off, so your patterns play as they did. Turn it on when you want
it, then SAVE twice.

---

<div class="cheat" markdown="1">

## 14. Cheat sheet

<div class="cheat-grid" markdown="1">
<div markdown="1">

**Buttons**

| Job | FM-1 | SMK-37 |
|---|---|---|
| 303 panel | HOME | PATCH / KNOB BANK |
| Drums and pad | EDIT | PARA |
| Tempo, length | ENV | CHORD |
| Step edit | SEQ | SEQ |
| Acid gen | ARP | ARP |
| DEVILFISH FX | FX | FX |
| Model | GLO | GLOBE |
| Setup, system, display | LFO | NOTE REPEAT |
| Action | SEL | SCALE |
| Play / stop | PLAY | SEQ PLAY |
| Record | REC | SEQ REC |
| Save (×2 in 3 s) | SAVE | BT |
| Octave | OCT−/+ | OCTAVE−/+ |

**Knobs**

| Job | FM-1 | SMK-37 |
|---|---|---|
| Values 1–4 | K1–K4 | K5–K8 |
| Next page / cursor | SELECT | K2, < > |
| Transpose | ALGORITHM | K3 |
| Pattern 1–16 | PRESETS | K4 |
| Output | MASTER | K1 |

**Keys:** stopped = play · playing = transpose · legato = slide

</div>
<div markdown="1">

**Pages (values 1 · 2 · 3 · 4)**

| Page | Values |
|---|---|
| PANEL 1/2 | CUTOFF · RESO · ENV MOD · DECAY |
| PANEL 2/2 | ACCENT · TUNING · WAVE · VOLUME |
| SEQUENCER | TEMPO · STEPS · TRIPLET · PATTERN |
| STEP EDIT | PITCH · NOTE/TIE/REST · ACC · SLIDE |
| ACID GEN 1/2 | SCALE · ROOT · DENSITY · OCTAVES |
| ACID GEN 2/2 | ACCENTS · SLIDES · TIES · LENGTH |
| ACID GEN 3/3 | EVOLVE · NOTES · AUTO · — (SEL = evolve or generate, REC = undo) |
| DF 1/3 | OVERDRIVE · FILT TRACK · SOFT ATK · SLIDE TIME |
| DF 2/3 | NORM DEC · ACC DEC · SWEEP · MUFFLER |
| DF 3/3 | ACC SW/HI RES · MODEL · **BASS** · — (SEL = BASS on/off) |
| SETUP | KEY OCT · LIVE ACC · CLOCK · MIDI CH |
| SYSTEM | CPU 0 · CPU 1 · CORES · CLOCK IN |
| DISPLAY | SKIN (CLASSIC / LARGE) · — · — · — |
| DRUMS | PATTERN · LEVEL · TUNE · DECAY |
| DRUM DRIFT | CHANGE · EVERY · MUTATE · POOL |
| GROOVE | SWING · HAT BUSY · FILL · — |
| GENERATE | STYLE · DENSITY · SURPRISE · LOCK |
| DRUM FX | DRIVE · DUCK · GATE · — |
| PERFORM | LANE · STATE · KEYS · — |
| DRUM STEP | LANE · STEP · CHANCE · ONPLAY |
| DRUM LANE | LEVEL · TUNE · DECAY · SOUND |
| PAD HARMONY 1/3 | LEVEL · STYLE · EVERY · CHORD (SEL = on/off) |
| PAD PLAY 2/3 | FEEL · HITS · CHANCE · DRIFT (SEL = new scene) |
| PAD SND 3/3 | TONE · LFO RATE · LFO DEPTH · LOCK (SEL = new sound) |
| ACID GEN 3/3 | EVOLVE · NOTES · AUTO · PAD LINK |

**SEL:** STEP = note/rest · ACID GEN 1/2 and 2/2 = new pattern · ACID GEN 3/3 = evolve (or new pattern if EVOLVE is off) · DF 3/3 = BASS on/off · DRUMS = on/off · DRIFT = on/off · GROOVE, GENERATE = new beat ·
PERFORM = keys · DRUM STEP = cycle step · DRUM LANE = next lane · PAD HARMONY = pad on/off · PAD PLAY = new scene · PAD SND = new pad sound

**REC (drums):** DRUMS, PERFORM = fill (hold) · DRIFT = restore · GROOVE = break → build, hold = drop · others = live REC

**Drum keys:** 1–16 steps / mute+solo · 17–24 lanes · 25 fill · 26 restore · 27 new beat

**Cubase:** Destinations → tick port · Follows Project Position ON · Always Send Start OFF · CLOCK AUTO

**Quick moves**

| To … | Do this |
|---|---|
| Step-record a line | REC → keys (SEL = rest, SEQ = tie) → REC |
| New acid line | ARP → SEL |
| New drum beat | EDIT → GENERATE → SEL |
| Drums on / off | EDIT → DRUMS → SEL |
| Pad on / off | EDIT → PAD HARMONY 1/3 → SEL |
| New pad scene | EDIT → PAD PLAY 2/3 → SEL |
| New pad sound | EDIT → PAD SND 3/3 → SEL |
| Accent live | FM-1: LIVE ACCENT · SMK: play hard |
| Save everything | SAVE, SAVE (within 3 s) |
| Big or small screen text | LFO ×3 → DISPLAY → K1 (SMK: K5) → SAVE ×2 |

</div>
</div>

</div>
