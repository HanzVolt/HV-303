#!/bin/sh
# v2.2 host checks (both boards, each its own build). Replaces the v1.4-v2.1 check scripts (v14..v18, v20, v21, which drove the old
# navigation and the CLASSIC skin; their jobs are done here by the equivalence tests against v2.1.1):
#  1. SOUND UNCHANGED: every tests-host script of v2.1.1, translated to the v2.2 buttons (translate_nav.py), renders the same WAV from v2.2
#     built with -DTB_NO_AGC -DTBR_TWEAK=0 as from the v2.1.1 build (git da29b6e) -- bit for bit; the only allowed difference is the GLO model
#     switch, which v2.2 does when the button is released (the audio may differ from that tap on). The DISPLAY scripts are skipped (page gone).
#  2. OLD SAVES: the v1.3 .. v2.1.1 store fixtures load and play the same in v2.2 (NO_AGC) as in v2.1.1.
#  3. AUTO-GAIN: factory cell gain 0; RESO 127 / CUTOFF 0 untouched; OVERDRIVE 25 -> 127 adds <= 5 dB (the build without it: > 10 dB); RESO 0 is
#     <= 3.5 dB over RESO 20 at the same CUTOFF (both models), limiter hold <= 3.5 %; DEVILFISH OVERDRIVE 0 silent.
#  4. PAD DUCK: 0 = bit for bit the build without it (check 1); > 0 lowers GHOST under the 303.
#  5. LIVE: the 303 mute ramps to silence and back, the drums mute, GLO held leaves LIVE.
#  6. RADIO (full 5-minute show, with its TWEAK moves): user patterns INTACT, RESONANCE <= 70 outside excursions and <= 59 on the drop downbeats,
#     excursions happen, the TWEAK events happen; stopping hands back (a RESONANCE turned during the hand-back stays); -DTBR_TWEAK=0 still runs.
#  8. v2.2.1 COMP (the 303 compressor; OFF = the v2.2 output sample for sample, ON: true peak <= -1 dBTP at the worst knobs, the drums = the drum bus exactly, saved), RADIO (comp forced on, 303 within +-3 LU, drops hold the level,
#     pad -20..-6 LU from the 303 (v2.2.7 G2), true peak <= -1 dBTP, drums exact), RADIO from 15 screens and back, single / slow / reversed OCT never start it.
#  10. v2.2.2 RADIO's BUILD variants: 8 of them, none twice in a row, the full 16th snare roll in a minority, the SHORT build's gap, same seed same builds.
#  11. v2.2.3 RADIO K2 KEY / K3 SCALE (re-key keeps the line's rhythm, accents, slides; in key; AUTO = no change; restart AUTO) and K4 pad roll (8 feels, no repeats, 303 bit-identical, faded: no click, level within 1.2 LU).
#  12. v2.2.3 RADIO HOUSE (v2.2.7: fills only on the last bar of a drop, the four section-end fills; the 303 also rests for the transition moves): never twice in a row,
#     played by the drums, no 16-hit roll, the gaps silent; the 303 rests only at the HOUSE places and comes back; the switch-ups happen; same seed same show.
#  13. v2.2.7 RADIO pad play styles (the v2.2.2 pad engine and voice, 8 styles from the genre bags, EARLY 15..45 %, each style shaped as designed, no pad-free
#     plan, the pad behind the 303 per style, the 303 never over the drums): v22/pads.py.
#  16. v2.2.7 KICK DRIVE (DRUMS 3/8 K4; 0 = v2.2.7 bit for bit; saved) and RADIO's per-song kick (4 flavors, never twice in a row, genre weights): v22/kick.py.
#  17. v2.2.8 RADIO MIX (FX while RADIO plays: DRUMS / 303 / PAD 0 = mute .. 64 = 0 dB .. 127 = +6 dB; v2.2.12: the 4th is 101 LEVEL, was KICK DRIVE; untouched = v2.2.7 sample for sample; mutes exact,
#     ramped; +6 dB within the ceilings; stored ver 9 only after the hand-back, never while RADIO plays; v2.2.7 saves migrate): v22/mix.py.
#  20. v2.2.11 RADIO's HV-101 part (one role per genre, sections, locks, levels by measurement; RADIO off = v2.2.10): v22/radio101.py.
#  22. v2.2.13 FM-1 KEYS 303 / 101: v22/keys101.py.
#  23. v2.2.14 FM-1 RADIO's 101 tiers (the draw per genre, never FEATURED twice, tiers off = v2.2.13, the show unchanged, windows and hand-backs, triplets, half-time, no dropped events, levels, true peak): v22/tier101.py.
#  21. v2.2.12 RADIO MIX 101 LEVEL (4th knob, was KICK DRIVE): untouched = 2dc66cf sample for sample, the kick fixed, scales / mutes the 101, stop restores, v2.2.11 records load: v22/lvl101.py.
#  19. v2.2.9 the SH-101 voice (OFF = v2.2.8 (688988c) sample for sample, ON plays under the clip, RADIO unchanged, its own save in blob 3, the nine pages draw): v22/sh101.py.
#  18. v2.2.8 RADIO snare rolls only as the build into a drop and as a phrase / section-end fill (never in a groove, never over 4 bars; the factory ROLL patterns stay out of RADIO): v22/snare.py.
#  7. page titles <= 23 characters and the LARGE layout fits (TB_TITLE_CHECK, TB_FIT_CHECK).
#  9. the robot DJ (RADIO visualizer, both boards; v2.2.4 pose frames: each pose his picture plus its sprite exactly, crossfaded whole-pose moves on 16ths,
#     knob poses and home held >= 2 beats, knob poses follow the knob RADIO turns) and the lossless kit (sample for sample the shared kit): v22/robot.py.
# Needs ffmpeg (loudness), numpy, python3, git (the v2.1.1 sources; or V211_SRC=<dir with fm1/ smk37/>). Nothing leaves the box.
set -e
cd "$(dirname "$0")"
REPO=$(cd .. && pwd)
../common/sync.sh > /dev/null
ROOT=$(cd "$(dirname "$0")/.." && pwd)
W=${V22C_DIR:-$ROOT/tmp-work/v22c}; rm -rf $W; mkdir -p $W/base $W/base22 $W/tree $W/o $ROOT/tmp-work
fail=0
pass() { echo "PASS $*"; }
bad() { echo "FAIL $*"; fail=1; }
if [ -n "$V211_SRC" ]; then cp -r $V211_SRC/. $W/base/; else git -C $REPO archive da29b6e | tar -x -C $W/base; fi
git -C $REPO archive 5560d26 | tar -x -C $W/base22   # the v2.2 release commit: COMP OFF must sound exactly like it
mkdir -p $W/base227; git -C $REPO archive 2e33694 | tar -x -C $W/base227   # v2.2.7 drum mix, before G2: KICK DRIVE 0 must sound exactly like it
mkdir -p $W/base228; git -C $REPO archive cd85698 | tar -x -C $W/base228   # v2.2.7 as released: RADIO MIX untouched must sound exactly like it
# v2.2.8 snare rule: RADIO's snare rolls changed on purpose, so the RADIO MIX reference is v2.2.7 plus that one change (the commit "RADIO snare rolls only as builds ...")
SNC=$(git -C $REPO log --format=%H -1 --grep='RADIO snare rolls only as builds')
[ -n "$SNC" ] && git -C $REPO diff $SNC^ $SNC -- common fm1/firmware smk37/firmware | (cd $W/base228 && patch -p1 -s)
for b in fm1 smk37; do mkdir -p $W/tree/$b; cp -r $REPO/$b/firmware $REPO/$b/tests $W/tree/$b/; done
(cd $W && python3 $REPO/tools/agc/tap_patch.py)          # taps (TAP303 / TAPMIX) and TB_KN / TB_BASSON / TB_DRUMS in a scratch copy only
hb() {   # hb <tree> <board> <out> [cflags]
  R=$1; bd=$2; O=$3; shift 3; D=""; [ $bd = smk37 ] && D="-DBOARD_SMK37=1"
  cc -O2 -w -DDINGHY_HOST -DAPP_VER=\"2.2.8-3030\" $D "$@" -I$R/$bd/firmware/hal -I$R/$bd/firmware/src -I$R/$bd/firmware/gen -o $O $R/$bd/firmware/src/volt.c -lm
}
for b in fm1 smk37; do
  hb $W/base $b $W/v211_$b
  hb $REPO $b $W/e_$b -DTB_NO_AGC -DTBR_TWEAK=0
  hb $W/tree $b $W/t_$b                        # full v2.2, with taps
  hb $W/tree $b $W/tn_$b -DTB_NO_AGC           # the same without the auto-gain (raw level)
  hb $W/tree $b $W/t0_$b -DTBR_TWEAK=0         # without the RADIO TWEAK
  hb $REPO $b $W/f_$b                          # as shipped (title / fit checks)
  hb $REPO $b $W/fz_$b -DTBR_101=0             # v2.2.11: as shipped without RADIO's own 101 part (the checks of RADIO as it was)
  hb $REPO $b $W/fq_$b -DTBR_TIER=0            # v2.2.14: as shipped without the 101 tiers (= v2.2.13: v22/tier101.py B)
  hb $W/base22 $b $W/b22_$b                    # v2.2 (5560d26), for the COMP OFF = v2.2 comparison
  hb $W/base227 $b $W/b227_$b                  # v2.2.7 (2e33694): clean kick, for the KICK DRIVE 0 = v2.2.7 comparison
  hb $W/base228 $b $W/b228_$b                  # v2.2.7 as released (cd85698) + the v2.2.8 snare rule: RADIO MIX untouched = it, and its ver 8 saves
