#!/bin/sh
# v2.1 GHOST host checks (both boards, each its own build: FM-1 4 GHOST pages, SMK-37 Elite 6).
#  1. a fresh unit: GHOST OFF at its defaults (scene B = A), PAD LINK OFF
#  2. GHOST OFF = v2.0, bit for bit: the same scripts rendered by a v2.0 host build (git worktree of `fx`, f1c3ef3): demo, drums,
#     BASS, MIDI clock, the GHOST pages visited with the pad off, and DELAY / REVERB (both sends, PAD SEND too) / EQ moved
#  3. a v2.0 save (ver 7) with the pad OFF: migrated to ver 8, pad OFF, FX kept, and the demo from it = v2.0 playing the same save
#  4. a v2.0 save (ver 7) and a v1.9.1 save (ver 6) with SCENES ON: GHOST ON with the mapping of PROPOSAL.md (re-implemented
#     here in Python from the old build's own "pad cfg" line), the 16 pattern seeds kept
#  5. v1.8 (ver 5) / v1.7 (ver 4) saves: on, LEVEL, TONE, MOTION (LFO DEPTH), COLOR mapped, the rest at the defaults
#  6. ver 8 round trip: every GHOST knob on every page moved by its knob (SMK: scene A, SPACE, SCENE, then scene B), SAVE x2,
#     reload and resave the same
#  7. GHOST ON (the pad alone): sounds, no clipping, the same twice (deterministic); every chord tone is in the key's scale and
#     the voices strictly rise, the top at E6 or under; a different 303 line gives a different chord path
#  8. FREEZE (SEL on GHOST 2): no chord change after it while playing; STOP then lets it go unless frozen (silent 1.5 s after STOP)
#  9. NEW SEED (GHOST 3 SEL) and MUTATE (GHOST 4 SEL) change the seed and the sound; LINE and PULSE change the sound
# 10. REVERB PAD SEND goes to GHOST (wet differs with the send up)
# 11. SMK-37 Elite: ENSEMBLE changes the sound; GRAIN + FREEZE differs from FREEZE alone; MIDI OUT channel 3 sends the chord as
#     notes (every note-on is followed by its note-off once GHOST is OFF) and does not change the audio; MORPH 100 with scene B
#     = X is bit-identical to scene A = X; SEL on GHOST 6 copies scene A onto B
# 12. titles fit (TB_TITLE_CHECK, with the live chord names and FROZEN) and every label / value / message fits (TB_FIT_CHECK)
# 13. host-sim screenshots of the GHOST pages (LARGE, playing, GHOST ON) -> renders/ghost/
# (host hook: TB_GHOST="on=1 mood=2 ... b.tone=90 frz=1".) Nothing leaves the box.
set +e
cd "$(dirname "$0")"
../common/sync.sh > /dev/null
W=/tmp/v21c; mkdir -p $W
OUT=${OUT:-$(cd "$(dirname "$0")/.." && pwd)/renders/ghost}; mkdir -p "$OUT"
REF=${V20_SRC:-/tmp/v20src}         # v2.0 source: git worktree add --detach /tmp/v20src fx   (fx = f1c3ef3)
R191=${V191_SRC:-/tmp/v191src}      # v1.9.1 source: git worktree add /tmp/v191src pad
fail=0
sha() { sha256sum "$1" | cut -d' ' -f1; }
pass() { echo "PASS $*"; }
bad() { echo "FAIL $*"; fail=1; }
padline() { grep -m1 "pad cfg $2" "$1" | sed 's/pad cfg [a-z]*: //'; }
fxline() { grep -m1 "fx cfg $2" "$1" | sed 's/fx cfg [a-z]*: //'; }
DEFG="on 0 level 80 mood 0 follow 70 color 1 every 3 voices 6 spread 40 loops 3 line 0 lock 70 length 8 pulse 0 tone 40 shape 0 motion 30 tide 25 ens 0 grain 0 midi 0 morph 0 edit 0 link 0 B 80 0 70 1 3 6 40 3 0 70 8 0 40 0 30 25"
[ -f $REF/common/tb303_app.c ] || { echo "FAIL no v2.0 source at $REF"; exit 1; }
[ -f $R191/common/tb303_app.c ] || { echo "FAIL no v1.9.1 source at $R191"; exit 1; }
printf "100 end\n" > $W/end.txt
for b in fm1 smk37; do
  T=../$b; D=""; [ $b = smk37 ] && D="-DBOARD_SMK37=1"
  cc -O2 -w -DDINGHY_HOST -DTB_LEGACY_ACC_DRAIN=1 -DAPP_VER=\"2.1-3030\" $D -I$T/firmware/hal -I$T/firmware/src -I$T/firmware/gen -o $W/h_$b $T/firmware/src/volt.c
  R=$REF/$b; cc -O2 -w -DDINGHY_HOST -DAPP_VER=\"2.0-3030\" $D -I$R/firmware/hal -I$R/firmware/src -I$R/firmware/gen -o $W/r_$b $R/firmware/src/volt.c
  R=$R191/$b; cc -O2 -w -DDINGHY_HOST -DAPP_VER=\"1.9.1-3030\" $D -I$R/firmware/hal -I$R/firmware/src -I$R/firmware/gen -o $W/o_$b $R/firmware/src/volt.c
  H=$W/h_$b; O=$W/r_$b; O19=$W/o_$b
  EDIT=6; SEL=3; SAVE=9; PLAY=12; ENC=0; K1=2; K2=3; K3=4; K4=5; NPG=4; DEMO=fm1_demo.txt; SFX=""
  [ $b = smk37 ] && { EDIT=13; SEL=8; SAVE=11; PLAY=16; ENC=1; K1=4; K2=5; K3=6; K4=7; NPG=6; DEMO=smk_demo.txt; SFX=_smk37; }
  nav() { printf "%s btn $EDIT\n" $1; i=0; while [ $i -lt $2 ]; do printf "%s enc $ENC 1\n" $(($1 + 20 + 20 * i)); i=$((i + 1)); done; }   # EDIT + SELECT x n
  st() { rm -f $W/st.bin; [ -n "$1" ] && gunzip -c "$1" > $W/st.bin; }

  # 1.
  st; HOST_STORE=$W/st.bin $H $W/f_$b $W/end.txt > $W/f_$b.log
  p=$(padline $W/f_$b.log boot | sed 's/ seeds.*//')
  [ "$p" = "$DEFG" ] && grep -q "pad OFF" $W/f_$b.log && pass "fresh $b: GHOST OFF, defaults, scene B = A, PAD LINK OFF" || bad "fresh $b: [$p]"

  # 2.
  for s in $DEMO drums_$b.txt pad_off_$b.txt pad_pages_$b.txt bass127$SFX.txt cubase_clock$SFX.txt; do
    st; HOST_STORE=$W/st.bin $H $W/n_$b $s > /dev/null; st; HOST_STORE=$W/st.bin $O $W/o_$b $s > /dev/null
    g=$(sha $W/n_$b.wav); r=$(sha $W/o_$b.wav)
    [ "$g" = "$r" ] && pass "GHOST off $b ($s): v2.1 = v2.0 ($g)" || bad "GHOST off $b ($s): v2.1 $g v2.0 $r"
  done
  for fx in "3 60 50 70 48 56 0 0" "3 50 0 70 64 80 90 100" "6 90 40 50 60 70 30 100 18 12 24 6 12 0 12 12 20 12 1"; do
    st; HOST_STORE=$W/st.bin TB_FX="$fx" $H $W/n_$b $DEMO > /dev/null; st; HOST_STORE=$W/st.bin TB_FX="$fx" $O $W/o_$b $DEMO > /dev/null
    g=$(sha $W/n_$b.wav); r=$(sha $W/o_$b.wav)
    [ "$g" = "$r" ] && pass "GHOST off $b (TB_FX \"$fx\"): v2.1 = v2.0 ($g)" || bad "GHOST off $b (TB_FX $fx): v2.1 $g v2.0 $r"
  done

  # 3.
  st fixtures/v20-store-padoff-$b.bin.gz; cp $W/st.bin $W/st0.bin
  HOST_STORE=$W/st.bin $H $W/m_$b $DEMO > $W/m_$b.log; HOST_STORE=$W/st0.bin $O $W/mr_$b $DEMO > $W/mr_$b.log
  g=$(sha $W/m_$b.wav); r=$(sha $W/mr_$b.wav)
  if grep -q "v2.0 record (ver 7, 1776 B) migrated to ver 8 (1800 B).*pad OFF" $W/m_$b.log && grep -q "pad OFF" $W/m_$b.log && [ "$(fxline $W/m_$b.log boot)" = "$(fxline $W/mr_$b.log boot)" ] && [ "$g" = "$r" ]; then
    pass "v2.0 save (pad OFF) $b: ver 7 -> 8, pad OFF, FX kept ($(fxline $W/m_$b.log boot | cut -c1-30)...), demo from it = v2.0 ($g)"
  else bad "v2.0 save (pad OFF) $b: fx [$(fxline $W/m_$b.log boot)] vs [$(fxline $W/mr_$b.log boot)] wav $g vs $r"; fi

  # 4. / 5.
  for fx in v20-store-padon v191-store v18-store v17-store; do
    st fixtures/$fx-$b.bin.gz; cp $W/st.bin $W/st0.bin
    HOST_STORE=$W/st.bin $H $W/mp_$b $W/end.txt > $W/mp_$b.log
    if [ $fx = v191-store ]; then HOST_STORE=$W/st0.bin $O19 $W/mq_$b $W/end.txt > $W/mq_$b.log; else HOST_STORE=$W/st0.bin $O $W/mq_$b $W/end.txt > $W/mq_$b.log; fi
    python3 - "$(padline $W/mq_$b.log boot)" "$(padline $W/mp_$b.log boot)" $fx <<'PY' > $W/map_$b.out
