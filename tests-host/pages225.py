#!/usr/bin/env python3
"""v2.2.5 every-page render (both boards, each its own host build, LARGE skin): one picture per page with the new names, the hint line and the page counter,
plus the REC / DEVILFISH / playing states and LIVE; contact sheets per section.  usage: pages225.py [OUTDIR]   (default renders/pages225 next to this script)
Nothing leaves the box."""
import os, subprocess, sys
from PIL import Image, ImageDraw, ImageFont
HERE = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.dirname(HERE)
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, 'renders', 'pages225')
os.makedirs(OUT, exist_ok=True)
for f in os.listdir(OUT): os.remove(os.path.join(OUT, f))
BT = {'fm1': dict(HOME=8, SEQ=11, EDIT=6, ARP=10, FX=2, ENV=4, LFO=5, GLO=7, SEL=3, REC=13, PLAY=12, SELE=0, K1=2),
      'smk37': dict(HOME=12, SEQ=15, EDIT=13, ARP=6, FX=14, ENV=9, LFO=7, GLO=10, SEL=8, REC=17, PLAY=16, SELE=1, K1=4)}
def plan(b):
    c = BT[b]; smk = b == 'smk37'
    P = []   # (name, [button names to tap before the shot], wait ms before the shot)
    P += [('303-filter', [], 0), ('303-tone', ['HOME'], 0), ('df-grit', ['HOME'], 0), ('df-decays', ['HOME'], 0), ('bass-model', ['HOME'], 0)]
    P += [('new-melody', ['SEQ'], 0), ('melody-feel', ['SEQ'], 0), ('evolve', ['SEQ'], 0), ('edit-notes', ['SEQ'], 0)]
    P += [('beat', ['EDIT'], 0)] + [(n, ['EDIT'], 0) for n in ('beat-changes', 'swing-fill', 'new-beat', 'drum-punch', 'mute-lanes', 'drum-steps', 'drum-sound')]
    pad = ['pad-play', 'pad-rhythm', 'pad-melody', 'pad-tone'] + (['pad-space', 'pad-scenes'] if smk else [])
    P += [(pad[0], ['ARP'], 0)] + [(n, ['ARP'], 0) for n in pad[1:]]
    P += [('delay', ['FX'], 0)] + [(n, ['FX'], 0) for n in ('reverb', 'eq-low', 'eq-mid', 'eq-high')]
    P += [('tempo-pattern', ['ENV'], 0), ('setup', ['LFO'], 0), ('system-info', ['LFO'], 0)]
    P += [('live-303', ['GLOHOLD'], 800), ('live-fx', ['LFO'], 300), ('live-exit', ['GLOHOLD'], 800)]
    P += [('edit-notes-rec', ['SEQ', 'SEQ', 'SEQ', 'SEQ', 'REC'], 1800), ('edit-notes-rec-tie', ['SEQ'], 1800),   # (the tie: SEQ writes it, the page stays)
          ('new-melody-after-rec', ['REC', 'SEQ'], 1800)]
    P += [('filter-devilfish', ['GLOTAP', 'HOME'], 1800), ('df-grit-devilfish', ['HOME', 'HOME'], 0), ('new-melody-devilfish', ['SEQ'], 0), ('beat-devilfish', ['EDIT'], 0)]
    P += [('pad-play-devilfish', ['ARP'], 0), ('delay-devilfish', ['FX'], 0), ('new-melody-playing', ['GLOTAP', 'SEQ', 'PLAY'], 1900), ('mute-lanes-playing', ['EDIT'] * 6, 0)]
    return P
def script(b):
    c = BT[b]; P = plan(b); t = 500; ev = []; shots = []
    cur = None
    for name, taps, wait in P:
        # taps that begin a new section from another one: the plan lists the right number of presses already
        for tp in taps:
            if tp == 'GLOHOLD': ev.append((t, 'btndown %d' % c['GLO'])); t += 700; ev.append((t, 'btnup %d' % c['GLO'])); t += 100
            elif tp == 'GLOTAP': ev.append((t, 'btn %d' % c['GLO'])); t += 150
            else: ev.append((t, 'btn %d' % c[tp])); t += 100
        t += max(wait, 400)
        ev.append((t, 'shot')); shots.append((t, name)); t += 100
    # the beat page after the playing new-melody: EDIT lands on BEAT, so MUTE LANES needs five more presses
    ev.append((t, 'end'))
    return ev, shots
