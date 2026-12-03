#!/bin/sh
# v1.9 SCENES host checks (both boards).
#  1. a fresh unit: pad OFF, STYLE RIFF, EVERY BAR, CHORD TRIAD, PAD LINK OFF, the documented defaults
#  2. pad OFF: the demo scripts' WAV SHA-256 = the v1.7/v1.8 builds (bit-identical)
#  3. a v1.8 save (ver 5) loads with the exact mapping (CHORD, FOLLOW -> STYLE+EVERY, the rest kept), seeds default, PAD LINK OFF
#  4. a v1.7 save (ver 4) the same; v1.5 / v1.4 / v1.3 saves load with the pad at its defaults
#  5. a ver 6 save round-trips every pad setting and all 16 scene seeds
#  6. RIFF follows the 303 step by step: a minor riff whose 2nd half sits on iv -> chords i, iv, i, iv (1/2 bar);
#     a bVI / bVII riff -> bVI, bVII; every chord moves each voice by at most 5 semitones (voice leading)
#  7. RIFF follows EVOLVE (the chords change after an evolve applies, and are identical before) and ACID GEN
#  8. STYLE HOLD keeps one chord; LOOP and WALK move between degrees of the key
#  9. PAD LINK: OFF -> an evolve / a new pattern leaves the scene seeds alone; ON -> evolve mutates one part of the seed, a new pattern rolls it
# 10. STOP: the pad no longer drones (the level after STOP equals the pad-OFF level; v1.8 stayed at ~1066 RMS)
# 11. the pad alone (host: TB_PADONLY): STAB and COMP are audible and silent after STOP; BREATH swells and falls
# Nothing leaves the box.
set +e
cd "$(dirname "$0")"
W=/tmp/v19c; mkdir -p $W
fail=0
sha() { sha256sum "$1" | cut -d' ' -f1; }
pass() { echo "PASS $*"; }
bad() { echo "FAIL $*"; fail=1; }
WANT_FM1=19e33470cbf7af7cf00495b42365836c280ea33844e70d11690853210ed8dac4
WANT_SMK=6d5a754736e63ea60c1a15ebea632eaa440f9146e52e272ff283c2ff8e09c93d
cfgline() { grep -m1 "pad cfg $2" "$1" | sed 's/pad cfg [a-z]*: //'; }
# the first N chord degrees of a log, as a string like "0303..."
degs() { grep "pad: chord" "$1" | awk '{printf "%s", $4}'; }
for b in fm1 smk37; do
  T=../$b; D=""; [ $b = smk37 ] && D="-DBOARD_SMK37=1"
  cc -O2 -w -DDINGHY_HOST -DAPP_VER=\"1.9.1-3030\" $D -I$T/firmware/hal -I$T/firmware/src -I$T/firmware/gen -o $W/h_$b $T/firmware/src/volt.c
  H=$W/h_$b
  EDIT=6; SEL=3; SAVE=9; ARP=10; PLAY=12; ENC=0; K1=2; K2=3; K3=4; K4=5
  [ $b = smk37 ] && { EDIT=13; SEL=8; SAVE=11; ARP=6; PLAY=16; ENC=1; K1=4; K2=5; K3=6; K4=7; }
  DEMO=fm1_demo.txt; [ $b = smk37 ] && DEMO=smk_demo.txt
  WANT=$WANT_FM1; [ $b = smk37 ] && WANT=$WANT_SMK
  # script pieces: open HARMONY (EDIT + 8 x SELECT); with the page index N turn the encoder N times
  nav() { printf "100 btn $EDIT\n"; i=0; while [ $i -lt 8 ]; do printf "%s enc $ENC 1\n" $((200 + 100 * i)); i=$((i + 1)); done; }
  printf "100 end\n" > $W/end.txt

  # 1. fresh unit
  rm -f $W/st.bin; HOST_STORE=$W/st.bin $H $W/f_$b $W/end.txt > $W/f_$b.log
  FRESH=$(cfgline $W/f_$b.log boot)
  case "$FRESH" in "on 0 level 80 style 0 every 3 chord 0 feel 0 hits 0 chance 80 drift 0 tone 40 lfo 30/25 lock 0 wave 0 link 0 "*) pass "fresh $b: pad OFF, STYLE RIFF, EVERY BAR, CHORD TRIAD, FEEL PAD, HITS SCENE, CHANCE 80, DRIFT 0, LOCK OFF, PAD LINK OFF";; *) bad "fresh $b: $FRESH";; esac
  grep -q "pad OFF" $W/f_$b.log || bad "fresh $b: banner not pad OFF"

  # 2. pad OFF bit-identical
  $H $W/d19_$b $DEMO > /dev/null
  g=$(sha $W/d19_$b.wav)
  [ "$g" = "$WANT" ] && pass "sound pad OFF $b ($DEMO): v1.9 = v1.7/v1.8 ($g)" || bad "sound pad OFF $b: $g want $WANT"

  # 3. a v1.8 save (ver 5): exact mapping, oracle = the 24 tail bytes of the record
  gunzip -c fixtures/v18-store-$b.bin.gz > $W/o18.bin
  HOST_STORE=$W/o18.bin $H $W/m18_$b $W/end.txt > $W/m18_$b.log
  python3 - $W/o18.bin $W/m18_$b.log "$FRESH" <<'PY' > $W/m18_$b.exp || true