import sys, re
old, new, fx = sys.argv[1], sys.argv[2], sys.argv[3]
def kv(s):
    s = s.split(' seeds ')[0]; t = s.replace('/', ' ').split(); d = {}
    i = 0
    while i < len(t) - 1:
        if re.match(r'^[a-z]+$', t[i]) and re.match(r'^[0-9a-f]+$', t[i + 1]): d[t[i]] = t[i + 1]; i += 2
        else: i += 1
    return d
o = kv(old); n = {k: int(v) for k, v in kv(new).items()}
oi = lambda k: int(o[k])
lfo_depth = int(re.search(r'lfo (\d+)/(\d+)', old).group(2))
D = dict(level=80, mood=0, follow=70, color=1, every=3, voices=6, spread=40, loops=3, line=0, lock=70, length=8, pulse=0, tone=40, shape=0, motion=30, tide=25)
e = dict(D); e['on'] = oi('on') & 1
if fx in ('v20-store-padon', 'v191-store'):            # PROPOSAL.md: v1.9 SCENES -> GHOST
    e.update(level=oi('level'), tone=oi('tone'), motion=lfo_depth, every=oi('every') if oi('every') < 12 else 3)
    e['color'] = [0, 1, 3, 4][oi('chord') & 3]; e['mood'] = [0, 1, 3, 0][oi('style') & 3]; e['shape'] = [0, 2, 1, 0][oi('wave') & 3]
    f = oi('feel'); e['line'] = {2: 1, 3: 2}.get(f, 0)
    if f in (1, 5): e['pulse'] = oi('hits') or 5
    if oi('lock') == 2: e['lock'] = 100
    fo = 70 - oi('drift') // 2; e['follow'] = fo if 0 <= fo <= 100 else 70
