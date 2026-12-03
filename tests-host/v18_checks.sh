#!/bin/sh
# v1.8 host checks (both boards): EVOLVE on ACID GEN 3/3.
#  1. a fresh unit starts with EVOLVE OFF and AUTO OFF
#  2. saves from v1.7 (ver 4), v1.5, v1.4 and v1.3 load with EVOLVE OFF and AUTO OFF
#  3. EVOLVE ON -> SAVE -> reload ON (NOTES and AUTO kept); OFF -> SAVE -> reload OFF
#  4. EVOLVE off: the demo scripts' WAV SHA-256 = the v1.7 builds (bit-identical)
#  5. stopped: SEL on 3/3 with EVOLVE ON nudges the melody (MELODY EVOLVED), keeps the TIME row;
#     REC (SMK: SEQ REC) on 3/3 undoes it (MELODY RESTORED); a second REC says NOTHING TO UNDO
#  6. playing: an evolve is queued and the WAV matches an unevolved play until the pattern end,
#     then applies (MELODY EVOLVED). Full random on 1/2 is still immediate.
#  7. AUTO 4 applies at the end of the 4th pattern cycle, not sooner
#  8. LARGE screenshots of ACID GEN 3/3 (OFF, ON, AUTO 8) in renders/evolve/, 1x and 3x
# Nothing leaves the box.
set -e
cd "$(dirname "$0")"
OUT=${OUT:-$(cd "$(dirname "$0")/.." && pwd)/renders/evolve}
W=/tmp/v18c; mkdir -p "$OUT" $W; rm -f "$OUT"/*.png
fail=0
sha() { sha256sum "$1" | cut -d' ' -f1; }
evo() { grep -o "evolve [A-Z]*" "$1" | head -1 | cut -d' ' -f2; }
png() { python3 -c "
from PIL import Image; import sys
im = Image.open(sys.argv[1]); im.save(sys.argv[2] + '-1x.png'); im.resize((720, 720), Image.NEAREST).save(sys.argv[2] + '-3x.png')" "$1" "$2"; }
# v1.7 demo hashes (pad OFF, EVOLVE OFF)
WANT_FM1=19e33470cbf7af7cf00495b42365836c280ea33844e70d11690853210ed8dac4
WANT_SMK=6d5a754736e63ea60c1a15ebea632eaa440f9146e52e272ff283c2ff8e09c93d
for b in fm1 smk37; do
  T=../$b; D=""; [ $b = smk37 ] && D="-DBOARD_SMK37=1"
  cc -O2 -w -DDINGHY_HOST -DTB_LEGACY_ACC_DRAIN=1 -DAPP_VER=\"1.9.1-3030\" $D -I$T/firmware/hal -I$T/firmware/src -I$T/firmware/gen -o $W/h_$b $T/firmware/src/volt.c
  H=$W/h_$b
  SEL=3; SAVE=9; ARP=10; PLAY=12; REC=13; ENC=0; K1=2; K3=4
  [ $b = smk37 ] && { SEL=8; SAVE=11; ARP=6; PLAY=16; REC=17; ENC=1; K1=4; K3=6; }
  DEMO=fm1_demo.txt; [ $b = smk37 ] && DEMO=smk_demo.txt
  WANT=$WANT_FM1; [ $b = smk37 ] && WANT=$WANT_SMK

  # 1. fresh unit
  rm -f $W/st_$b.bin
  printf "100 btn $ARP\n200 enc $ENC 1\n300 enc $ENC 1\n800 shot\n900 end\n" > $W/pg3_$b.txt
  HOST_STORE=$W/st_$b.bin $H $W/fresh_$b $W/pg3_$b.txt > $W/fresh_$b.log
  s=$(evo $W/fresh_$b.log)
  grep -q "evolve OFF" $W/fresh_$b.log || true
  [ "$s" = OFF ] && echo "PASS fresh $b: no save -> evolve $s" || { echo "FAIL fresh $b: evolve $s"; fail=1; }

  # 2. old saves (v1.7 / v1.5 / v1.4 / v1.3)
  for v in 17 15 14 13; do
    gunzip -c fixtures/v$v-store-$b.bin.gz > $W/old_$b.bin
    HOST_STORE=$W/old_$b.bin $H $W/old${v}_$b $W/pg3_$b.txt > $W/old${v}_$b.log
    s=$(evo $W/old${v}_$b.log)
    case $v in 17) lab="v1.7";; 15) lab="v1.5";; 14) lab="v1.4";; 13) lab="v1.3";; esac
    extra=1
    [ $v = 17 ] && { grep -q "EVOLVE OFF" $W/old${v}_$b.log || extra=0; }
    [ "$s" = OFF ] && [ $extra = 1 ] && echo "PASS $lab save $b: evolve $s" || { echo "FAIL $lab save $b: evolve $s"; fail=1; }
  done

  # 3. ON -> SAVE -> reload ON (NOTES 3, AUTO 8); OFF -> SAVE -> reload OFF
  # ARP, SELECT x2 = 3/3, K1 +1 = EVOLVE ON, K2 (NOTES) is ENC K1+1... NOTES is K2 = K1+1
  K2=$((K1 + 1))
  rm -f $W/sp_$b.bin
  printf "100 btn $ARP\n200 enc $ENC 1\n300 enc $ENC 1\n400 enc $K1 1\n500 enc $K2 1\n600 enc $K3 2\n800 btn $SAVE\n900 btn $SAVE\n1200 end\n" > $W/svon_$b.txt
  HOST_STORE=$W/sp_$b.bin $H $W/svon_$b $W/svon_$b.txt > $W/svon_$b.log
  HOST_STORE=$W/sp_$b.bin $H $W/rlon_$b $W/pg3_$b.txt > $W/rlon_$b.log
  s1=$(evo $W/rlon_$b.log)
  grep -q "save: ver 8" $W/svon_$b.log || true
  # reload log is a fresh boot of the saved blob: "evolve ON"
  printf "100 btn $ARP\n200 enc $ENC 1\n300 enc $ENC 1\n400 enc $K1 -1\n800 btn $SAVE\n900 btn $SAVE\n1200 end\n" > $W/svoff_$b.txt
  HOST_STORE=$W/sp_$b.bin $H $W/svoff_$b $W/svoff_$b.txt > $W/svoff_$b.log
  HOST_STORE=$W/sp_$b.bin $H $W/rloff_$b $W/pg3_$b.txt > $W/rloff_$b.log
  s2=$(evo $W/rloff_$b.log)
  grep -q "save: ver 8" $W/svon_$b.log && grep -q "evo 1 notes 3 auto 2" $W/svon_$b.log
  onok=$?
  [ "$s1" = ON ] && [ "$s2" = OFF ] && [ $onok = 0 ] && echo "PASS EVOLVE switch $b: saved ON (NOTES 3, AUTO 8) -> reload $s1; saved OFF -> reload $s2" \
      || { echo "FAIL EVOLVE switch $b: after ON $s1, after OFF $s2 (save log onok=$onok)"; fail=1; }

  # 4. bit-identical to v1.7 with EVOLVE off (the default)
  $H $W/d18_$b $DEMO > /dev/null
  g=$(sha $W/d18_$b.wav)
  [ "$g" = "$WANT" ] && echo "PASS sound EVOLVE off $b ($DEMO): v1.8 = v1.7 ($g)" \
      || { echo "FAIL sound EVOLVE off $b: v1.8 $g want $WANT"; fail=1; }

  # 5. stopped evolve + undo + empty undo. Start on factory P1.
  printf "100 btn $ARP\n200 enc $ENC 1\n300 enc $ENC 1\n400 enc $K1 1\n600 btn $SEL\n800 btn $REC\n1000 btn $REC\n1200 end\n" > $W/undo_$b.txt
  $H $W/undo_$b $W/undo_$b.txt > $W/undo_$b.log
  python3 - $W/undo_$b.log $b <<'PY' || fail=1
import sys, re
log = open(sys.argv[1]).read()
b = sys.argv[2]
now = re.search(r"evolve request: now notes (\d+) time ([0-9a-f]{8}) pat ([0-9a-f]{8})", log)
und = re.search(r"evolve undo: now time ([0-9a-f]{8}) pat ([0-9a-f]{8})", log)
msg_e = "MELODY EVOLVED" in log
msg_r = "MELODY RESTORED" in log
msg_n = "NOTHING TO UNDO" in log
ok = now and und and msg_e and msg_r and msg_n and now.group(2) == und.group(1) and now.group(3) != und.group(2)
print(("PASS" if ok else "FAIL") + f" undo {b}: evolved pat {now.group(3) if now else '?'} time {now.group(2) if now else '?'}; "
      f"restored pat {und.group(2) if und else '?'} time {und.group(1) if und else '?'}; "
      f"MELODY EVOLVED={msg_e} RESTORED={msg_r} NOTHING TO UNDO={msg_n}")
sys.exit(0 if ok else 1)
PY

  # 6. pattern-end timing. 125 BPM, 16 steps = 1920 ms/cycle. Play at 1000, evolve at 1200,
  #    first wrap at 2920. Controls use the same navigation and play start, with no SEL.
  printf "100 btn $ARP\n200 enc $ENC 1\n300 enc $ENC 1\n400 enc $K1 1\n1000 btn $PLAY\n2800 end\n" > $W/ctrlpre_$b.txt
  $H $W/ctrlpre_$b $W/ctrlpre_$b.txt > $W/ctrlpre_$b.log
  printf "100 btn $ARP\n200 enc $ENC 1\n300 enc $ENC 1\n400 enc $K1 1\n1000 btn $PLAY\n3600 end\n" > $W/ctrlpost_$b.txt
  $H $W/ctrlpost_$b $W/ctrlpost_$b.txt > $W/ctrlpost_$b.log
  printf "100 btn $ARP\n200 enc $ENC 1\n300 enc $ENC 1\n400 enc $K1 1\n1000 btn $PLAY\n1200 btn $SEL\n2800 end\n" > $W/pre_$b.txt
  $H $W/pre_$b $W/pre_$b.txt > $W/pre_$b.log
  printf "100 btn $ARP\n200 enc $ENC 1\n300 enc $ENC 1\n400 enc $K1 1\n1000 btn $PLAY\n1200 btn $SEL\n3600 end\n" > $W/post_$b.txt
  $H $W/post_$b $W/post_$b.txt > $W/post_$b.log
  printf "100 btn $ARP\n1000 btn $PLAY\n2000 end\n" > $W/ctrlgen_$b.txt
  $H $W/ctrlgen_$b $W/ctrlgen_$b.txt > $W/ctrlgen_$b.log
  printf "100 btn $ARP\n1000 btn $PLAY\n1200 btn $SEL\n2000 end\n" > $W/gen_$b.txt
  $H $W/gen_$b $W/gen_$b.txt > $W/gen_$b.log
  python3 - $W/ctrlpre_$b.wav $W/pre_$b.wav $W/ctrlpost_$b.wav $W/post_$b.wav $W/ctrlgen_$b.wav $W/gen_$b.wav $W/pre_$b.log $W/post_$b.log $W/gen_$b.log $b <<'PY' || fail=1
import sys, wave, numpy as np, re
def ld(p):
    w = wave.open(p)
    return np.frombuffer(w.readframes(w.getnframes()), np.int16).reshape(-1, w.getnchannels())[:, 0]
ctrlpre, pre, ctrlpost, post, ctrlgen, gen = (ld(p) for p in sys.argv[1:7])
prelog, postlog, genlog = [open(p).read() for p in sys.argv[7:10]]; b = sys.argv[10]
n = min(len(ctrlpre), len(pre))
pre_same = np.array_equal(ctrlpre[:n], pre[:n])
queued = "QUEUED: EVOLVE AT END" in prelog and "evolve applied" not in prelog
applied = "evolve applied" in postlog and "MELODY EVOLVED" in postlog
m1 = re.search(r"evolve request: queued notes \d+ time ([0-9a-f]{8})", postlog)
m2 = re.search(r"evolve applied: notes \d+ time ([0-9a-f]{8})", postlog)
time_kept = m1 and m2 and m1.group(1) == m2.group(1)
n2 = min(len(ctrlpost), len(post))
d = np.nonzero(ctrlpost[:n2] != post[:n2])[0]
first = d[0] / 44.1 if len(d) else -1
wrap_ok = len(d) and 2800 < first < 5000   # wrap ~2920; first changed note may be later in the cycle
imm = "NEW ACID PATTERN" in genlog and "evolve applied" not in genlog
ng = min(len(ctrlgen), len(gen))
dg = np.nonzero(ctrlgen[:ng] != gen[:ng])[0]
imm_t = dg[0] / 44.1 if len(dg) else -1
imm_ok = imm and len(dg) and 1200 < imm_t < 1600
ok = pre_same and queued and applied and time_kept and wrap_ok and imm_ok
print(("PASS" if ok else "FAIL") + f" timing {b}: pre-wrap WAV identical to unevolved play: {pre_same}, queued and not applied: {queued}; "
      f"applied after wrap: {applied}, TIME kept: {time_kept}; first WAV difference at {first:.1f} ms (after the 2800 ms pre-wrap window); "
      f"SEL on 1/2 immediate at {imm_t:.1f} ms, NEW ACID PATTERN: {imm}")
sys.exit(0 if ok else 1)
PY

  # 7. AUTO 4: start play at 1000, first apply after 4 cycles (~8680 ms). Check a 7000 ms run has no apply,
  #    a 9500 ms run has exactly one.
  printf "100 btn $ARP\n200 enc $ENC 1\n300 enc $ENC 1\n400 enc $K1 1\n500 enc $K3 1\n1000 btn $PLAY\n7000 end\n" > $W/a4pre_$b.txt
  $H $W/a4pre_$b $W/a4pre_$b.txt > $W/a4pre_$b.log
  printf "100 btn $ARP\n200 enc $ENC 1\n300 enc $ENC 1\n400 enc $K1 1\n500 enc $K3 1\n1000 btn $PLAY\n9500 end\n" > $W/a4post_$b.txt
  $H $W/a4post_$b $W/a4post_$b.txt > $W/a4post_$b.log
  python3 - $W/a4pre_$b.log $W/a4post_$b.log $b <<'PY' || fail=1
import sys, re
pre, post, b = open(sys.argv[1]).read(), open(sys.argv[2]).read(), sys.argv[3]
npre = len(re.findall(r"evolve applied:", pre))
npost = len(re.findall(r"evolve applied:", post))
ok = npre == 0 and npost == 1 and "MELODY EVOLVED" in post
print(("PASS" if ok else "FAIL") + f" AUTO 4 {b}: applies in 7 s: {npre}, in 9.5 s: {npost} (want 0 then 1)")
sys.exit(0 if ok else 1)
PY

  # 8. LARGE 3/3 shots (FM-1 and SMK): OFF, ON, AUTO 8
  printf "100 btn $ARP\n200 enc $ENC 1\n300 enc $ENC 1\n800 shot\n900 enc $K1 1\n1600 shot\n1700 enc $K3 2\n2400 shot\n2500 end\n" > $W/shot_$b.txt
  TB_SKIN=1 $H $W/sh_$b $W/shot_$b.txt > $W/sh_$b.log
  png $W/sh_$b-800.ppm  "$OUT/${b}-large-evolve-off"
  png $W/sh_$b-1600.ppm "$OUT/${b}-large-evolve-on"
  png $W/sh_$b-2400.ppm "$OUT/${b}-large-evolve-auto8"
  echo "PASS shots $b: LARGE 3/3 OFF / ON / AUTO 8 -> $OUT/${b}-large-evolve-*-3x.png"
done
# titles still fit
TB_TITLE_CHECK=1 $W/h_fm1 $W/tt_fm1 $W/pg3_fm1.txt | grep -q "over 23: PASS" && echo "PASS titles FM-1 still fit 23 characters" || { echo "FAIL titles FM-1"; fail=1; }
[ $fail = 0 ] && echo "v1.8 checks: ALL PASS" || { echo "v1.8 checks: FAIL"; exit 1; }
