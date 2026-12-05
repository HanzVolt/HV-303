#!/usr/bin/env python3
"""translate.py <board> <in> <out>: rewrite a v2.1.1 tests-host script for the v2.2 section buttons, landing on the same
page at the same time (extra presses of the section button 2 ms apart right after: SELECT moves the cursor on STEP); everything else is copied as is."""
import sys
b, src, dst = sys.argv[1], sys.argv[2], sys.argv[3]
smk = b == 'smk37'
pad = ['PAD%d' % i for i in range(1, (7 if smk else 5))]
drum = ['DRUMS', 'DDRIFT', 'GROOVE', 'DGEN', 'DFX', 'PERF', 'DSTEP', 'DLANE']
OLD = [['PANEL_A', 'PANEL_B'], ['SEQ'], ['STEP'], ['GEN1', 'GEN2', 'GEN3'], ['DF1', 'DF2', 'DF3', 'DELAY', 'REVERB', 'EQ1', 'EQ2', 'EQ3'],
       ['SETUP', 'SETUP2', 'DISPLAY'], drum + pad]
NEW = [['PANEL_A', 'PANEL_B', 'DF1', 'DF2', 'DF3'], ['GEN1', 'GEN2', 'GEN3', 'STEP'], drum, pad, ['DELAY', 'REVERB', 'EQ1', 'EQ2', 'EQ3'],
       ['SEQ'], ['SETUP', 'SETUP2']]
if smk: BT = dict(HOME=12, KB=0, ENV=9, SEQ=15, ARP=6, FX=14, LFO=7, EDIT=13, REC=17); SELE = 1
else: BT = dict(HOME=8, ENV=4, SEQ=11, ARP=10, FX=2, LFO=5, EDIT=6, REC=13); SELE = 0
OLDSEC = {BT['HOME']: 0, BT['ENV']: 1, BT['SEQ']: 2, BT['ARP']: 3, BT['FX']: 4, BT['LFO']: 5, BT['EDIT']: 6}
if smk: OLDSEC[BT['KB']] = 0
NEWBTN = {0: BT['HOME'], 1: BT['SEQ'], 2: BT['EDIT'], 3: BT['ARP'], 4: BT['FX'], 5: BT['ENV'], 6: BT['LFO']}
def where(name):
    for s, l in enumerate(NEW):
        if name in l: return s, l.index(name)
    raise SystemExit('no new page for ' + name)
os_, op = 0, 0          # old section / index
ns, np_ = 0, 0          # new
rec = 0
out = []
def go(t, name):
    global ns, np_
    s, i = where(name)
    ev = []
    if s != ns: ev.append('btn %d' % NEWBTN[s]); ns, np_ = s, 0
    n = len(NEW[s])
    while np_ != i: ev.append('btn %d' % NEWBTN[s]); np_ = (np_ + 1) % n
    return [(t + 2 * k, e) for k, e in enumerate(ev)]
for line in open(src):
    p = line.split()
    if not p or p[0].startswith('#') or len(p) < 2: out.append((None, line.rstrip('\n'))); continue
    t = int(p[0]); cmd = p[1:]
    if cmd[0] == 'btn' and int(cmd[1]) in OLDSEC and not (int(cmd[1]) == BT['SEQ'] and rec):
        s = OLDSEC[int(cmd[1])]
        if s == os_: op = (op + 1) % len(OLD[s])
        else: os_, op = s, 0
        if OLD[os_][op] == 'DISPLAY': raise SystemExit('DISPLAY page (gone in v2.2)')
        out += go(t, OLD[os_][op]); continue
    if cmd[0] == 'enc' and int(cmd[1]) == SELE and OLD[os_][op] != 'STEP' and len(OLD[os_]) > 1:
        n = int(cmd[2]); op = (op + (1 if n > 0 else len(OLD[os_]) - 1)) % len(OLD[os_])
        if OLD[os_][op] == 'DISPLAY': raise SystemExit('DISPLAY page (gone in v2.2)')
        out += go(t, OLD[os_][op]); continue
    if cmd[0] == 'btn' and int(cmd[1]) == BT['REC']:
        rec ^= 1
        if rec: os_, op = 2, 0; ns, np_ = 1, 3
    if cmd[0] == 'pad': os_, op = 2, 0; ns, np_ = 1, 3
    out.append((t, ' '.join(cmd)))
with open(dst, 'w') as f:
    for t, e in out: f.write((e if t is None else '%d %s' % (t, e)) + '\n')
