# HV-303

HV-303 — TB-303 circuit-modelled standalone firmware for the M-VAVE FM-1 and SMK-37 Elite by Hans Volt. Original 303 and Devil Fish modes, 808/909 drums, ACID GEN with EVOLVE, pad/chord synth, MIDI clock sync.

<p>
<img src="docs/screenshots/fm1-large-home.png" alt="HV-303 LARGE skin, ORIGINAL mode, 303 PANEL 1/2" width="360">
<img src="docs/screenshots/fm1-large-devilfish-home.png" alt="HV-303 LARGE skin, DEVILFISH mode, 303 PANEL 1/2" width="360">
</p>

## Identity and testing

- Package identities: **FM-1_3030** (M-VAVE FM-1) and **SMK-37 Elite_3030** (M-VAVE SMK-37 Elite). These are two separate builds. Never flash one device's package on the other.
- Current release: **v1.8-3030** (27 November 2026).
- Host tests for this release all pass. **This exact package has not been flashed or played on a real FM-1 or SMK-37 Elite.**
- **This is a test build.** Use a spare unit and flash at your own risk. There is no warranty.

## Features

HV-303 turns the keyboard into a TB-303-style bass line machine.

- **303 bass:** a circuit-modelled monophonic 303 voice with two models, **ORIGINAL** and **DEVILFISH**, switched with GLO (SMK: GLOBE). Accent, slide, and a BASS compensation you can turn on or off.
- **Sequencer:** 16 patterns, step edit, and step record. Notes, ties and rests, with accent and slide.
- **ACID GEN:** press SEL (SMK: SCALE) on pages 1/2 or 2/2 for a brand-new random acid pattern. That full-random generate is unchanged in v1.8.
- **EVOLVE (v1.8):** an extra page, ACID GEN 3/3, for a slow change to the melody. It is always **OFF** until you switch it on. With it on, a few notes move to a neighbouring note in your scale and the rhythm stays put. AUTO can take that small step every 4, 8 or 16 bars. The change waits for the end of the pattern while you are playing. REC on that page only undoes the last change.
- **Drums:** an 8-lane drum machine with Hans Volt's own TR-808 and TR-909 recordings, in ACID, HOUSE, TECHNO and TRANCE.
- **Pad / chord synth (v1.7):** a six-oscillator pad that follows the 303 pattern to fill out the track. Off by default. You can generate a new sound, lock the sound and change only the notes, and use PAD, STAB, STRUM or ARP modes, including a 4-bar chord progression. The kick can duck the pad.
- **MIDI clock:** INT, EXT or AUTO (default AUTO). A red EXT shows on the screen when the unit is following an external clock.
- **Two screen looks:** **LARGE** (big silver knobs; a freshly flashed unit starts here) and **CLASSIC** (the original small-text HV-303 panel). Choose one on the DISPLAY page (SETUP 3/3: LFO three times, or NOTE REPEAT on the SMK-37 Elite, then K1, or K5 on the SMK). A unit with a save from v1.5 or earlier keeps CLASSIC until you change it. Press SAVE twice to keep the choice after power-off.

The FM-1 and SMK-37 Elite builds work the same way. Only some button names and knob numbers differ (see the manual).

## How to flash

1. Download the **.html flash page for your device** from the [latest release](https://github.com/HanzVolt/HV-303/releases/tag/v1.8-3030):
   - FM-1: `TB303-Flash-FM1-3030-v1.8-20261127.html`
   - SMK-37 Elite: `TB303-Flash-SMK37-Elite-3030-v1.8-20261127.html`
2. Open that page in desktop **Chrome or Edge** (Firefox and Safari are refused). The page already contains the complete package; it does not need a server or the internet.
3. Connect your **spare** unit with a USB data cable, directly, with no hub. Close DAWs, M-UPGRADE and every other MIDI app or tab.
4. Wait for the page's 23 offline simulations to pass. Tick the box confirming the spare unit, press the flash button, and allow MIDI SysEx when the browser asks. Select the spare MIDI target, then press the same button again to flash.
5. Keep the cable connected and the page open until the device returns and reports its identity: **FM-1_3030** or **SMK-37 Elite_3030**.

You can also install the matching `.fwsc` file from the same release. The firmware bytes in the flash page are the same as in that file.

Flashing replaces the firmware. An interruption can leave the unit in update mode. Use a spare device. Do not write an FM-1 package to an SMK, or an SMK package to an FM-1 (or to an SMK-37 Pro). On the SMK-37 Elite, do not use M-VAVE's own update loader with this package; use the HTML flash page, which stages the package's own loader.

The user manual is in the same release: `TB303-3030-v1.8-Manual.pdf`. EVOLVE is in section 5.1.