import sys
d = open(sys.argv[1], 'rb').read(); o = 12268
assert int.from_bytes(d[o:o+4], 'little') == 5
t = d[o+1720-24:o+1720]
on, level, chord, follow, tone, lr, ld, lock, wave, mode, det, pwm, atk, dec = t[:14]; seed = int.from_bytes(t[16:20], 'little')
CH = [0, 2, 0, 0, 2, 2, 1, 1]; ST = [0, 0, 0, 0, 3, 2]; EV = [0, 0, 1, 3, 3, 3]
exp = "on %d level %d style %d every %d chord %d feel %d hits 0 chance 80 drift 0 tone %d lfo %d/%d lock %d wave %d link 0 snd %d/%d/%d/%d/%08x" % (
    on & 1, level, ST[follow % 6], EV[follow % 6], CH[chord & 7], mode, tone, lr, ld, lock, wave, det, pwm, atk, dec, seed)
log = open(sys.argv[2]).read()
got = [l for l in log.split('\n') if l.startswith('pad cfg boot')][0].split(': ', 1)[1]
seeds = got.split(' seeds ')[1]; fresh_seeds = sys.argv[3].split(' seeds ')[1]
print(exp)
print(got.split(' seeds ')[0])
print('SEEDS_DEFAULT' if seeds == fresh_seeds else 'SEEDS_CHANGED')
print('MIGRATED' if 'v1.8 record (ver 5' in log else 'NOT_MIGRATED')
PY
  e1=$(sed -n 1p $W/m18_$b.exp); e2=$(sed -n 2p $W/m18_$b.exp)
  if [ "$e1" = "$e2" ] && [ -n "$e1" ] && grep -q SEEDS_DEFAULT $W/m18_$b.exp && grep -q "^MIGRATED" $W/m18_$b.exp; then
    pass "v1.8 save $b: mapped exactly ($e1), 16 seeds at their defaults, PAD LINK OFF"
  else bad "v1.8 save $b: expected [$e1] got [$e2] $(tail -2 $W/m18_$b.exp | tr '\n' ' ')"; fi

  # 4. a v1.7 save (ver 4) and older
  gunzip -c fixtures/v17-store-$b.bin.gz > $W/o17.bin
  HOST_STORE=$W/o17.bin $H $W/m17_$b $W/end.txt > $W/m17_$b.log
  python3 - $W/o17.bin $W/m17_$b.log <<'PY' > $W/m17_$b.exp || true
import sys
d = open(sys.argv[1], 'rb').read(); o = 12268
assert int.from_bytes(d[o:o+4], 'little') == 4
t = d[o+1716-20:o+1716]
on, level, chord, follow, tone, lr, ld, lock, wave, mode, det, pwm, atk, dec = t[:14]; seed = int.from_bytes(t[16:20], 'little')
CH = [0, 2, 0, 0, 2, 2, 1, 1]; ST = [0, 0, 0, 0, 3, 2]; EV = [0, 0, 1, 3, 3, 3]
exp = "on %d level %d style %d every %d chord %d feel %d hits 0 chance 80 drift 0 tone %d lfo %d/%d lock %d wave %d link 0 snd %d/%d/%d/%d/%08x" % (
    on & 1, level, ST[follow % 6], EV[follow % 6], CH[chord & 7], mode, tone, lr, ld, lock, wave, det, pwm, atk, dec, seed)
