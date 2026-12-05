# HV-303 90s Acid Dream Box

HV-303 90s Acid Dream Box — TB-303 circuit-modelled standalone firmware for the M-VAVE FM-1 and SMK-37 Elite by Hanz Volt. Original 303 and Devil Fish modes, 808/909 drums, ACID GEN with EVOLVE, GHOST generative pad, a 303 delay and reverb, a 10-band 303 EQ, LIVE and RADIO, MIDI clock sync.

<p>
<img src="docs/screenshots/fm1-large-home.png" alt="HV-303 LARGE skin, ORIGINAL mode, 303 PANEL 1/2" width="360">
<img src="docs/screenshots/fm1-large-devilfish-home.png" alt="HV-303 LARGE skin, DEVILFISH mode, 303 PANEL 1/2" width="360">
</p>

## Identity and testing

- Package identities: **FM-1_3030** (M-VAVE FM-1) and **SMK-37 Elite_3030** (M-VAVE SMK-37 Elite). These are two separate builds. Never flash one device's package on the other.
- Current release: **v2.2.5-3030**. It follows v2.2.4-3030, which stays published as it was (v2.2.4 was the first release to include the work from v2.2 through v2.2.3). The earlier releases v2.1.1-3030, v1.9-3030, v1.8.1-3030 and v1.8-3030 stay as they were.
- Host tests for this release all pass.
- Flash at your own risk. There is no warranty.

## Features

HV-303 turns the keyboard into a TB-303-style bass line machine.

- **303 bass:** a circuit-modelled monophonic 303 voice with two models, **ORIGINAL** and **DEVILFISH**, switched with GLO (SMK: GLOBE). Accent, slide, and a BASS compensation you can turn on or off.
- **Sequencer:** 16 patterns, step edit, and step record. Notes, ties and rests, with accent and slide.
- **NEW MELODY (v2.2.5; was ACID GEN):** the first press of SEQ opens NEW MELODY. Press SEL (SMK: SCALE) for a brand-new random acid pattern; REC right after undoes it. That full-random generate is unchanged. Every page now has a plain name and a one-line hint of what SEL and REC do there. If step-record is on, press REC first, or SEQ writes a tie on EDIT NOTES.
- **EVOLVE (v1.8):** an extra page for a slow change to the melody. It is always **OFF** until you switch it on. With it on, a few notes move to a neighbouring note in your scale and the rhythm stays put. AUTO can take that small step every 4, 8 or 16 bars. The change waits for the end of the pattern while you are playing. REC on that page only undoes the last change.
- **Drums:** an 8-lane drum machine with Hanz Volt's own TR-808 and TR-909 recordings, in ACID, HOUSE, TECHNO and TRANCE.
- **GHOST (v2.1):** a generative pad that **listens to the 303** and picks its own chords, with a Markov mood, least-movement voicing, eight voices that breathe on their own cycles, a Turing-machine line and a Euclidean pulse. It **replaces the v1.9 SCENES pad**. Off by default. FM-1 pages: GHOST PLAY, TIME, FATE, VOICE (FREEZE on SEL). The SMK-37 Elite adds SPACE (chorus, grain freeze, MIDI out) and SCENE (A/B scenes and morph). **A save with the pad on now sounds different**, because GHOST is a new engine. A pad that was OFF stays OFF.
- **Delay, reverb and 303 EQ (v2.0):** a tempo-synced delay on the 303, a reverb with a separate send for the 303 and for GHOST (the drums stay dry), and a 10-band EQ (31 Hz to 16 kHz, ±12 dB) right after the 303 and before the effects. All of them start **off**.
- **LIVE and RADIO (v2.2):** hold **GLO** for half a second for LIVE, where the section buttons become mutes, a delay / reverb throw, break / build / drop and more. From any screen, press OCT− then OCT+ (within 0.4 s) for **RADIO**, a show director that plays a whole track by itself. In v2.2.4 the RADIO screen has a robot DJ that moves through 12 poses as one whole figure. Pads in RADIO are calmer and stay out of the 303's way, and some tracks and sections have no pads. Tracks follow house song structure, with fills, drum entries and exits, and 303 switch-ups. Builds use eight snare-build variants. On the SMK-37 Elite the pad sits a little lower under the 303. In v2.2.5 RADIO has a fifth style, **GOA**, picked at random with the other four: 143 to 146 BPM, PHRYGIAN or ACID lines, 16-bar filter rides, and a little more headroom so it stays under the true-peak limit. RADIO knobs: K2 / K6 = KEY, K3 / K7 = SCALE, K4 / K8 rerolls the pad sound and feel on every click.
- **PAD DUCK and auto-gain (v2.2):** GHOST can duck under the 303. Turning OVERDRIVE up, or RESONANCE to 0 with the CUTOFF open, no longer jumps in level.
- **MIDI clock:** INT, EXT or AUTO (default AUTO). A red EXT shows on the screen when the unit is following an external clock.
- **Screen look:** **LARGE** is the only look since v2.2. The CLASSIC skin and the DISPLAY page are gone. A save made with CLASSIC loads with LARGE.

The FM-1 and SMK-37 Elite builds work the same way. Only some button names and knob numbers differ (see the manual).

Saves from **v1.7 through v2.1.1 migrate**. Save format 8, unchanged. See the manual, sections 10.8 to 10.10.

## How to flash