else:                                                  # v1.7 / v1.8 (seen through the v2.0 build's v1.9 meaning)
    e.update(level=oi('level'), tone=oi('tone'), motion=lfo_depth, color=[0, 1, 3, 4][oi('chord') & 3])
bad = [k for k in e if n.get(k) != e[k]]
seeds_ok = old.split(' seeds ')[1] == new.split(' seeds ')[1] if fx in ('v20-store-padon', 'v191-store') else True
print('OK' if not bad and seeds_ok else 'BAD %s seeds %s' % ([(k, n.get(k), e[k]) for k in bad], seeds_ok))
print(' '.join('%s %d' % (k, n[k]) for k in ('on', 'level', 'mood', 'follow', 'color', 'every', 'line', 'lock', 'pulse', 'tone', 'shape', 'motion')))
PY
    if [ "$(head -1 $W/map_$b.out)" = OK ] && grep -q "migrated" $W/mp_$b.log; then pass "$fx save $b: mapped ($(tail -1 $W/map_$b.out))$( [ $fx = v20-store-padon ] || [ $fx = v191-store ] && echo ', 16 seeds kept')"
    else bad "$fx save $b: $(head -1 $W/map_$b.out) | old [$(padline $W/mq_$b.log boot | cut -c1-120)]"; fi
  done

  # 6.
  { nav 100 8
    t=400; for pg in $(seq 1 $NPG); do
      [ $pg -gt 1 ] && { printf "$t enc $ENC 1\n"; t=$((t + 50)); }
      for k in $K1 $K2 $K3 $K4; do printf "$t enc $k %s\n$((t + 25)) enc $k -1\n" $(( (pg * 7 + k) % 5 + 3 )); t=$((t + 50)); done   # (+d then -1: a knob at its top moves too)
    done
    if [ $b = smk37 ]; then       # on GHOST 6: EDIT = B (K1 +2), MORPH (K2); SELECT x9 -> GHOST 1 (wraps through the drum pages); scene B pages 1-4
      printf "$t enc $K1 2\n"; t=$((t + 50)); printf "$t enc $K2 30\n"; t=$((t + 50))
      i=0; while [ $i -lt 9 ]; do printf "$t enc $ENC 1\n"; t=$((t + 30)); i=$((i + 1)); done
      for pg in 1 2 3 4; do
        [ $pg -gt 1 ] && { printf "$t enc $ENC 1\n"; t=$((t + 50)); }
        for k in $K1 $K2 $K3 $K4; do printf "$t enc $k %s\n$((t + 25)) enc $k -1\n" $(( (pg * 3 + k) % 4 + 4 )); t=$((t + 50)); done
      done
    fi
    printf "$((t + 200)) btn $SAVE\n$((t + 400)) btn $SAVE\n$((t + 800)) end\n"; } > $W/rt_$b.txt
  st; HOST_STORE=$W/st.bin $H $W/rt_$b $W/rt_$b.txt > $W/rt_$b.log; cp $W/st.bin $W/rt.bin
  HOST_STORE=$W/rt.bin $H $W/rl_$b $W/end.txt > $W/rl_$b.log
  printf "100 btn $SAVE\n300 btn $SAVE\n700 end\n" > $W/rs.txt; HOST_STORE=$W/rt.bin $H $W/rs_$b $W/rs.txt > $W/rs_$b.log
  c1=$(padline $W/rt_$b.log save); c2=$(padline $W/rl_$b.log boot); c3=$(padline $W/rs_$b.log save)
  python3 - "$c1" "$DEFG" $b <<'PY' > $W/rt_$b.chk
