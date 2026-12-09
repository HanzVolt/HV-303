#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""v2.2.11 gate: the whole app image must sit inside what the Felucca update loader writes.
The loader (<board>/firmware/loader/ldr_core.c) writes ONLY flash [LDR_APP_LO, LDR_APP_HI); app.bin starts 0x120 into the app area
(fm1pkg_make.py: app_area_head 0x120 B, app.bin at 0x120). Anything of the image past LDR_APP_HI is never written.
Two checks, both from the files themselves:
  1. size: LDR_APP_LO + 0x120 + len(volt.bin) + MARGIN <= LDR_APP_HI (the values parsed from ldr_core.c and fm1pkg_make.py);
  2. loader simulation: unpack the .fwsc (identity markers, UFW list, flash.bin), copy ONLY [LDR_APP_LO, LDR_APP_HI) of flash.bin onto a
     flash that holds other bytes (0xA5), decrypt the app area (SFC, chip key from fm1pkg_make.KEY) and compare every byte of volt.bin.
usage: loader_window_check.py <fm1|smk37> <volt.bin> <package.fwsc> [margin bytes, default 4096 (Hans, Dec 7 2026: at least 4 KB under the real window on both boards)]   exit 0 = PASS"""
import re, struct, sys
from pathlib import Path
ROOT = Path(__file__).resolve().parent.parent
b, binp, pkgp = sys.argv[1], Path(sys.argv[2]), Path(sys.argv[3]); MARGIN = int(sys.argv[4]) if len(sys.argv) > 4 else 4096
sys.path.insert(0, str(ROOT / b / 'tools')); import fm1pkg_make as P
src = (ROOT / b / 'firmware/loader/ldr_core.c').read_text()
LO = int(re.search(r'#define LDR_APP_LO (0x[0-9a-fA-F]+)u', src).group(1), 16)
HI = int(re.search(r'#define LDR_APP_HI (0x[0-9a-fA-F]+)u', src).group(1), 16)
APP0 = LO + 0x120
app = binp.read_bytes(); n = len(app); lim = HI - APP0
ok = True
end = APP0 + n
print(f"{b}: loader window [0x{LO:X}, 0x{HI:X}) (ldr_core.c); app.bin at flash 0x{APP0:X}; image {n} B ends 0x{end:X}; limit {lim} B; "
      f"margin {lim - n} B (gate >= {MARGIN} B): {'PASS' if lim - n >= MARGIN else 'FAIL'}")
ok &= lim - n >= MARGIN
# ---- 2. the loader, simulated on the package bytes
raw = pkgp.read_bytes()
lg = bytearray()
for i in range(20): lg += raw[i * 0x30:i * 0x30 + 0x2F]
lg += raw[20 * 0x30:]
hdr = bytearray(lg[0:0x40]); P.enc(hdr, 0, 0x40)
total, nf = struct.unpack_from('<IH', hdr, 4)
flash = None
for i in range(nf):
    e = bytearray(lg[0x40 + i * 0x50:0x40 + (i + 1) * 0x50]); P.enc(e, 0, 0x50)
    typ, idx, crc, _, off, ln, _al = struct.unpack_from('<HHHHIII', e, 0)
    name = e[0x40:0x50].split(b'\0')[0].decode()
    if name == 'flash.bin':
        flash = bytes(lg[off:off + ln]); assert P.crc16(flash) == crc, 'flash.bin CRC'
assert flash is not None, 'no flash.bin in the package'
dev = bytearray(b'\xA5' * max(len(flash), HI + 0x10000))
dev[LO:HI] = flash[LO:HI]                                   # the loader: sector by sector, [LO, HI) only
area = bytearray(dev[LO:LO + 0x120 + n + 32])
P.sfc(area, 0, len(area), 0, P.KEY)                          # (SFC is an XOR stream: the same call decrypts)
got = bytes(area[0x120:0x120 + n])
bad = sum(1 for x, y in zip(got, app) if x != y)
first = next((i for i, (x, y) in enumerate(zip(got, app)) if x != y), None)
print(f"{b}: loader simulation on {pkgp.name}: flash.bin {len(flash)} B, written [0x{LO:X}, 0x{HI:X}), app.bin read back {n} B: "
      f"{'every byte = volt.bin: PASS' if not bad else f'{bad} bytes differ (first at app offset {first}, flash 0x{APP0 + first:X}): FAIL'}")
ok &= bad == 0
sys.exit(0 if ok else 1)
