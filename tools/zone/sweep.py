#!/usr/bin/env python3
"""zone sweep: the 303 alone (TAP303, before the limiter) over RESO x CUTOFF x ENV MOD x DECAY x accent x model x register.
Per render (1.0-4.6 s): R1 p90 (1-8 kHz peak minus 40-500 Hz peak), f26 p90 (2-6 kHz share), low share (40-250 Hz energy share, median),
RMS dBFS, peak dBFS, K-ish loudness (BS.1770 shelf+HP power weights on the frame spectra), whistle (frames whose strongest 1-8 kHz peak
is >= 10 dB over its +-200 Hz surround and not within 1/4 semitone of a note harmonic), centroid motion (std of log2 centroid)."""
import os, sys, subprocess, numpy as np, itertools, json
from multiprocessing import Pool
B = '/workspace/hv303-v22-work/bin/zone_fm1'; FS = 44100; WIN = 2048; HOP = 1024
w_ = np.hanning(WIN); f_ = np.fft.rfftfreq(WIN, 1 / FS)
b18 = (f_ >= 1000) & (f_ < 8000); blo = (f_ >= 40) & (f_ < 500); b26 = (f_ >= 2000) & (f_ < 6000); bl = (f_ >= 40) & (f_ < 250)
def kw(f):   # BS.1770 K weighting magnitude^2 (approx.: +4 dB high shelf above ~1.5 kHz, 2nd-order HP at 38 Hz)
    f = np.maximum(f, 1.0); hp = (f / 38.0) ** 4 / (1 + (f / 38.0) ** 4)
    sh = 1 + (10 ** 0.4 - 1) * (f / 1500.0) ** 2 / (1 + (f / 1500.0) ** 2)
    return hp * sh
KW = kw(f_)
PAT = {('lo', 0): "0v - 3v 7v - 0 5v - 7v - 10v 3v - 0v 7v -", ('lo', 1): "0v! - 3v 7v - 0! 5v - 7v! - 10v 3v - 0v! 7v -",
       ('hi', 0): "0^ - 3^ 7^ - 0^ 5^ - 7^ - 10 3^ - 0^ 7^ -", ('hi', 1): "0^! - 3^ 7^ - 0^! 5^ - 7^! - 10 3^ - 0^! 7^ -"}
F0 = {'lo': 32.7, 'hi': 130.8}   # C1 / C3 (approx.: the pattern root; the harmonic test uses the frame's own bass peak)
def one(job):
    key, kn, pat = job
    tag = '/dev/shm/zs_%d' % os.getpid()
    e = dict(os.environ); e.pop('HOST_STORE', None); e['TB_KN'] = kn; e['TB_PAT0'] = pat; e['TAP303'] = tag + '.303'
    subprocess.run([B, tag, '/workspace/hv303-v22-work/zone/s.txt'], env=e, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    x = np.fromfile(tag + '.303', dtype='<i4').astype(float)[int(1.0 * FS): int(4.6 * FS)]
    n = (len(x) - WIN) // HOP
    X = np.lib.stride_tricks.sliding_window_view(x, WIN)[::HOP][:n] * w_
    p = np.abs(np.fft.rfft(X, axis=1)) ** 2
    e_ = p.sum(1); act = e_ > 1e-6 * e_.max()
    p = p[act]; e_ = e_[act]
    r1 = 10 * np.log10(p[:, b18].max(1) / (p[:, blo].max(1) + 1e-12) + 1e-12)
    f26 = p[:, b26].sum(1) / e_; low = p[:, bl].sum(1) / e_
    cen = (p * f_).sum(1) / e_
    # whistle: strongest 1-8 kHz bin vs its +-200 Hz surround, off the harmonics of the frame's bass peak
    i18 = np.where(b18)[0]; wh = 0
    lo_i = np.where(blo)[0]
    for k in range(len(p)):
        j = i18[np.argmax(p[k, i18])]; s = p[k, max(j - 10, 0): j + 10]; sur = (s.sum() - p[k, j]) / max(len(s) - 1, 1)
        fb = f_[lo_i[np.argmax(p[k, lo_i])]]; h = f_[j] / max(fb, 1); off = abs(12 * np.log2(max(h, 1e-3) / max(round(h), 1)))
        if p[k, j] > 10 * sur and off > 0.25 and p[k, j] > 0.05 * e_[k]: wh += 1
    db = lambda v: 10 * np.log10(v + 1e-15)
    ms = np.mean(x * x)
    loud = db((p * KW).sum(1).mean() / (w_.sum() / 2) ** 2 * 2 / 32768.0 ** 2)
    return key, dict(r1=float(np.percentile(r1, 90)), r1max=float(r1.max()), f26=float(db(np.percentile(f26, 90))), low=float(db(np.median(low))),
                     rms=float(db(ms / 32768.0 ** 2)), pk=float(20 * np.log10(np.abs(x).max() / 32768 + 1e-9)), loud=float(loud),
                     wh=float(wh / max(len(p), 1)), mot=float(np.std(np.log2(cen + 1))))
if __name__ == '__main__':
    R = [0, 10, 20, 30, 40, 50, 56, 63, 70, 80, 90, 100, 110, 118, 127]; C = [0, 10, 20, 35, 50, 65, 80, 90, 100, 110, 127]
    M = {'O': '18=0', 'D28': '18=1 8=28 17=2', 'D48': '18=1 8=48 17=2', 'D68': '18=1 8=68 17=2'}
    jobs = []
    for m, r, c, env, dec, acc, reg in itertools.product(M, R, C, (25, 65, 100), (20, 95), (0, 1), ('lo', 'hi')):
        kn = '%s 0=%d 1=%d 2=%d 3=%d 4=%d' % (M[m], c, r, env, dec, 90 if acc else 50)
        jobs.append(('%s %d %d %d %d %d %s' % (m, r, c, env, dec, acc, reg), kn, PAT[(reg, acc)]))
    if len(sys.argv) > 1: jobs = jobs[:int(sys.argv[1])]
    out = {}
    with Pool(7) as pl:
        for i, (k, v) in enumerate(pl.imap_unordered(one, jobs, chunksize=8)):
            out[k] = v
            if i % 1000 == 0: print(i, len(jobs), flush=True)
    json.dump(out, open('zone_sweep.json' if len(sys.argv) == 1 else 'zone_test.json', 'w'))
    print('done', len(out))
