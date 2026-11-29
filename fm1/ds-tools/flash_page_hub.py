#!/usr/bin/env python3
# Seq64 hub build (22 Nov 2026): the FM-1 flash page, derived from the Drum-Step page (derive_flash_page.py does the
# package swap + counted text replacements). NOT YET HARDWARE-TESTED.
import json, subprocess, sys, pathlib
here = pathlib.Path(__file__).resolve().parent
OLD_PKG = 'c60da2eb4b9f6969670a02acedbe0a11d851a0f3a736fb600a1b9ed7cda9e88f'
NEW_PKG = '4c349724e7ed2455e3bd9cbaf994347422681eab829bd82ab627c0d56dc3f8e3'
OLD_APP = 'c82d431295c52e5787a17014cdf7655ee939ded93b94b88d0f9fe954a484fd77'
NEW_APP = '0b9e6e4faf777b3a469e3d2c872c25093961ee6c99d2104de5e709fffaa8a7e1'
WHAT = 'SEQ64: the synth sequencer goes up to 64 steps, STEPS knob 1-64'
banner = ('<p class="untested">NOT YET HARDWARE-TESTED: Hans must flash and re-test this package on his real FM-1. '
          'P-Vox FM-1_7869 Seq64 package (22 Nov 2026), prepared as the candidate to replace the older P-Vox upload on '
          'The Firmware Hub (not uploaded): the Drum-Step build plus a longer synth sequencer. <strong>SEQUENCER K2 STEPS '
          'now runs 1-64</strong> (was 1-16), one value per knob click with no acceleration, so every length from a '
          'single step to 64 can be set. The power-on pattern is the same 16 steps; steps 17-64 start as rests. Above 16 '
          'steps the step display shows one page of 16 (the page with the REC cursor, else the playing step, else the '
          'last step) and a 4-part page strip under it; at 16 steps or fewer it looks as before. REC, the key transpose '
          '(lowest note over STEPS) and ARP FROM SEQ use all the steps in use. The drum track keeps its own 16 steps and '
          'is unchanged. Sequencer steps live in RAM only, as before (they were never saved). The audio interrupt, the '
          'synth render and every second-core function disassemble identically to the Drum-Step build. This exact '
          'package has never been flashed.</p>\n'
          '<p class="untested">NOT YET HARDWARE-TESTED: Hans must flash and re-test this package on his real FM-1. '
          'P-Vox FM-1_7869 Drum-Step package (22 Nov 2026)')
rows = ('<tr><td>This build vs Drum-Step (Seq64, 22 Nov 2026)</td><td>Host tests (normal and UBSan): <strong>19 / 19</strong> '
        'new Seq64 checks (STEPS range 1-64 and default 16; power-on pattern with steps 17-64 rests; every value from '
        '1 to 64 and back, one per click through the panel path, fast turns not accelerated; other knobs unchanged; '
        'clamps; playback in order with wrap at 1, 3, 16, 37 and 64 steps; a single note in 3 steps plays once a cycle; '
        'REC writes all 64 steps and wraps; STEPS below the REC cursor sends it to step 1; key transpose takes the '
        'lowest note over STEPS; ARP FROM SEQ with 64 different notes stops its list at 48 with no overrun; the drum '
        'track stays at 16 steps). Every earlier suite passes (400 PASS lines, 0 FAIL, in make test and make test-san; '
        'the Drum-Step build had 381). The older D12, Drift-Full, Arp-Hold and Wander-Drift harnesses give the same '
        'logs on Drum-Step and this build. All 63 factory presets render byte-identical; 32 / 32 nav screen frames '
        'byte-identical; the 8,247-line drum-hit trace is byte-identical; a 2,488-line synth-sequencer trace (STEPS 1-16 '
        'at every RATE, GATE, REC by key and MIDI, STEPS turned while playing and in REC, key transpose, STOP / PLAY, '
        'swing, ARP FROM SEQ, panic) is byte-identical. The audio interrupt, polivoks_render, USB audio, MIDI in and '
        'all xf_c1_* second-core functions disassemble identically (address loads compared by symbol). The second '
        'core&rsquo;s binary differs in 48 bytes only because the sequencer state grew by 48 B and the variables after '
        'it moved. Nothing ran on an FM-1.</td></tr>')
cfg = {
  'parent': '/workspace/artifacts/Polivoks-Flash-DrumStep-FM1-20261122.html',
  'package': str(here.parent / 'pkg' / 'Polivoks-Hub-FM1-20261122.fwsc'),
  'out': '/workspace/artifacts/Polivoks-Flash-Hub-FM1-20261122.html',
  'replace': [
    [OLD_PKG, NEW_PKG, 2],
    ['c60da2eb…e88f', '4c349724…f8e3', 1],
    [OLD_APP, NEW_APP, 2],
    ['c82d4312…84fd77', '0b9e6e4f…a8a7e1', 1],
    ['APP_SIZE = 144488,', 'APP_SIZE = 144936,', 1],
    ['144,488', '144,936', 2],
    ['437,076', '436,628', 2],
    ['437076', '436628', 1],
    ['<title>Polivoks DRUM-STEP TEST BUILD (', '<title>Polivoks SEQ64 HUB CANDIDATE (' + WHAT + '), DRUM-STEP TEST BUILD (', 1],
    ['<h1>Polivoks — DRUM-STEP TEST BUILD (', '<h1>Polivoks — SEQ64 HUB CANDIDATE (' + WHAT + '), DRUM-STEP TEST BUILD (', 1],
    ['<p class="untested">NOT YET HARDWARE-TESTED: Hans must flash and re-test this package on his real FM-1. P-Vox FM-1_7869 Drum-Step package (22 Nov 2026)', banner, 1],
    ['; 1,768 B larger than the NoText build&rsquo;s 142,720 B:',
     '; 448 B larger than the Drum-Step build&rsquo;s 144,488 B: the 64-step sequencer, its page strip and the knob '
     'without acceleration. Drum-Step: 1,768 B larger than the NoText build&rsquo;s 142,720 B:', 1],
    ['RAM .data+.bss is 39,608 B of 98,304 (NoText 39,544 B;',
     'RAM .data+.bss is 39,672 B of 98,304 (Drum-Step 39,608 B; +64 B: 48 B for sequencer steps 17-64, 16 B alignment). '
     'Drum-Step: RAM .data+.bss is 39,608 B of 98,304 (NoText 39,544 B;', 1],
    ['FORM score (reference only, not a gate)</td><td><strong>596</strong> = audio IRQ 37 + USB prep 10 + synth 549, the same as NoText',
     'FORM score (reference only, not a gate)</td><td><strong>596</strong> = audio IRQ 37 + USB prep 10 + synth 549, the same as '
     'Drum-Step with the same checker and scope; the sequencer runs in the main program, outside the scored audio path. '
     'Drum-Step: 596, the same as NoText', 1],
    ['I understand this Polivoks firmware is an untested prototype: ',
     'I understand this Polivoks firmware is an untested prototype: this Seq64 build&rsquo;s 64-step sequencer was never '
     'played or seen on an FM-1, ', 1],
    ['<tr><td>This build vs NoText (Drum-Step, 22 Nov 2026)</td>', rows + '<tr><td>Drum-Step vs NoText (22 Nov 2026)</td>', 1],
  ]
}
p = here / 'flash_page_hub.json'
p.write_text(json.dumps(cfg, ensure_ascii=False, indent=1), encoding='utf-8')
sys.exit(subprocess.call([sys.executable, str(here / 'derive_flash_page.py'), str(p)]))