done

# ---- 1. translated-navigation equivalence against v2.1.1
python3 v22/eqv.py $W $REPO || fail=1
# ---- 2. old saves
python3 v22/saves.py $W $REPO || fail=1
# ---- 3. auto-gain, 4. PAD DUCK
python3 v22/agc.py $W $REPO || fail=1
# ---- 5. LIVE
python3 v22/live.py $W $REPO || fail=1
# ---- 6. RADIO
python3 v22/radio.py $W $REPO || fail=1
# ---- 8. v2.2.1: COMP, RADIO levels / pad / peaks, RADIO from every screen
python3 v22/comp.py $W $REPO || fail=1
# ---- 10. v2.2.2: RADIO's BUILD variants
python3 v22/builds.py $W $REPO || fail=1
# ---- 11. v2.2.3: RADIO's KEY / SCALE / pad roll knobs
python3 v22/knobs.py $W $REPO || fail=1
# ---- 12. v2.2.3: RADIO HOUSE structure (fills by phrase, drum layers, 303 rests and switch-ups)
python3 v22/house.py $W $REPO || fail=1
# ---- 13. v2.2.4: RADIO's calm pad (density, voices, register against the 303, pad-free moments, K8 brings it back)
python3 v22/pads.py $W $REPO || fail=1
# ---- 14. v2.2.5: RADIO GOA
python3 v22/goa.py $W $REPO || fail=1
# ---- 15. v2.2.6: GENRE lock, PHRYG DOM, pad styles, 8-bar mix
python3 v22/genre.py $W $REPO || fail=1
# ---- 16. v2.2.7: KICK DRIVE and RADIO's per-song kick
python3 v22/kick.py $W $REPO || fail=1
# ---- 17. v2.2.8: RADIO MIX (FX in RADIO: DRUMS / 303 / PAD / KICK DRIVE, saved after the hand-back)
python3 v22/mix.py $W $REPO || fail=1
# ---- 18. v2.2.8: RADIO's snare rolls
python3 v22/snare.py $W $REPO || fail=1
# ---- 19. v2.2.9: the SH-101 voice (OFF = v2.2.8 sample for sample; ON plays; RADIO unchanged; blob 3 save; the pages)
mkdir -p $W/sh101; python3 v22/sh101.py $W/sh101 $REPO || fail=1
# ---- 20. v2.2.11: RADIO's HV-101 part (RADIO off = v2.2.10 sample for sample; the show is the same without it; per genre role, key, sections, level, register; locks, INTENSITY, SEQ skip, hand-back)
mkdir -p $W/r101; python3 v22/radio101.py $W $REPO || fail=1
# ---- 21. v2.2.12: RADIO MIX 101 LEVEL (the 4th knob, was KICK DRIVE): untouched = 2dc66cf (v2.2.11) sample for sample; the kick is fixed; it scales and mutes the 101; a stop restores; v2.2.11 records load
mkdir -p $W/b2dc; git -C $REPO archive 2dc66cf | tar -x -C $W/b2dc
for b in fm1 smk37; do hb $W/b2dc $b $W/b2dc_$b; done
python3 v22/lvl101.py $W $REPO || fail=1
# ---- 22. v2.2.13 (FM-1 only): KEYS 303 / 101 (OCT+ then OCT-): the switch and its timing, RADIO's combo = v2.2.12, live 101 notes / glide / held key over the line, MIDI, the 34 settings, boot on the 303; keys on the 303 = v2.2.12 sample for sample (both boards)
mkdir -p $W/b2212; git -C $REPO archive 5c1b7ec | tar -x -C $W/b2212
for b in fm1 smk37; do hb $W/b2212 $b $W/b2212_$b; done
python3 v22/keys101.py $W $REPO || fail=1
mkdir -p $W/t101; python3 v22/tier101.py $W $REPO || fail=1
# ---- 7. titles and layout
for b in fm1 smk37; do
  printf "100 end\n" > $W/o/end.txt
  TB_TITLE_CHECK=1 TB_FIT_CHECK=1 HOST_STORE= $W/f_$b $W/o/fit_$b $W/o/end.txt > $W/o/fit_$b.txt 2>&1 || true
  grep -E "^title:" $W/o/fit_$b.txt | grep -q PASS && pass "$b page titles: $(grep -E '^title:' $W/o/fit_$b.txt)" || bad "$b page titles: $(grep -E '^title:' $W/o/fit_$b.txt)"
  grep -E "^fit:.*checks, 0 fail: PASS" $W/o/fit_$b.txt > /dev/null && pass "$b layout: $(grep -E '^fit:.*checks' $W/o/fit_$b.txt)" || bad "$b layout fit: $(grep '^fit:' $W/o/fit_$b.txt | tail -1)"
done
# ---- 9. SMK robot DJ and the lossless kit
python3 v22/robot.py $W $REPO || fail=1
[ $fail = 0 ] && echo "v2.2 host checks: ALL PASS" || { echo "v2.2 host checks: FAIL"; exit 1; }
