#!/usr/bin/env python3
"""Drum-Step (22 Nov 2026): derive a flash page from its parent page. Swaps the embedded .fwsc (base64 data URI)
and applies literal text replacements, each with a required occurrence count, so nothing changes silently.
usage: derive_flash_page.py config.json"""
import base64, hashlib, json, re, sys
cfg = json.load(open(sys.argv[1], encoding='utf-8'))
s = open(cfg['parent'], encoding='utf-8').read()
pkg = open(cfg['package'], 'rb').read()
m = re.search(r'(data:application/octet-stream;base64,)([A-Za-z0-9+/=]{1000,})', s)
assert m and len(re.findall(r'[A-Za-z0-9+/=]{100000,}', s)) == 1, 'one embedded package expected'
old = base64.b64decode(m.group(2))
s = s[:m.start(2)] + base64.b64encode(pkg).decode() + s[m.end(2):]
for a, b, n in cfg['replace']:
    c = s.count(a)
    assert c == n, f'{a[:60]!r}: {c} found, {n} wanted'
    s = s.replace(a, b)
open(cfg['out'], 'w', encoding='utf-8').write(s)
print('parent package', len(old), hashlib.sha256(old).hexdigest())
print('new package   ', len(pkg), hashlib.sha256(pkg).hexdigest())
print('wrote', cfg['out'], len(s.encode()), 'B')
