#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""v2.2.11 negative control for the loader-window gates: this board's volt.bin with N extra bytes (0x5A, not 0xFF, so the page sees them),
packed exactly as build.py packs it (the board's fm1pkg_make.py, its loader ota.bin). The gates must refuse it; it is never published.
usage: make_oversize_control.py <fm1|smk37> <volt.bin> <loader ota.bin> <extra bytes> <identity> <out.fwsc> <out volt.bin>"""
import sys
from pathlib import Path
ROOT = Path(__file__).resolve().parent.parent
b, app, ota, extra, ident, out, outb = sys.argv[1], Path(sys.argv[2]), Path(sys.argv[3]), int(sys.argv[4]), sys.argv[5], Path(sys.argv[6]), Path(sys.argv[7])
import os
os.environ.setdefault("AC79_SDK", str(ROOT / b / "sdk-blobs"))   # (as score.sh: the SDK files kept in the board tree)
sys.path.insert(0, str(ROOT / b / "tools")); import fm1pkg_make as P
P.set_board(b)
a = app.read_bytes() + b'\x5A' * extra
pkg = P.ufw(P.flash_image(a, P.KEY), ota.read_bytes(), ident)
out.write_bytes(pkg); outb.write_bytes(a)
print(f"control {b}: volt.bin {len(app.read_bytes())} + {extra} = {len(a)} B, package {out.name} {len(pkg)} B, identity {ident}")
