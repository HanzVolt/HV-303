#!/usr/bin/env python3
"""v22_checks 19 (v2.2.9): the SH-101 voice. usage: sh101.py WORKDIR REPO  (builds f_<board> = this tree and b_<board> = v2.2.8 (688988c) in WORKDIR itself).
A. OFF (the default) is v2.2.8: the 303 line, the 303 with drums and GHOST, and the 20 s RADIO show render sample for sample the same as v2.2.8's; visiting the nine 101 pages, turning
   every knob there and making a new 101 line (the voice still OFF) changes nothing either.
B. ON plays (a bass line under the 303), stays under the clip, and OFF again returns to v2.2.8's output sample for sample once the release is over.
C. RADIO with the voice ON: v2.2.8's RADIO sample for sample after the voice's tail (the voice plays no new notes in RADIO).
D. saved: the main save (blob 2) is byte for byte v2.2.8's; the 101 settings are blob 3; they come back after a reboot (the voice OFF); a v2.2.8 store loads with the 101 defaults;
   v2.2.8 loads this store and plays as before (blob 3 ignored).
E. the pages draw (nine screens per board, none blank, the PLAY page shows the OFF / ON state)."""
import sys, os, re, subprocess, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ebu import wav16, true_peak
W, REPO = sys.argv[1], sys.argv[2]
ok = True
def chk(c, msg):
    global ok
    print(('PASS ' if c else 'FAIL ') + msg); ok = ok and bool(c)
B = {'fm1': dict(PLAY=12, SAVE=9, SEL=3, LFO=5, EDIT=6, ARP=10, GLO=7, OD=0, OU=1, ES=0, K=[2, 3, 4, 5]),
     'smk37': dict(PLAY=16, SAVE=11, SEL=8, LFO=7, EDIT=13, ARP=6, GLO=10, OD=4, OU=5, ES=1, K=[4, 5, 6, 7])}
SR = 44100
os.makedirs(f'{W}/o', exist_ok=True)
base_dir = f'{W}/b228src'
if not os.path.isdir(base_dir):
    os.makedirs(base_dir)
    subprocess.run(f'git -C {REPO} archive 688988c | tar -x -C {base_dir} && sh {base_dir}/common/sync.sh > /dev/null', shell=True, check=True)
def build(root, b, out, ver, extra=()):
    D = ['-DBOARD_SMK37=1'] if b == 'smk37' else []
    subprocess.run(['cc', '-O2', '-w', '-DDINGHY_HOST', f'-DAPP_VER="{ver}"'] + D + list(extra) + [f'-I{root}/{b}/firmware/hal', f'-I{root}/{b}/firmware/src', f'-I{root}/{b}/firmware/gen', '-o', out, f'{root}/{b}/firmware/src/volt.c', '-lm'], check=True)
for b in B:
    build(REPO, b, f'{W}/f_{b}', '2.2.9-3030'); build(base_dir, b, f'{W}/b_{b}', '2.2.8-3030')
    build(REPO, b, f'{W}/fz_{b}', '2.2.9-3030', ['-DTBR_101=0'])   # v2.2.11: this tree without RADIO's own 101 part (RADIO writes one on purpose: v22/radio101.py)
def run(binp, b, tag, ev, store='', env=None):
    sc = f'{W}/o/{tag}.txt'; open(sc, 'w').write('\n'.join(f'{t} {e}' for t, e in sorted(ev, key=lambda x: x[0])) + '\n')
    e = dict(os.environ, HOST_STORE=store, RADIO_LOG=f'{W}/o/{tag}.log'); e.update(env or {})
    return subprocess.run([f'{W}/{binp}_{b}', f'{W}/o/{tag}', sc], env=e, capture_output=True, text=True, check=True).stdout
def rm(*fs):
    for f in fs:
        if os.path.exists(f'{W}/o/{f}'): os.remove(f'{W}/o/{f}')
def cfg(out, tag):
    m = re.findall(rf'^sh101 cfg {tag}: (.*)$', out, re.M); return m[-1] if m else None
def blobs(path):
    d = open(path, 'rb').read(); n = 4084 + 4          # (tests/host.c: SECTOR_MAX 4084 + a 4-byte header, the settings sector first)
    return [d[n * (1 + i):n * (2 + i)] for i in range(8)]
