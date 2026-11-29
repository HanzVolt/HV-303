#!/usr/bin/env python3
# NoText (23 Nov 2026): the SMK-37 Elite flash page, from the Seq64 SMK page (derive_flash_page.py: package swap +
# counted text replacements). NOT YET HARDWARE-TESTED.
import json, subprocess, sys, pathlib
here = pathlib.Path(__file__).resolve().parent
OLD_PKG = '771fb483208949f375643e764677f4188ecec2dd893f4ba35f61383173f9d8cc'
NEW_PKG = '8dd561f35b9af7cc68ec5432b1f65b48369a24e894a7e94fa7bf28d6466b6e3d'
OLD_APP = '96c34706c9f176ef78ffc8bfae5d8f7c5c689e5400f4fb4efbb223ebad366728'
NEW_APP = '15bdf15e95059ef9fee814fff332e2a567353458cb5f5560687f8bb9cf78ad90'
banner = ('<p class="untested">NOT YET HARDWARE-TESTED: this SMK-37 Elite NoText package (23 Nov 2026) has never been '
          'flashed to or run on any SMK-37 Elite. It is the Seq64 build with the label cleanup the FM-1 already has: the '
          'added pages (ARP, SEQUENCER, DRUMS, DELAY, REVERB, the drum and Wander / Drift pages, DRUM STEP and PAD REC) no '
          'longer show the <strong>EXTRAS</strong> box at the top, the <strong>ADDED</strong> tag or the '
          '<strong>NOT ON A POLIVOKS</strong> line. The drum pages (PAD REC too) keep the dosimeter. Nothing else changed: '
          'sound, presets, sequencer, drums, PAD REC slots and every knob and button behave as in Seq64.</p>\n'
          '<p class="untested">NOT YET HARDWARE-TESTED: this SMK-37 Elite Seq64 package (22 Nov 2026)')
row = ('<tr><td>This build vs Seq64 (NoText, 23 Nov 2026)</td><td>volt.bin <strong>162,408 bytes</strong> [M] '
       '(Seq64 162,624 B; &minus;216 B: the label strings and their drawing code removed); spare <strong>457,112 B</strong> '
       '[M] (Seq64 456,896 B); RAM .data+.bss 44,556 B of 98,304 [M] (unchanged). Limited-scope score '
       '<strong>597 [M]</strong> = 37 + 11 + 549, the same as Seq64 with the same checker and scope. Host tests (make test '
       'and make test-san): 752 PASS, 0 FAIL (same as Seq64; only the host wall-clock timing line differs). All 63 '
       'factory presets render byte-identical (64 files; also the tree&rsquo;s FM-1 build); nav, FILTER / AMP / generator '
       'screens byte-identical; the 8,247-line drum trace and both synth-sequencer traces byte-identical. Only frames '
       'that carried the labels differ (all 13 added windows, DRUM STEP and PAD REC, EN and RU). The 12 windows the FM-1 '
       'also has now match the FM-1 hub build except the footer knob names (K5-K8 on the Elite, K1-K4 on the FM-1). The '
       'audio interrupt, polivoks_render, USB audio, MIDI in and all xf_c1_* functions disassemble identically; '
       'ramtext, c1text and the loader are byte-identical. Nothing ran on an SMK-37 Elite.</td></tr>')
cfg = {
  'parent': '/workspace/artifacts/Polivoks-Flash-Seq64-SMK37-20261122.html',
  'package': str(here.parent / 'pkg' / 'Polivoks-SMK37-Elite-NoText-20261123.fwsc'),
  'out': '/workspace/artifacts/Polivoks-Flash-NoText-SMK37-20261123.html',
  'replace': [
    [OLD_PKG, NEW_PKG, 2],
    ['771fb483…f9d8cc', '8dd561f3…6b6e3d', 1],
    [OLD_APP, NEW_APP, 2],
    ['APP_SIZE = 162624,', 'APP_SIZE = 162408,', 1],
    ['Decrypted app slot starts with volt.bin 162,624 B', 'Decrypted app slot starts with volt.bin 162,408 B', 1],
    ["'Spare 456,896 B after", "'Spare 457,112 B after", 1],
    ['t.length === 456896', 't.length === 457112', 1],
    ['volt.bin <strong>162,624 bytes</strong> [M] (SHA-256 96c34706…366728)',
     'volt.bin <strong>162,408 bytes</strong> [M] (SHA-256 15bdf15e…78ad90)', 1],
    ['<strong>456,896 bytes spare</strong>', '<strong>457,112 bytes spare</strong>', 1],
    ["This build's volt.bin (162,624 B [M])", "This build's volt.bin (162,408 B [M])", 1],
    ['<title>Polivoks SMK-37 Elite SEQ64 (22 Nov 2026)',
     '<title>Polivoks SMK-37 Elite NOTEXT (23 Nov 2026) — added pages without the EXTRAS / ADDED labels — on the SEQ64 build (22 Nov 2026)', 1],
    ['<h1>Polivoks — SMK-37 Elite SEQ64 (22 Nov 2026):',
     '<h1>Polivoks — SMK-37 Elite NOTEXT (23 Nov 2026): the added pages lose the EXTRAS box, the ADDED tag and the NOT ON A POLIVOKS line, as on the FM-1. SEQ64 (22 Nov 2026):', 1],
    ['<p class="untested">NOT YET HARDWARE-TESTED: this SMK-37 Elite Seq64 package (22 Nov 2026)', banner, 1],
    ['untested prototype: ', 'untested prototype: its NoText screens were never seen on an Elite, ', 1],
    ['<tr><td>This build vs Drum-Step (Seq64, 22 Nov 2026)</td>', row + '<tr><td>Seq64 vs Drum-Step (22 Nov 2026)</td>', 1],
  ]
}
p = here / 'flash_page_notext.json'
p.write_text(json.dumps(cfg, ensure_ascii=False, indent=1), encoding='utf-8')
sys.exit(subprocess.call([sys.executable, str(here / 'derive_flash_page.py'), str(p)]))
