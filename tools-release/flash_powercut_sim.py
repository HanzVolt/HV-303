#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""v2.2.11: simulate the full flash of one board, with the power cut at every step (flash_sim/main.c).
The board's own firmware/src/ota.c (app step 1) and firmware/loader/ldr_core.c (the loader, step 2, its window LDR_APP_LO/HI)
are compiled unchanged for the host; FL_RANGE_OK is taken from that board's firmware/loader/loader.c.
usage: flash_powercut_sim.py <fm1|smk37> <new.fwsc> <new volt.bin> <old.fwsc> <old volt.bin> [quick]   exit 0 = PASS"""
import re, struct, subprocess, sys, tempfile
from pathlib import Path
ROOT = Path(__file__).resolve().parent.parent; S = Path(__file__).resolve().parent / 'flash_sim'
b = sys.argv[1]; newp, newb, oldp, oldb = map(Path, sys.argv[2:6]); quick = sys.argv[6:7]
sys.path.insert(0, str(ROOT / b / 'tools')); import fm1pkg_make as P
def logical(raw):
    lg = bytearray()
    for i in range(20): lg += raw[i * 0x30:i * 0x30 + 0x2F]
    return bytes(lg + raw[20 * 0x30:])
def flashbin(lg):
    hdr = bytearray(lg[0:0x40]); P.enc(hdr, 0, 0x40); _, nf = struct.unpack_from('<IH', hdr, 4)
    for i in range(nf):
        e = bytearray(lg[0x40 + i * 0x50:0x40 + (i + 1) * 0x50]); P.enc(e, 0, 0x50)
        typ, idx, crc, _, off, ln, _al = struct.unpack_from('<HHHHIII', e, 0)
        if e[0x40:0x50].split(b'\0')[0] == b'flash.bin': return bytes(lg[off:off + ln])
    raise SystemExit('no flash.bin')
ldr = (ROOT / b / 'firmware/loader/loader.c').read_text()
rng = re.search(r'#define FL_RANGE_OK\(off, n\) (.*)', ldr).group(1).strip()
src = ROOT / b / 'firmware/src/ota.c'; core = ROOT / b / 'firmware/loader/ldr_core.c'
print(f"{b}: {core.relative_to(ROOT)} (window), {src.relative_to(ROOT)} (step 1), FL_RANGE_OK from loader.c: {rng}")
with tempfile.TemporaryDirectory() as t:
    t = Path(t); exe = t / 'sim'
    d = ['-DBOARD_SMK37=1', '-DSMK_MODEL="SMK-37 Elite"'] if b == 'smk37' else []
    cmd = ['cc', '-O2', '-w', '-std=gnu11', *d, f'-DOTA_C="{src}"', f'-DLDR_C="{core}"', f'-DFL_RANGE_OK(off,n)={rng}', '-I', str(S),
           str(S / 'main.c'), str(S / 'app.c'), str(S / 'ldr.c'), '-o', str(exe)]
    subprocess.run(cmd, check=True)
    lgn = logical(newp.read_bytes()); (t / 'img').write_bytes(lgn)
    (t / 'new').write_bytes(flashbin(lgn)); (t / 'old').write_bytes(flashbin(logical(oldp.read_bytes())))
    r = subprocess.run([str(exe), str(t / 'img'), str(t / 'old'), str(t / 'new'), str(newb.stat().st_size), str(oldb.stat().st_size), *quick], text=True, capture_output=True)
    print(r.stdout.rstrip()); print(r.stderr.rstrip()) if r.stderr else None
    sys.exit(r.returncode)