log = open(sys.argv[2]).read()
got = [l for l in log.split('\n') if l.startswith('pad cfg boot')][0].split(': ', 1)[1].split(' seeds ')[0]
print(exp); print(got); print('MIGRATED' if 'v1.7 record (ver 4' in log else 'NOT_MIGRATED')
PY
  e1=$(sed -n 1p $W/m17_$b.exp); e2=$(sed -n 2p $W/m17_$b.exp)
  [ "$e1" = "$e2" ] && [ -n "$e1" ] && grep -q "^MIGRATED" $W/m17_$b.exp && pass "v1.7 save $b: mapped exactly ($e1)" || bad "v1.7 save $b: expected [$e1] got [$e2]"
  for v in 15 14 13; do
    gunzip -c fixtures/v$v-store-$b.bin.gz > $W/old.bin
    HOST_STORE=$W/old.bin $H $W/o${v}_$b $W/end.txt > $W/o${v}_$b.log
    c=$(cfgline $W/o${v}_$b.log boot)
    [ "$c" = "$FRESH" ] && pass "v1.$((v - 10)) save $b: pad at its defaults, pad OFF" || bad "v1.$((v - 10)) save $b: $c"
  done

  # 5. a ver 6 save round-trips: HARMONY (STYLE WALK +1... , EVERY, CHORD), PLAY, SOUND, PAD LINK, a new pattern (rolls the seed), SAVE x2
  { nav; i=0
    printf "1100 btn $SEL\n1200 enc $K1 -30\n1300 enc $K2 1\n1400 enc $K3 -2\n1500 enc $K4 2\n"
    printf "1600 enc $ENC 1\n1700 enc $K1 3\n1800 enc $K2 6\n1900 enc $K3 -17\n2000 enc $K4 23\n"
    printf "2100 enc $ENC 1\n2200 enc $K1 11\n2300 enc $K2 -7\n2400 enc $K3 5\n2500 enc $K4 1\n"
    printf "2600 btn $ARP\n2700 enc $ENC 1\n2800 enc $ENC 1\n2900 enc $K4 1\n"
    printf "3000 enc $ENC 1\n3100 btn $SEL\n3300 btn $SAVE\n3500 btn $SAVE\n3900 end\n"; } > $W/sv6_$b.txt
  rm -f $W/s6.bin; HOST_STORE=$W/s6.bin $H $W/sv6_$b $W/sv6_$b.txt > $W/sv6_$b.log
  HOST_STORE=$W/s6.bin $H $W/rl6_$b $W/end.txt > $W/rl6_$b.log
  c1=$(cfgline $W/sv6_$b.log save); c2=$(cfgline $W/rl6_$b.log boot)
  if [ -n "$c1" ] && [ "$c1" = "$c2" ] && grep -q "save: ver 7" $W/sv6_$b.log && [ "$c1" != "$FRESH" ] && grep -q "link 1" $W/sv6_$b.log; then
    s0=$(echo "$FRESH" | sed 's/.*seeds //' | cut -d' ' -f1); s1=$(echo "$c1" | sed 's/.*seeds //' | cut -d' ' -f1)
    [ "$s0" != "$s1" ] && pass "ver 6 save $b: every pad setting, PAD LINK and the 16 seeds round-trip (seed P1 $s0 -> $s1)" || bad "ver 6 save $b: the new pattern did not roll the seed"
  else bad "ver 6 save $b: save [$c1] reload [$c2]"; fi
  # a second save (reload, SAVE x2) keeps the same line
  printf "100 btn $SAVE\n300 btn $SAVE\n700 end\n" > $W/rs.txt
  HOST_STORE=$W/s6.bin $H $W/rs_$b $W/rs.txt > $W/rs_$b.log
  [ "$(cfgline $W/rs_$b.log save)" = "$c1" ] && pass "ver 6 save $b: load -> save again unchanged" || bad "ver 6 resave $b changed"

  # 6. RIFF tracks the 303 step by step. scale MINOR root C; EVERY 1/2 BAR (EVERY K3 -2 from BAR (v1.9.1 knob order: 1/2 BAR is two steps below 1 BAR))
  { nav; printf "1100 btn $SEL\n1200 enc $K3 -2\n1300 btn $PLAY\n9000 end\n"; } > $W/trk_$b.txt
  rm -f $W/s.bin
  TB_GEN="1 0" TB_PAT0="0 - 3 - 7 - 10 - 5 - 8 - 0^ - 8 -" HOST_STORE=$W/s.bin $H $W/trkA_$b $W/trk_$b.txt > $W/trkA_$b.log
  da=$(degs $W/trkA_$b.log | cut -c1-8)
  [ "$da" = "03030303" ] && pass "RIFF $b: C Eb G Bb | F Ab C Ab -> chords i iv i iv i iv i iv (per half bar, from the notes the 303 plays)" || bad "RIFF $b: degrees $da"
  rm -f $W/s.bin
  TB_GEN="1 0" TB_PAT0="8 - 0 - 3 - 8 - 10 - 2 - 5 - 10 -" HOST_STORE=$W/s.bin $H $W/trkB_$b $W/trk_$b.txt > $W/trkB_$b.log
  db=$(degs $W/trkB_$b.log | cut -c1-8)
  [ "$db" = "56565656" ] && pass "RIFF $b: Ab C Eb Ab | Bb D F Bb -> bVI bVII bVI bVII" || bad "RIFF $b B: degrees $db"
  python3 - $W/trkA_$b.log $W/trkB_$b.log <<'PY' && pass "voice leading $b: each voice moves at most 5 semitones between chords, 3 voices, inside 48..84" || bad "voice leading $b"
