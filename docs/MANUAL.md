<div class="cover" markdown="1">

# HV-303 / TB-303 firmware

<p class="cover-sub">Circuit-modelled acid bass line with an 808/909 drum lane and GHOST, a generative pad</p>

<p class="cover-ver">User manual · firmware v2.1.1-3030</p>

<p class="cover-dev"><b>M-VAVE FM-1</b> (build FM-1_3030) &nbsp;·&nbsp; <b>M-VAVE SMK-37 Elite</b> (build SMK-37 Elite_3030)</p>

<p class="cover-by">Firmware by Hans Volt</p>

</div>

## Contents

1. [Before you start](#1-before-you-start)
2. [Quick start](#2-quick-start)
3. [The sound](#3-the-sound)
4. [The sequencer and step editing](#4-the-sequencer-and-step-editing)
5. [ACID GEN: the pattern generator](#5-acid-gen-the-pattern-generator)
6. [The FX pages (DEVILFISH, DELAY, REVERB, 303 EQ)](#6-the-fx-pages-devilfish-delay-reverb-303-eq)
7. [SETUP, SYSTEM and DISPLAY](#7-setup-system-and-display)
8. [The drum lane](#8-the-drum-lane)
9. [GHOST — the generative pad (v2.1)](#9-ghost--the-generative-pad-v21)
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
out the track, (v1.8) EVOLVE, a slow change to the melody, (v1.9) SCENES, a pad that played chords chosen from your own bass line, (v2.0) a **303 EQ**, a tempo-synced **delay** and a **reverb**, and (v2.1) **GHOST**, a generative pad that listens to the 303 and replaces SCENES.

**What changed in v2.1.1:** Fixed a faint tone that kept sounding after accented notes. In v1.8 to v2.1 the accent sweep capacitor in the 303 model stopped draining a little above zero, so after STOP the voice stayed about 0.7 % open and its oscillator leaked through, a steady tone at the pitch of the last note (about −54 dBFS with the default pattern, louder with delay, reverb or EQ on). It now drains to zero: on the host model the output is a steady line within 0.11 s of STOP (about 6.4 s with strong delay and reverb). Nothing else in the sound changed. A small steady DC offset can remain after playing; it is not a tone.

There are two builds, one for each keyboard. They work the same way. Only some button names and knob numbers differ.

| | M-VAVE FM-1 | M-VAVE SMK-37 Elite |
|---|---|---|
| Build | FM-1_3030 | SMK-37 Elite_3030 |
| Keys | 27 keys | 37 keys (the 303's three octaves, C to C) |
| Faders and pads | none | 4 faders, 16 pads |
| MIDI in | USB and TRS jack | USB |

> **Flashing:** use the flash page for your device in `release/fm1/` or `release/smk37/`
> (HV-303-Flash-…-v2.1.1.html; the older-style TB303-Flash-…-v2.1.1-….html page is there too and does the same job).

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
| FX / FX | DEVILFISH 1/3, 2/3, 3/3, **DELAY**, **REVERB**, **303 EQ 1/3, 2/3, 3/3** (v2.0) |
| LFO / NOTE REPEAT | SETUP, SYSTEM, DISPLAY |
| EDIT / PARA | DRUMS, DRUM DRIFT, GROOVE, GENERATE, DRUM FX, PERFORM, DRUM STEP, DRUM LANE, **GHOST PLAY**, **TIME**, **FATE**, **VOICE** (FM-1: 1/4–4/4; SMK-37 Elite also **SPACE 5/6** and **SCENE 6/6**) (v2.1, replacing the v1.9 SCENES pad pages) |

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

### 2.6 Add GHOST under the bass (v2.1)

GHOST is a generative pad. It is **off** until you turn it on. It listens to the notes your 303 plays and picks its own
chords in the key of ACID GEN, so the track sounds fuller and keeps moving.

1. Press **EDIT** (SMK: PARA) and keep pressing it (or turn **SELECT**) until you pass **DRUM LANE** and reach **GHOST PLAY 1/4** (SMK: 1/6).
2. Press **SEL** (SMK: SCALE) to switch GHOST **ON**. The title shows **OFF**, or the chord it is playing.
3. Press **PLAY**. You should hear GHOST under the bass and drums. It fades out after STOP.
4. On **GHOST TIME 2/4**, press **SEL** to **FREEZE** the chord you like (again to let it move).
5. On **GHOST FATE 3/4**, press **SEL** for a **new seed** (GHOST plays this pattern a different way); on **GHOST VOICE 4/4**, **SEL** **mutates** it a little.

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

**Full random is unchanged.** On pages **1/2** and **2/2**, SEL still writes a brand-new pattern at once, even if EVOLVE
is on. That change does not wait for the pattern end.

**AUTO** is the hands-free version of the same small change. A "bar" here is one play-through of your 303 pattern (so a
12-step pattern counts as one bar), not a fixed 16-step drum bar. AUTO also waits for the pattern end.

**REC** on **this page only** takes back one step (the screen says **MELODY RESTORED**). Press again and it says
**NOTHING TO UNDO**. If an evolve is waiting for the pattern end, REC cancels it at once. On every other page, REC
still starts step record, as before.

Undo is only kept in memory. It is cleared when you change pattern slot, load a save, or switch the device off.

---

## 6. The FX pages (DEVILFISH, DELAY, REVERB, 303 EQ)

Press **FX**. Eight pages: DEVILFISH 1/3, 2/3, 3/3, then (v2.0) **DELAY**, **REVERB** and **303 EQ 1/3, 2/3, 3/3**
(section 6.1). Press FX again, or turn SELECT, for the next page. DEVILFISH 1/3 and 2/3 only act in **DEVILFISH** mode:
in ORIGINAL their title ends in "OFF". Press **GLO** (SMK: GLOBE) to hear them.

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

### 6.1 DELAY, REVERB and the 303 EQ (v2.0)

The signal path: **303 → 303 EQ → (drum DUCK / GATE) → DELAY → REVERB**. The pad goes only to the reverb (its
PAD SEND), never to the delay. The **drums stay dry**. All three start **off**: delay MIX 0, both reverb sends 0 and
every EQ band at 0 dB. While they are off the sound is exactly v1.9.1's, bit for bit (apart from the v2.1.1 fix below). A page's title ends in "OFF"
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
<figure><img src="manual-img/large-eq1.png" alt="303 EQ 1/3"><figcaption>303 EQ 1/3: 31, 62, 125, 250 Hz.</figcaption></figure>
<figure><img src="manual-img/large-eq3.png" alt="303 EQ 3/3"><figcaption>303 EQ 3/3: 8 and 16 kHz, EQ ON / OFF.</figcaption></figure>
</div>

| Page | K1 (SMK: K5) | K2 (K6) | K3 (K7) | K4 (K8) |
|---|---|---|---|---|
| 303 EQ 1/3 | 31 HZ | 62 HZ | 125 HZ | 250 HZ |
| 303 EQ 2/3 | 500 HZ | 1 KHZ | 2 KHZ | 4 KHZ |
| 303 EQ 3/3 | 8 KHZ | 16 KHZ | **EQ** ON / OFF | — |

Each band is −12 to +12 dB in 1 dB steps, default 0 DB. The middle eight are one-octave bells at the standard (ISO)
centres; 31 Hz is a low shelf and 16 kHz a high shelf. **EQ OFF** bypasses all ten and keeps your settings, to compare.
A band at 0 dB costs nothing. Boosting many bands at once can make the 303 louder: the output limiter keeps it from
clipping, so turn VOLUME down a little if it starts to squash.

DELAY, REVERB and the EQ are saved with SAVE (section 10). The EQ follows the design of the FORM firmware's 10-band EQ
(Hans Volt, GPL-3.0).

---

## 7. SETUP, SYSTEM and DISPLAY

Press **LFO** (SMK: NOTE REPEAT). Press again for SYSTEM, and a third time for DISPLAY.

### 7.1 SETUP (title "SETUP v2.1.1-3030")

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


## 9. GHOST — the generative pad (v2.1)

GHOST is a pad that **listens to your 303 and decides for itself** what to play under it. It replaces the SCENES pad of
v1.9 / v2.0. Every chord slot it looks at the notes the 303 is about to play, scores every chord of your scale against
them, against its own MOOD and against a seeded random wish, and moves to the winner with the least movement of the
voices. A looping random pattern (FATE) adds a plucked LINE and rhythmic stabs (PULSE), and up to eight voices breathe in
and out on loops of different lengths, so the pad keeps changing without you touching it.

**It starts OFF.** With GHOST OFF the 303, the drums, the delay, the reverb, the EQ and the sequencer give exactly the same
sound as v2.0, bit for bit (checked on the host model), apart from the v2.1.1 fix: after an accented note the 303 now falls silent after STOP.

The GHOST pages are at the end of the EDIT / PARA section, just after **DRUM LANE**. Press **EDIT** (SMK: PARA) repeatedly,
or turn **SELECT**, until you see **GHOST PLAY**. The two builds differ here:

| | M-VAVE FM-1 | M-VAVE SMK-37 Elite |
|---|---|---|
| Pages | 4: PLAY, TIME, FATE, VOICE | 6: PLAY, TIME, FATE, VOICE, **SPACE**, **SCENE** |
| Knobs | K1–K4 | K5–K8 (the four page knobs; K1–K4 stay MASTER, SELECT, ALGORITHM, PRESETS) |
| Page button | SEL | SCALE |
| Extras | — | ENSEMBLE (chorus), GRAIN (granular FREEZE), MIDI OUT, scenes A / B with MORPH |

The SMK-37 Elite has the same four page knobs as on every other page, so its extra controls are two more pages, not
more knobs on the same page.

<div class="figrow" markdown="1">
<figure><img src="manual-img/ghost1-off.png" alt="GHOST PLAY 1/4 off"><figcaption>GHOST PLAY 1/4 in the LARGE skin, GHOST OFF (the default). SEL turns it on.</figcaption></figure>
<figure><img src="manual-img/ghost1-on.png" alt="GHOST PLAY 1/4 on, playing"><figcaption>GHOST ON and playing: the title shows the chord GHOST is playing (here G sus 7).</figcaption></figure>
</div>

<div class="figrow" markdown="1">
<figure><img src="manual-img/ghost2.png" alt="GHOST TIME 2/4"><figcaption>GHOST TIME 2/4: EVERY, VOICES, SPREAD, LOOPS. SEL = FREEZE.</figcaption></figure>
<figure><img src="manual-img/ghost2-frozen.png" alt="GHOST 2/4 FROZEN"><figcaption>FREEZE on: the title says FROZEN and the chord stays.</figcaption></figure>
</div>

<div class="figrow" markdown="1">
<figure><img src="manual-img/ghost3.png" alt="GHOST FATE 3/4"><figcaption>GHOST FATE 3/4: LINE, LOCK, LENGTH, PULSE. SEL = a new seed.</figcaption></figure>
<figure><img src="manual-img/ghost4.png" alt="GHOST VOICE 4/4"><figcaption>GHOST VOICE 4/4: TONE, SHAPE, MOTION, TIDE. SEL = mutate.</figcaption></figure>
</div>

When the title is too long for the screen together with the pattern number, the word GHOST is left out
(for example "TIME 2/4 SEL=FRZ P1"). On the SMK-37 Elite the page numbers read 1/6 to 6/6.

### 9.1 GHOST PLAY 1/4 — what it plays

Press **SEL** (SMK: SCALE) to switch GHOST **ON** or **OFF** (the screen says GHOST ON / GHOST OFF). While GHOST is on, the
title shows the chord it is playing: for example **GHOST 1/4 A-7** (A minor seventh), **C** (C major), **DSUS** or **FMA9**.

| Knob | FM-1 | SMK-37 | Values | Default | What it does |
|---|---|---|---|---|---|
| LEVEL | K1 | K5 | 0–127 | 80 | How loud GHOST is. |
| MOOD | K2 | K6 | **HOME** / WANDER / DARK / FLOAT | HOME | Which chord moves it likes. HOME comes back to the home chord (cadences); WANDER goes anywhere but where it is; DARK leans to the flat sixth, flat seventh and fourth; FLOAT moves a third away. |
| FOLLOW | K3 | K7 | 0–100 % | 70 % | How much it listens to the 303. 100 %: the chord the 303's notes fit best (accents and downbeats count more). 0 %: MOOD and the seed decide alone. |
| COLOR | K4 | K8 | TRIAD / **7TH** / 9TH / SUS / QUARTAL / CLOUD | 7TH | The kind of chord: stacked scale steps (3 to 7 different notes). CLOUD is a wide, open stack. |

The chords are built from **your scale**: key and scale come from **ACID GEN** (SCALE and ROOT, plus TRANSPOSE), so GHOST
is always in the same key as the 303.

### 9.2 GHOST TIME 2/4 — when and how wide

| Knob | FM-1 | SMK-37 | Values | Default | What it does |
|---|---|---|---|---|---|
| EVERY | K1 | K5 | 1/8T … **1 BAR** … 4 BARS | 1 BAR | How often GHOST may move to a new chord (the same 12 values as before, triplets and dotted included). A "bar" is one play-through of your 303 pattern. It only moves when the new chord wins clearly. |
| VOICES | K2 | K6 | 3–8 | 6 | How many voices play the chord. The lowest is always the chord's root, in the bass. |
| SPREAD | K3 | K7 | 0–127 | 40 | Close (0) to wide (127) voicing. The top voice never goes above E6; with many voices and a wide spread GHOST closes the voicing up to stay under it. |
| LOOPS | K4 | K8 | TIGHT / EVEN / ODD / **PRIME** | PRIME | Each voice swells and fades on its own loop. The loop lengths (in steps) are close together (TIGHT), even, odd, or prime numbers (PRIME), so the voices rarely line up again, like Brian Eno's tape loops. |

**SEL = FREEZE.** The chord, the voices and the line stop changing (title **GHOST 2/4 FROZEN**). Press SEL again to let it
move (GHOST MOVES). Frozen, GHOST also keeps sounding after STOP, as a drone, until you press SEL again or turn it off.

### 9.3 GHOST FATE 3/4 — the line and the pulse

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

### 9.4 GHOST VOICE 4/4 — the sound

| Knob | FM-1 | SMK-37 | Values | Default | What it does |
|---|---|---|---|---|---|
| TONE | K1 | K5 | 0–127 | 40 | Dark to bright (a soft low-pass filter). Accented 303 notes brighten it for a moment; how much follows FOLLOW. |
| SHAPE | K2 | K6 | **SAW** / WIDE / PULSE / SOFT | SAW | The oscillators: two per voice. WIDE detunes them more. |
| MOTION | K3 | K7 | 0–127 | 30 | A sweep of the tone. Higher MOTION sweeps deeper and faster: from about 12 s per cycle to about 2 s. 0 = no sweep. |
| TIDE | K4 | K8 | 0–127 | 25 | A very slow ebb and flow (about 3 minutes a cycle) that darkens the tone by up to half at its low point. 0 = off. |

**SEL = MUTATE.** One bit of the pattern's seed changes (GHOST MUTATED): the same character, a little different.

### 9.5 SMK-37 Elite: GHOST SPACE 5/6 and GHOST SCENE 6/6

<div class="figrow" markdown="1">
<figure><img src="manual-img/ghost-smk-5.png" alt="GHOST SPACE 5/6"><figcaption>SMK-37 Elite, GHOST SPACE 5/6: ENSEMBLE, GRAIN, MIDI OUT. SEL = FREEZE.</figcaption></figure>
<figure><img src="manual-img/ghost-smk-6.png" alt="GHOST SCENE 6/6"><figcaption>SMK-37 Elite, GHOST SCENE 6/6: EDIT (A / B) and MORPH. SEL copies the scene.</figcaption></figure>
</div>

**GHOST SPACE 5/6**

| Knob | SMK-37 | Values | Default | What it does |
|---|---|---|---|---|
| ENSEMBLE | K5 | 0–127 | 0 | A slow two-voice chorus on GHOST. 0 = off. |
| GRAIN | K6 | 0–127 | 0 | How FREEZE sounds. 0: the frozen chord keeps playing. Higher: FREEZE plays overlapping grains of the last 0.37 s of GHOST instead. |
| MIDI OUT | K7 | **OFF** / 1–16 | OFF | Sends GHOST's chord (and LINE notes) as MIDI notes on this channel over USB, so a DAW or another synth can play along. Notes are only sent while GHOST sounds; every note gets its note-off when GHOST stops, is turned off or the channel changes. |

**SEL = FREEZE** (the same as on GHOST TIME 2/6).

**GHOST SCENE 6/6 — two scenes and a MORPH**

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

**PAD LINK** is on **ACID GEN 3/3** (K4, SMK: K8), OFF by default. When it is ON, a new acid pattern gives that pattern a
new GHOST seed, and about one evolve in four mutates it, so GHOST changes along with the melody.

### 9.8 Mixing, CPU, saving and defaults

- GHOST goes into the mix after the 303. The drum kick ducks it a little (DRUM FX, DUCK), as before.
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
- tempo, transpose and the ACID GEN settings
- SETUP: KEY OCTAVE, LIVE ACCENT, CLOCK, MIDI CH
- DISPLAY: SKIN (v1.6)
- the drum lane: all drum settings, the 16 USER beats and their chances (not ONPLAY or PERFORM KEYS)
- GHOST (v2.1): on/off, every knob on its pages, the **16 seeds** (one per pattern) and, on the SMK-37 Elite, scene B, SPACE and SCENE
- EVOLVE (v1.8): on/off, NOTES and AUTO (not the one-step undo, which is only in memory); PAD LINK (v1.9)
- DELAY, REVERB and the 303 EQ (v2.0): every value and EQ ON / OFF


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


**I don't hear GHOST (the pad).**
GHOST starts **OFF**. Press EDIT / PARA until you pass DRUM LANE and reach GHOST PLAY 1/4 (SMK: 1/6), then press SEL (SMK: SCALE) to
turn it on, and press PLAY. Turn LEVEL up if it is still quiet, and TONE up if it is too dark. GHOST fades out after STOP unless it is
frozen; while stopped, play a key and it blooms a chord for about a second.

**My old save has no pad sound after the update.**
Saves from v1.6 and earlier load with the pad OFF, so your 303 and drums sound as they did. A v1.7 to v2.0 save loads with its pad settings mapped to GHOST
(sections 10.7 and 10.9); a pad that was ON now plays GHOST, which sounds different from the old pad. Turn GHOST on when you want it, then SAVE twice.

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
| DEVILFISH, DELAY, REVERB, 303 EQ | FX | FX |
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
| GHOST PLAY 1/4 | LEVEL · MOOD · FOLLOW · COLOR (SEL = on/off) |
| GHOST TIME 2/4 | EVERY · VOICES · SPREAD · LOOPS (SEL = freeze) |
| GHOST FATE 3/4 | LINE · LOCK · LENGTH · PULSE (SEL = new seed) |
| GHOST VOICE 4/4 | TONE · SHAPE · MOTION · TIDE (SEL = mutate) |
| GHOST SPACE 5/6 (SMK) | ENSEMBLE · GRAIN · MIDI OUT · — (SEL = freeze) |
| GHOST SCENE 6/6 (SMK) | EDIT A/B · MORPH · — · — (SEL = copy scene) |
| ACID GEN 3/3 | EVOLVE · NOTES · AUTO · PAD LINK |

**SEL:** STEP = note/rest · ACID GEN 1/2 and 2/2 = new pattern · ACID GEN 3/3 = evolve (or new pattern if EVOLVE is off) · DF 3/3 = BASS on/off · DRUMS = on/off · DRIFT = on/off · GROOVE, GENERATE = new beat ·
PERFORM = keys · DRUM STEP = cycle step · DRUM LANE = next lane · GHOST PLAY = on/off · GHOST TIME, SPACE = freeze · GHOST FATE = new seed · GHOST VOICE = mutate · GHOST SCENE = copy scene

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
| GHOST on / off | EDIT → GHOST PLAY → SEL |
| Freeze GHOST | EDIT → GHOST TIME → SEL |
| New GHOST seed | EDIT → GHOST FATE → SEL |
| Accent live | FM-1: LIVE ACCENT · SMK: play hard |
| Save everything | SAVE, SAVE (within 3 s) |
| Big or small screen text | LFO ×3 → DISPLAY → K1 (SMK: K5) → SAVE ×2 |

</div>
</div>

</div>