import sys
a = sys.argv[1].split(' seeds ')[0].split(); d = sys.argv[2].split(); b = sys.argv[3]
A = dict(zip(a[0:44:2], a[1:44:2])); DA = dict(zip(d[0:44:2], d[1:44:2]))
scene = ['level', 'mood', 'follow', 'color', 'every', 'voices', 'spread', 'loops', 'line', 'lock', 'length', 'pulse', 'tone', 'shape', 'motion', 'tide']
movedA = [k for k in scene if A[k] != DA[k]]
B = a[a.index('B') + 1:]; DB = d[d.index('B') + 1:]
movedB = sum(1 for i in range(16) if B[i] != DB[i])
ok = len(movedA) == 16
if b == 'smk37': ok = ok and movedB == 16 and A['ens'] != '0' and A['grain'] != '0' and A['midi'] != '0' and A['morph'] != '0' and A['edit'] == '1'
print('OK %d/16 A%s' % (len(movedA), ', B %d/16, SPACE + SCENE moved' % movedB if b == 'smk37' else '') if ok else 'BAD A %s B %d %s' % (movedA, movedB, A))
PY
  if [ -n "$c1" ] && [ "$c1" = "$c2" ] && [ "$c1" = "$c3" ] && grep -q "save: ver 8 1800 B" $W/rt_$b.log && grep -q "^OK" $W/rt_$b.chk; then
    pass "ver 8 save $b: $(cat $W/rt_$b.chk) by knob, SAVE x2, reload and resave the same"
  else bad "ver 8 save $b: [$c1] [$c2] [$c3] $(cat $W/rt_$b.chk)"; fi

  # 7. - 11. (python: audio and logs)
  printf "300 btn $PLAY\n4000 btn $PLAY\n7000 end\n" > $W/ps_$b.txt
  { nav 100 9; printf "400 btn $PLAY\n3000 btn $SEL\n6000 btn $PLAY\n9000 end\n"; } > $W/frz_$b.txt          # GHOST 2: FREEZE at 3 s, STOP at 6 s
  { nav 100 10; printf "400 btn $PLAY\n2000 btn $SEL\n6000 end\n"; } > $W/seed_$b.txt                        # GHOST 3: NEW SEED at 2 s
  { nav 100 11; printf "400 btn $PLAY\n2000 btn $SEL\n6000 end\n"; } > $W/mut_$b.txt                         # GHOST 4: MUTATE at 2 s
  { nav 100 8; printf "400 btn $PLAY\n6000 end\n"; } > $W/plain_$b.txt
  { nav 100 12; printf "400 btn $PLAY\n3000 btn $SEL\n7000 end\n"; } > $W/frz5_$b.txt                        # SMK GHOST 5: FREEZE at 3 s
  { nav 100 13; printf "400 btn $SEL\n600 end\n"; } > $W/copy_$b.txt                                          # SMK GHOST 6: copy A -> B
  { nav 100 8; printf "400 btn $PLAY\n5000 btn $PLAY\n5100 btn $SEL\n6000 end\n"; } > $W/midi_$b.txt          # STOP, then GHOST OFF
  B=$b H=$H W=$W DEMO=$DEMO python3 - <<'PY' > $W/aud_$b.out