import sys, re
for f in sys.argv[1:]:
    ch = [list(map(int, re.findall(r'midi (\d+) (\d+) (\d+)', l)[0])) for l in open(f) if l.startswith('pad: chord')]
    assert len(ch) >= 8
    for a, c in zip(ch, ch[1:]):
        assert max(abs(x - y) for x, y in zip(sorted(a), sorted(c))) <= 5, (a, c)
    assert all(48 <= n <= 84 for c in ch for n in c), ch
PY

  # 7. RIFF follows EVOLVE (AUTO) and ACID GEN
  { printf "100 btn $ARP\n200 enc $ENC 1\n300 enc $ENC 1\n400 enc $K1 1\n500 enc $K2 2\n600 enc $K3 1\n700 btn $EDIT\n"
    i=0; while [ $i -lt 8 ]; do printf "%s enc $ENC 1\n" $((800 + 100 * i)); i=$((i + 1)); done
    printf "1700 btn $SEL\n1800 enc $K3 -2\n1900 btn $PLAY\n40000 end\n"; } > $W/evo_$b.txt
  rm -f $W/s.bin; { nav; printf "1100 btn $SEL\n1200 enc $K3 -2\n1300 btn $PLAY\n40000 end\n"; } > $W/noevo_$b.txt
  TB_GEN="1 0" TB_PAT0="0 - 3 - 7 - 10 - 5 - 8 - 0^ - 8 -" HOST_STORE=$W/s.bin $H $W/evoOn_$b $W/evo_$b.txt > $W/evoOn_$b.log
  rm -f $W/s.bin
  TB_GEN="1 0" TB_PAT0="0 - 3 - 7 - 10 - 5 - 8 - 0^ - 8 -" HOST_STORE=$W/s.bin $H $W/evoOff_$b $W/noevo_$b.txt > $W/evoOff_$b.log
  e_on=$(degs $W/evoOn_$b.log); e_off=$(degs $W/evoOff_$b.log)
  n_ev=$(grep -c "evolve applied" $W/evoOn_$b.log)
  pre=$(echo "$e_on" | cut -c1-16); pre0=$(echo "$e_off" | cut -c1-16)
  distinct_off=$(echo "$e_off" | fold -w1 | sort -u | wc -l)
  if [ "$pre" = "$pre0" ] && [ "$e_on" != "$e_off" ] && [ "$n_ev" -ge 2 ] && [ "$distinct_off" -eq 2 ]; then
    pass "RIFF follows EVOLVE $b: $n_ev evolves applied; chords equal the EVOLVE-off run until the first one ($pre), different after ($(echo "$e_on" | cut -c17-40)); EVOLVE off stays on i / iv"
  else bad "RIFF follows EVOLVE $b: on [$e_on] off [$e_off] evolves $n_ev"; fi
  { nav; printf "1100 btn $SEL\n1200 enc $K3 -2\n1300 btn $PLAY\n6000 btn $ARP\n6100 btn $SEL\n16000 end\n"; } > $W/gen_$b.txt
  rm -f $W/s.bin; TB_GEN="1 0" TB_PAT0="0 - 3 - 7 - 10 - 5 - 8 - 0^ - 8 -" HOST_STORE=$W/s.bin $H $W/gen_$b $W/gen_$b.txt > $W/gen_$b.log
  g_all=$(degs $W/gen_$b.log); g_pre=$(echo "$g_all" | cut -c1-6)
  g_post=$(echo "$g_all" | cut -c9-)
  if [ "$g_pre" = "030303" ] && [ -n "$g_post" ] && [ "$(echo "$g_post" | fold -w1 | sort -u | tr -d '\n')" != "03" ] && grep -q "NEW ACID PATTERN" $W/gen_$b.log; then
    pass "RIFF follows ACID GEN $b: before the new pattern 0303.., after it ($g_post)"
  else bad "RIFF follows ACID GEN $b: [$g_all]"; fi

  # 8. HOLD / LOOP / WALK  (STYLE is K2: RIFF 0, WALK 1, LOOP 2, HOLD 3)
  for sty in 1 2 3; do
    { nav; printf "1100 btn $SEL\n1200 enc $K2 $sty\n1300 btn $PLAY\n24000 end\n"; } > $W/sty_$b.txt
    rm -f $W/s.bin; TB_GEN="1 0" TB_PAT0="0 - 3 - 7 - 10 - 5 - 8 - 0^ - 8 -" HOST_STORE=$W/s.bin $H $W/sty${sty}_$b $W/sty_$b.txt > $W/sty${sty}_$b.log
    ds=$(degs $W/sty${sty}_$b.log); nd=$(echo "$ds" | fold -w1 | sort -u | wc -l)
    case $sty in
      3) [ "$nd" -eq 1 ] && pass "STYLE HOLD $b: one chord ($ds)" || bad "STYLE HOLD $b: $ds";;
      2) [ "$nd" -ge 2 ] && pass "STYLE LOOP $b: a progression ($ds)" || bad "STYLE LOOP $b: $ds";;
      1) [ "$nd" -ge 2 ] && pass "STYLE WALK $b: a walk ($ds)" || bad "STYLE WALK $b: $ds";;
    esac
  done

  # 9. PAD LINK. GEN page 3/3 (EVOLVE K1, PAD LINK K4); a new pattern is SELECT on GEN page 1/3
  link_run() {   # $1 = link value to add on K4 (0 or 1), $2 = log
    { printf "100 btn $ARP\n200 enc $ENC 1\n300 enc $ENC 1\n400 enc $K1 1\n"
      [ "$1" = 1 ] && printf "500 enc $K4 1\n"
      t=600; i=0; while [ $i -lt 24 ]; do printf "%s btn $SEL\n" $t; t=$((t + 200)); i=$((i + 1)); done
      printf "%s enc $ENC 1\n" $((t + 100)); t=$((t + 300)); i=0
      while [ $i -lt 4 ]; do printf "%s btn $SEL\n" $t; t=$((t + 200)); i=$((i + 1)); done; printf "%s end\n" $((t + 200)); } > $W/lk_$b.txt
    rm -f $W/s.bin; HOST_STORE=$W/s.bin $H $W/lk_$b $W/lk_$b.txt > $2
  }
  link_run 0 $W/lkOff_$b.log; link_run 1 $W/lkOn_$b.log
  nOff=$(grep -c "scene seed" $W/lkOff_$b.log); nMut=$(grep -c "mutate" $W/lkOn_$b.log); nRoll=$(grep -c " roll " $W/lkOn_$b.log)
  python3 - $W/lkOn_$b.log <<'PY' && okm=1 || okm=0
