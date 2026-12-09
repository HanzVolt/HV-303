# RADIO's HV-101 part (v2.2.11)

Hans, Dec 7 2026: "make HV-303 RADIO generate and play an HV-101 part in every song, alongside the 303."
Code: `common/tb303_radio.c` (block `#if TBR_101`: `t1r_song`, `t1r_tick`, `t1r_start`, `t1r_stop`) and the hooks in
`common/tb303_sh101.c` (`t101_rad`, `T101_MUTE`). `-DTBR_101=0` builds RADIO exactly as v2.2.10 (the level knob is v22/lvl101.py) (checked: v22/radio101.py A).

## What it does

Every RADIO song writes its own 101 part from that song's key, scale, tempo and sections. Nothing is saved or reused.
The part has its own random numbers, seeded from the song's draw and the track number, and it draws nothing from RADIO's
own generator, so the 303, the drums, the pad and every RADIO event are the same show with or without it
(host model: the 303, drum and pad buses sample for sample).

| Genre | Role (CHOICE, from the sources below) | Register | Patch (dark, per song ±: CUTOFF ±4, RES ±6, DECAY ±3) |
|---|---|---|---|
| ACID | OCTAVE BASS: snaking 16ths with octave jumps, mostly on the offbeat 8ths; the 303 above it as the counter riff | 16' + sub −1 oct, weight under 160 Hz | saw + pulse with LFO PWM, low cutoff, moderate resonance, short decay, a little portamento |
| HOUSE | DEEP BASS: a syncopated sub line off the kick (templates on steps 2 7 10 14 / 2 6 10 11 14 / 3 6 10 14), some notes tied | 16' + strong sub | sub-heavy square, low resonance, held (S 40) |
| TECHNO | STABS: 3 or 4 short resonant stabs a bar, the same every bar, one moved and re-pitched every 2 bars | 4' (C4..B4), above the 303's fundamentals | saw + pulse with ENV PWM, resonance 70, short decay |
| TRANCE | OFFBEAT BASS: one note on every offbeat 8th, cut before the next kick; at high INTENSITY the double offbeat | 16' + sub | pulse + saw, short decay, no sustain |
| GOA | ROLLING BASS: the three 16ths after each kick; the last beat of the second bar moves to the 2nd degree (PHRYGIAN: the minor 2nd) or the octave | 16' + sub | a lightly filtered square, low resonance, short decay |