import subprocess, os, sys, wave, re
import numpy as np
B, H, W, DEMO = os.environ['B'], os.environ['H'], os.environ['W'], os.environ['DEMO']; sr = 44100
def run(tag, script, ghost='on=1', extra=None, padonly=True):
    env = dict(os.environ, HOST_STORE=W + '/au.bin', TB_GHOST=ghost)
    if padonly: env['TB_PADONLY'] = '1'
    env.update(extra or {})
    if os.path.exists(W + '/au.bin'): os.remove(W + '/au.bin')
    o = subprocess.run([H, W + '/' + tag, script], env=env, capture_output=True, text=True).stdout
    w = wave.open(W + '/' + tag + '.wav'); x = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16).reshape(-1, w.getnchannels())[:, 0].astype(float)
    return x, o
rms = lambda x: float(np.sqrt((x ** 2).mean())) if len(x) else 0.0
res = []; ok = True
def chk(n, c, t):
    global ok; ok = ok and bool(c); res.append(('PASS ' if c else 'FAIL ') + n + ': ' + t)
SC = {0: [0, 3, 5, 7, 10], 1: [0, 2, 3, 5, 7, 8, 10], 2: [0, 1, 3, 5, 7, 8, 10], 3: [0, 2, 3, 5, 7, 9, 10], 4: [0, 3, 5, 6, 7, 10], 5: [0, 1, 3, 7, 10]}
def chords(log): return [[int(v) for v in m.group(1).split()] for m in re.finditer(r'pad: chord deg \d+ notes ([\d ]+) \(slot', log)]
# 7.
x1, l1 = run('g1', DEMO); x2, _ = run('g2', DEMO)
a, b = int(1.5 * sr), int(8 * sr)
chk('GHOST ON sounds', rms(x1[a:b]) > 300 and np.abs(x1).max() < 32767 and np.array_equal(x1, x2), 'the pad alone: RMS %.0f, peak %.0f (no clipping), two runs identical' % (rms(x1[a:b]), np.abs(x1).max()))
good = True; n = 0; bc = None; hi = 0
for gen, pat in (('0 0', None), ('1 9', None), ('3 2', '0 3 7 ~ 10 - 5! 7 0 ^0 - 3 7 5 3 0'), ('5 4', None), ('2 7', '0! - 1 3 - 7 10 - 0 1 - 3 - 7 - 0')):
    for color in range(6):
        ex = {'TB_GEN': gen}
        if pat: ex['TB_PAT0'] = pat
        _, lg = run('sc', W + '/plain_' + B + '.txt', 'on=1 voices=8 spread=%d color=%d' % (color * 25, color), ex)
        s, r = (int(v) for v in gen.split())
        for c in chords(lg):
            n += 1
            if any((v - r) % 12 not in SC[s] for v in c) or any(c[i + 1] <= c[i] for i in range(len(c) - 1)) or max(c) > 88:
                good = False; bc = (gen, color, c)
