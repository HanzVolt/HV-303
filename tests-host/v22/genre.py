#!/usr/bin/env python3
"""v22_checks 15 (v2.2.6): GENRE lock on SELECT, locked-GOA PHRYG DOM, auto feel, 8-bar mix.
usage: genre.py WORKDIR REPO. Binaries in WORKDIR: f_<board>.
SELECT is encoder 0 on the FM-1 and encoder 1 on the SMK-37 Elite. AUTO..GOA is 0..5.
A lock takes effect at the next 4-bar phrase as an 8-bar mix. Locking the style already
playing does not queue a new track. Landing bar lines are phrase-aligned: (cnt-1)%64==0.
Locked GOA with SCALE AUTO draws PHRYGIAN, ACID or PHRYG DOM (PHRYG DOM is not required
in a short run). A SCALE PHRYG DOM lock holds. v2.2.7: every song logs its PAD PLAY STYLE (no auto feel any more);
a GOA song's style is from the GOA bag (EARLY HELD SWELL DRONE ARP HUSH: no STABS / ANSWER)."""
import sys, os, re, collections, subprocess
W, REPO = sys.argv[1], sys.argv[2]
ok = True
def chk(c, msg):
    global ok
    print(('PASS ' if c else 'FAIL ') + msg); ok = ok and bool(c)
B = {
    'fm1': dict(OD=0, OU=1, GLO=7, PLAY=12, SEL=0, K3=4),
    'smk37': dict(OD=4, OU=5, GLO=10, PLAY=16, SEL=1, K3=6),
}
GNAME = ['ACID', 'HOUSE', 'TECHNO', 'TRANCE', 'GOA']
GOA_OK = {'PHRYGIAN', 'ACID', 'PHRYG DOM'}
GOA_BAG = {'EARLY', 'HELD', 'SWELL', 'DRONE', 'ARP', 'HUSH'}   # v2.2.7: TBR_PSW GOA row
def start(c):
    return [(300, f'btn {c["PLAY"]}'), (2000, f'btndown {c["GLO"]}'), (2600, f'btnup {c["GLO"]}'),
            (3000, f'btn {c["OD"]}'), (3200, f'btn {c["OU"]}')]
def run(b, tag, ev, env=None):
    sc = f'{W}/o/{tag}.txt'
    open(sc, 'w').write('\n'.join(f'{t} {e}' for t, e in ev) + '\n')
    e = dict(os.environ, HOST_STORE='', RADIO_LOG=f'{W}/o/{tag}.log')
    e.update(env or {})
    out = subprocess.run([f'{W}/f_{b}', f'{W}/o/{tag}', sc], env=e, capture_output=True, text=True, check=True).stdout
    wav = f'{W}/o/{tag}.wav'
    if os.path.exists(wav): os.remove(wav)
    E = []
    for l in open(f'{W}/o/{tag}.log'):
        if l[0] == 'E':
            v = l.split()
            E.append((int(v[1]), int(v[2]), ' '.join(v[3:])))
    ui = re.findall(r'^ui: (.+)$', out, re.M)
    return out, E, ui
def tracks(E):
    out = []
    for t, cnt, e in E:
        m = re.match(r'TRACK (\d+) genre (\w+) scale (.+?) root (\d+) bpm (\d+) arc (\d+)', e)
        if m:
            out.append(dict(t=t, cnt=cnt, n=int(m.group(1)), g=m.group(2), sc=m.group(3),
                            root=int(m.group(4)), bpm=int(m.group(5)), arc=int(m.group(6))))
    return out
