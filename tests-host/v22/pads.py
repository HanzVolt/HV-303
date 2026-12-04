#!/usr/bin/env python3
"""v22_checks 13 (v2.2.4 calm pad): RADIO's pad density, voices, register against the 303, and its pad-free moments. usage: pads.py WORKDIR REPO.
Binaries in WORKDIR: f_<board> (as shipped; host PAD_LOG and RADIO_LOG). A 40-minute RADIO render per board: while the pad is in, chord changes
<= 12 / min, LINE plucks <= 8 / min, PULSE stabs <= 20 / min, all pad onsets <= 40 / min; 3..5 voices (<= 4 on a drop); the lowest pad voice G3 (MIDI 55)
or higher and the median voice over the 303's median note by a fifth or more; <= 45 % of the 303's notes with a pad voice within 2 semitones (unison or a
second in the same octave); the pad out for 25..55 % of the show, in 15..45 % of the tracks for the whole track, its fades only on 8-bar phrase lines
(a section's start or every 8 bars in it), never out in a break the 303 sits out; a K8 reroll while it is out brings it back (within 1 s) for the rest
of the track (and the show otherwise goes on the same: the same sections)."""
import sys, os, subprocess, statistics
W = sys.argv[1]
ok = True
def chk(c, msg):
    global ok
    print(('PASS ' if c else 'FAIL ') + msg); ok = ok and bool(c)
B = {'fm1': dict(OD=0, OU=1, GLO=7, PLAY=12, K8=5), 'smk37': dict(OD=4, OU=5, GLO=10, PLAY=16, K8=7)}
MIN = int(os.environ.get('V22_PADS_MIN', '40'))
def run(b, tag, extra=(), mins=MIN):
    ev = [(300, f'btn {B[b]["PLAY"]}'), (2000, f'btndown {B[b]["GLO"]}'), (2600, f'btnup {B[b]["GLO"]}'), (3000, f'btn {B[b]["OD"]}'), (3200, f'btn {B[b]["OU"]}')] + list(extra) + [(mins * 60000, 'end')]
    sc = f'{W}/o/{tag}.txt'; open(sc, 'w').write('\n'.join(f'{t} {e}' for t, e in sorted(ev)) + '\n')
    e = dict(os.environ, HOST_STORE='', RADIO_LOG=f'{W}/o/{tag}.log', PAD_LOG=f'{W}/o/{tag}.plog')
    subprocess.run([f'{W}/f_{b}', f'{W}/o/{tag}', sc], env=e, capture_output=True, check=True)
    os.remove(f'{W}/o/{tag}.wav')
    E = [(int(v[1]), int(v[2]), v[3:]) for v in (l.split() for l in open(f'{W}/o/{tag}.log') if l[0] == 'E')]
    P = [l.split() for l in open(f'{W}/o/{tag}.plog')]
    return E, P
def gate(E):                                                     # [(ms, out)] from RADIO ON
    g = []
    for ms, cnt, w in E:
        if w[0] == 'RADIO' and w[1] == 'ON': g.append((ms, False))
        if w[0] == 'PAD' and w[1] in ('OUT', 'IN'): g.append((ms, w[1] == 'OUT'))
    return g
def out_at(g, ms):
    o = True
    for t, v in g:
        if t > ms: break
        o = v
    return o
