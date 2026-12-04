#!/usr/bin/env python3
"""v22_checks 5: LIVE. usage: live.py WORKDIR REPO"""
import sys, os, subprocess, numpy as np
W = sys.argv[1]
ok = True
def chk(c, msg):
    global ok
    print(('PASS ' if c else 'FAIL ') + msg); ok = ok and bool(c)
BT = {'fm1': dict(GLO=7, HOME=8, EDIT=6, ARP=10, FX=2, SEQ=11, LFO=5, SEL=3, REC=13, PLAY=12, K4=5, SELE=0),
      'smk37': dict(GLO=10, HOME=12, EDIT=13, ARP=6, FX=14, SEQ=15, LFO=7, SEL=8, REC=17, PLAY=16, K4=7, SELE=1)}
def db(x, t0, t1):
    s = x[int(t0 * 44100):int(t1 * 44100)]; return 20 * np.log10(max(np.sqrt((s * s).mean()), 1e-9) / 32768)
def run(b, tag, sc, env=None):
    e = dict(os.environ, HOST_STORE='', TAP303=f'{W}/o/{tag}.303', TAPMIX=f'{W}/o/{tag}.mix'); e.update(env or {})
    r = subprocess.run([f'{W}/t_{b}', f'{W}/o/{tag}', sc], env=e, capture_output=True, text=True, check=True)
    return np.fromfile(f'{W}/o/{tag}.303', dtype='<i4').astype(float), np.fromfile(f'{W}/o/{tag}.mix', dtype='<i4').astype(float), r.stdout
for b, c in BT.items():
    ev = [(300, f'btn {c["PLAY"]}'), (2000, f'btndown {c["GLO"]}'), (2600, f'btnup {c["GLO"]}'),    # LIVE on
          (3000, f'btn {c["HOME"]}'), (4000, f'btn {c["HOME"]}'),                                  # 303 mute / unmute
          (4500, f'btn {c["EDIT"]}'), (5000, f'btn {c["EDIT"]}'),                                  # drums mute / unmute
          (5500, f'btn {c["ARP"]}'), (6000, f'btn {c["ARP"]}'),                                    # GHOST mute / unmute
          (16000, f'btndown {c["GLO"]}'), (16600, f'btnup {c["GLO"]}'), (18000, 'end')]            # LIVE off
    sc = f'{W}/o/live_{b}.txt'; open(sc, 'w').write('\n'.join(f'{t} {e}' for t, e in ev) + '\n')
    a, m, out = run(b, 'lv', sc, {'TB_GHOST': 'on=1'})
    chk('LIVE: HOLD GLO TO LEAVE' in out and 'LIVE OFF' in out, f'{b} LIVE: GLO held 450 ms enters, held again leaves (messages seen)')
    chk(db(a, 3.2, 3.9) < -100 and db(a, 2.2, 2.9) > -25 and db(a, 4.2, 4.6) > -25, f'{b} LIVE: HOME mutes the 303 ({db(a, 2.2, 2.9):.1f} -> {db(a, 3.2, 3.9):.1f} dBFS) and unmutes ({db(a, 4.2, 4.6):.1f})')
    # drums muted == drums off and GHOST muted == GHOST off: the mix in the window is the same, sample for sample (the drum compare runs without GHOST)
    _, mn, _ = run(b, 'lvn', sc)
    _, md, _ = run(b, 'lvd', sc, {'TB_DRUMS': '0'})
    _, mg, _ = run(b, 'lvg', sc, {'TB_GHOST': 'on=0'})
    w = slice(int(4.6 * 44100), int(4.9 * 44100)); g = slice(int(5.7 * 44100), int(5.95 * 44100))
    dd, dg = float(np.abs(mn[w] - md[w]).max()), float(np.abs(m[g] - mg[g]).max())
    chk(dd <= 64, f'{b} LIVE: EDIT mutes the drums (mix = drums-off mix, max difference {dd:.0f} on a 40959 limiter scale)')
    chk(dg <= 64, f'{b} LIVE: ARP mutes GHOST (mix = GHOST-off mix, max difference {dg:.0f} on a 40959 limiter scale)')
    chk(db(m, 17.0, 17.9) > -30, f'{b} LIVE: after leaving LIVE everything plays ({db(m, 17.0, 17.9):.1f} dBFS)')
sys.exit(0 if ok else 1)
