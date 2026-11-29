#!/usr/bin/env python3
# Seq64 (22 Nov 2026): the SMK-37 Elite flash page, from the Drum-Step SMK page (derive_flash_page.py: package swap +
# counted text replacements). NOT YET HARDWARE-TESTED.
import json, subprocess, sys, pathlib
here = pathlib.Path(__file__).resolve().parent
OLD_PKG = '1b20110262c0ce096ba2018f7ecdc06334ec949108c9e4ab9f0c8aa46438ff24'
NEW_PKG = '771fb483208949f375643e764677f4188ecec2dd893f4ba35f61383173f9d8cc'
OLD_APP = '850e5857d5af7bc4cb58a0afef3bc1f5768afea17b62c8ecf194c954d1a42082'
NEW_APP = '96c34706c9f176ef78ffc8bfae5d8f7c5c689e5400f4fb4efbb223ebad366728'
banner = ('<p class="untested">NOT YET HARDWARE-TESTED: this SMK-37 Elite Seq64 package (22 Nov 2026) has never been '
          'flashed to or run on any SMK-37 Elite. It is the Drum-Step build plus a longer synth sequencer: '
          '<strong>SEQUENCER K6 STEPS now runs 1-64</strong> (was 1-16), one value per knob click with no acceleration, so '
          'every length from a single step to 64 can be set. The power-on pattern is the same 16 steps; steps 17-64 start '
          'as rests. Above 16 steps the step display shows one page of 16 (the page with the REC cursor, else the playing '
          'step, else the last step) with a 4-part page strip under it; at 16 steps or fewer it looks as before. REC, the '
          'key transpose and ARP FROM SEQ use all the steps in use (FROM SEQ keeps at most 48 different notes). The drum '
          'track, DRUM STEP and PAD REC are unchanged; the 408-byte PAD REC slot format and the preset store are unchanged '
          '(the sequencer steps were never saved and still are not: RAM only). The audio interrupt, the synth render and '
          'every second-core function disassemble identically to the Drum-Step build.</p>\n'
          '<p class="untested">NOT YET HARDWARE-TESTED: this SMK-37 Elite Drum-Step package (22 Nov 2026)')
row = ('<tr><td>This build vs Drum-Step (Seq64, 22 Nov 2026)</td><td>volt.bin <strong>162,624 bytes</strong> [M] '
       '(Drum-Step 162,336 B, rebuilt here bit-exact; +288 B: the 64-step sequencer, the page strip, the knob without '
       'acceleration); spare <strong>456,896 B</strong> [M] (Drum-Step 457,184 B); RAM .data+.bss 44,556 B of 98,304 [M] '
       '(Drum-Step 44,524 B; +32 B: the sequencer state grew 48 B, 16 B of it fitted into existing alignment padding). '
       'Limited-scope score <strong>597 [M]</strong> = 37 + 11 + 549, the same as Drum-Step with the same checker and '
       'scope. Host tests (make test and make test-san): 752 PASS, 0 FAIL (Drum-Step 731); new <strong>21 / 21</strong> '
       'Seq64 checks (STEPS 1-64 and default 16, every value one click at a time both ways with fast clicks not '
       'accelerated, playback with wrap at 1, 3, 16, 37 and 64 steps, one note in 3 steps, REC over 64 steps from MIDI '
       'and from the Elite keybed, STEPS below the REC cursor, key transpose over STEPS, FROM SEQ with 64 different notes '
       'capped at 48, drums stay at 16, the PAD REC blob still 408 B and unchanged). All 63 factory presets render '
       'byte-identical (64 files; also the tree&rsquo;s FM-1 build); nav, FILTER / AMP / generator, PAD REC and DRUM STEP '
       'screens byte-identical; of the 13 ADDED windows only SEQUENCER differs, in its STEPS bar only. Synth-sequencer '
       'traces at STEPS 1-16 (FM-1-style keys 2,488 lines; Elite keys 2,478 lines) and the 8,247-line drum trace are '
       'byte-identical. The audio interrupt, polivoks_render, USB audio, MIDI in and all xf_c1_* functions disassemble '
       'identically (address loads compared by symbol). Nothing ran on an SMK-37 Elite.</td></tr>')
cfg = {
  'parent': '/workspace/artifacts/Polivoks-Flash-DrumStep-SMK37-20261122.html',
  'package': str(here.parent / 'pkg' / 'Polivoks-SMK37-Elite-Seq64-20261122.fwsc'),
  'out': '/workspace/artifacts/Polivoks-Flash-Seq64-SMK37-20261122.html',
  'replace': [
    [OLD_PKG, NEW_PKG, 2],
    ['1b201102…438ff24', '771fb483…f9d8cc', 1],
    [OLD_APP, NEW_APP, 2],
    ['APP_SIZE = 162336,', 'APP_SIZE = 162624,', 1],
    ['Decrypted app slot starts with volt.bin 162,336 B', 'Decrypted app slot starts with volt.bin 162,624 B', 1],
    ["'Spare 457,184 B after", "'Spare 456,896 B after", 1],
    ['t.length === 457184', 't.length === 456896', 1],
    ['<tr><td>App image</td><td>volt.bin <strong>162,336 bytes</strong> [M] (SHA-256 850e5857…a42082)',
     '<tr><td>App image</td><td>volt.bin <strong>162,624 bytes</strong> [M] (SHA-256 96c34706…366728)', 1],
    ['<strong>457,184 bytes spare</strong>', '<strong>456,896 bytes spare</strong>', 1],
    ["This build's volt.bin (162,336 B [M])", "This build's volt.bin (162,624 B [M])", 1],
    ['<title>Polivoks SMK-37 Elite DRUM STEP (22 Nov 2026)',
     '<title>Polivoks SMK-37 Elite SEQ64 (22 Nov 2026) — synth sequencer up to 64 steps, STEPS 1-64 — on the DRUM STEP build (22 Nov 2026)', 1],
    ['<h1>Polivoks — SMK-37 Elite DRUM STEP (22 Nov 2026):',
     '<h1>Polivoks — SMK-37 Elite SEQ64 (22 Nov 2026): the synth sequencer goes up to 64 steps (K6 STEPS 1-64, one per click), on the DRUM STEP build. DRUM STEP (22 Nov 2026):', 1],
    ['<p class="untested">NOT YET HARDWARE-TESTED: this SMK-37 Elite Drum-Step package (22 Nov 2026)', banner, 1],
    ['I understand this Polivoks SMK-37 Elite firmware is an untested prototype: ',
     'I understand this Polivoks SMK-37 Elite firmware is an untested prototype: its 64-step sequencer was never played or seen on an Elite, ', 1],
    ['<tr><td>This build vs PAD REC (Drum-Step, 22 Nov 2026)</td>', row + '<tr><td>Drum-Step vs PAD REC (22 Nov 2026)</td>', 1],
  ]
}
p = here / 'flash_page_seq64.json'
p.write_text(json.dumps(cfg, ensure_ascii=False, indent=1), encoding='utf-8')
sys.exit(subprocess.call([sys.executable, str(here / 'derive_flash_page.py'), str(p)]))