Sections: INTRO silent; BUILD enters thin and grows from 20 % to 100 % of its notes while its filter opens (−24 → 0);
DROP all notes; BREAK 25 % (TRANCE keeps beats 1 and 3's offbeats), filter −18; OUTRO 60 %, filter −8, silent for its last 8 bars.
The next bar's half of the 2-bar line is written from the middle of the bar, so the half that is playing is never touched.

Controls (RADIO's own controls and pages are unchanged): KEY / SCALE (locked or free) apply to every 101 note as it plays
(the 101 reads the 303's root, scale and transpose at each note); INTENSITY scales the note density and the ENV depth;
SEQ skip and the genre mix thin and darken the part through the 8-bar mix (silent on the land's bar), and the next song writes a new part.
When RADIO stops, the user's own 101 settings come back exactly as they were (SAVE afterwards stores them, never RADIO's patch).

## Levels (measured, host model, drops, short-term loudness re the 303; v22/radio101.py C)

| | FM-1 | SMK-37 Elite |
|---|---|---|
| ACID | −5.5 .. −4.8 LU | −4.0 .. −3.0 LU |
| HOUSE | −6.8 .. −3.4 LU | −5.5 .. −3.7 LU |
| TECHNO | −8.2 .. −5.9 LU | −8.2 .. −7.0 LU |
| TRANCE | −6.8 .. −3.2 LU | −6.3 .. −4.3 LU |
| GOA | −5.0 LU | −3.9 LU |

Bass roles: 67–95 % of their energy under 160 Hz and 4.2–8.9 dB under the 303 in the 303's strongest octave (80–160 Hz).
TECHNO stabs: 0 % under 160 Hz (41–55 dB under the 303 there). True peak with the part is within +0.3 dB of the same show without it
(the gate: ≤ −1 dBTP, or at most +0.3 dB over the show without the part where that is already over −1).

101 LEVEL (v2.2.12): RADIO MIX's 4th knob (FX while RADIO plays; FM-1 K4, SMK-37 Elite K8) replaces KICK DRIVE, which RADIO now keeps on AUTO (the song's own kick, unchanged). It scales RADIO's 101 part with the
same law as DRUMS, 303 and PAD: 64 (the default) = the level in the table above, bit for bit; 1..63 = -24..0 dB; 65..127 = 0..+6 dB; 0 = RADIO's 101 muted (it glides over one audio block, no click). DRUMS / 303 / PAD do not move the 101.
It is held across songs and stored like the other three after the hand-back (bit 7 of the stored byte marks the new meaning; a v2.2.8-v2.2.11 record loads with 64). The user's own 101 is not affected.

## v2.2.14 (FM-1): three tiers, movement, half-time, triplets

Approved by Hans on Dec 8, 2026 (the plan: /var/tmp/sh101-research/report.md). Code: tb303_radio.c t1r_plan / t1r_tick (`TBR_TIER`, on for the FM-1; `-DTBR_TIER=0` = v2.2.13's RADIO sample for sample), tb303_sh101.c (triplet bars), tb303_drums.c (the two levels).

- Tier per song from the 101's own stream (t1r.rt), never FEATURED twice in a row. FEATURED is drawn with p / (1 - p) when the last song was not FEATURED, so the share is p:
  ACID 20 / 55 / 25, HOUSE 40 / 50 / 10, TECHNO 25 / 55 / 20, TRANCE 25 / 60 / 15, GOA 10 / 55 / 35 (QUIET / SUPPORT / FEATURED, %).
- QUIET: x0.562 (-5.0 dB) on the 101 bus, CUTOFF -8, 60 % of the notes, no movement, no triplets.
- SUPPORT: the v2.2.11 part; CUTOFF layers held a section: INTRO (silent), BUILD -24 -> 0 as before, first DROP +2, later drops +5, BREAK -18, OUTRO -8. Movement in drops only, an 8-bar triangle peaking on bar 4 (the 303's ride peaks on the phrase line):
  ACID PW +20, HOUSE PW +24, TECHNO CUTOFF -5 .. +5 / RESONANCE -4 .. +4 (both ways round the layer, so its level stays), TRANCE CUTOFF +4 .. -3 against the 303's ride, DECAY +4 on alternate phrases, GOA PW +20.
  Outside a FEATURED window the 101's CUTOFF is never more than +6 over the song's own.
- FEATURED window: the BREAK (>= 8 bars, after a drop) and the BUILD after it, landing on the DROP (at most 24 bars where the break allows: it starts later in the break, keeping >= 8 of it), or the middle 8 bars of the second drop (>= 16 bars). Half and half where both exist.
  In it: 101 x1.334 (+2.5 dB), CUTOFF +10, RESONANCE +6 (<= 85), ENV +8, >= 75 % of the notes; movement: ACID PW +56 / CUTOFF +4 / RES +4, HOUSE PW +64 / CUTOFF +4, TECHNO CUTOFF +16 / RES +12, TRANCE CUTOFF +10 .. -7 / DECAY +10, GOA PW +56 / CUTOFF +6.
  The 303: x0.866 (-1.25 dB) after the COMP and its CUTOFF lane 5 lower. The window's last bar hands back: every value glides so that it lands on the next downbeat.
- Glides: one unit a 16th for the 101's CUTOFF, RESONANCE, PW, DECAY, ENV (the hand-back bar: whatever lands on the downbeat); the levels 48 / 4096 a 16th. Frozen in a bar where the 303 snaps (drop ride line, not falling) or twists (T3).
- Half-time (ACID 15, HOUSE 25, TECHNO 10, TRANCE 20, GOA 5 % of songs): BREAK (HOUSE / TRANCE also OUTRO): a note every 2nd step, tied over the next, GATE mode (no retrigger), twice the density cut.
- Triplets (ACID 10, TECHNO 16, TRANCE 7, GOA 29 % of non-QUIET songs; about 10 % of all songs): 8T for one bar on the last bar of every 16-bar line and of each drop; GOA the 8T roll (kick, bass, bass) for bars 8..15 of its second drop;
  TECHNO / GOA FEATURED: one 16T bar two bars before the hand-back. The beat's first lane note on the triplet grid by sample offset (tbc_step_q8), gate = GLEN % of the triplet step; at most 5 events a 16th in the 8-event queue.
- Checks: tests-host/v22/tier101.py (A draws, B tiers off = v2.2.13, C the show, windows, hand-backs, triplets, half-time, queue, levels, true peak).

## Sources

- Sound On Sound, Classic Tracks: 808 State 'Pacific State', Richard Buskin, April 2014.
  https://www.soundonsound.com/techniques/classic-tracks-808-state-pacific-state
- Sound On Sound, Classic Tracks: A Guy Called Gerald 'Voodoo Ray', Tom Doyle, July 2015 (two SH-101 parts; "I got the 303 to do a counter riff").
  https://www.soundonsound.com/techniques/classic-tracks-guy-called-gerald-voodoo-ray
- Red Bull Music Academy Daily, Instrumental Instruments: Roland SH-101, 29 Sep 2017 (Juan Atkins: the 101 "for the bass sound";
  Gerald Simpson: "really low, deep tones").
  https://daily.redbullmusicacademy.com/2017/09/roland-sh101-instrumental-instruments/
- We Make Dance Music, Make Peak Time Techno like ANNA, Amelie Lens & Charlotte de Witte (stabs repeat every bar, change every two).
  https://www.wemakedancemusic.com/en/news/how-to-make-peak-time-techno-like-anna
- The Producer School, Trance & Hard House Basslines: 5 Essential Patterns, 2 Aug 2025 (offbeat, double offbeat, cut before the next kick).
  https://theproducerschool.com/blogs/featured-blogs/5-essential-bass-patterns-that-define-hard-house-and-trance-music
- Gearspace, The ultimate Goa Trance technique thread (anigbrowl, 18 Jun 2013): SH-101 basses "particularly with a lightly filtered square wave";
  the 303 often sits farther back. https://gearspace.com/threads/the-ultimate-goa-trance-technique-thread.846372/
- Myloops, How to Make a Psytrance Rolling Bassline That Locks With the Kick (three notes between each kick, short decay).
  https://www.myloops.net/how-to-make-a-psytrance-rolling-bassline

The patch values, ranks and section densities are design CHOICES within what these sources describe, set by measurement (levels and register above),
not taken from any one record.
