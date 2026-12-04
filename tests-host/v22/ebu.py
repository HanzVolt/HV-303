"""ffmpeg ebur128 helpers for the v2.2.1 checks: a short-term (3 s) series, integrated loudness and 4x true peak of a raw s32le mono stem or a 16-bit wav."""
import subprocess, re, numpy as np
def series(path, raw=True, ch=1):
    src = ['-f', 's32le', '-ar', '44100', '-ac', str(ch), '-i', path] if raw else ['-i', path]
    vol = 'volume=volume=65536:precision=float,' if raw else ''
    af = vol + 'ebur128=metadata=1:peak=true,ametadata=mode=print:file=-:key=lavfi.r128.S'
    r = subprocess.run(['ffmpeg', '-hide_banner', '-nostats'] + src + ['-af', af, '-f', 'null', '-'], capture_output=True, text=True)
    t, S, cur = [], [], None
    for l in r.stdout.splitlines():
        m = re.match(r'frame:\d+\s+pts:\d+\s+pts_time:([\d.]+)', l)
        if m: cur = float(m.group(1))
        m = re.match(r'lavfi.r128.S=(-?[\d.]+|-inf)', l)
        if m and cur is not None: t.append(cur); S.append(-99.0 if m.group(1) == '-inf' else float(m.group(1)))
    I = re.findall(r'I:\s+(-?[\d.]+|-inf) LUFS', r.stderr); P = re.findall(r'Peak:\s+(-?[\d.]+|-inf) dBFS', r.stderr)
    return np.array(t), np.array(S), (float(I[-1]) if I and I[-1] != '-inf' else -99.0), (float(P[-1]) if P and P[-1] != '-inf' else -99.0)
def wav16(path, t0=0.0):
    return np.fromfile(path, dtype='<i2', offset=44).reshape(-1, 2)[int(t0 * 44100):, 0]
def true_peak(w, tmp):
    open(tmp, 'wb').write(np.asarray(w, dtype='<i2').tobytes())
    r = subprocess.run(['ffmpeg', '-hide_banner', '-nostats', '-f', 's16le', '-ar', '44100', '-ac', '1', '-i', tmp, '-af', 'ebur128=peak=true', '-f', 'null', '-'], capture_output=True, text=True)
    p = re.findall(r'Peak:\s+(-?[\d.]+) dBFS', r.stderr); return float(p[-1])
