#!/usr/bin/env python3
"""Drum-Step: compare named functions between two volt.dis files with addresses normalised away
(instruction text only; branch targets as 'sym+off'; address loads as their symbol, so data that moved does not\ncount; other constants kept)."""
import re, sys
def funcs(path):
    f, cur = {}, None
    for line in open(path, encoding='utf-8', errors='replace'):
        m = re.match(r'^([A-Za-z_.$][\w.$]*):\s*$', line)
        if m: cur = m.group(1); f.setdefault(cur, []); continue
        m = re.match(r'^\s*[0-9a-f]+:\s+(?:[0-9a-f]{2} )+\s*\t(.*)$', line)
        if m and cur:
            t = m.group(1)
            t = re.sub(r'<([^ >:]+)\s*:\s*[0-9a-f]+\s*>', r'<\1>', t)
            t = re.sub(r'\b(call|goto)\s+-?\d+\s+<', r'\1 <', t)
            t = re.sub(r'\s*#\s*<[^>]*>', '', t)                  # the disassembler's guess for a constant
            t = re.sub(r'-?\d+ <([^>+]+)>', r'<\1>', t)          # an address load: the symbol, not where it sits
            t = re.sub(r'-?\d+ <((?!_data_load)[^>]+\+0x[0-9A-Fa-f]+)>', r'<\1>', t)   # an address load inside an object
            t = re.sub(r'(-?\d+) <[^>]*\+0x[^>]*>', r'\1', t)  # a plain constant that only looks like an address
            f[cur].append(t.strip())
    return f
a, b = funcs(sys.argv[1]), funcs(sys.argv[2])
names = sys.argv[3:]
for n in names:
    if n not in a or n not in b: print(f"  {n}: MISSING ({'first' if n not in a else 'second'})"); continue
    d = [(x, y) for x, y in zip(a[n], b[n]) if x != y]
    extra = '' if not d else '; ' + '; '.join(f'{x!r} -> {y!r}' for x, y in d[:3]) + (' ...' if len(d) > 3 else '')
    print(f"  {n}: {'IDENTICAL' if a[n] == b[n] else f'DIFFERS in {len(d)} line(s)'} ({len(a[n])} vs {len(b[n])} lines){extra}")