import sys, re
n = 0
for l in open(sys.argv[1]):
    m = re.search(r'mutate ([0-9a-f]{4}) -> ([0-9a-f]{4})', l)
    if m:
        a, c = int(m.group(1), 16), int(m.group(2), 16); n += 1
        parts = [(0xF, 0), (0x70, 0), (0x380, 0), (0xFC00, 0)]
        ch = sum(1 for mk, _ in parts if (a & mk) != (c & mk))
        assert ch == 1, (a, c)
assert n >= 1
PY
  if [ "$nOff" -eq 0 ] && [ "$nMut" -ge 1 ] && [ "$nRoll" -ge 1 ] && [ $okm = 1 ]; then
    pass "PAD LINK $b: OFF -> 24 evolves and 4 new patterns leave the seeds alone; ON -> $nMut evolves mutated exactly one part of the seed, $nRoll new patterns rolled it"
  else bad "PAD LINK $b: off $nOff mutate $nMut roll $nRoll one-part $okm"; fi

  # 10. STOP: no drone (full mix; pad ON level after STOP = pad OFF level)
  { nav; printf "1000 btn $SEL\n1100 btn $PLAY\n5000 btn $PLAY\n12000 end\n"; } > $W/stop_on_$b.txt
  { nav; printf "1100 btn $PLAY\n5000 btn $PLAY\n12000 end\n"; } > $W/stop_off_$b.txt
  rm -f $W/s.bin; HOST_STORE=$W/s.bin $H $W/stopOn_$b $W/stop_on_$b.txt > /dev/null
  rm -f $W/s.bin; HOST_STORE=$W/s.bin $H $W/stopOff_$b $W/stop_off_$b.txt > /dev/null
  python3 - $W/stopOn_$b.wav $W/stopOff_$b.wav <<'PY' > $W/stop_$b.out
