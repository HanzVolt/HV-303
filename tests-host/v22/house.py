#!/usr/bin/env python3
"""v22_checks 12 (v2.2.3 HOUSE): RADIO's house structure. usage: house.py WORKDIR REPO. Binaries in WORKDIR: f_<board> (as shipped).
A 60-minute RADIO render per board (RADIO_LOG, TB_RFLOG). v2.2.7 (Hans: fills only where a drop ends): a fill only on the last bar of a drop, from the
section-end tier (KICK OUT BAR, TOMS BAR, STAB AND STOP, ROLL INTO GAP: all four used), never the same fill twice in a row, every planned fill is played by the
drums in its bar, no fill bar has more than 8 snare hits, STAB AND STOP / ROLL INTO GAP are silent at their ends; the 303 rests only where HOUSE puts them (an
intro's first 8 bars, a break's first half, a drop phrase's last beat; v2.2.6: no outro rest) or where the song's transition move takes it out (v2.2.7 DROPOUT /
CUT / ECHO: the last bar of a build or a drop) and always comes back; the switch-ups happen (OCTAVE, BEAT OUT, SPARSE, NEW RIFF; SHORTEN when the song drew STUTTER); the same seed gives
the same show."""
import sys, os, subprocess, collections
W = sys.argv[1]
ok = True
def chk(c, msg):
    global ok
    print(('PASS ' if c else 'FAIL ') + msg); ok = ok and bool(c)
B = {'fm1': dict(OD=0, OU=1, GLO=7, PLAY=12), 'smk37': dict(OD=4, OU=5, GLO=10, PLAY=16)}
MIN = int(os.environ.get('V22_HOUSE_MIN', '60'))
FN = ["PICKUP", "OPEN HAT", "KICK OUT BEAT", "CLAPS", "SNARE BUILD", "TOMS BEAT", "3+3+2", "SNARE+CLAP",
      "HALF ROLL", "SNARE+TOMS", "KICK OUT HALF", "CLAP ROLL", "KICK OUT BAR", "TOMS BAR", "STAB AND STOP", "ROLL INTO GAP"]
SEC = ['INTRO', 'BUILD', 'DROP', 'BREAK', 'OUTRO']
def run(b, tag):
    ev = [(300, f'btn {B[b]["PLAY"]}'), (2000, f'btndown {B[b]["GLO"]}'), (2600, f'btnup {B[b]["GLO"]}'), (3000, f'btn {B[b]["OD"]}'), (3200, f'btn {B[b]["OU"]}'), (MIN * 60000, 'end')]
    sc = f'{W}/o/{tag}.txt'; open(sc, 'w').write('\n'.join(f'{t} {e}' for t, e in ev) + '\n')
    e = dict(os.environ, HOST_STORE='', RADIO_LOG=f'{W}/o/{tag}.log', TB_RFLOG=f'{W}/o/{tag}.rf')
    subprocess.run([f'{W}/f_{b}', f'{W}/o/{tag}', sc], env=e, capture_output=True, check=True)
    os.remove(f'{W}/o/{tag}.wav')
    E = []
    for l in open(f'{W}/o/{tag}.log'):
        if l[0] == 'E': v = l.split(); E.append((int(v[2]), ' '.join(v[3:])))
    rf = [tuple(int(x) for x in l.split()) for l in open(f'{W}/o/{tag}.rf')]
    return E, rf
