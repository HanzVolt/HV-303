#!/usr/bin/env python3
"""m.py: render the scratch-instrumented host app and measure the 303 alone (TAP303, before the limiter) and the full mix (TAPMIX before tb_limit, WAV after)."""
import os, subprocess, sys, re, numpy as np, wave
B=os.environ.get('BINP','/workspace/hv303-v22-work/bin/ag2_'); W='/tmp/dfl_agc_'+os.environ.get('WTAG','a'); os.makedirs(W, exist_ok=True)
def lufs(path, fmt='s32le', vol=65536):
    r = subprocess.run(['ffmpeg','-hide_banner','-nostats','-f',fmt,'-ar','44100','-ac','1','-i',path,'-af',f'volume=volume={vol}:precision=float,ebur128','-f','null','-'],capture_output=True,text=True).stderr
    m = re.findall(r'I:\s+(-?[\d.]+|-inf) LUFS', r); return float(m[-1]) if m and m[-1]!='-inf' else -99.0
def db(x): return 20*np.log10(max(x,1e-9)/32768)
def run(board, tag, kn='', env=None, script=None, t0=1.0, binp=None):
    e = dict(os.environ); e.pop('HOST_STORE', None)
    e.update(TB_KN=kn, TAP303=f'{W}/{tag}.303', TAPMIX=f'{W}/{tag}.mix'); e.update(env or {})
    s = script or f'/workspace/hv303-v22-work/agc/play_{board}.txt'
    subprocess.run([(binp or B)+board, f'{W}/{tag}', s], env=e, capture_output=True, check=True)
    a = np.fromfile(f'{W}/{tag}.303', dtype='<i4').astype(np.float64); mx = np.fromfile(f'{W}/{tag}.mix', dtype='<i4').astype(np.float64)
    i0 = int(t0*44100); a = a[i0:]; mxs = mx[i0:]
    with wave.open(f'{W}/{tag}.wav') as w: y = np.frombuffer(w.readframes(w.getnframes()), dtype='<i2').reshape(-1, w.getnchannels())[:,0].astype(np.float64)
    y = y[i0:]
    r = dict(r303=db(np.sqrt(np.mean(a*a))), p303=db(np.max(np.abs(a))), l303=lufs(f'{W}/{tag}.303'),
             rmix=db(np.sqrt(np.mean(mxs*mxs))), pmix=db(np.max(np.abs(mxs))), rout=db(np.sqrt(np.mean(y*y))),
             knee=100*np.mean(np.abs(mxs) > 24575), hold=100*np.mean(np.abs(mxs) >= 40959))
    r['lgr'] = r['rmix'] - r['rout']
    return r
if __name__ == '__main__':
    print(run(sys.argv[1], 'x', sys.argv[2] if len(sys.argv) > 2 else ''))
