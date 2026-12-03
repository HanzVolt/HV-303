# TB-303 firmware: modelling choices (FM-1 and SMK-37 Elite)

Source of truth: `/workspace/tb303-research/TB303_circuit_reference.md` (section numbers in [brackets]).
Every number below is in `common/gen_tb303_tables.py` (which writes `tb303_tables.h`) or in the named source file.
**CHOICE** = a modelling decision for something the reference marks UNVERIFIED, INFERRED, or does not give.
**DERIVED** = computed from parts values that the reference gives.

## A. The reference's UNVERIFIED list (§10), item by item

| §10 | Open point | What the firmware does (CHOICE) |
|---|---|---|
| 1 | Square duty, Q8 bias, saw direction | Saw: a **rising ramp** with a reset (the SN sketch). Square: the saw is **AC-coupled at its mean (50 % duty, no pitch dependence)** and **soft-switched by tanh** over about ±8 % of the ramp. Level is 3 Vpp against the saw's 6.5 Vpp (from the reference's 5–8 V figure). |
| 2 | VCF input / feedback routing | Input: the R62 220k / R70 2.2k divider into the input pair, which has a tanh nonlinearity. Feedback: ladder output → C25/C27 coupling (15.9 Hz, R113/R114 100k × 0.1 µF) → C14/C15 coupling (**10 Hz**, the TS2 pole cluster) → VR4 → subtracted at the input pair. C16/C17 are not modelled separately. |
| 3 | Sweep mixing resistor; C13 load | The mixing resistor is a **100k into a virtual-ground summing node**. C13 charges through D24 + R46 + VR4 gang 2 and discharges through the pot and the 100k (Thevenin tables per resonance position). |
| 4 | Sweep pot 100k vs dual 50k | **Dual 50k B** (the reference's resolution). |
| 5 | MEG max decay 2.5 s vs 2 s | **2.5 s** to 10 % (SN). Minimum 200 ms. The law is T10 = 0.2 + 2.3·rA(pot), where rA is an audio taper with 10 % at mid travel (CHOICE). |
| 6 | VEG discharge and gate-off ramp | DFM measurements as given: 4 ms delay, 3 ms **linear** attack, R123 1.5M × C42 1 µF decay (τ 1.5 s, DERIVED). At gate-off: 8 ms at the current level, then an 8 ms **linear** fall to zero. |
| 7 | R129 / VCA offset trim | **No offset**: the VCA closes fully. There is no bleed-through. |
| 8 | Pitch pointer; tie gate; CV on REST | The pitch list advances on **NOTE steps only**. A TIE extends the gate to 3.5 ticks of the **last** tied step. On a REST the CV **holds** the last note. Triplet mode: 8 ticks a step, with the gate falling at **4.5 of 8** half-ticks (9/16). |
| 9 | Accent on a slid-to note (no retrigger) | The accent latch **follows every NOTE step, slid-to ones included**. A slid-to accented note gets the VCA/sweep accent from the still-decaying MEG. The MEG is not retriggered and its decay rate is not changed mid-note. |
| 10 | IC13/Q35, Q36/Q37 | Not modelled as parts. Slide is modelled by behaviour: the gate is held, there is no retrigger, and the CV goes through C35 0.22 µF × 100k RC (τ 22 ms, DERIVED). |
| 11 | TM3 tolerance | Trimmed to **2.00 ms** (500 Hz ring) at the SN p.7 calibration point: low C, CUTOFF at centre, ENV MOD minimum, RESONANCE maximum. `TB_CUT_REF_HZ = 478` is the "TM3 trimmer" of this model. The host test measures 500 Hz. |
| 12 | Output HPF corners | Two equal 1-pole high-passes at **28.2 Hz**, fitted to DFM's "32 Hz −5 dB". DEVILFISH bass mod (C20/C21 ×10): −1 dB at 32 Hz → **11.2 Hz** each. |
| 13 | No DF schematic | All DF values are CHOICES, listed in section C. |

Conflicts (§11): 24 dB/oct 4-pole; 50 kB sweep pot; MEG max from the SN (2.5 s); Decay pot 1M A; ladder bottom cap **C18 0.018 µF vs 0.033 µF** (ratio 0.545). All follow the reference's resolutions.

## B. Other modelling decisions (stock / ORIGINAL)
- **Ladder core.** The TS1 diode-ladder state equations with C1 = C18 = 0.545·C. The firmware's DC gain and ring frequency match the analysis: the linear threshold is k = 30.4 and the ring is at ω = 1.631 G. Rung nonlinearity is **omitted**; the only nonlinearity is the input pair: tanh(x), approximated by x − 4x³/27 and clamped at ±1.5.
- **Discretisation.** 2× oversampled, diagonal-implicit Gauss-Seidel. This scheme keeps the ring frequency accurate and stays stable. Its oscillation threshold rises with g (1 + 2.1g + 0.9g², fitted in `design/proto2.c`), so k is compensated per sample. The three reciprocals and the compensation come from a 130-point table with linear interpolation (error < 1e-4).
- **Resonance.** ORIGINAL at full resonance rings long but **does not sustain**: the ring-decay ratio over 35 ms is 0.94–0.98 across the cutoff range. This matches "self-oscillation only in a limited range" closely enough. DEVILFISH Hi-Res (2× feedback) sustains at mid/high cutoff (ratio 1.00–1.04).
- **Cutoff pot.** Linear in octaves. The range is ±2.32 octaves around the trimmed 500 Hz ring, i.e. about 100 Hz–2.5 kHz. The max is DERIVED from DFM p.6 and the range is symmetric (CHOICE).
- **Env Mod.** The VR5 50k(A) wiper with R61 10k at the CCW end gives a fraction of (10k + 50k·rA)/60k, so the minimum is 1/6 and never zero. Full MEG at maximum = **4 octaves** (CHOICE). The SN p.8 base-cutoff lowering is modelled as **half the excursion**, measured from the stock minimum, so the calibration point stays at 500 Hz (CHOICE). There is **no key tracking**.
- **MEG.** The charge pulse is D37 + R152 100R into C62 1 µF (τ 0.1 ms) for C54 0.047 µF × R148 10k ≈ **21 samples** (the pulse length is INFERRED). Accent forces the decay to the 200 ms minimum. MEG peak = 4.7 V (5.333 V rail minus a diode, CHOICE).
- **Accent → VCA.** MEG × ACCENT pot → R119 47k / C36 33 nF (τ 1.55 ms) → added to the VEG at **weight 1.0** (CHOICE; R120/D27 scaling UNVERIFIED).
- **Accent sweep.** D24 (ideal, 0.6 V) → R46 47k → VR4 gang 2 → C13 1 µF, with a 100k to the cutoff node. The wiper reaches the cutoff at **2.2× the env-mod octaves per volt** (100k vs R63 220k, DERIVED from the ratio), and also reaches the VCA at 0.3 per 2.79 V (CHOICE). The resonance knob moves the wiper, so it shapes the sweep: host test, C13 after 8 accents is 1.448 V at RES CCW and 1.152 V at RES CW. C13 carries charge from accent to accent, and the tail continues after gate-off.
- **Pitch.** 1 V/oct, A = 2.75 V = 110 Hz (SN p.7). The low C key is 2.0 V. TUNING is ±700 cents and does not move the filter (DFM p.12).
- **Saw anti-aliasing.** The reset uses a polyBLEP. This is a digital necessity, not part of the circuit.
- **Output level.** Q15 full scale ≈ +6 dB over the first test build. At heavy DEVILFISH overdrive with high VOLUME the output reaches digital full scale and clips; the VOLUME knob compensates.

## C. DEVILFISH (§12) values: all CHOICE unless the DFM gives the number
| Feature | Model |
|---|---|
| Filter tracking | Linear, 0 → **2.7 kHz/V** at full (DFM), zero near low C (2 V). |
| Overdrive | Linear 0..1 over the first 20 % of the pot (DFM "stock setting 2"), then exponential to **66.6×** at full (DFM). |
| Hi-Res | ACC SW/HI RES: 2 = sweep on + normal res; 1 = sweep on + **2× feedback**; 0 = sweep off + 2× feedback (DFM p.17–18). |
| Cutoff / Env Mod range | Cutoff **50 Hz–5 kHz** (DFM: "about 5 kHz", the low end CHOICE). Env Mod: R61 shorted (can reach zero), ~3× range: fraction 3·rA. |
| VEG decay (Decay knob) | First half of travel: 16 ms → 3 s (exponential). Second half: 3 s decay to a sustain level that rises from silence to full, so full travel = infinite sustain (DFM: "infinite sustain"). |
| Separate MEG decays | NORM DECAY and ACC DECAY are each **30 ms–3 s**, exponential pot law. |
| Soft attack | 0.3–30 ms on non-accented notes, exponential law, linear rise. Accented notes always use 0.3 ms. |
| Note end | DF uses a log release from gate-off (τ **4 ms**) instead of the 8 + 8 ms. |
| Slide time | (100k DAC + 3.3k + 0–500k linear) × 0.22 µF: τ 22.7–132.7 ms, ~60–360 ms audible (DFM). Host: τ 132.8 ms at full. |
| Sweep speed | C13 FAST **0.22 µF** / NORMAL 1 µF / SLOW **3.3 µF**. The Fast/Slow values are UNVERIFIED. |
| Muffler | Circuit UNVERIFIED. Above a 150 Hz split, the signal is clipped at a mode level and the bass passes: 1 = gentle (0.45 of full ladder level), 2 = hard (0.22, the "square-wave buzz"). This replaces an earlier tanh version to stay inside the 590 budget. |
| Bass | The output HPFs move to 11.2 Hz (above). |
| Not modelled | Filter FM, the external CV inputs, the Filter/Audio FM jacks, the ECO fix (not in the brief). |

## D. Sequencer and UI decisions
- **Clock.** 24 ppqn, 6 ticks a step (triplet 8), run in half-ticks. The gate rises at tick 0 and falls at tick 3.5 (triplet 4.5 of 8), sample-exact: the audio block is split at every event. Tempo is 40–300 BPM, internal only; **MIDI clock is not followed** (CHOICE). MIDI Start/Continue/Stop do start and stop the sequencer.
- **Slide.** The note with SLIDE holds the gate into the next NOTE (no retrigger), and the C35 glide runs during that next note, starting at its tick 0. Slide into a REST does nothing. Equal pitches = tie. Across the pattern boundary the lookahead reads the next (or queued) pattern.
- **Pattern change.** Queued to the pattern end while playing, as on the 303. Immediate when stopped.
- **Editor.** The TIME row and PITCH list are kept "in step": a step that becomes a NOTE inserts its pitch entry, and one that stops being a NOTE removes it. The real 303 keeps them apart; this choice means editing one step never shifts another step's note.
- **Keys.** When stopped, keys play the voice. Legato = slide (the 303 performance trick). When playing, a key **transposes** from middle C (CHOICE). Accent from the keys: on SMK, velocity ≥ 100 (CHOICE); on FM-1 (no velocity), SETUP → LIVE ACCENT.
- **Storage.** One blob: **blob 2** (FM-1 0xF6000, SMK 0xA0000), STORE_MAGIC "T303", 592 B. It is written only when SAVE is pressed twice, with the output muted while flash is written. P-Vox's blobs (0, 5, 6, 7 and settings) are never touched. On SMK the platform's owner tag stays family "VOLT", so installing this does not clear P-Vox data and P-Vox does not clear this.
- **Factory patterns.** 16 generated acid lines with fixed seeds. They are the same on every unit until the user saves.