chk('chords in key', good and n > 50, '%d chords over 5 keys / scales x 6 COLORs x VOICES 8, SPREAD 0-125: every tone in the scale, the voices strictly rising, top <= E6' % n if good else 'bad %s' % (bc,))
_, la = run('fa', W + '/plain_' + B + '.txt', 'on=1', {'TB_GEN': '1 9', 'TB_PAT0': '0 - 3 - 7 - 3 - 0 - 3 - 7 - 10 -'})
_, lb = run('fb', W + '/plain_' + B + '.txt', 'on=1', {'TB_GEN': '1 9', 'TB_PAT0': '5 - 8 - 12 - 8 - 5 - 8 - 0 - 3 -'})
chk('FOLLOW', chords(la) != chords(lb), 'two 303 lines in A minor: chord bass notes %s... vs %s...' % ([c[0] for c in chords(la)[:6]], [c[0] for c in chords(lb)[:6]]))
# 8.
xf, lf = run('frz', W + '/frz_' + B + '.txt'); t = lf.find('GHOST FROZEN')
nf = len(chords(lf[t:]))
xs, _ = run('stop', W + '/ps_' + B + '.txt')
chk('FREEZE', t > 0 and nf == 0 and rms(xf[int(7.5 * sr):]) > 200, 'SEL on GHOST 2: "GHOST FROZEN", no chord change after it (%d before), still sounding after STOP (RMS %.0f)' % (len(chords(lf[:t])), rms(xf[int(7.5 * sr):])))
chk('STOP lets go', rms(xs[int(2 * sr):int(3.5 * sr)]) > 300 and rms(xs[int(5.5 * sr):]) < 3, 'playing RMS %.0f; from 1.5 s after STOP RMS %.1f' % (rms(xs[int(2 * sr):int(3.5 * sr)]), rms(xs[int(5.5 * sr):])))
# 9.
xp, _ = run('pl', W + '/plain_' + B + '.txt'); xn, ln = run('seed', W + '/seed_' + B + '.txt'); xm, lm = run('mut', W + '/mut_' + B + '.txt')
c = int(2.5 * sr)
m1 = re.search(r'pad: seed P1 roll \S+ -> \S+', ln); m2 = re.search(r'pad: seed P1 mutate \S+ -> \S+', lm)
chk('NEW SEED', 'NEW GHOST SEED' in ln and m1 and np.array_equal(xp[:int(1.9 * sr)], xn[:int(1.9 * sr)]) and not np.array_equal(xp[c:], xn[c:]), 'SEL on GHOST 3: %s; the same until it, different after' % (m1.group(0) if m1 else '-'))
chk('MUTATE', 'GHOST MUTATED' in lm and m2 and not np.array_equal(xp[c:], xm[c:]), 'SEL on GHOST 4: %s' % (m2.group(0) if m2 else '-'))
xl, _ = run('ln', W + '/plain_' + B + '.txt', 'on=1 line=2')
xq, _ = run('pu', W + '/plain_' + B + '.txt', 'on=1 pulse=5')
blk = lambda x: np.array([rms(x[i:i + 1024]) for i in range(int(1.5 * sr), int(5.5 * sr), 1024)])
cv = lambda x: blk(x).std() / max(1.0, blk(x).mean())
chk('LINE / PULSE', not np.array_equal(xp, xl) and cv(xq) > 1.5 * cv(xp), 'LINE BUSY changes the sound; PULSE 5 stabs (level variation %.2f vs %.2f)' % (cv(xq), cv(xp)))
# 10.
d0, _ = run('rv0', DEMO, 'on=1', {'TB_FX': '3 50 0 70 48 56 0 0'}, False)
d1, _ = run('rv1', DEMO, 'on=1', {'TB_FX': '3 50 0 70 48 56 0 100'}, False)
chk('REVERB PAD SEND', rms((d1 - d0)[a:b]) > 50, 'PAD SEND 100: GHOST wet RMS %.0f' % rms((d1 - d0)[a:b]))
# 11.
if B == 'smk37':
    xe, _ = run('en', W + '/plain_' + B + '.txt', 'on=1 ens=100')
    x5, l5 = run('f5', W + '/frz5_' + B + '.txt'); x6, _ = run('f6', W + '/frz5_' + B + '.txt', 'on=1 grain=127')
    chk('ENSEMBLE', not np.array_equal(xp, xe) and np.abs(xe).max() < 32767, 'ENSEMBLE 100 changes the sound (RMS %.0f vs %.0f)' % (rms(xe[a:]), rms(xp[a:])))
    chk('GRAIN', 'GHOST FROZEN' in l5 and np.array_equal(x5[:int(2.9 * sr)], x6[:int(2.9 * sr)]) and not np.array_equal(x5[int(3.1 * sr):], x6[int(3.1 * sr):]) and rms(x6[int(3.5 * sr):]) > 200,
        'SEL on GHOST 5 freezes; GRAIN 127: the same until FREEZE, then grains (RMS %.0f)' % rms(x6[int(3.5 * sr):]))
    xmi, lmi = run('mi', W + '/midi_' + B + '.txt', 'on=1 midi=3'); xmo, _ = run('mo', W + '/midi_' + B + '.txt', 'on=1')
    on = {}; non = 0
    for m in re.finditer(r'MIDI out ([89])2 (\d+) (\d+)', lmi):
        k = int(m.group(2))
        if m.group(1) == '9': on[k] = on.get(k, 0) + 1; non += 1
        else: on[k] = on.get(k, 0) - 1
    chk('MIDI OUT', non > 5 and all(v == 0 for v in on.values()) and np.array_equal(xmi, xmo) and not re.search(r'MIDI out [89][013-9A-F] ', lmi), 'channel 3: %d note-ons, each with its note-off after STOP + GHOST OFF; the audio unchanged' % non)
    xa, _ = run('ma', W + '/plain_' + B + '.txt', 'on=1 mood=2 color=2 tone=90 voices=8 line=2 every=0')
    xb, _ = run('mb', W + '/plain_' + B + '.txt', 'on=1 b.mood=2 b.color=2 b.tone=90 b.voices=8 b.line=2 b.every=0 morph=100')
    xh, _ = run('mh', W + '/plain_' + B + '.txt', 'on=1 b.mood=2 b.color=2 b.tone=90 b.voices=8 b.line=2 b.every=0 morph=40')
    chk('MORPH', np.array_equal(xa, xb) and not np.array_equal(xa, xh) and not np.array_equal(xp, xh), 'MORPH 100 with scene B = X is bit-identical to scene A = X; MORPH 40 is between (differs from both)')