import sys, wave, numpy as np
def r(f, a, b):
    w = wave.open(f); d = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16).astype(float); sr = w.getframerate() * w.getnchannels()
    return float(np.sqrt((d[int(a * sr):int(b * sr)] ** 2).mean()))
on, off = r(sys.argv[1], 8, 12), r(sys.argv[2], 8, 12)
pl = r(sys.argv[1], 3, 5)
print(int(on), int(off), int(pl))
print('OK' if abs(on - off) <= 0.05 * max(off, 1) + 3 and pl > 3 * on else 'BAD')
PY
  if [ "$(tail -1 $W/stop_$b.out)" = OK ]; then pass "STOP $b: after STOP the pad is silent (RMS $(head -1 $W/stop_$b.out | awk '{print $1}') with the pad ON = $(head -1 $W/stop_$b.out | awk '{print $2}') pad OFF; playing: $(head -1 $W/stop_$b.out | awk '{print $3}'))"
  else bad "STOP $b: $(cat $W/stop_$b.out)"; fi

  # 11. the pad alone: FEEL on HARMONY page 2/3 K1: PAD 0, STAB 1, STRUM 2, ARP 3, BREATH 4, COMP 5
  for fe in 1 5 4; do
    { nav; printf "1000 btn $SEL\n1100 enc $ENC 1\n1200 enc $K1 $fe\n1400 btn $PLAY\n9000 btn $PLAY\n14000 end\n"; } > $W/fe_$b.txt
    rm -f $W/s.bin; TB_PADONLY=1 HOST_STORE=$W/s.bin $H $W/fe${fe}_$b $W/fe_$b.txt > /dev/null
    python3 - $W/fe${fe}_$b.wav $fe <<'PY' > $W/fe${fe}_$b.out
import sys, wave, numpy as np
w = wave.open(sys.argv[1]); d = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16).reshape(-1, w.getnchannels()).astype(float).mean(axis=1); sr = 44100
rm = [np.sqrt((d[int(s * sr):int((s + .25) * sr)] ** 2).mean()) for s in np.arange(2, 9, .25)]
tail = np.sqrt((d[int(11 * sr):int(14 * sr)] ** 2).mean())
fe = int(sys.argv[2])
loud = max(rm) > 200
ok = loud and tail < 3
if fe == 4: ok = ok and max(rm) > 1.8 * (min(rm) + 1)      # BREATH: the voices swell and fall
if fe in (1, 5): ok = ok and sum(1 for x in rm if x < 30) >= 3   # stabs ring and die between hits
if fe == 1:                                                       # v1.9.1: a stab is loud enough to be heard (as loud as the sustained pad's mean 1161 RMS), rings 0.25 .. 1 s, and dies
    r1 = [np.sqrt((d[int(s * sr):int((s + .1) * sr)] ** 2).mean()) for s in np.arange(1.4, 9, .1)]
    runs, c = [], 0
    for x in r1 + [0]:
        if x > 100: c += 1
        elif c: runs.append(c); c = 0
    ok = ok and max(r1) > 1500 and len(runs) >= 3 and all(2 <= r <= 10 for r in runs[1:])
    print('stab bursts (0.1 s windows above 100):', runs, file=sys.stderr)
print(int(max(rm)), int(min(rm)), int(tail)); print('OK' if ok else 'BAD')
PY
    nm=STAB; [ $fe = 5 ] && nm=COMP; [ $fe = 4 ] && nm=BREATH
    [ "$(tail -1 $W/fe${fe}_$b.out)" = OK ] && pass "FEEL $nm $b (pad alone): audible, dies after STOP (peak/min/tail RMS $(head -1 $W/fe${fe}_$b.out))" || bad "FEEL $nm $b: $(cat $W/fe${fe}_$b.out)"
  done
done
[ $fail = 0 ] && echo "ALL PASS" || { echo "SOME FAILED"; exit 1; }
