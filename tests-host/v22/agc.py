#!/usr/bin/env python3
"""v22_checks 3 + 4: auto-gain numbers, DEVILFISH OVERDRIVE 0, PAD DUCK (measured with the taps). usage: agc.py WORKDIR REPO"""
import sys, os, subprocess, re, numpy as np
W = sys.argv[1]
ok = True
def chk(c, msg):
    global ok
    print(('PASS ' if c else 'FAIL ') + msg); ok = ok and bool(c)
def db(x): return 20 * np.log10(max(x, 1e-9) / 32768)
def lufs(p):
    r = subprocess.run(['ffmpeg', '-hide_banner', '-nostats', '-f', 's32le', '-ar', '44100', '-ac', '1', '-i', p, '-af', 'volume=volume=65536:precision=float,ebur128', '-f', 'null', '-'], capture_output=True, text=True).stderr
    m = re.findall(r'I:\s+(-?[\d.]+|-inf) LUFS', r); return float(m[-1]) if m and m[-1] != '-inf' else -99.0
def run(b, binp, tag, kn='', env=None, t0=1.0):
    e = dict(os.environ, HOST_STORE='', TB_KN=kn, TAP303=f'{W}/o/{tag}.303', TAPMIX=f'{W}/o/{tag}.mix'); e.update(env or {})
    subprocess.run([f'{W}/{binp}_{b}', f'{W}/o/{tag}', f'{W}/o/play_{b}.txt'], env=e, capture_output=True, check=True)
    i0 = int(t0 * 44100)
    a = np.fromfile(f'{W}/o/{tag}.303', dtype='<i4').astype(float)[i0:]; m = np.fromfile(f'{W}/o/{tag}.mix', dtype='<i4').astype(float)[i0:]
    open(f'{W}/o/{tag}.x', 'wb').write(a.astype('<i4').tobytes())
    return dict(a=a, m=m, hold=100 * np.mean(np.abs(m) >= 40959), peak=db(np.abs(a).max()), lufs=lufs(f'{W}/o/{tag}.x'))
for b in ('fm1', 'smk37'):
    play = 12 if b == 'fm1' else 16
    open(f'{W}/o/play_{b}.txt', 'w').write(f'500 btn {play}\n8500 end\n')
    # factory cell and RESO 127 / CUTOFF 0: gain 0 -> the same 303 as the build without the auto-gain
    for lab, kn in (('factory ORIGINAL', ''), ('ORIGINAL RESO 127 CUTOFF 0', '0=0,1=127'), ('DEVILFISH RESO 127 CUTOFF 0', '0=0,1=127,18=1')):
        x, y = run(b, 't', 'g0', kn)['a'], run(b, 'tn', 'g1', kn)['a']
        d = float(np.abs(x - y).max()) if len(x) == len(y) else 1e9
        chk(d == 0.0, f'{b} {lab}: the auto-gain changes nothing (the 303 is the same sample for sample; max difference {d:.0f})')
    for c, r, lim in ((64, 40, 4.5), (40, 100, 4.5), (127, 20, 5.0)):
        k = lambda d: f'0={c},1={r},18=1,8={d}'
        a25, a127 = run(b, 't', 'd25', k(25))['lufs'], run(b, 't', 'd127', k(127))['lufs']
        n25, n127 = run(b, 'tn', 'n25', k(25))['lufs'], run(b, 'tn', 'n127', k(127))['lufs']
        chk(a127 - a25 <= lim and n127 - n25 >= 10.0, f'{b} DEVILFISH CUTOFF {c} RESO {r}: OVERDRIVE 25 -> 127 adds {a127 - a25:+.1f} LU (limit {lim}); without the auto-gain {n127 - n25:+.1f} LU (>= 10)')
    for df in (0, 1):
        for c in (64, 96, 127):
            r0, r20 = run(b, 't', 'r0', f'0={c},1=0,18={df}'), run(b, 't', 'r20', f'0={c},1=20,18={df}')
            chk(r0['lufs'] - r20['lufs'] <= 3.5 and r0['hold'] <= 3.5, f'{b} {"DEVILFISH" if df else "ORIGINAL"} CUTOFF {c}: RESO 0 is {r0["lufs"] - r20["lufs"]:+.1f} LU over RESO 20 (limit 3.5), limiter hold {r0["hold"]:.1f} % (limit 3.5)')
    nb = run(b, 'tn', 'nb0', '0=127,1=0,18=0')['lufs'] - run(b, 'tn', 'nb20', '0=127,1=20,18=0')['lufs']
    chk(nb >= 5.0, f'{b} the test can see the old jump: without the auto-gain RESO 0 / CUTOFF 127 is {nb:+.1f} LU over RESO 20 (>= 5)')
    s = run(b, 't', 'dr0', '0=64,1=40,18=1,8=0')
    chk(s['peak'] < -90, f'{b} DEVILFISH OVERDRIVE 0 stays silent (303 peak {s["peak"]:.1f} dBFS)')
    # PAD DUCK: the pad alone = the mix with GHOST on minus the mix with GHOST off (the 303 and drums are the same in both)
    off = run(b, 't', 'pdoff', '', env={'TB_GHOST': 'on=0'})['m']
    pad = {}
    for pd in (0, 127):
        on = run(b, 't', f'pd{pd}', '', env={'TB_GHOST': 'on=1', 'TB_PDUCK': str(pd)})['m']
        pad[pd] = db(np.sqrt(np.mean((on - off) ** 2)))
    chk(pad[0] > -60 and pad[127] <= pad[0] - 3.0, f'{b} PAD DUCK 127 ducks GHOST under the 303, averaged over the pattern; 12 dB at full depth (pad {pad[0]:.1f} dBFS RMS at 0, {pad[127]:.1f} at 127: {pad[127] - pad[0]:+.1f} dB)')
sys.exit(0 if ok else 1)