for b, c in B.items():
    K, ES = c['K'], c['ES']
    nav = lambda t: [(t, f'btn {c["LFO"]}'), (t + 100, f'btn {c["LFO"]}'), (t + 200, f'btn {c["LFO"]}')]    # SETUP, SYSTEM INFO, 101 PLAY
    pg = lambda t, n: [(t + 100 * i, f'enc {ES} 1') for i in range(n)]
    play = [(100, f'btn {c["PLAY"]}')]
    radio = lambda t0: [(t0, f'btn {c["PLAY"]}'), (t0 + 1700, f'btndown {c["GLO"]}'), (t0 + 2300, f'btnup {c["GLO"]}'), (t0 + 2700, f'btn {c["OD"]}'), (t0 + 2900, f'btn {c["OU"]}')]
    drums = [(100, f'btn {c["EDIT"]}'), (200, f'btn {c["SEL"]}'), (300, f'btn {c["ARP"]}'), (400, f'btn {c["SEL"]}'), (500, f'btn {c["PLAY"]}')]
    # ---- A: OFF is v2.2.8
    for nm, ev in (('303', play + [(16000, 'end')]), ('303 + drums + GHOST', drums + [(20000, 'end')]), ('RADIO 20 s', radio(300) + [(24000, 'end')])):
        run('fz' if nm.startswith('RADIO') else 'f', b, f'a1_{b}', ev); run('b', b, f'a2_{b}', ev)   # (v2.2.11: RADIO through the build without its 101 part)
        x, y = wav16(f'{W}/o/a1_{b}.wav'), wav16(f'{W}/o/a2_{b}.wav')
        chk(len(x) == len(y) and np.array_equal(x, y) and np.abs(x).max() > 1000, f'{b} 101 OFF, {nm}: the output is v2.2.8\'s sample for sample ({len(x)} samples, peak {np.abs(x).max()})')
        rm(f'a1_{b}.wav', f'a2_{b}.wav')
    visit = play + nav(1000) + pg(1400, 1) + [(1600 + 50 * i, f'enc {K[i % 4]} {-9 + 3 * i}') for i in range(8)] + [(2200, f'btn {c["SEL"]}'), (2300, f'btn {c["SEL"]}')] \
            + pg(2500, 7) + [(3300 + 50 * i, f'enc {K[i % 4]} {-17 + 5 * i}') for i in range(12)] + [(4100, f'btn {c["LFO"]}')]
    run('f', b, f'a3_{b}', visit + [(16000, 'end')]); run('b', b, f'a4_{b}', play + [(16000, 'end')])
    x, y = wav16(f'{W}/o/a3_{b}.wav'), wav16(f'{W}/o/a4_{b}.wav')
    chk(len(x) == len(y) and np.array_equal(x, y), f'{b} 101 OFF, all nine 101 pages visited, 20 knob turns and a new line on LINE: the 303 is v2.2.8\'s sample for sample')
    rm(f'a3_{b}.wav', f'a4_{b}.wav')
    # ---- B: ON plays, OFF returns
    on_ev = play + nav(1000) + [(2000, f'btn {c["SEL"]}')] + [(9000, f'btn {c["SEL"]}')] + [(24000, 'end')]
    out = run('f', b, f'b1_{b}', on_ev); run('b', b, f'b2_{b}', play + [(24000, 'end')])
    x, y = wav16(f'{W}/o/b1_{b}.wav').astype(np.int64), wav16(f'{W}/o/b2_{b}.wav').astype(np.int64)
    d = x - y; seg = slice(int(2.5 * SR), int(8.5 * SR))
    pk_on = np.abs(x[seg]).max(); clip_on = int((np.abs(x[seg]) >= 32767).sum()); clip_off = int((np.abs(y[seg]) >= 32767).sum())
    chk('101 ON' in out and 'OFF' in out and np.sqrt((d[seg] ** 2).mean()) > 1500, f'{b} 101 ON: the voice plays under the 303 (its part rms {np.sqrt((d[seg] ** 2).mean()):.0f}, the 303 alone {np.sqrt((y[seg] ** 2).mean()):.0f}; peak {pk_on})')
    chk(np.abs(d[:int(1.9 * SR)]).max() == 0, f'{b} 101 ON: nothing changes before the voice is turned on (first {1.9:.1f} s identical)')
    chk(clip_on <= clip_off + 0.002 * (seg.stop - seg.start), f'{b} 101 ON: clipped samples {clip_on} against {clip_off} without it (limit +0.2 %)')
    chk(np.abs(d[int(12 * SR):]).max() == 0, f'{b} 101 OFF again (9 s): from 12 s the output is v2.2.8\'s sample for sample (the release is over)')
    # the release: the voice ends within 1.5 s of OFF
    chk(np.abs(d[int(10.5 * SR):int(12 * SR)]).max() <= 2, f'{b} 101 OFF: the tail is gone within 1.5 s (|diff| <= 2 from 10.5 s)')
    jump = np.abs(np.diff(d[seg])).max()
    print(f'  {b} largest sample step in the voice\'s part: {jump}')
    rm(f'b1_{b}.wav', f'b2_{b}.wav')
    out = run('f', b, f'b3_{b}', drums[:-1] + nav(1000) + [(2000, f'btn {c["SEL"]}')] + [(2500, f'btn {c["PLAY"]}')] + [(26000, 'end')])
    x = wav16(f'{W}/o/b3_{b}.wav').astype(np.int64)
    run('f', b, f'b4_{b}', drums + [(26000, 'end')]); y = wav16(f'{W}/o/b4_{b}.wav').astype(np.int64)
    sg = slice(int(8 * SR), int(24 * SR))
    chk(np.abs(x[sg]).max() > 1000 and (np.abs(x[sg]) >= 32767).sum() <= (np.abs(y[sg]) >= 32767).sum() + 0.005 * (sg.stop - sg.start),
        f'{b} drums + GHOST + 101 ON: peak {np.abs(x[sg]).max()}, clipped samples {(np.abs(x[sg]) >= 32767).sum()} (without the voice {(np.abs(y[sg]) >= 32767).sum()}; limit +0.5 %)')
    rm(f'b3_{b}.wav', f'b4_{b}.wav')
    # ---- C: RADIO with the voice ON
    on_radio = nav(100) + [(500, f'btn {c["SEL"]}')] + radio(1500) + [(36000, 'end')]
    run('fz', b, f'c1_{b}', on_radio); run('b', b, f'c2_{b}', radio(1500) + [(36000, 'end')])   # (v2.2.11: without RADIO's own 101 part, which v22/radio101.py checks)
    x, y = wav16(f'{W}/o/c1_{b}.wav'), wav16(f'{W}/o/c2_{b}.wav')
    n = min(len(x), len(y)); dd = np.nonzero(x[:n] != y[:n])[0]
    chk(n > 0 and (len(dd) == 0 or dd[-1] < int(8 * SR)), f'{b} RADIO with the voice ON: v2.2.8\'s RADIO sample for sample from 8 s on (last difference at {dd[-1] / SR if len(dd) else 0:.2f} s; the voice plays no notes in RADIO)')
    rm(f'c1_{b}.wav', f'c2_{b}.wav')
    # ---- D: saved
    sv = [(500, f'btn {c["SAVE"]}'), (800, f'btn {c["SAVE"]}')]
    st1, st2, st3 = f'{W}/o/st_base_{b}', f'{W}/o/st_new_{b}', f'{W}/o/st_set_{b}'
    for f in (st1, st2, st3):
        if os.path.exists(f): os.remove(f)
    out_b = run('b', b, f'd1_{b}', play[:0] + sv + [(3000, 'end')], store=st1)
    out_n = run('f', b, f'd2_{b}', sv + [(3000, 'end')], store=st2)
    b1, b2 = blobs(st1), blobs(st2)
    # v2.2.12: RADIO MIX's 4th byte (the last byte of the record) is 101 LEVEL, stored with bit 7 set (the old KICK byte had none: loads as 64): that one bit is the only allowed difference
    m1, m2 = bytearray(b1[2]), bytearray(b2[2]); want4 = 0x80 | 64   # v2.2.12: the old default 0 (KICK AUTO) becomes 101 LEVEL 64 with the marker
    same = m1[4 + 1803] == 0 and b2[2][4 + 1803] == want4
    m1[4 + 1803] = m2[4 + 1803] = 0; same = same and m1 == m2
    chk(same and b1[2][0] == 1, f'{b} SAVE: the main save (blob 2) is v2.2.8\'s byte for byte, except bit 7 of RADIO MIX\'s 4th byte (101 LEVEL marker, v2.2.12: 0x{b1[2][4 + 1803]:02X} -> 0x{b2[2][4 + 1803]:02X}) ({len(b1[2])} B sector, record length {b1[2][1] | b1[2][2] << 8})')
    chk(all((bytearray(b1[i]) == bytearray(b2[i]) if i != 2 else m1 == m2) for i in range(8) if i != 3) and b2[3][0] == 1 and b1[3][0] == 0, f'{b} SAVE: the only other flash sector written is blob 3 (the 101): {b2[3][1] | b2[3][2] << 8} B record')
    # settings: FILTER page (page 4): CUTOFF K1 turned down 20, then GLIDE page: PORTAMENTO
    ev = nav(100) + pg(500, 4) + [(1000, f'enc {K[0]} -20'), (1200, f'enc {K[1]} 10')] + pg(1500, 3) + [(2000, f'enc {K[2]} 30')] + [(2500, f'btn {c["SAVE"]}'), (2800, f'btn {c["SAVE"]}')] + [(4000, 'end')]
    out_s = run('f', b, f'd3_{b}', ev, store=st3)
    cs = cfg(out_s, 'save'); out_r = run('f', b, f'd4_{b}', [(1000, 'end')], store=st3); cb = cfg(out_r, 'boot')
    chk(cs is not None and cb is not None and cs.split()[2:] == cb.split()[2:] and cs.split()[1] == '0', f'{b} 101 settings: saved and back after a reboot, the voice OFF  [{cs}]')
    kv = dict(zip(cs.split()[0::2], cs.split()[1::2])) if cs else {}
    chk(kv and int(kv['cut']) < 52 and int(kv['res']) > 45 and int(kv['port']) > 40, f'{b} 101 settings: the knobs moved them (CUTOFF 52 -> {kv.get("cut")}, RESONANCE 45 -> {kv.get("res")}, PORTAMENTO 40 -> {kv.get("port")}; the encoders accelerate)')
    out_o = run('f', b, f'd5_{b}', [(1000, 'end')], store=st1); co = cfg(out_o, 'boot')
    chk(co is not None and ' cut 52 ' in co + ' ' and ' level 48 ' in co + ' ' and co.split()[1] == '0', f'{b} a v2.2.8 store (no blob 3) loads with the 101 defaults  [{co}]')
    p1 = run('b', b, f'd6_{b}', play + [(14000, 'end')], store=st1); w1 = wav16(f'{W}/o/d6_{b}.wav')
    p2 = run('b', b, f'd7_{b}', play + [(14000, 'end')], store=st3); w2 = wav16(f'{W}/o/d7_{b}.wav')
    chk(np.array_equal(w1, w2) and np.abs(w1).max() > 1000, f'{b} v2.2.8 loads a store with the 101 settings in blob 3 and plays exactly as from its own (blob 3 ignored)')
    rm(*[f'd{i}_{b}.{e}' for i in range(1, 8) for e in ('wav', 'txt')])
    # ---- E: the pages draw
    ev = nav(100) + [(400 + 400 * i, 'shot') for i in range(9)]
    for i in range(8): ev.append((550 + 400 * i, f'enc {ES} 1'))
    ev.append((4000, 'end')); run('f', b, f'e1_{b}', ev)
    from PIL import Image
    shots = [f'e1_{b}-{400 + 400 * i}.ppm' for i in range(9) if os.path.exists(f'{W}/o/e1_{b}-{400 + 400 * i}.ppm')]
    ims = [Image.open(f'{W}/o/{f}') for f in shots]
    arrs = [np.asarray(im.convert('L')).astype(int) for im in ims]
    chk(len(ims) == 9 and all(a.std() > 10 for a in arrs) and len({a.tobytes() for a in arrs}) == 9, f'{b} the nine 101 screens are drawn (9 shots, none blank, all different)')
    if ims:
        w, h = ims[0].size; sheet = Image.new('RGB', (w * 3, h * 3))
        for i, im in enumerate(ims[:9]): sheet.paste(im.convert('RGB'), ((i % 3) * w, (i // 3) * h))
        sheet.save(f'{W}/o/sh101_pages_{b}.png')
    for f in os.listdir(f'{W}/o'):
        if f.endswith('.ppm'): os.remove(f'{W}/o/{f}')
print('ALL PASS' if ok else 'FAILED')
sys.exit(0 if ok else 1)
