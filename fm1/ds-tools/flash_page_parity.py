#!/usr/bin/env python3
# Parity (23 Nov 2026): the FM-1 flash page for the parity build, derived from the Seq64 hub page (derive_flash_page.py
# does the package swap + counted text replacements). NOT YET HARDWARE-TESTED. Scratch only: not uploaded.
import json, subprocess, sys, pathlib, hashlib
here = pathlib.Path(__file__).resolve().parent
pkgp = here.parent / 'pkg' / 'Polivoks-Parity-FM1-20261123.fwsc'
appp = here.parent / 'build' / 'volt.bin'
OLD_PKG = '4c349724e7ed2455e3bd9cbaf994347422681eab829bd82ab627c0d56dc3f8e3'
OLD_APP = '0b9e6e4faf777b3a469e3d2c872c25093961ee6c99d2104de5e709fffaa8a7e1'
NEW_PKG = hashlib.sha256(pkgp.read_bytes()).hexdigest()
NEW_APP = hashlib.sha256(appp.read_bytes()).hexdigest()
APP = appp.stat().st_size
SPARE = 581564 - APP
assert APP == 157132 and SPARE == 424432, (APP, SPARE)
f = lambda n: f'{n:,}'
WHAT = 'PARITY: PAD REC, the classic arpeggiator, the EG plots, the analyser band, value-only repaint'
banner = ('<p class="untested">NOT YET HARDWARE-TESTED: Hans must flash and re-test this package on his real FM-1. '
          'P-Vox FM-1_7869 Parity package (23 Nov 2026), a scratch build (not uploaded, not a Hub candidate until Hans '
          'signs off): the Seq64 hub build plus five things from the SMK-37 Elite. <strong>PAD REC</strong> (an EXTRAS '
          'page right after DRUM STEP): the 16 white keys are the pads in DRUM STEP order and no key plays the synth on '
          'that page; REC arms a take (one bar of count-in, or the next bar if the drums run), SEL undoes, SEQ clears all, '
          'a key held 0.5 s wipes its voice, K1 slot, K2 LIVE / STEP, K3 quantise, K4 the step cursor; SAVE keeps the '
          'groove in one of 8 slots in flash blob 0 (0xF4000, unused by P-Vox until now; it is only read back when its '
          'own header, length and CRC match). <strong>CLASSIC ARP</strong> (a page right after ARPEGGIO): UP, DOWN, '
          'UP-DN, RANDOM, PLAYED, 7 rates, 1-4 octaves, gate 5-100 % (100 = tie); SEL or ARP on its page switches it, REC '
          'is LATCH; it plays through the same MIDI-note path as the ARPEGGIO, so only one of the two arps (or the EXTRAS '
          'sequencer) runs at a time; it follows MIDI clock, otherwise 120 BPM (or the last MIDI tempo). '
          '<strong>FILTER</strong> shows a live filter-envelope plot; <strong>AMP EG</strong> is a plot with a moving dot '
          '(the numbers are on the K1-K4 footer and in the knob turns). The synth pages have a 24-bar '
          '<strong>analyser band</strong> at the bottom in place of the K1-K4 footer (EXTRAS pages keep their footer). A '
          'knob turn repaints the screen below the header only. The audio interrupt, the synth render, USB audio, MIDI in '
          'and every second-core function disassemble identically to the Seq64 hub build; all 63 presets render '
          'byte-identical. This exact package has never been flashed.</p>\n'
          '<p class="untested">NOT YET HARDWARE-TESTED: Hans must flash and re-test this package on his real FM-1. '
          'P-Vox FM-1_7869 Seq64 package (22 Nov 2026)')
rows = ('<tr><td>This build vs Seq64 hub (Parity, 23 Nov 2026)</td><td>Host tests (normal and UBSan): <strong>584 PASS '
        'lines, 0 FAIL</strong> in make test and make test-san (the hub build had 400). New: 43 FM-1 parity checks (PAD '
        'REC from the keybed: lane order, black keys and the synth silent, live hits, SEL undo, clear, a held key wipes '
        'its lane, the K4 cursor, the 408-byte flash image and its refusal of foreign data; the classic arp: its page, '
        'on / off, one arp at a time, patterns in every mode, notes and gate through the engine, rate and gate length, '
        'LATCH, pass-through when off, the clear on CC 120 / CC 123 / program change / preset load, MIDI clock and Stop; '
        'the FILTER and AMP EG plots and the moving dot, the analyser band, the value-only repaint giving the same '
        'pixels as a full draw), plus the Elite&rsquo;s PAD REC, AMP ENV, plot and analyser suites built for the FM-1 '
        '(49 + 37 + 30 + 25). Two DRUM STEP walk checks now expect PAD REC after DRUM STEP. All 63 factory presets '
        'render byte-identical; the 8,247-line drum-hit trace and the 2,488-line sequencer trace are byte-identical; '
        '28 of 32 nav frames differ by design (the analyser band, the taller panels, the plots), the save and compare '
        'frames are identical. A build with the five features switched off is byte-identical to the hub build '
        '(volt.bin and package). The audio interrupt, polivoks_render, USB audio, MIDI in and all xf_c1_* second-core '
        'functions disassemble identically (address loads compared by symbol); the second core&rsquo;s binary differs '
        'in 16 bytes, the new addresses of two shared tables. Nothing ran on an FM-1.</td></tr>')