for b in B:
    E, P = run(b, f'pads_{b}')
    g = gate(E); t0 = g[0][0]; tend = E[-1][0]
    secs = []; tracks = []
    for ms, cnt, w in E:
        if w[0] == 'SECTION': secs.append((ms, (cnt - 1) >> 4, w[1], int(w[3])))
        if w[0] == 'TRACK': tracks.append(ms)
    # the pad's time in, its events while in
    inms = sum((g[i + 1][0] if i + 1 < len(g) else tend) - g[i][0] for i in range(len(g)) if not g[i][1])
    inmin = inms / 60000
    last = None; ch = L = Pn = 0; vo_all = []; lows = []; cur = None; notes = []; bad_v = []
    secat = lambda ms: next((s for s in reversed(secs) if s[0] <= ms), None)
    for v in P:
        ms = int(v[0])
        if ms < t0: continue
        if v[1] == 'C':
            nv = int(v[2]); vo = tuple(int(x) for x in v[3:3 + nv]); cur = vo
            if out_at(g, ms): last = vo; continue
            if vo != last: ch += 1; last = vo
            vo_all += list(vo); lows.append(min(vo))
            s = secat(ms)
            if nv > 5 or nv < 3 or (s and s[2] == 'DROP' and nv > 4 and ms - s[0] > 4000): bad_v.append((ms, nv, s[2] if s else '?'))
        elif v[1] == 'L' and not out_at(g, ms): L += 1
        elif v[1] == 'P' and not out_at(g, ms): Pn += 1
        elif v[1] == 'N' and cur and not out_at(g, ms): notes.append((int(v[2]), cur))
    r = lambda n: n / max(inmin, 1e-9)
    chk(r(ch) <= 12 and r(L) <= 8 and r(Pn) <= 20 and r(ch + L + Pn) <= 40,
        f'{b} pad density while in ({inmin:.1f} min): chords {r(ch):.1f} / min, plucks {r(L):.1f} / min, stabs {r(Pn):.1f} / min, onsets {r(ch + L + Pn):.1f} / min')
    chk(not bad_v, f'{b} pad voices 3..5 (<= 4 on a drop): mean {statistics.mean(int(v[2]) for v in P if v[1] == "C"):.2f} ({bad_v[:3]})')
    m303 = statistics.median(m for m, _ in notes) if notes else 0; mpad = statistics.median(vo_all) if vo_all else 0
    chk(lows and min(lows) >= 55 and mpad - m303 >= 7, f'{b} register: lowest pad voice MIDI {min(lows) if lows else None} (>= 55 G3), pad median {mpad} over the 303 median {m303} by {mpad - m303}')
    cl = sum(1 for m, vo in notes if any(abs(x - m) <= 2 for x in vo))
    chk(notes and cl / len(notes) <= 0.45, f'{b} {100 * cl / max(len(notes), 1):.1f} % of the 303 notes with a pad voice within 2 semitones (<= 45 %; {len(notes)} notes)')
    share = 1 - inms / (tend - t0)
    tr = [(tracks[i], tracks[i + 1] if i + 1 < len(tracks) else tend) for i in range(len(tracks))]
    full = [(a, z) for a, z in tr[:-1] if all(out_at(g, t) for t in range(a + 2000, z - 2000, 1000) if not any(s[2] == 'BREAK' and s[0] <= t < s[0] + s[3] * 2000 for s in secs))]
    chk(0.25 <= share <= 0.55 and 0.15 <= len(full) / max(len(tr) - 1, 1) <= 0.45, f'{b} pad out {100 * share:.1f} % of the show (25..55 %); {len(full)} of {len(tr) - 1} whole tracks pad-free (15..45 %; breaks the 303 sits out aside)')
    badf = []
    for ms, cnt, w in E:
        if w[0] == 'PAD' and w[1] in ('OUT', 'IN') and w[-1] != 'K':
            bar, st = (cnt - 1) >> 4, (cnt - 1) & 15
            s = next((s for s in reversed(secs) if s[1] <= bar), None)
            if st != 0 or not s or (bar - s[1]) % 8: badf.append((ms, cnt, w))
    rest_out = [ms for ms, cnt, w in E if w[:2] == ['303', 'REST'] and (lambda s: s and s[2] == 'BREAK')(secat(ms + 1)) and out_at(g, ms + 1)]
    chk(not badf and not rest_out, f'{b} pad fades only on 8-bar phrase lines ({sum(1 for _, _, w in E if w[0] == "PAD" and w[1] in ("OUT", "IN"))} fades; off {badf[:2]}), never out in a break the 303 sits out ({rest_out[:2]})')
    # K8 while out: back within 1 s, in to the track's end
    o = next(((g[i][0], g[i + 1][0] if i + 1 < len(g) else tend) for i in range(len(g)) if g[i][1] and (g[i + 1][0] if i + 1 < len(g) else tend) - g[i][0] > 20000), None)
    if o:
        tk = o[0] + 8000
        E2, _ = run(b, f'pads_k_{b}', [(tk, f'enc {B[b]["K8"]} 1')], mins=int(tk / 60000) + 4)
        g2 = gate(E2); nxt = next((ms for ms in tracks if ms > tk), None)
        back = next((t for t, v in g2 if t >= tk and not v), None)
        stay = back is not None and not any(v for t, v in g2 if back < t < (nxt or 1e12) - 100)
        same = [w for _, _, w in E2 if w[0] == 'SECTION'] == [w for ms, _, w in E if w[0] == 'SECTION' and ms <= E2[-1][0]]
        chk(back is not None and back - tk <= 1000 and stay and same, f'{b} K8 at {tk / 1000:.1f} s (pad out): back after {(back - tk) if back else None} ms, in to the track end ({stay}); the same sections ({same})')
    else: chk(False, f'{b} no long pad-free stretch to test K8 on')
sys.exit(0 if ok else 1)