1. Download the **.html flash page for your device** from the [latest release](https://github.com/HanzVolt/HV-303/releases/tag/v2.2.5-3030). The main pages are the streamlined ones:
   - FM-1: `HV-303-Flash-FM1-3030-v2.2.5.html`
   - SMK-37 Elite: `HV-303-Flash-SMK37-Elite-3030-v2.2.5.html`

   The older-style `TB303-Flash-…-v2.2.5-20261204.html` pages are in the same release and do the same job.
2. Open that page in desktop **Chrome or Edge** (Firefox and Safari are refused). The page already contains the complete package; it does not need a server or the internet.
3. Connect your **spare** unit with a USB data cable, directly, with no hub. Close DAWs, M-UPGRADE and every other MIDI app or tab.
4. Wait for the page's 23 offline simulations to pass. Tick the box confirming the spare unit, press the flash button, and allow MIDI SysEx when the browser asks. Select the spare MIDI target, then press the same button again to flash.
5. Keep the cable connected and the page open until the device returns and reports its identity: **FM-1_3030** or **SMK-37 Elite_3030**.

You can also install the matching `.fwsc` file from the same release. The firmware bytes in the flash page are the same as in that file.

Flashing replaces the firmware. An interruption can leave the unit in update mode. Use a spare device. Do not write an FM-1 package to an SMK, or an SMK package to an FM-1 (or to an SMK-37 Pro). On the SMK-37 Elite, do not use M-VAVE's own update loader with this package; use the HTML flash page, which stages the package's own loader.

The user manual is in the same release: `TB303-3030-v2.2.5-Manual.pdf`. LIVE and RADIO are in section 14, GHOST is in section 9, the delay, reverb and EQ are in the FX section, and save format 8 is in sections 10.8 to 10.10.

## Source

The complete firmware source for both builds is in this repository. The FM-1 and SMK-37 Elite builds do not cross-compile, so each device has its own tree, and the sound engine is shared:

- `common/`: the shared TB-303 engine and app (`tb303_dsp.c`, `tb303_seq.c`, `tb303_app.c`, `tb303_drums.c`, `tb303_pad.c`, `tb303_fx.c`, `tb303_live.c`, `tb303_radio.c`, `tb303_robot.c`, the screens, the generated tables, `volt.c`), the table generators, and the engine's host tests (`common/host/`). `common/sync.sh` copies the shared files into both device trees.
- `fm1/`: the FM-1 build, package identity **FM-1_3030**. `firmware/` holds the app (`src/`), the hardware layer (`hal/`) and the update loader (`loader/`). `tools/` holds the build script and package maker, and `ds-tools/` the scoring and flash-page tools.
- `smk37/`: the SMK-37 Elite build, package identity **SMK-37 Elite_3030**, same layout.
- `tests-host/`, `fm1/tests/`, `smk37/tests/`: full-app host runs on a fake board (screens, WAV, save-format, GHOST, RADIO and effects checks) that need no hardware.
- `tools/`: the drum importer (`import_drums.py`, `drum_kit_map.txt`), the RADIO robot pose tools, and the auto-gain and zone helpers. `tools-release/`: the flash-page makers (standard and streamlined). `release.sh`: the maintainer's whole-release script. It uses paths on the maintainer's machine and is not needed to build.
- `docs/`: the manual source (`MANUAL.md`), controls, the GHOST and earlier SCENES design records, the ACID GEN and skins notes, and the modelling choices.

## Build from source

You need the JieLi Linux toolchain and three AC79 SDK files, as for the other FM-1 firmwares.

1. Toolchain: `fm1/tools/get_toolchain.sh` (installs into `~/.jieli`; or set `JIELI_TOOLCHAIN`). Python 3 with Pillow is also needed.
2. AC79 SDK: put the SDK files of AC79NN_SDK_V1.2.1_2023-12-13 in a directory and set `AC79_SDK` to it. The build uses `cpu/wl82/tools/uboot.boot`, `cpu/wl82/tools/cfg_tool.bin` and `cpu/wl82/tools/cfg/eq_cfg_hw.bin`. `fm1/tools/build.py` checks their sha256 (`SDK_SHA256`) and warns if they differ.
3. Run `./build.sh` (both devices), `./build.sh fm1` or `./build.sh smk37`.
4. Output: `fm1/build/volt.fwsc` and `smk37/build/volt-smk37-elite.fwsc`. Install a `.fwsc` through the device's update loader, or make a flash page with `tools-release/make_flash_page_tb303.py` (or the streamlined page with `tools-release/make_flash_page_streamlined.py`).
5. `./score.sh fm1` or `./score.sh smk37` builds one device and prints its score.

Host checks (no hardware): `gcc -O2 -std=c11 -o /tmp/test_tb303 common/host/test_tb303.c -lm && /tmp/test_tb303 out/` and the scripts in `tests-host/` (for example `tests-host/v22_checks.sh` for RADIO, `tests-host/v21_checks.sh` for GHOST, and `tests-host/v211_checks.sh` for the accent-tone fix).

The drum tables `common/tb303_drum_samples.h` and `common/tb303_drum_samples_fm1.h` are committed and are what the firmware is built from. They were generated from Hanz Volt's own recordings with `tools/import_drums.py`; the WAV files are not in this repository.

## Licence

- The code is **GPL-3.0-only** (`LICENSE`, and each file's header), the same as P-Vox.
- **The drum sounds** are Hanz Volt's own recordings and are not offered under the GPL (`NOTICE.txt`).
- Fonts and other notices: `NOTICE.txt` and `ATTRIBUTION.txt`.