for b, c in B.items():
    # lock GOA at 20 s (5 detents from AUTO); run to 420 s
    ev = start(c) + [(20000, f'enc {c["SEL"]} 5'), (420000, 'end')]
    out, E, ui = run(b, f'g_{b}', ev)
    T = tracks(E)
    chk(any('GENRE GOA' in m for m in ui), f'{b} GENRE lock: the banner names GOA ({[m for m in ui if m.startswith("GENRE")][:6]})')
    # landings after the lock, in the 20 s .. 400 s window: phrase-aligned
    lands = [x for x in T if 20000 <= x['t'] <= 400000]
    goa = [x for x in lands if x['g'] == 'GOA']
    align = [(x['cnt'] - 1) % 64 == 0 for x in lands]
    chk(all(align), f'{b} GENRE landings 20-400 s are on a 4-bar phrase line ({len(lands)} tracks, cnts {[x["cnt"] for x in lands][:8]})')
    # already-playing GOA at lock time may yield 0 new GOA tracks; a later lock land is GOA
    playing = [x for x in T if x['t'] < 20000]
    after = [x for x in T if x['t'] >= 20000]
    if playing and playing[-1]['g'] == 'GOA':
        chk(True, f'{b} GENRE: AUTO was already on GOA at the lock (no new track required; {len(after)} later tracks)')
    else:
        chk(len(goa) >= 1, f'{b} GENRE: a GOA track lands after the lock ({len(goa)} in 20-400 s, styles {[x["g"] for x in lands]})')
    # 5-7 min arcs: a GOA track that both starts and ends inside the window lasts 150-400 s;
    # a lock that lands a long arc may not finish before 400 s (that is allowed)
    durs = []
    for i, x in enumerate(T):
        if x['g'] != 'GOA' or x['t'] < 20000: continue
        end = T[i + 1]['t'] if i + 1 < len(T) else None
        if end is not None and end <= 400000:
            durs.append(end - x['t'])
    if durs:
        chk(all(150000 < d < 400000 for d in durs), f'{b} GOA arcs that finished by 400 s last 150-400 s ({[round(d/1000) for d in durs]} s)')
    else:
        chk(True, f'{b} GOA arc still running at 400 s (5-7 min; no finished duration to check)')
    # SCALE AUTO pool: all locked-GOA scales in the three, PHRYG DOM not required
    scs = [x['sc'] for x in T if x['g'] == 'GOA' and x['t'] >= 20000]
    if scs:
        chk(all(s in GOA_OK for s in scs), f'{b} locked GOA SCALE AUTO pool {collections.Counter(scs)} is in {sorted(GOA_OK)}')
    else:
        chk(True, f'{b} no new locked-GOA track in the window (AUTO was already on GOA)')
    # 8-bar mix is logged
    mix = [e for _, _, e in E if e.startswith('MIX ')]
    chk(any(e.startswith('MIX plan') or e.startswith('MIX begin') for _, _, e in E) or (playing and playing[-1]['g'] == 'GOA' and not after),
        f'{b} 8-bar MIX plan/begin logged ({mix[:4]}) or the lock dropped a queue onto the playing GOA')
    # v2.2.7: PAD PLAY STYLE events (one per song); GOA songs draw from the GOA bag
    sty = []; g = None; ntr = 0
    for _, _, e in E:
        if e.startswith('TRACK '): g = e.split()[3]; ntr += 1
        elif e.startswith('PADSTYLE '): sty.append((g, e.split()[1]))
    chk(ntr >= 1 and len(sty) == ntr and not any(e.startswith('FEEL ') for _, _, e in E), f'{b} PAD STYLE events are logged, one per song ({len(sty)} of {ntr}; no auto FEEL): {sty[:6]}')
    gs = [s_ for g_, s_ in sty if g_ == 'GOA']
    chk(all(s_ in GOA_BAG for s_ in gs), f'{b} GOA songs\' styles {collections.Counter(gs)} are in the GOA bag {sorted(GOA_BAG)}')

    # SCALE PHRYG DOM lock + GENRE GOA
    ev = start(c) + [(15000, f'enc {c["K3"]} 7'), (18000, f'enc {c["SEL"]} 5'), (180000, 'end')]
    out2, E2, ui2 = run(b, f'gpd_{b}', ev)
    T2 = tracks(E2)
    locked = [x for x in T2 if x['t'] >= 20000]
    # some tracks may start before the scale lock takes the new line; after both locks, scale is PHRYG DOM
    late = [x for x in T2 if x['t'] >= 30000]
    chk(late and all(x['sc'] == 'PHRYG DOM' for x in late),
        f'{b} SCALE PHRYG DOM lock holds on later tracks ({[(x["t"], x["g"], x["sc"]) for x in late][:6]})')
    chk(any('SCALE PHRYG DOM' in m for m in ui2), f'{b} banner includes SCALE PHRYG DOM ({[m for m in ui2 if m.startswith("SCALE")][:4]})')
sys.exit(0 if ok else 1)
