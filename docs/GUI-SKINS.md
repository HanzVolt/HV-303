# HV-303 panel skins (v1.1-3030, FM-1 and SMK-37 Elite; v1.6: CLASSIC and LARGE)

## v1.6: two skins, chosen on SETUP 3/3 DISPLAY

- **CLASSIC** is the panel described below (v1.1–v1.5), now with **HV-303** where it said TB-303 ("HV-303" in the
  middle band, "HV-303 BassLine" on the Devil Fish skin). No TB-303 text is drawn anywhere; the crash and USB rescue
  screens say HV-303 too (APP_NAME).
- **LARGE** (`common/tb303_large.c`, fonts and wordmarks from `common/gen_large_assets.py` -> `tb303_large_assets.h`,
  2 bits a pixel) draws the approved D2 mockups (renders/panel-d2-hv303-mockups/): page plate, the page's four controls
  as silver TB-303 knobs (MODE-style selectors for 2-4 choices, tan buttons with LEDs for ACCENT / SLIDE / SEL BASS),
  large labels (Liberation Sans Bold 15 / 14, Barlow Condensed 16 / 14, two lines when needed) and values (Liberation
  Sans Bold 28, Barlow Condensed 28 / 26 / 22 / 17, two lines for e.g. "ON NORMAL"), the lettering band (model plate,
  TEMPO, HV-303 / Computer Controlled) and the keyboard row (drum pages: the lane's 16 steps). DEVILFISH mode: the
  "Devil Fish" / "HV-303 BassLine" plate with the Gate LED in the "e", and on DEVILFISH 1-3 the Devil Fish sub-panel
  with black pots (0-8 scale), chrome toggles and the MEG LEDs (DEVILFISH-PANEL-FACTS.md). Shapes are anti-aliased in
  code (1/16 px). Same six-band, changed-bands-only repaint as CLASSIC.
- A host check (TB_FIT_CHECK) proves that every label, value, title and message of every page fits (tests-host/v16_checks.sh).
- v1.7: the pad / chord pages (PAD 1/2, PAD 2/2) use the same generic four-knob layout in both skins; the screen still says HV-303.
- v1.8: ACID GEN 3/3 (EVOLVE, NOTES, AUTO) uses the same generic four-knob / selector layout in both skins.
- The skin is global and saved in bit 7 of the save's palette byte (no save-format change; older saves have 0 = CLASSIC).
  A new unit starts LARGE.

The rest of this file describes the CLASSIC skin.


Both devices have a 240 × 240 RGB565 screen, so the layout is the same on both. Source files:
- `common/tb303_skin.c` draws the panels.
- `common/gen_skin_assets.py` generates `tb303_skin_assets.h`.
- `sk_build()` in `common/tb303_app.c` collects the live state.

Each model has its own skin:
- **ORIGINAL** shows the stock TB-303 panel.
- **DEVILFISH** shows the Devil Fish panel.

Pressing GLO switches both the model and the skin. The maker's mark is replaced with **HV-303** in two places:
- the logo position at the top left of both skins
- the "Real World Interfaces" position on the Devil Fish skin, in red serif

No Roland logo or other artwork was copied. Everything is drawn in code. Text uses fonts that were rasterised on the box:
- Barlow Condensed (OFL) for the labels
- Liberation Sans and Liberation Serif (OFL) for "HV-303", "Bass Line", "Computer Controlled", "Devil Fish" and "HV-303 BassLine" (v1.6: was "TB-303" / "TB-303 BassLine")

## What is live
- **Top knob row (both skins):** TUNING, CUT OFF FREQ, RESONANCE, ENV MOD, DECAY and ACCENT. Each knob has a pointer over a ring of 11 ticks across 270°.
- **WAVEFORM:** the slide switch in the top strip shows saw or square.
- **TEMPO knob:** 40–300 BPM.
- **VOLUME:** the stock VOLUME knob, or the Devil Fish Volume knob.
- **MODE selector:** points to PLAY (PATTERN), or to WRITE (PATTERN) while recording or on the step editor.
- **Devil Fish controls:**
  - Knobs: Overdrive, Normal Decay, Accent Decay, Filter Tracking, Soft Attack, Slide Time.
  - Bat-handle toggles: Sweep Speed (F/N/S), Hi Res (2/1/0) and Muffler (2/1/0).
- **Active controls:** the four parameters on the encoders for the current page are marked in red. Knobs get a bar and Devil Fish controls get a dot.
- **Value pop-up:** turning a control shows its value in a small black box under it for 1.2 s.
- **Keyboard LEDs (red on stock, cyan on Devil Fish):**
  - **While playing, or on the step editor:** the LED over the step's note key lights. STEP (DOWN) or UP lights for the octave, and ACCENT and SLIDE light for those flags.
  - **When stopped:** the white-key LED shows the pattern number (1–8), and A or B shows the section (patterns 1–8 or 9–16).
  - **RUN:** blinks with the steps.
  - **NORMAL MODE:** lit unless recording.
- **Editor pages** (SEQ, STEP, ACID GEN, SETUP, and the DF pages in ORIGINAL mode): a black label plate covers the middle band. It shows the page title, the four parameters and, on SEQ and STEP, a 16-step strip. The strip marks note, tie and rest, plus accent (red), slide (orange), the cursor and the play position.
- **Messages** (QUEUED, TRANSPOSE and so on): a small black box in the middle band for 1.5 s.

## How it runs
- **Main loop only.** Nothing is drawn in the audio interrupt.
- **Banded repaint.** The screen is painted in six bands of 240 × 40. Only bands whose state changed are repainted, at most two per main-loop pass, so key and MIDI handling stays responsive.
- **Separate memory section.** The skin's variables live in their own `.bss.sk` section. Without that, the compiler's global merging re-laid the audio globals, and the SMK render score rose from 514 to 520. With it, the `tb303_render` code is instruction-for-instruction identical to v1.0-3030 on both boards.

## What could not be matched exactly
- **Screen size.** A whole 303 panel has to fit on a 1.3-inch, 240 × 240 screen. Labels are 5 px capitals, and some are shortened or stacked: "Over/drive", "(TRANSP.)", "A PATT.SECT. B". On the Devil Fish skin the MODE labels are initials (P/W, "TR PAT").
- **Layout.** The proportions are adapted to the screen, not measured from the photos, and I never saw the photos myself. Everything follows the parent's written description. The Devil Fish knob scales have 9 ticks (0–8) without numerals.
- **No textures or lighting.** There is a brushed-metal grain, shaded knobs and bevelled buttons, but no photographic texture.
- **TRACK PATT.GROUP.** It always points at "I". This firmware has 16 patterns: 1–8 are section A and 9–16 are section B, with no tracks or pattern groups.
- **Filter FM.** The knob is drawn at 0 because filter FM is not modelled.
- **Static controls.** RUN/STOP, PATTERN CLEAR, FUNCTION, PITCH MODE, BACK, WRITE/NEXT, the red buttons by TEMPO and Accent, and the jack labels have no screen function. The device's own buttons do the work.
- **Fonts.** The "Devil Fish" and "Bass Line" lettering uses Liberation Serif/Sans. They are not the original typefaces.
- **Removed setting.** SETUP COLOUR is gone, because the screen palettes no longer apply.

> **v2.2:** the CLASSIC skin and the DISPLAY page were removed; LARGE is the only look and a save made with CLASSIC loads LARGE. The CLASSIC sections above are history.