print('\n'.join(res)); print('OK' if ok else 'BAD')
PY
  sed '$d' $W/aud_$b.out | while read -r line; do echo "$line ($b)"; done
  [ "$(tail -1 $W/aud_$b.out)" = OK ] || fail=1
  if [ $b = smk37 ]; then         # SEL on GHOST 6 (scene A edited): the saved scene B = scene A
    { nav 100 13; printf "400 btn $SEL\n600 btn $SAVE\n800 btn $SAVE\n1200 end\n"; } > $W/copys_$b.txt
    st; HOST_STORE=$W/st.bin TB_GHOST="on=1 mood=2 tone=99 pulse=3" $H $W/cs_$b $W/copys_$b.txt > $W/cs_$b.log
    python3 - "$(padline $W/cs_$b.log save)" <<'PY' && pass "scene copy $b: SEL on GHOST 6 \"SCENE A COPIED TO B\", the saved scene B = scene A" || bad "scene copy $b: $(padline $W/cs_$b.log save)"
import sys
a = sys.argv[1].split(' seeds ')[0].split(); A = [a[i] for i in range(3, 35, 2)]; B = a[a.index('B') + 1:]
sys.exit(0 if A == B[:16] and A[1] == '2' and A[12] == '99' and A[11] == '3' else 1)
PY
    grep -q "SCENE A COPIED TO B" $W/cs_$b.log || bad "scene copy $b: no message"
  fi

  # 12.
  TB_TITLE_CHECK=1 $H $W/tt_$b $W/end.txt > $W/tt_$b.log; grep -q "over 23: PASS" $W/tt_$b.log && pass "titles $b: $(grep 'combinations' $W/tt_$b.log | sed 's/title: //')" || bad "titles $b"
  TB_SKIN=1 TB_FIT_CHECK=1 $H $W/fit_$b $W/end.txt > $W/fit_$b.log
  grep -q "checks, 0 fail: PASS" $W/fit_$b.log && pass "fit $b: $(grep -m1 '^fit: .*checks' $W/fit_$b.log)" || { bad "fit $b"; grep FAIL $W/fit_$b.log | head -5; }

  # 13. screenshots (LARGE): GHOST 1 OFF; GHOST ON (SEL) + PLAY, then each page; GHOST 2 FROZEN (its own run); CLASSIC GHOST 1 ON
  { nav 100 8; printf "400 shot\n500 btn $SEL\n600 btn $PLAY\n2600 shot\n"; t=2700; for pg in $(seq 2 $NPG); do printf "$t enc $ENC 1\n$((t + 900)) shot\n"; t=$((t + 1000)); done
    printf "$((t + 100)) end\n"; } > $W/shots_$b.txt
  rm -f $W/shots_$b-*.ppm; st; HOST_STORE=$W/st.bin $H $W/shots_$b $W/shots_$b.txt > $W/shots_$b.log
  for pg in $(seq 0 $NPG); do        # (by the shot times: the host also drops a frame on its own now and then)
    case $pg in 0) n=ghost1-off; t=400;; 1) n=ghost1-on; t=2600;; *) n=ghost$pg; t=$((2600 + 1000 * (pg - 1)));; esac
    python3 -c "
