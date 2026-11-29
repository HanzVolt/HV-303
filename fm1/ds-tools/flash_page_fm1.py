#!/usr/bin/env python3
# Drum-Step (22 Nov 2026): the FM-1 flash page, from the NoText page (derive_flash_page.py does the swap + checks)
import json, subprocess, sys, pathlib
here = pathlib.Path(__file__).resolve().parent
OLD_PKG = 'a1d919e59b1e72b4c109ba8bf3ecff0b7cd24185731196a75523ba2fd7960ce0'
NEW_PKG = 'c60da2eb4b9f6969670a02acedbe0a11d851a0f3a736fb600a1b9ed7cda9e88f'
OLD_APP = 'c357f414fbc89007424e39fd6645de24121e8ee0bfd8098d5da642eaded0d5fe'
NEW_APP = 'c82d431295c52e5787a17014cdf7655ee939ded93b94b88d0f9fe954a484fd77'
WHAT = ('DRUM STEP page: the 16 white keys program the USER drum pattern step by step, '
        'with a chance per hit of 100 / 75 / 50 / 25 %')
banner = ('<p class="untested">NOT YET HARDWARE-TESTED: Hans must flash and re-test this package on his real FM-1. '
          'P-Vox FM-1_7869 Drum-Step package (22 Nov 2026): the NoText build plus one new EXTRAS page, '
          '<strong>DRUM STEP / ШАГИ УДАРНЫХ</strong>, one click after DRUMS. K1 STEP picks the step (1-16); the 16 white '
          'keys (from the lowest F: kick, snare, clap, closed hat, open hat, low / mid / high tom, rim, cowbell, clave, '
          'low / mid / high conga, ride, crash) switch that voice on or off at that step; K2 CHANCE sets the last-touched '
          'hit to 100, 75, 50 or 25 %. The first edit copies the playing pattern into USER and switches PATTERN to USER. '
          'On this page the keys do not play the synth; SEL switches DRUMS on or off. The drum Drift, fills and HAT BUSY '
          'never write USER. A hit at 100 % (every hit, until CHANCE is turned) plays exactly as before. USER and its '
          'chances live in RAM only: after a power cycle PATTERN USER comes back, its steps and chances do not '
          '(FM-1 has no user-pattern store). The audio interrupt, the synth render and every second-core function '
          'disassemble identically to the NoText build. This exact package has never been flashed.</p>\n'
          '<p class="untested">NOT YET HARDWARE-TESTED: P-Vox FM-1_7869 NoText package (22 Nov 2026)')
rows = ('<tr><td>This build vs NoText (Drum-Step, 22 Nov 2026)</td><td>Host tests (normal and UBSan): <strong>29 / 29</strong> '
        'new DRUM STEP checks (white-key map, window order, cursor, SEL = DRUMS, the first edit copies the pattern and '
        'its genre into USER, OCT does not move the keys, the keys never reach the synth on the page, arp and PERFORM '
        'keys let go on the page, audition while stopped, CHANCE knob, GENERATE clears the chances, 80 step masks and '
        '8 bars with no chance set: identical and no random number drawn; 75 / 50 / 25 % kept 2,996 / 1,998 / 1,004 '
        'of 4,000; 50 % through the clock 121 / 256; MUTATE, SURPRISE, a held FILL, Drift fills and HAT BUSY FULL leave '
        'USER alone; RESTORE, LOCK, edits while playing, a pattern change still waiting for the beat). Every earlier '
        'suite passes (8 / 8 in make test and make test-san); the older D12, Drift-Full, Arp-Hold and Wander-Drift '
        'harnesses give byte-identical logs on NoText and this build. All 63 factory presets render byte-identical '
        '(64 files); 32 / 32 nav screen frames byte-identical; an 8,247-line scripted drum-hit trace (every pattern, '
        'the Drift, fills, swing, GENERATE, RESTORE, the arp) is byte-identical. The audio interrupt, polivoks_render, '
        'USB audio, MIDI in and all xf_c1_* second-core functions disassemble identically (address loads compared by '
        'symbol). The second core&rsquo;s binary differs in 45 bytes only because the drum state grew by 80 B and the '
        'variables after it moved. Nothing ran on an FM-1.</td></tr>')
cfg = {
  'parent': '/workspace/artifacts/Polivoks-Flash-Drums12-Transpose-7869-NoText.html',
  'package': '/workspace/scratch/polivoks-drumstep-fm1-20261122/pkg/Polivoks-DrumStep-FM1-20261122.fwsc',
  'out': '/workspace/artifacts/Polivoks-Flash-DrumStep-FM1-20261122.html',
  'replace': [
    [OLD_PKG, NEW_PKG, 2],
    ['a1d919e5…0ce0', 'c60da2eb…e88f', 1],
    [OLD_APP, NEW_APP, 2],
    ['c357f414…d0d5fe', 'c82d4312…84fd77', 1],
    ['APP_SIZE = 142720,', 'APP_SIZE = 144488,', 1],
    ['142,720', '144,488', 2],
    ['438,844', '437,076', 2],
    ['438844', '437076', 1],
    ['<title>Polivoks graphical NO-TEXT UI', '<title>Polivoks DRUM-STEP TEST BUILD (' + WHAT + '), graphical NO-TEXT UI', 1],
    ['<h1>Polivoks — NO-TEXT UI', '<h1>Polivoks — DRUM-STEP TEST BUILD (' + WHAT + '), NO-TEXT UI', 1],
    ['<p class="untested">NOT YET HARDWARE-TESTED: Hans must flash and re-test this package on his real FM-1. P-Vox FM-1_7869 NoText package (22 Nov 2026)', banner, 1],
    ['; 328 B smaller than the hardware-tested FM-1_7869 image, from removing the on-screen EXTRAS / ADDED / NOT ON A POLIVOKS labels only)',
     '; 1,768 B larger than the NoText build&rsquo;s 142,720 B: the DRUM STEP page, its grid, the chance roll and the '
     'page&rsquo;s words in both languages. NoText: 328 B smaller than the hardware-tested FM-1_7869 image, from removing the on-screen EXTRAS / ADDED / NOT ON A POLIVOKS labels only)', 1],
    ['RAM .data+.bss is 39,544 B of 98,304 (Merge-FM1 39,496 B).',
     'RAM .data+.bss is 39,608 B of 98,304 (NoText 39,544 B; +64 B: the chance per hit, 2 bits a step, and the last-touched voice). NoText: RAM .data+.bss is 39,544 B of 98,304 (Merge-FM1 39,496 B).', 1],
    ['FORM score (reference only, not a gate)</td><td><strong>596</strong> = audio IRQ 37 + USB prep 10 + synth 549, measured',
     'FORM score (reference only, not a gate)</td><td><strong>596</strong> = audio IRQ 37 + USB prep 10 + synth 549, the same as NoText with the same checker (target_budget.py sha 80f18ee7…e424) and scope; DRUM STEP and the chance roll run in the main program, outside the scored audio path. NoText and Drums-12: 596, measured', 1],
    ['I understand this Polivoks firmware is an untested prototype: ',
     'I understand this Polivoks firmware is an untested prototype: this Drum-Step TEST build&rsquo;s DRUM STEP page and per-hit chance (ADDED) were never played or seen on an FM-1, ', 1],
    ['<tr><td>App image</td>', rows + '<tr><td>App image</td>', 1],
  ]}
p = here / 'flash_page_fm1.json'
json.dump(cfg, open(p, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
subprocess.run([sys.executable, str(here / 'derive_flash_page.py'), str(p)], check=True)