for b in B:
    E, rf = run(b, f'house_{b}')
    secs = []                                                    # (first bar, name, bars)
    fills = []                                                   # (bar, tier, name)
    rests = []                                                   # (bar, st, section, pos, slen)
    backs = 0
    for cnt, t in E:
        w = t.split()
        if w[0] == 'SECTION': secs.append((((cnt - 1) >> 4), w[1], int(w[3])))
        elif w[0] == 'FILL': fills.append((int(w[2]), int(w[4]), ' '.join(w[5:])))
        elif t == '303 REST' and secs:
            bar, st = (cnt - 1) >> 4, (cnt - 1) & 15; sb, nm, n = secs[-1]
            if bar - sb >= n: sb, nm, n = bar, 'NEXT', 0     # (the bar line: logged before the section starts)
            rests.append((bar, st, nm, bar - sb, n))
        elif t == '303 BACK': backs += 1
    def where(bar):
        for sb, nm, n in reversed(secs):
            if sb <= bar < sb + n: return sb, nm, n
        return None
    bad = []
    for bar, tier, nm in fills:
        w = where(bar)
        if not w: bad.append((bar, 'no section')); continue
        sb, sn, n = w; p = bar - sb; L = p + 1
        if sn != 'DROP' or L != n: bad.append((bar, sn, p, n, 'not the last bar of a drop')); continue
        if tier != 3 or FN.index(nm) // 4 != 3: bad.append((bar, sn, p, n, tier, nm))
    ndrop = sum(1 for _, nm, n in secs if nm == 'DROP')
    chk(len(fills) >= 25 and not bad, f'{b} {MIN} min: {len(fills)} fills ({ndrop} drops), each on the last bar of a drop, from the section-end tier ({bad[:3]})')
    cnt = collections.Counter(n for _, _, n in fills)
    chk(set(cnt) == set(FN[12:]), f'{b} the four section-end fills used, no other ({", ".join(f"{k} {cnt[k]}" for k in FN if cnt[k])})')
    chk(all(fills[i][2] != fills[i - 1][2] for i in range(1, len(fills))), f'{b} never the same fill twice in a row')
    played = collections.defaultdict(list)
    for r in rf: played[r[0]].append(r)
    last = max(played) if played else 0
    miss = [f for f in fills if f[0] < last and (f[0] not in played or any(r[2] != FN.index(f[2]) for r in played.get(f[0], [])))]
    chk(not miss, f'{b} every planned fill played by the drums in its own bar ({len(played)} bars logged; missing {miss[:3]})')
    sn = max(sum(1 for r in v if r[4]) for v in played.values())   # (r: bar st id kick snare ...)
    chk(sn <= 8, f'{b} at most {sn} snare hits in a fill bar (no 16-hit roll)')
    gapok = all(all(sum(r[3:]) == 0 for r in v if r[1] >= (11 if r[2] == 14 else 14)) for v in played.values() if v[0][2] in (14, 15))
    chk(gapok, f'{b} STAB AND STOP and ROLL INTO GAP are silent at their ends')
    okr = []
    for bar, st, nm, p, n in rests:
        okr.append((nm == 'INTRO' and p < 8) or (nm == 'BREAK' and p == 0) or (nm == 'DROP' and p % 8 == 7 and st >= 12) or nm == 'NEXT'   # v2.2.6: first 8 of the intro only; no outro rest
                   or (nm in ('BUILD', 'DROP') and p == n - 1))                                                                   # v2.2.7: the transition move's last bar
    chk(rests and all(okr) and backs >= len(rests) - 1, f'{b} the 303 rests only where HOUSE puts them ({len(rests)} rests, {backs} back; {[r for r, o in zip(rests, okr) if not o][:3]})')
    ev = collections.Counter(t.split()[0] if not t.startswith('SWITCH') else t for _, t in E)
    sw = {k: ev[k] for k in ('SWITCH OCTAVE', 'SWITCH BEAT OUT', 'SWITCH SPARSE', 'OCTAVE', 'SHORTEN', 'NEW')}
    # SHORTEN only on the STUTTER track move (weight 1 of 17, never the last track's): a 60 min seed can miss it (this FM-1 seed: 0 STUTTER; SMK: 10 SHORTEN). When STUTTER is drawn, SHORTEN must fire.
    nst = sum(1 for _, t in E if t.startswith('TMOVE 8') or 'STUTTER' in t)
    chk(all(sw[k] for k in sw if k != 'SHORTEN'), f'{b} the 303 switch-ups happen: {sw}')
    chk((nst == 0 and sw['SHORTEN'] == 0) or (nst > 0 and sw['SHORTEN'] > 0), f'{b} SHORTEN only on STUTTER tracks (STUTTER TMOVE {nst}, SHORTEN {sw["SHORTEN"]})')
    E2, rf2 = run(b, f'house2_{b}')
    chk(E2 == E and rf2 == rf, f'{b} the same seed gives the same show ({len(E2)} events again)')
sys.exit(0 if ok else 1)