from PIL import Image; import sys; im = Image.open(sys.argv[1]); im.save(sys.argv[2] + '.png'); im.resize((720, 720), Image.NEAREST).save(sys.argv[2] + '@3x.png')" $W/shots_$b-$t.ppm "$OUT/$b-large-$n"
  done
  { nav 100 9; printf "400 btn $PLAY\n2000 btn $SEL\n2900 shot\n3000 end\n"; } > $W/shotf_$b.txt
  rm -f $W/shotf_$b-*.ppm; st; HOST_STORE=$W/st.bin TB_GHOST="on=1" $H $W/shotf_$b $W/shotf_$b.txt > /dev/null
  python3 -c "
from PIL import Image; import sys; im = Image.open(sys.argv[1]); im.save(sys.argv[2] + '.png'); im.resize((720, 720), Image.NEAREST).save(sys.argv[2] + '@3x.png')" $W/shotf_$b-2900.ppm "$OUT/$b-large-ghost2-frozen"
  { nav 100 8; printf "400 btn $SEL\n500 btn $PLAY\n2600 shot\n2700 end\n"; } > $W/shotc_$b.txt
  rm -f $W/shotc_$b-*.ppm; st; HOST_STORE=$W/st.bin TB_SKIN=0 $H $W/shotc_$b $W/shotc_$b.txt > /dev/null
  python3 -c "
from PIL import Image; import sys; im = Image.open(sys.argv[1]); im.save(sys.argv[2] + '.png'); im.resize((720, 720), Image.NEAREST).save(sys.argv[2] + '@3x.png')" $W/shotc_$b-2600.ppm "$OUT/$b-classic-ghost1-on"
  nshot=$(ls "$OUT"/$b-*@3x.png | wc -l)
  [ $nshot -eq $((NPG + 3)) ] && pass "screenshots $b: $nshot pages -> renders/ghost/ ($(cd "$OUT" && ls $b-*@3x.png | sed 's/@3x.png//' | tr '\n' ' '))" || bad "screenshots $b: $nshot"
  rm -f $W/*.ppm
done
[ $fail = 0 ] && echo "ALL PASS" || { echo "SOME FAILED"; exit 1; }
