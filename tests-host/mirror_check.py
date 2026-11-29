#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""v1.3 mirror check: decode the host emulator's recorded mirror stream (OUT-mirror.syx, OUT-mirror.log) with
fm1-base's own viewer decoder (tools/fm1_mirror.py Screen, used here as an external reference, not shipped) and
compare it pixel by pixel with the emulator's screenshots (the goldens). Usage:
  mirror_check.py OUT BOARD OUTDIR       (FM1_BASE_TOOLS: fm1-base/tools)"""
import os, sys
sys.path.insert(0, os.environ.get("FM1_BASE_TOOLS", "/workspace/screen-mirror-research/fm1-base/tools"))
import fm1_mirror as M          # noqa: E402
import fm1_backup as B          # noqa: E402

out, board, outdir = sys.argv[1:4]
stream = open(out + "-mirror.syx", "rb").read()
log = [tuple(map(int, l.split())) for l in open(out + "-mirror.log")]   # ms, bytes so far, frames so far

def upto(ms):                    # bytes on the wire before millisecond ms
    n = 0
    for t, b, _ in log:
        if t < ms: n = b
    return n

def shot(ms):
    d = open(f"{out}-{ms}.ppm", "rb").read()
    return d[len(b"P6 240 240 255\n"):]

def rgb(scr):
    o = bytearray()
    for v in scr.px:
        o += bytes(((v >> 11) * 255 // 31, (v >> 5 & 63) * 255 // 63, (v & 31) * 255 // 31))
    return bytes(o)

def decode(n):
    scr, seq, gaps, cmds, hellos = M.Screen(), None, 0, {}, []
    for pkt in M.split(stream[:n]):
        f = B.parse_frame(pkt)
        if not f:
            scr.bad += 1; continue
        cmd, b = f
        cmds[cmd] = cmds.get(cmd, 0) + 1
        if cmd == M.MR_REQ: hellos.append(tuple(b)); continue
        if cmd in (M.MR_RECT, M.MR_FILL):
            if seq is not None and b[4] != (seq + 1) & 255: gaps += 1
            seq = b[4]
        scr.frame(pkt)
    return scr, gaps, cmds, hellos

def bytes_in(a, b):
    return upto(b) - upto(a)

# case: name, window (ms from, to), the shot it must match, whether it must match
cases = [("A full refresh (0x50/2)", 200, 1200, 1200, True),
         ("B one band (knob turn)", 1300, 1900, 1900, True),
         ("C playhead only (steady play, 1 s)", 2600, 3600, None, None),
         ("C' play + stop, settled", 2000, 4300, 4300, True),
         ("D GLO switch", 4400, 5000, 5000, True),
         ("E lost frame (seq gap): stale", 5100, 5600, 5600, False),
         ("E 0x50/2 after the gap", 5700, 6700, 6700, True)]
fails = 0
print(f"{board}: {len(stream)} mirror wire bytes, {log[-1][2] if log else 0} frames, drained <= 96 B/ms (2 x 48 SysEx B a ms)")
for name, a, b, s, want in cases:
    n = bytes_in(a, b)
    busy = [t for t, _, _ in log if a <= t < b]
    span = (busy[-1] - busy[0] + 1) if busy else 0
    line = f"  {name:38s} {n:6d} B  on the wire {span:4d} ms (at 96 B/ms: {n / 96:6.1f} ms; at 48 B/ms: {n / 48:6.1f} ms)"
    if s is not None:
        scr, gaps, cmds, hellos = decode(upto(s))
        same = rgb(scr) == shot(s)
        ok = (same == want) and scr.bad == 0
        if name.startswith("E 0x50/2"): ok = ok and gaps >= 1
        if name.startswith("E lost"): ok = ok and gaps >= 1
        line += f"  vs shot {s}: {'identical' if same else 'DIFFERENT'} (gaps {gaps}, bad {scr.bad}) {'OK' if ok else 'FAIL'}"
        fails += not ok
        if name.startswith("A ") or name.startswith("E 0x50/2"):
            scr.png(f"{outdir}/{board}-mirror-{s}-3x.png", 3)
    print(line)
scr, gaps, cmds, hellos = decode(len(stream))
print(f"  commands: " + ", ".join(f"0x{c:02X} x{n}" for c, n in sorted(cmds.items())) + f"; hellos {sorted(set(hellos))}")
scr.png(f"{outdir}/{board}-mirror-3x.png", 3)
print(f"  decoded PNG: {outdir}/{board}-mirror-3x.png")
print(f"{board}: {'PASS' if not fails else f'{fails} FAIL'}")
sys.exit(1 if fails else 0)
