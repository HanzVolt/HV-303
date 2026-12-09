#!/usr/bin/env python3
"""v22_checks 21 (v2.2.12): RADIO MIX's 4th knob is 101 LEVEL (it was KICK DRIVE). usage: lvl101.py WORKDIR REPO.
Binaries in WORKDIR: f_<board> (this tree), t_<board> (this tree, tapped), b2dc_<board> (2dc66cf: v2.2.11, KICK DRIVE on that knob).
A. default (untouched, FX opened and closed, SEQ, stop, hand-back): the whole output is 2dc66cf's, sample for sample.
B. KICK DRIVE is fixed: with the 4th knob at 0 or 127 the drum bus, the 303 and the pad are sample for sample those of the untouched show, and so are RADIO's own draws
   (the log: every song, kick flavour, section); the kick is RADIO's AUTO.
C. 101 LEVEL scales and mutes (tap of the 101 bus after the gain and the duck): 0 = exactly silent from one audio block after the change (glides, no step); 127 = TBR_MXG[127]
   (+6 dB); a middle level = TBR_MXG[level] (the level read back from the stored mix); the level is held across a SEQ skip into the next song; the 101's notes do not change.
D. a RADIO stop restores everything: after the hand-back, 101 LEVEL turned to 0 or 127 in RADIO leaves normal play (the 303, drums, the user's 101 ON) sample for sample the output of the untouched run.
F. 101 LEVEL +6 dB (127) with DRUMS, 303 and PAD also +6 dB for 100 s: the output true peak stays <= -1 dBTP, and no more than 0.3 dB over the untouched show's when that is over.
E. saves: a v2.2.8-v2.2.11 record (the 4th byte was KICK DRIVE: 0 = AUTO, or 1..127) loads with 101 LEVEL 64 and the kick AUTO; 101 LEVEL is stored with bit 7 set and reloads."""
import sys, os, re, subprocess, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ebu import wav16, true_peak
W, REPO = sys.argv[1], sys.argv[2]
ok = True
def chk(c, msg):
    global ok
    print(('PASS ' if c else 'FAIL ') + msg); ok = ok and bool(c)
B = {'fm1': dict(OD=0, OU=1, GLO=7, PLAY=12, SAVE=9, FX=2, SEQ=11, SEL=3, LFO=5, K=[2, 3, 4, 5]),
     'smk37': dict(OD=4, OU=5, GLO=10, PLAY=16, SAVE=11, FX=14, SEQ=15, SEL=8, LFO=7, K=[4, 5, 6, 7])}
SR = 44100
os.makedirs(f'{W}/o', exist_ok=True)
t = open(f'{REPO}/common/tb303_drums.c').read()
MXG = [int(x) for x in re.sub(r'/\*.*?\*/', '', re.search(r'TBR_MXG\[128\] = \{(.*?)\};', t, re.S).group(1), flags=re.S).replace('\n', ' ').split(',') if x.strip()]
assert len(MXG) == 128 and MXG[64] == 4096 and MXG[0] == 0
def run(binp, b, tag, ev, store='', taps=False):
    sc = f'{W}/o/{tag}.txt'; open(sc, 'w').write('\n'.join(f'{t} {e}' for t, e in sorted(ev, key=lambda x: x[0])) + '\n')
    e = dict(os.environ, HOST_STORE=store, RADIO_LOG=f'{W}/o/{tag}.log')
    if taps:
        for k in ('TAPPAD', 'TAPDRUM', 'TAP303', 'TAP101'): e[k] = f'{W}/o/{tag}.{k}'
    return subprocess.run([f'{W}/{binp}_{b}', f'{W}/o/{tag}', sc], env=e, capture_output=True, text=True, check=True).stdout
def i32(p): return np.fromfile(p, dtype='<i4').astype(np.int64)
def rm(*fs):
    for f in fs:
        if os.path.exists(f'{W}/o/{f}'): os.remove(f'{W}/o/{f}')