cfg = {
  'parent': '/workspace/artifacts/Polivoks-Flash-Hub-FM1-20261122.html',
  'package': str(pkgp),
  'out': '/workspace/artifacts/Polivoks-Flash-Parity-FM1-20261123.html',
  'replace': [
    [OLD_PKG, NEW_PKG, 2],
    ['4c349724…f8e3', NEW_PKG[:8] + '…' + NEW_PKG[-4:], 1],
    [OLD_APP, NEW_APP, 2],
    ['0b9e6e4f…a8a7e1', NEW_APP[:8] + '…' + NEW_APP[-6:], 1],
    ['APP_SIZE = 144936,', f'APP_SIZE = {APP},', 1],
    ['144,936', f(APP), 2],
    ['436,628', f(SPARE), 2],
    ['436628', str(SPARE), 1],
    ['<title>Polivoks SEQ64 HUB CANDIDATE (', '<title>Polivoks PARITY TEST BUILD (' + WHAT + '), SEQ64 HUB CANDIDATE (', 1],
    ['<h1>Polivoks — SEQ64 HUB CANDIDATE (', '<h1>Polivoks — PARITY TEST BUILD (' + WHAT + '), SEQ64 HUB CANDIDATE (', 1],
    ['<p class="untested">NOT YET HARDWARE-TESTED: Hans must flash and re-test this package on his real FM-1. P-Vox FM-1_7869 Seq64 package (22 Nov 2026)', banner, 1],
    ['; 448 B larger than the Drum-Step build&rsquo;s 144,488 B:',
     f'; {f(APP - 144936)} B larger than the Seq64 hub build&rsquo;s 144,936 B: PAD REC 4,596 B, the classic arp and its '
     'page 3,864 B, the EG plots 3,700 B, the analyser band 208 B (it replaces the synth pages&rsquo; K1-K4 footer code), '
     'the value-only repaint 288 B (each measured by leaving that one feature out of this build). Seq64: 448 B larger '
     'than the Drum-Step build&rsquo;s 144,488 B:', 1],
    ['RAM .data+.bss is 39,672 B of 98,304 (Drum-Step 39,608 B;',
     'RAM .data+.bss is 42,032 B of 98,304 (Seq64 hub 39,672 B; +2,360 B: PAD REC 644 B, the classic arp 580 B, the '
     'analyser 1,076 B, the plots 48 B, the repaint 12 B, in their own RAM section). Seq64: RAM .data+.bss is 39,672 B '
     'of 98,304 (Drum-Step 39,608 B;', 1],
    ['FORM score (reference only, not a gate)</td><td><strong>596</strong> = audio IRQ 37 + USB prep 10 + synth 549, the same as Drum-Step',
     'FORM score (reference only, not a gate)</td><td><strong>596</strong> = audio IRQ 37 + USB prep 10 + synth 549, the '
     'same as the Seq64 hub build with the same checker and scope; everything new runs in the main program, outside '
     'the scored audio path. Seq64: 596, the same as Drum-Step', 1],
    ['I understand this Polivoks firmware is an untested prototype: this Seq64',
     'I understand this Polivoks firmware is an untested prototype: this Parity build&rsquo;s PAD REC (which writes '
     'flash sector 0xF4000 on SAVE), classic arp, plots and analyser were never played or seen on an FM-1, this Seq64', 1],
    ['<tr><td>This build vs Drum-Step (Seq64, 22 Nov 2026)</td>', rows + '<tr><td>Seq64 vs Drum-Step (22 Nov 2026)</td>', 1],
  ]
}
p = here / 'flash_page_parity.json'
p.write_text(json.dumps(cfg, ensure_ascii=False, indent=1), encoding='utf-8')
sys.exit(subprocess.call([sys.executable, str(here / 'derive_flash_page.py'), str(p)]))
