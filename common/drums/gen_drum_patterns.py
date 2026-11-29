#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""TB-303 v1.4 drum lane: the 4 x 12 genre patterns and the generator's per-genre probability tables.

Every grid below is transcribed from a cited source (see SOURCES and the research write-up
/workspace/tb303-research/drum-genre-research.md). Tokens: "5" = hit on step 5 (1-based, 16 steps a bar),
"5A" = accented, "5G" = ghost (soft). A lane or step marked CHOICE in `choice` is NOT in the source text
(placement or velocity read as a design choice) and is listed as such in the write-up.
`fill` patterns (rolls / builds) are kept out of the probability statistics.

Lanes: 0 KICK (BD), 1 SNARE (SN), 2 CLAP (CL), 3 CLOSED HAT (CH), 4 OPEN HAT (OH), 5 RIDE (CY), 6 TOM (LT/MT/HT),
7 PERC (RS rim / CB cowbell / SH shaker / tambourine; one sample per kit slot).
Run: python3 gen_drum_patterns.py > tb303_drum_pat.h ; python3 gen_drum_patterns.py --md > table.md
"""
import sys

LANES = ["BD", "SN", "CL", "CH", "OH", "CY", "TM", "PC"]
LANE_NAME = ["KICK", "SNARE", "CLAP", "C-HAT", "O-HAT", "RIDE", "TOM", "PERC"]
GENRES = ["ACID", "HOUSE", "TECHNO", "TRANCE"]

SOURCES = {
    "PO": "Pocket Operations rev 3.1 (P. Wenzel, 2024), https://shittyrecording.studio/assets/pdf/Pocket_Operations-Revision_3.1.pdf",
    "AT-ARM": "Attack Magazine, Armando-Style Acid House, https://www.attackmagazine.com/technique/beat-dissected/armando-acid-house/",
    "AT-CHI": "Attack Magazine, 21st-Century Chicago House, https://www.attackmagazine.com/technique/beat-dissected/21st-century-chicago-house/",
    "AT-JER": "Attack Magazine, 90s Jersey House, https://www.attackmagazine.com/technique/beat-dissected/90s-jersey-garage-house/",
    "AT-BEL": "Attack Magazine, Belleville Techno, https://www.attackmagazine.com/technique/beat-dissected/belleville-techno/",
    "AT-THU": "Attack Magazine, Thumping Techno, https://www.attackmagazine.com/technique/beat-dissected/thumping-techno/",
    "AT-PRO": "Attack Magazine, Progressive Techno, https://www.attackmagazine.com/technique/beat-dissected/progressive-techno/",
    "AT-DRV": "Attack Magazine, Driven 909, https://www.attackmagazine.com/technique/beat-dissected/driven-909/",
    "AT-RUM": "Attack Magazine, Dark Techno Rumble, https://www.attackmagazine.com/technique/beat-dissected/dark-techno-rumble/",
    "AT-ROLL": "Attack Magazine, 10 Snare Rolls For The Drop, https://www.attackmagazine.com/technique/tutorials/10-snare-rolls-for-the-drop/",
    "MR-4x4": "MusicRadar/Future Music, How to program 6 different four-to-the-floor grooves, https://www.musicradar.com/how-to/how-to-program-6-different-four-to-the-floor-grooves",
    "MR-BEATS": "MusicRadar, How to make better beats (2023), https://www.musicradar.com/news/make-better-beats",
    "MR-ROLL": "MusicRadar/Computer Music, How to create the ultimate snare roll build-up, https://www.musicradar.com/how-to/how-to-create-the-ultimate-snare-roll-build-up",
    "SONAA": "SONAA, Acid Techno production guide (secondary source), https://sonaa.ca/en/styles/techno/acid-techno/",
    "ZYN": "Zynthion, Trance drum pattern (secondary source), https://www.zynthion.com/tools/drum-patterns/trance",
    "PATCH": "Patchpad, Classic Trance Drive (secondary source), https://patchpad.uk/pattern/classic-trance/",
    "WP-TRANCE": "Wikipedia, Trance music, https://en.wikipedia.org/wiki/Trance_music",
}

ALL16 = " ".join(str(i) for i in range(1, 17))
def but(steps, skip):
    s = set(int(x) for x in skip.split())
    return " ".join(str(i) for i in steps if i not in s)

PATS = [
 # ------------------------------------------------------------------ ACID
 dict(g="ACID", n="ARMANDO 151", src="AT-ARM", bpm=122, lanes=dict(BD="1 5 9 13", CH="1 2G 4G 5 6G 8G 9 10G 12G 13 14G 16G", OH="3 7 11 15", PC="4G 10G 14G"),
      choice="CH velocities (source: 'different velocities', no values); PC (rim) steps: source says 'fills in spaces between the kick and open hat, catching them only occasionally', exact steps not in the text"),
 dict(g="ACID", n="ACID TECHNO GRID", src="SONAA", bpm=140, lanes=dict(BD="1 5 9 13", PC="5 13", CH="1 2 4 5 6 8 9 10 12 13 14 16", OH="3 7 11 15"), choice=""),
 dict(g="ACID", n="ACID TECHNO PYRAMID", src="SONAA", bpm=138, lanes=dict(BD="1A 5A 9A 13A", CH="5G 8A 11G", OH="1G 2G 3A 4 5G 6G 7 8 9G 10G 11 12 13G 14G 15 16", PC="4 12", CL="15G 16"),
      choice="OH velocities between kicks (source: 'velocities between 1 and 105, accented on the offbeat of beat 1', 'rise between each kick'); CL roll steps (source: 'a clap roll answers at the end of the bar')"),
 dict(g="ACID", n="SQUAT", src="SONAA", bpm=145, lanes=dict(BD="1A 5A 9A 13A", SN="5A 13A", CH="5G 8A 11G", OH="3A 7 11 15", PC="4 12"),
      choice="OH reduced to the offbeats (the 16th OH run is pattern 3)"),
 dict(g="ACID", n="PO TECHNO", src="PO", bpm=130, lanes=dict(BD="1 5 9 13 15", SN="5 13", CH="10", OH="3 7 11 15"), choice=""),
 dict(g="ACID", n="PO HOUSE", src="PO", bpm=122, lanes=dict(BD="1 5 9 13", SN="5 13", CY="1", OH="3 7 11 15"), choice=""),
 dict(g="ACID", n="PO HOUSE 2", src="PO", bpm=124, lanes=dict(BD="1 5 9 13", SN="5 13", CH=ALL16, OH="3 6 11 14"), choice=""),
 dict(g="ACID", n="CHICAGO 707", src="AT-CHI", bpm=123, lanes=dict(BD="1 5 9 13", CH="1 2G 4G 5 6G 8G 9 10G 12G 13 14G 16G", OH="3 7 11 15", CL="5 13", PC="3 7 11 15"),
      choice="CH velocities; OH steps (source: 'the open hat doesn't just play on the offbeat', grid not in the text); PC = tambourine on every offbeat (source)"),
 dict(g="ACID", n="CHICAGO TURN", src="AT-CHI", bpm=123, lanes=dict(BD="1 5 9 13 15G", CH="1 2G 4G 5 6G 8G 9 10G 12G 13 14G 16G", OH="3 7 11 15", CL="5 13", PC="3 7 11 15"),
      choice="as CHICAGO 707 plus the source's turnaround kick on the final offbeat, 'slightly lower velocity'"),
 dict(g="ACID", n="ARMANDO CLAP BAR", src="AT-ARM", bpm=122, lanes=dict(BD="1 5 9 13", CH="1 2G 4G 5 6G 8G 9 10G 12G 13 14G 16G", OH="3 7 11 15", CL="7 10 12 15", PC="16G"),
      choice="the source's 4th-bar syncopated clap fill + tambourine; clap steps not in the text"),
 dict(g="ACID", n="JACK GHOSTS", src="PO", bpm=125, lanes=dict(BD="1 5 9 13", SN="5A 8G 10G 13A 16G", OH="3 7 11 15"),
      choice="PO GHOST SNARE 1-A over the PO HOUSE kick/hat skeleton (combination is ours)"),
 dict(g="ACID", n="ACPERIENCE ROLL", src="AT-ROLL", bpm=130, fill=True, lanes=dict(BD="1 5 9 13", SN="1G 2G 3G 4G 5G 6G 7G 8G 9 10 11 12 13A 14A 15A 16A", OH="3 7 11 15"),
      choice="the source: 16th snare roll with a volume ramp (Hardfloor 'Acperience 1'); the ramp is quantised to 3 levels"),
 # ------------------------------------------------------------------ HOUSE
 dict(g="HOUSE", n="PO HOUSE", src="PO", bpm=124, lanes=dict(BD="1 5 9 13", SN="5 13", CY="1", OH="3 7 11 15"), choice=""),
 dict(g="HOUSE", n="PO HOUSE 2", src="PO", bpm=124, lanes=dict(BD="1 5 9 13", SN="5 13", CH=ALL16, OH="3 6 11 14"), choice=""),
 dict(g="HOUSE", n="BRIT HOUSE", src="PO", bpm=126, lanes=dict(BD="1 5 9 13", CL="5 13", CY="3 7 11 15", CH="1 2 4 5 6 8 9 10 12 13 14 16", OH="3 7 11 15"), choice=""),
 dict(g="HOUSE", n="FRENCH HOUSE", src="PO", bpm=124, lanes=dict(BD="1 5 9 13", CL="5 13", PC="1 2 3 5 7 8 9 10 11 13 15 16", CH=ALL16, OH="2 4 6 8 10 12 14 16"), choice="PC = shaker (SH)"),
 dict(g="HOUSE", n="DIRTY HOUSE", src="PO", bpm=125, lanes=dict(BD="1 3A 5 9 11 13A 16", SN="5 13A", CL="3A 5 9 11 13A", CH="11 16", OH="3A 11 15"), choice="the source's accent row (^ on 3 and 13) applied to every voice on those steps (909 Total Accent)"),
 dict(g="HOUSE", n="DEEP HOUSE", src="PO", bpm=120, lanes=dict(BD="1 5 9 13", CL="5 13", CH="2 8 10", OH="3 7 11 15"), choice=""),
 dict(g="HOUSE", n="DEEPER HOUSE", src="PO", bpm=120, lanes=dict(BD="1 5 9 13", CL="2 10", TM="3 8 11", PC="4 9", OH="3 7 11 12 15"), choice="TM = mid tom, PC = shaker"),
 dict(g="HOUSE", n="SLOW DEEP HOUSE", src="PO", bpm=115, lanes=dict(BD="1 5 9 13", CL="5 13", PC=ALL16, CH="1 5 9 13", OH="3 4 7 8 10 11 13"), choice="PC = shaker"),
 dict(g="HOUSE", n="MR HOUSE", src="MR-4x4", bpm=125, lanes=dict(BD="1 5 9 13", CL="5 13", OH="3 7 11 15"), choice=""),
 dict(g="HOUSE", n="NY JACKIN", src="MR-4x4", bpm=124, lanes=dict(BD="1 5 9 13", CL="5 13", OH="3 7 11 15", SN="8G 14G"),
      choice="source: ghost snares 'sparsely dropped on even 16th-notes'; the two steps are ours"),
 dict(g="HOUSE", n="JERSEY 909", src="AT-JER", bpm=122, lanes=dict(BD="1 5 9 13", CL="5A 13A", SN="2G", OH="3 7 11 15", CH="8G 12 16G"),
      choice="SN noise 'after the first kick of each bar' (step 2 ours); CH steps/velocities ours (source: 'a few carefully placed closed hats')"),
 dict(g="HOUSE", n="CHICAGO 21C", src="AT-CHI", bpm=123, lanes=dict(BD="1 5 9 13", CH="1 2G 4G 5 6G 8G 9 10G 12G 13 14G 16G", OH="3 7 11 15", CL="5 13", PC="3 7 11 15"),
      choice="CH velocities; PC = tambourine on every offbeat (source)"),
 # ------------------------------------------------------------------ TECHNO
 dict(g="TECHNO", n="PO TECHNO", src="PO", bpm=130, lanes=dict(BD="1 5 9 13 15", SN="5 13", CH="10", OH="3 7 11 15"), choice=""),
 dict(g="TECHNO", n="BELLEVILLE", src="AT-BEL", bpm=122, lanes=dict(BD="1 5 9 13", CL="5 13", OH="3 7 11 15", CH="1G 2G 4 5G 6G 8 9G 10G 12 13G 14G 16"),
      choice="CH: source has two closed hats (fast-attack one mainly on offbeats + a soft 16th 'mid hat'); merged into one lane, velocities ours"),
 dict(g="TECHNO", n="BELLEVILLE DOUBLE", src="AT-BEL", bpm=122, lanes=dict(BD="1 5 9 13", CL="5 13", OH="3 7 11 12 15", CH="1G 2G 4 5G 6G 8 9G 10G 13G 14G 16"),
      choice="the source's 'double hit' Detroit trick; which step doubles is ours"),
 dict(g="TECHNO", n="THUMPING", src="AT-THU", bpm=132, lanes=dict(BD="1 5 9 13", SN="3 7 11 14 15", CH="2G 3 4G 6G 7 8G 10G 11 12G 14 15 16", TM="15", PC="1 2", CY="1 5 9 13"),
      choice="SN 'on off beats and 16ths' (the 16th step 14 is ours); CH merges Hat 1 (offbeats) and Hat 2 (16ths); PC tuned rim 'emphasised the beginning of each bar' (steps ours); TM 'the final off beat of each bar' and CY 'same pattern as the kick' are from the source"),
 dict(g="TECHNO", n="THUMPING VAR", src="AT-THU", bpm=134, lanes=dict(BD="1 5 9 13", SN="3 7 11 15", CH="2G 3 4G 6G 7 8G 10G 11 12G 14 15 16", TM="8 15", PC="1 2", CY="1 5 9 13"),
      choice="THUMPING with the tom varied ('this can be varied throughout the track', source; the extra tom step 8 is ours)"),
 dict(g="TECHNO", n="DRIVEN RIDE", src="AT-DRV", bpm=124, lanes=dict(BD="1 5 9 13", CY="1G 2 3G 4 5G 6 7G 8 9G 10 11G 12 13G 14 15G 16", CL="5 13"),
      choice="CY 'on every 16th note, velocity down on the up and down beats' (source); CL on 2 and 4 is ours (not in the text read)"),
 dict(g="TECHNO", n="RUMBLE RIDE", src="AT-RUM", bpm=130, lanes=dict(BD="1A 5A 9A 13A", CY="1 3 5 7 9 11 13 15"), choice=""),
 dict(g="TECHNO", n="PROGRESSIVE", src="AT-PRO", bpm=135, lanes=dict(BD="1 5 9 13", CL="1G 5G 9G 13G", CH="1G 2G 3 4G 5G 6G 7 8G 9G 10G 11 12G 13G 14G 15 16G", PC="4G 7G 12G 14G"),
      choice="CL layered under every kick at -30 dB (source); CH 16ths + an 808 hat on the off-beat merged (accented offbeats ours); PC rim/cowbell 'emphasise the off-beats and syncopation, very quiet' (steps ours)"),
 dict(g="TECHNO", n="MR PERC TECHNO", src="MR-4x4", bpm=130, lanes=dict(BD="1 5 9 13", CH=ALL16, PC="3 4 11G 12G", TM="7 15"),
      choice="source: 'churning hi-hats and call-and-answer perc interplay'; the perc/tom steps are ours"),
 dict(g="TECHNO", n="DETROIT ACCENT", src="PO", bpm=128, lanes=dict(BD="1A 5A 9A 13A 15", SN="5 13", CH="10", OH="3 7 11 15"),
      choice="PO TECHNO with 909 Total Accent on the quarter notes (Aulart 'add an accent on the quarter notes', https://www.aulart.com/blog/create-a-detroit-techno-pattern-with-the-tr-909/)"),
 dict(g="TECHNO", n="MUTE BAR", src="AT-BEL", bpm=125, lanes=dict(BD="1 5 9 13", CL="5 13", CH="1G 2G 4 5G 6G 8 9G 10G 12 13G 14G 16"),
      choice="the source's 'mute a sound now and then' (open hats muted)"),
 dict(g="TECHNO", n="TECHNO 16 ROLL", src="MR-4x4", bpm=130, fill=True, lanes=dict(BD="1 5 9 13", SN="1G 2G 3G 4G 5G 6G 7G 8G 9 10 11 12 13A 14A 15A 16A", CH=ALL16),
      choice="'16th-note snare roll builds ... at the end of eight- or 16-bar sections' (source, tech-house step); ramp quantised"),
 # ------------------------------------------------------------------ TRANCE
 dict(g="TRANCE", n="ZYN TRANCE", src="ZYN", bpm=138, lanes=dict(BD="1 5 9 13", CL="5 13", OH="3 7 11 15"), choice=""),
 dict(g="TRANCE", n="MR TRANCE", src="MR-BEATS", bpm=140, lanes=dict(BD="1 5 9 13", SN="5 13", CL="5 13", CH="1 2 4 5 6 8 9 10 12 13 14 16", OH="3 7 11 15"),
      choice="the source's 'extra kicks' are in an image only: not transcribed"),
 dict(g="TRANCE", n="CLASSIC DRIVE", src="PATCH", bpm=138, lanes=dict(BD="1A 5A 9A 13A", CH="1G 2G 3G 4G 5G 6G 7G 8G 9G 10G 11G 12G 13G 14G 15G 16G", OH="3 7 11 15", CL="5 13", PC="16G"),
      choice="", chance={"CH": {2: 90, 4: 90, 6: 90, 8: 90, 10: 90, 12: 90, 14: 90, 16: 90}, "PC": {16: 50}}),
 dict(g="TRANCE", n="TRANCE RIDE", src="ZYN", bpm=138, lanes=dict(BD="1 5 9 13", CL="5 13", OH="3 7 11 15", CY="1 3 5 7 9 11 13 15"), choice="the source's 'add a ride on the eighths'"),
 dict(g="TRANCE", n="FRANTIC 16", src="MR-BEATS", bpm=140, lanes=dict(BD="1 5 9 13", CL="5 13", CH="1 2 4 5 6 8 9 10 12 13 14 16", OH="3 7 11 15"), choice=""),
 dict(g="TRANCE", n="PROG TRANCE", src="ZYN", bpm=132, lanes=dict(BD="1 5 9 13", CL="5 13", OH="3 7 11 15", CH="2G 4G 6G 8G 10G 12G 14G 16G"),
      choice="132 BPM 'slower, progressive' (source); the soft 16th CH layer is ours"),
 dict(g="TRANCE", n="DRIVE RIDE", src="PATCH", bpm=138, lanes=dict(BD="1A 5A 9A 13A", CH="1G 2G 3G 4G 5G 6G 7G 8G 9G 10G 11G 12G 13G 14G 15G 16G", OH="3 7 11 15", CL="5 13", CY="1 3 5 7 9 11 13 15"),
      choice="CLASSIC DRIVE + the ZYN ride on the eighths (combination ours)"),
 dict(g="TRANCE", n="UPLIFT", src="ZYN", bpm=138, lanes=dict(BD="1 5 9 13", CL="5A 13A", SN="5 13", OH="3 7 11 15", CH="16G"), choice="SN doubled with CL (MR-BEATS 'clap in time with the snare'); CH pickup on 16 ours"),
 dict(g="TRANCE", n="ROLL 16THS", src="AT-ROLL", bpm=138, fill=True, lanes=dict(BD="1 5 9 13", SN=ALL16), choice="Roll 1 (every 16th)"),
 dict(g="TRANCE", n="ROLL ACCENT 4", src="AT-ROLL", bpm=138, fill=True, lanes=dict(BD="1 5 9 13", SN="1A 2G 3G 4G 5A 6G 7G 8G 9A 10G 11G 12G 13A 14G 15G 16G"), choice="Roll 7 (first of four hard)"),
 dict(g="TRANCE", n="ROLL SPEED-UP", src="AT-ROLL", bpm=138, fill=True, lanes=dict(BD="1 5 9 13", SN="1G 5G 9 11 13A 14A 15A 16A"),
      choice="Roll 9 (quarters, eighths, 16ths) compressed into one bar (the source spreads it over a longer roll)"),
 dict(g="TRANCE", n="BUILD NO KICK", src="ZYN", bpm=138, fill=True, lanes=dict(SN="1G 2G 3G 4G 5 6 7 8 9 10 11 12 13A 14A 15A 16A", OH="3 7 11 15"),
      choice="'Before the drop, take out the kick and use the fill bar for a snare roll' (source); velocity ramp per WP-TRANCE 'build in velocity'"),
]

VEL = {"": 2, "A": 3, "G": 1}

def parse(p):
    grid = [[0] * 16 for _ in LANES]
    for ln, s in p["lanes"].items():
        li = LANES.index(ln)
        for tok in s.split():
            suf = tok[-1] if tok[-1] in "AG" else ""
            st = int(tok[:-1] if suf else tok)
            assert 1 <= st <= 16, (p["n"], tok)
            grid[li][st - 1] = VEL[suf]
    # choke: an open hat cuts the closed hat on the same step (MR-BEATS "deleting the closed hat on each"; AT-CHI mute group)
    for s in range(16):
        if grid[4][s] and grid[3][s] and p["g"] == "TRANCE":
            grid[3][s] = 0
    return grid

def stats(genre):
    ps = [p for p in PATS if p["g"] == genre and not p.get("fill")]
    n = len(ps)
    hit = [[0] * 16 for _ in LANES]; acc = [[0] * 16 for _ in LANES]; gh = [[0] * 16 for _ in LANES]
    for p in ps:
        g = parse(p)
        for l in range(8):
            for s in range(16):
                v = g[l][s]
                if v: hit[l][s] += 1
                if v == 3: acc[l][s] += 1
                if v == 1: gh[l][s] += 1
    prob = [[round(255 * hit[l][s] / n) for s in range(16)] for l in range(8)]
    pacc = [[round(255 * acc[l][s] / hit[l][s]) if hit[l][s] else 0 for s in range(16)] for l in range(8)]
    pgh = [[round(255 * gh[l][s] / hit[l][s]) if hit[l][s] else 0 for s in range(16)] for l in range(8)]
    dens = sum(sum(1 for v in row if v) for p in ps for row in parse(p)) / n
    return n, prob, pacc, pgh, dens

# per-genre groove (each value cited in the write-up; swing in the 50 % = straight convention of AT-BEL)
GROOVE = {
    "ACID":   dict(swing=54, bpm=(120, 145), dflt_bpm=125, fill="ROLL"),
    "HOUSE":  dict(swing=58, bpm=(115, 130), dflt_bpm=124, fill="ROLL"),
    "TECHNO": dict(swing=56, bpm=(120, 150), dflt_bpm=130, fill="TOMS"),
    "TRANCE": dict(swing=50, bpm=(132, 140), dflt_bpm=138, fill="ROLL"),
}

def c_out():
    assert len(PATS) == 48
    for g in GENRES:
        assert sum(1 for p in PATS if p["g"] == g) == 12, g
    o = []
    o.append("/* SPDX-License-Identifier: GPL-3.0-only */")
    o.append("/* GENERATED by common/drums/gen_drum_patterns.py: the 4 x 12 genre drum patterns (each transcribed from the source")
    o.append(" * named in its comment, see tb303-research/drum-genre-research.md) and the generator's per-genre probability tables")
    o.append(" * (hit / accent / ghost frequency per lane and step over the 10..12 non-fill patterns of the genre, 0..255). */")
    o.append("#ifndef TB303_DRUM_PAT_H\n#define TB303_DRUM_PAT_H\n#include <stdint.h>")
    o.append("#define TBD_NGENRE 4u\n#define TBD_NFAC 12u\n#define TBD_LANES 8u")
    o.append('static const char *const TBD_GENRE_NAME[TBD_NGENRE] = {"ACID", "HOUSE", "TECHNO", "TRANCE"};')
    o.append('static const char *const TBD_LANE_NAME[TBD_LANES] = {%s};' % ", ".join('"%s"' % x for x in LANE_NAME))
    o.append("/* a factory pattern: per lane 16 x 2-bit velocity (0 off, 1 ghost, 2 hit, 3 accent; step s in bits 2s..2s+1),")
    o.append(" * chance (percent of the time a step plays, 100 = always) only where the source gives one */")
    o.append("typedef struct { uint32_t v[TBD_LANES]; uint8_t bpm, fill; char name[18]; } tbd_fac_t;")
    o.append("static const tbd_fac_t TBD_FAC[TBD_NGENRE * TBD_NFAC] = {")
    for p in PATS:
        g = parse(p)
        words = []
        for l in range(8):
            w = 0
            for s in range(16):
                w |= g[l][s] << (2 * s)
            words.append("%uu" % w)   # (decimal: the build check reads 0x02xxxxxx as an XIP address)
        o.append('    {{%s}, %d, %d, "%s"},   /* %s [%s] */' % (", ".join(words), p["bpm"], 1 if p.get("fill") else 0, p["n"][:17], p["g"], p["src"]))
    o.append("};")
    o.append("/* step chances from the sources (Patchpad CLASSIC DRIVE only); index = factory pattern, lane, step */")
    o.append("typedef struct { uint8_t pat, lane, step, pct; } tbd_chance_t;")
    ch = []
    for i, p in enumerate(PATS):
        for ln, d in p.get("chance", {}).items():
            for st, pc in d.items():
                ch.append("{%d, %d, %d, %d}" % (i, LANES.index(ln), st - 1, pc))
    o.append("static const tbd_chance_t TBD_FAC_CHANCE[] = {%s};" % ", ".join(ch))
    o.append("#define TBD_NCHANCE %du" % len(ch))
    for name, k in (("TBD_PROB", 1), ("TBD_PACC", 2), ("TBD_PGHOST", 3)):
        o.append("static const uint8_t %s[TBD_NGENRE][TBD_LANES][16] = {" % name)
        for gname in GENRES:
            t = stats(gname)[k]
            o.append("    { /* %s */" % gname)
            for l in range(8):
                o.append("        {%s},   /* %s */" % (", ".join("%3d" % x for x in t[l]), LANE_NAME[l]))
            o.append("    },")
        o.append("};")
    o.append("static const uint8_t TBD_GENRE_SWING[TBD_NGENRE] = {%s};" % ", ".join(str(GROOVE[g]["swing"]) for g in GENRES))
    o.append("static const uint8_t TBD_GENRE_BPM[TBD_NGENRE][3] = {%s};   /* low, high, default */" % ", ".join("{%d, %d, %d}" % (GROOVE[g]["bpm"][0], GROOVE[g]["bpm"][1], GROOVE[g]["dflt_bpm"]) for g in GENRES))
    o.append("static const uint8_t TBD_GENRE_DENS[TBD_NGENRE] = {%s};   /* mean hits per bar of the non-fill patterns */" % ", ".join(str(round(stats(g)[4])) for g in GENRES))
    o.append("#endif")
    return "\n".join(o)

def md_out():
    o = []
    for g in GENRES:
        n, prob, pacc, pgh, dens = stats(g)
        o.append("#### %s: hit probability per step, %% (over %d non-fill source patterns; mean %.1f hits per bar)\n" % (g, n, dens))
        o.append("| lane | " + " | ".join(str(i) for i in range(1, 17)) + " |")
        o.append("|---|" + "---|" * 16)
        for l in range(8):
            o.append("| %s | " % LANE_NAME[l] + " | ".join("%d" % round(100 * x / 255) if x else "." for x in prob[l]) + " |")
        o.append("")
    o.append("#### The 48 patterns\n")
    for i, p in enumerate(PATS):
        g = parse(p)
        o.append("**%s %d: %s** (%d BPM%s) [%s]%s\n" % (p["g"], i % 12 + 1, p["n"], p["bpm"], ", fill/build" if p.get("fill") else "", p["src"], (" -- " + p["choice"]) if p["choice"] else ""))
        o.append("```")
        for l in range(8):
            if any(g[l]):
                o.append("%-6s %s" % (LANE_NAME[l], " ".join("".join(".gxX"[g[l][s]] for s in range(q * 4, q * 4 + 4)) for q in range(4))))
        o.append("```")
    return "\n".join(o)

if __name__ == "__main__":
    print(md_out() if "--md" in sys.argv else c_out())