def fix_plan():
    pass
def main():
    sheets = {}
    for b in ('fm1', 'smk37'):
        ev, shots = script(b)
        # 'mute-lanes-playing': EDIT (to BEAT) then 5 more presses = MUTE LANES
        txt = []
        for t, e in ev: txt.append('%d %s' % (t, e))
        W = '/tmp/pages225_' + b; os.makedirs(W, exist_ok=True)
        open(f'{W}/s.txt', 'w').write('\n'.join(txt) + '\n')
        D = ['-DBOARD_SMK37=1'] if b == 'smk37' else []
        subprocess.check_call(['cc', '-O2', '-w', '-DDINGHY_HOST', '-DAPP_VER="2.2.5-3030"', *D, f'-I{REPO}/{b}/firmware/hal', f'-I{REPO}/{b}/firmware/src', f'-I{REPO}/{b}/firmware/gen',
                               '-o', f'{W}/h', f'{REPO}/{b}/firmware/src/volt.c', '-lm'])
        st = f'{W}/st.bin'
        if os.path.exists(st): os.remove(st)
        subprocess.check_call([f'{W}/h', f'{W}/o', f'{W}/s.txt'], env=dict(os.environ, HOST_STORE=st), stdout=open(f'{W}/log.txt', 'w'))
        for i, (t, name) in enumerate(shots):
            im = Image.open(f'{W}/o-{t}.ppm').convert('RGB')
            n = f'{b}-{i + 1:02d}-{name}'
            im.save(f'{OUT}/{n}-1x.png'); im.resize((720, 720), Image.NEAREST).save(f'{OUT}/{n}-3x.png')
            sheets.setdefault(b, []).append((name, im))
    # contact sheets
    fnt = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', 15)
    groups = {'303-sound': ['303-filter', '303-tone', 'df-grit', 'df-decays', 'bass-model', 'filter-devilfish'],
              '303-pattern': ['new-melody', 'melody-feel', 'evolve', 'edit-notes', 'edit-notes-rec', 'edit-notes-rec-tie'],
              'drums': ['beat', 'beat-changes', 'swing-fill', 'new-beat', 'drum-punch', 'mute-lanes', 'drum-steps', 'drum-sound'],
              'pad': ['pad-play', 'pad-rhythm', 'pad-melody', 'pad-tone', 'pad-space', 'pad-scenes'],
              'fx-global-live': ['delay', 'reverb', 'eq-low', 'eq-mid', 'eq-high', 'tempo-pattern', 'setup', 'system-info', 'live-303', 'live-fx'],
              'states': ['mute-lanes-playing', 'new-melody-after-rec', 'df-grit-devilfish', 'new-melody-devilfish', 'beat-devilfish', 'pad-play-devilfish', 'delay-devilfish', 'new-melody-playing']}
    for b, L in sheets.items():
        d = dict(L)
        for g, names in groups.items():
            ims = [(n, d[n]) for n in names if n in d]
            cols = 4 if len(ims) > 6 else 3; rows = (len(ims) + cols - 1) // cols
            S = Image.new('RGB', (cols * 260 + 10, rows * 275 + 40), (28, 28, 30)); dr = ImageDraw.Draw(S)
            dr.text((10, 8), f'{b.upper()} v2.2.5 {g} (real renderer, LARGE skin, 1x)', fill=(240, 230, 210), font=fnt)
            for i, (n, im) in enumerate(ims):
                x, y = 10 + (i % cols) * 260, 36 + (i // cols) * 275
                S.paste(im, (x, y + 18)); dr.text((x, y), n, fill=(230, 140, 80), font=fnt)
            S.save(f'{OUT}/{b}-sheet-{g}.png')
    print('pages225:', len(os.listdir(OUT)), 'files in', OUT)
main()