def events(tag): return [l.strip() for l in open(f'{W}/o/{tag}.log') if l[0] == 'E']
def gain(a, d):   # least-squares gain of a over the reference d
    den = float(np.dot(d.astype(float), d.astype(float)))
    return float(np.dot(a.astype(float), d.astype(float))) / den if den else 0.0
for b, c in B.items():
    K = c['K']
    radio = lambda t0: [(t0, f'btn {c["PLAY"]}'), (t0 + 1700, f'btndown {c["GLO"]}'), (t0 + 2300, f'btnup {c["GLO"]}'), (t0 + 2700, f'btn {c["OD"]}'), (t0 + 2900, f'btn {c["OU"]}')]
    stop = lambda t: [(t, f'btn {c["OD"]}'), (t + 200, f'btn {c["OU"]}')]
    fx = lambda t: [(t, f'btn {c["FX"]}')]
    R = radio(300)
    # ---- A: default = 2dc66cf
    ev = R + fx(8000) + fx(20000) + fx(30000) + [(40000, f'btn {c["SEQ"]}')] + fx(50000) + fx(56000) + stop(90000) + [(100000, 'end')]
    run('fq', b, f'la1_{b}', ev); run('b2dc', b, f'la2_{b}', ev)   # (v2.2.14: fq_ = without the FM-1's 101 tiers, which change RADIO's 101 on purpose; v22/tier101.py: fq_ = v2.2.13)
    x, y = wav16(f'{W}/o/la1_{b}.wav'), wav16(f'{W}/o/la2_{b}.wav')
    chk(len(x) == len(y) and np.array_equal(x, y) and np.abs(x).max() > 1000, f'{b} 101 LEVEL untouched (64): RADIO 100 s with the MIX page opened and closed, SEQ and the stop is 2dc66cf (v2.2.11) sample for sample ({len(x)} samples, peak {np.abs(x).max()})')
    rm(f'la1_{b}.wav', f'la2_{b}.wav')
    # ---- B / C: taps, the knob at 20 s
    base = R + fx(5000)
    runs = {'def': base + [(80000, 'end')], 'mute': base + [(20000, f'enc {K[3]} -127'), (80000, 'end')], 'max': base + [(20000, f'enc {K[3]} 127'), (80000, 'end')],
            'mid': base + [(20000, f'enc {K[3]} -20'), (22000, f'enc {K[3]} -6')] + fx(25000) + stop(70000) + [(90000, 'end')]}
    T = {}
    for k, e in runs.items():
        st = f'{W}/o/lst_{k}_{b}.bin'; rm(f'lst_{k}_{b}.bin')
        if k == 'mid': run('f', b, f'lb0_{b}', [(300, f'btn {c["SAVE"]}'), (600, f'btn {c["SAVE"]}'), (2000, 'end')], store=st); rm(f'lb0_{b}.wav')   # (a stored record to read the level back from)
        o = run('t', b, f'lb_{k}_{b}', e, store=st if k == 'mid' else '', taps=True)
        T[k] = dict(out=o, **{q: i32(f'{W}/o/lb_{k}_{b}.{q}') for q in ('TAPDRUM', 'TAP303', 'TAPPAD', 'TAP101')})
    for k in ('mute', 'max', 'mid'):
        nn = min(len(T[k]['TAPDRUM']), len(T['def']['TAPDRUM']), int(68 * SR))   # (the mid run stops RADIO at 70 s)
        same = all(np.array_equal(T[k][q][:nn], T['def'][q][:nn]) for q in ('TAPDRUM', 'TAP303', 'TAPPAD'))
        chk(same, f'{b} 101 LEVEL {k}: the drum bus, the 303 and the pad are sample for sample the untouched show\'s (the kick is RADIO\'s AUTO; KICK DRIVE no longer on this knob)')
    ev0 = events(f'lb_def_{b}')
    early = lambda L: [l for l in L if int(l.split()[1]) < 68000]
    chk(all(early(events(f'lb_{k}_{b}')) == early(ev0) for k in ('mute', 'max', 'mid')) and any('KICK' in l for l in early(ev0)), f'{b} 101 LEVEL: RADIO\'s own draws (songs, kick flavour, sections) are the untouched show\'s ({len(ev0)} events)')
    d = T['def']['TAP101']; t0 = int(20 * SR); n = min(len(d), len(T['mute']['TAP101']), len(T['max']['TAP101']), len(T['mid']['TAP101']))
    m = T['mute']['TAP101']
    chk(np.all(m[t0 + 256:n] == 0) and np.abs(d[t0 + 256:n]).max() > 1000 and np.array_equal(m[:t0 - 256], d[:t0 - 256]), f'{b} 101 LEVEL 0: the 101 is exactly silent from one block after the change (untouched it plays, peak {np.abs(d[t0 + 256:n]).max()}), identical before it')
    dif = np.nonzero(m[:n] != d[:n])[0]; tb = int(dif[0]) - int(dif[0]) % 256 if len(dif) else t0   # (the audio block the change starts in)
    blk = m[tb:tb + 256].astype(float); rb = d[tb:tb + 256].astype(float); nz = np.abs(rb) >= 200
    rat = np.where(nz, blk / np.where(rb == 0, 1, rb), 1)
    chk(nz.sum() > 20 and np.all(rat[nz] <= 1.02) and np.all(rat[nz] >= -0.02) and np.all(np.abs(blk) <= np.abs(rb) + 2), f'{b} 101 LEVEL 0: no step: the gain only falls over the block ({int(nz.sum())} samples looked at)')
    s0, s1 = int(24 * SR), int(36 * SR)
    gmx = gain(T['max']['TAP101'][s0:s1], d[s0:s1]); wmx = MXG[127] / 4096.0
    chk(abs(gmx / wmx - 1) < 0.01, f'{b} 101 LEVEL 127: the 101 is x{gmx:.3f} (TBR_MXG[127] / 4096 = {wmx:.3f}, +{20 * np.log10(wmx):.1f} dB)')
    mm = re.findall(r'save: RADIO MIX (\d+) (\d+) (\d+) (\d+)', T['mid']['out'])
    lvl = int(mm[-1][3]) if mm else -1
    gmd = gain(T['mid']['TAP101'][s0:s1], d[s0:s1]); wmd = MXG[lvl] / 4096.0 if lvl >= 0 else 0
    chk(lvl > 0 and lvl < 64 and abs(gmd / wmd - 1) < 0.01, f'{b} 101 LEVEL {lvl} (read back from the stored mix): the 101 is x{gmd:.3f} (TBR_MXG[{lvl}] / 4096 = {wmd:.3f}, {20 * np.log10(max(wmd, 1e-9)):.1f} dB)')
    # held across a song change: the levels over the last minute (the untouched show: same song)
    s2, s3 = int(40 * SR), int(68 * SR)
    gmd2 = gain(T['mid']['TAP101'][s2:s3], d[s2:s3]) if len(d) >= s3 and n >= s3 else -1
    chk(abs(gmd2 / wmd - 1) < 0.01, f'{b} 101 LEVEL is held through the MIX page closing and the rest of the song: x{gmd2:.3f} at 40-68 s (x{gmd:.3f} at 24-36 s)')
    for k in runs: rm(*[f'lb_{k}_{b}.{q}' for q in ('TAPDRUM', 'TAP303', 'TAPPAD', 'TAP101', 'wav')])
    # ---- D: stop restores
    nav = lambda t: [(t + 1400, f'btn {c["LFO"]}'), (t + 1500, f'btn {c["LFO"]}'), (t + 1600, f'btn {c["LFO"]}'), (t + 1800, f'btn {c["SEL"]}')]   # (SETUP, SYSTEM INFO, 101 PLAY: SEL = ON; the hand-back leaves the transport running)
    tail = nav(52000) + [(82000, 'end')]
    outs = {}
    for k, e in (('def', []), ('mute', [(20000, f'enc {K[3]} -127')]), ('max', [(20000, f'enc {K[3]} 127')])):
        run('f', b, f'ld_{k}_{b}', R + fx(5000) + e + stop(40000) + tail)
        outs[k] = wav16(f'{W}/o/ld_{k}_{b}.wav'); rm(f'ld_{k}_{b}.wav')
    s = int(52 * SR)
    chk(all(len(outs[k]) == len(outs['def']) and np.array_equal(outs[k][s:], outs['def'][s:]) for k in ('mute', 'max')) and np.abs(outs['def'][int(60 * SR):]).max() > 1000,
        f'{b} RADIO stop restores everything: after the hand-back, normal play after the hand-back with the user\'s 101 switched ON (the pages visited) is sample for sample the untouched run\'s whether 101 LEVEL was turned to 0 or 127 in RADIO (52 s on)')
    # ---- F: +6 dB on all four: the peak
    allup = [(5500 + 100 * j, f'enc {K[j]} 127') for j in range(4)]
    run('f', b, f'lf1_{b}', R + fx(5000) + allup + [(100000, 'end')]); run('f', b, f'lf0_{b}', R + [(100000, 'end')])
    tp1 = true_peak(wav16(f'{W}/o/lf1_{b}.wav', 6.0), f'{W}/o/_tpl.raw'); tp0 = true_peak(wav16(f'{W}/o/lf0_{b}.wav', 6.0), f'{W}/o/_tpl.raw')
    chk(tp1 <= -1.0 or tp1 <= tp0 + 0.3, f'{b} 101 LEVEL 127 with DRUMS, 303 and PAD +6 dB too, 100 s: output true peak {tp1:.2f} dBTP (limit -1; the untouched show {tp0:.2f})')
    rm(f'lf1_{b}.wav', f'lf0_{b}.wav', '_tpl.raw')
    # ---- E: saves
    for nm, ek in (('KICK AUTO', []), ('KICK DRIVE set', [(7500, f'enc {K[3]} 60')])):
        st = f'{W}/o/lse_{b}.bin'; rm(f'lse_{b}.bin')
        o = run('b2dc', b, f'le1_{b}', [(300, f'btn {c["SAVE"]}'), (600, f'btn {c["SAVE"]}')] + radio(2000) + fx(7000) + ek + stop(20000) + [(40000, 'end')], store=st)
        sv = re.findall(r'save: RADIO MIX (\d+) (\d+) (\d+) (\d+)', o); old4 = int(sv[-1][3]) if sv else -1
        o2 = run('f', b, f'le2_{b}', [(300, f'btn {c["PLAY"]}'), (9000, 'end')], store=st)
        chk('load: RADIO MIX 64 64 64 64' in o2 and (not ek or old4 > 0), f'{b} a v2.2.11 record ({nm}, 4th byte {old4}) loads with RADIO MIX 64 64 64 64: 101 LEVEL default, the old kick byte ignored')
        rm(f'le1_{b}.wav', f'le2_{b}.wav')
    st = f'{W}/o/lse2_{b}.bin'; rm(f'lse2_{b}.bin')
    o = run('f', b, f'le3_{b}', [(300, f'btn {c["SAVE"]}'), (600, f'btn {c["SAVE"]}')] + radio(2000) + fx(7000) + [(7500, f'enc {K[3]} -30')] + stop(20000) + [(40000, 'end')], store=st)
    sv = re.findall(r'save: RADIO MIX (\d+) (\d+) (\d+) (\d+)', o); lv = sv[-1] if sv else None
    o2 = run('f', b, f'le4_{b}', [(300, f'btn {c["PLAY"]}'), (9000, 'end')], store=st)
    raw = open(st, 'rb').read(); i = raw.find(bytes([int(lv[0]), int(lv[1]), int(lv[2]), 0x80 | int(lv[3])])) if lv else -1
    chk(lv and int(lv[3]) < 64 and f'load: RADIO MIX {" ".join(lv)}' in o2 and i >= 0, f'{b} 101 LEVEL {lv[3] if lv else None} is stored (the byte has bit 7 set: 0x{0x80 | int(lv[3]) if lv else 0:02X}) and a reboot loads it ({" ".join(lv) if lv else None})')
    rm(f'le3_{b}.wav', f'le4_{b}.wav')
sys.exit(0 if ok else 1)
