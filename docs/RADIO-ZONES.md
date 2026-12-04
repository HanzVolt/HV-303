# HV-303 v2.2 RADIO: harsh zones, great extremes and excursions

RADIO only. The user's own knobs are never touched; in normal play and LIVE nothing here runs.

## The sweep (host model, the 303 alone before the limiter)

- **Size:** 15,840 renders.
- **Grid:**
  - Models: ORIGINAL, plus DEVILFISH at drive 28, 48 and 68 (ACC SW 2, RADIO's setting).
  - RESO: 0 10 20 30 40 50 56 63 70 80 90 100 110 118 127.
  - CUTOFF: 0 10 20 35 50 65 80 90 100 110 127.
  - ENV MOD: 25, 65, 100.
  - DECAY: 20, 95.
  - Accents: none, or pattern accents with ACCENT 90.
  - Register: low (C1) or high (C3).
- **Scripts:** `tools/zone/sweep.py`, `classify.py`, `plot.py`. The output is `common/tb303_zone.h`.

Metrics per render (1.0–4.6 s, 2048-sample Hann frames, hop 1024):

| Metric | What it measures |
|---|---|
| R1 (p90) | Strongest 1–8 kHz peak minus strongest 40–500 Hz peak. R1 = 0 dB is where the ringing is as loud as the note. That is the point Hans's ear set at RESO 63–64 (docs of the v2.2 shrill guard: the crossing sits at RESO 59–64 for CUTOFF 65–100). |
| f26 (p90) | The 2–6 kHz share of the energy. |
| low (median) | The 40–250 Hz share of the energy: the low end kept. |
| loudness | A K-weighted level, against ORIGINAL RESO 63 / CUTOFF 50 in the same context. |
| whistle | Frames whose top 1–8 kHz peak is ≥10 dB over its ±200 Hz surround, more than 1/4 semitone off the note's harmonics, and ≥5 % of the energy. That is self-oscillation not locked to the note. |
| motion | Standard deviation of the log2 spectral centroid. |

## Classes (2 bits per cell; 4 models × 15 × 11 = 165 B, plus 26 B of axes)

- **HARSH:** in ≥25 % of the 24 contexts, R1 > 0 dB, or f26 > −6 dB (2–6 kHz is over a quarter of the energy), or whistle > 25 % of the frames.
- **LOUD:** not HARSH, but in ≥25 % of the contexts the level is >8 dB over the reference. This is the open filter at RESO 0–10, and the drive at 48–68. RADIO's VOLUME guard and limiter trim handle it, and the loudness compensation preview would too. Excursions do not count LOUD time.
- **EXTREME-GOOD:** RESO > 63, HARSH in <10 % of the contexts, the low end kept (40–250 Hz share median ≥ −12 dB), and the ringing under the note (R1 median < −6 dB). This is the RESO 70–127 / CUTOFF 0–20 squelch corner that Hans likes (low share −0.4 dB at CUTOFF 0, so bass-heavy). Above drive 48 it is also RESO 70–100 at CUTOFF 110–127.
- **SAFE:** the rest at RESO ≤ 63. Any other cell over 63 counts as HARSH.

![zone map](zone-img/zone-map.png)
![metrics](zone-img/zone-metrics.png)

## The excursion rule (`common/tb303_radio.c` tbr_exc / tbr_xglide)

- **Sustained ceiling unchanged:** 63, a build's 70, and ≤59 on the drop downbeat.
- **When:** on a beat, when the cooldown is over, and only at musical points:
  - A build's last 4 bars (45 %, hold up to 1 bar). It is out 12 sixteenths before the drop.
  - A fill (35 %, up to 1 beat).
  - A phrase end, bar 8 of 8, second half (30 %, up to half a bar).
  - A 4-bar turn (12 %, up to half a bar).
  - Every chance is scaled by INTENSITY.
- **Target:** one of two random EXTREME-GOOD cells for the current model and drive, whichever is nearer the current CUTOFF.
- **Hold:** half the limit up to the limit, longer with INTENSITY, on the 8th grid. It is tempo-locked in 16ths, so it follows BPM.
- **Movement:** the knobs glide 3 units every 4 ms (about 0.1 s, no zipper).
  - In: CUTOFF first, then RESO.
  - Out: RESO down under 63 first, then CUTOFF back to where it was.
- **HARSH cut-out:** HARSH 16ths are counted on the way. More than 1 (2 at INTENSITY ≥ 96) means out now.
- **Cooldown:** 4–8 bars, shorter with INTENSITY.
- **After RADIO OFF:** a running excursion glides out. A knob, fader or CC the user moves during the 2-bar hand-back is theirs: the guard leaves it. In v2.2 before this change, the hand-back pulled a user's RESO 127 back to 60.

Why up to one bar: the dwell is a stab or a filter dive that resolves on the grid. EXTREME-GOOD cells have R1 < −6 dB (not shrill) and keep the low end, so a bar in a build is a classic squelch dive. HARSH passes are glide transients, about 0.1 s.

## Measured on the preview shows

The same seed and show, FM-1 and SMK-37 Elite (`/workspace/hv303-radio/out/radio-dwell/`):

- 12 excursions in 304 s, holds of 6–16 sixteenths (0.70–1.89 s at 121–129 BPM).
- Longest R1 > 0 run inside an excursion: 139 ms (FM-1) and 325 ms (SMK-37). Outside excursions it is 232 / 139 ms, the approved guard.
- RESO outside excursions is ≤70. The drop downbeats are at 58. User patterns are intact.

## v2.2: the TWEAK moves and the auto-gain (added after the excursions)

- **TWEAK** (`tbt_*` in `common/tb303_radio.c`, `-DTBR_TWEAK=0` compiles it out): a phrase-long CUTOFF ride with RESONANCE and ENV MOD riding against it, accent placement on RADIO's own scratch slot, beat-locked twists, a decay swell, and in DEVILFISH SWEEP SPEED and ACC DECAY by section. Order of the value chain: tweak value → INTENSITY → `tbr_reso` (ceiling 63, build ramp 70) → the zone map and the excursions. It does not change which excursions happen (12 per device in the reference show with the same seed).
- **Auto-gain** (`tba_gain`, table `common/tb303_agc.h`): applied in the 303 voice before the mix and the limiter, so it also levels RADIO. The shows are about 0.8 (FM-1) and 1.3 LU (SMK-37 Elite) louder than before at the same knobs; the RADIO level guard stays valid.
- Reference show (FM-1 / SMK-37 Elite): ACCENTS 21 / 22, TWIST 17 / 15, DECAY 3 / 3, SNAP 5 / 4; the filter snap-shut has no click (36 ms kept); longest R1 > 0 run inside an excursion 116 ms / 534 ms.
