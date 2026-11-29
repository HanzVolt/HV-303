#!/usr/bin/env python3
# Drum-Step (22 Nov 2026): the SMK-37 Elite flash page, from the PAD REC page (derive_flash_page.py: swap + checks)
import json, subprocess, sys, pathlib
here = pathlib.Path(__file__).resolve().parent
OLD_PKG = 'c2f2f5ae92e7884a8a63d0612e034db3e5b7bf9bee07c95c2466cc5773269e8d'
NEW_PKG = '1b20110262c0ce096ba2018f7ecdc06334ec949108c9e4ab9f0c8aa46438ff24'
OLD_APP = 'd57bc4928fa5e6da8498e9a22b3c624dd1c96e989acebf45d02e03c93383b49a'
NEW_APP = '850e5857d5af7bc4cb58a0afef3bc1f5768afea17b62c8ecf194c954d1a42082'
banner = ('<p class="untested">NOT YET HARDWARE-TESTED: this SMK-37 Elite Drum-Step package (22 Nov 2026) has never been '
          'flashed to or run on any SMK-37 Elite. It is the PAD REC build plus one new EXTRAS page, <strong>DRUM STEP / '
          'ШАГИ УДАРНЫХ</strong>, one click after DRUMS (PAD REC is now one click further, after DRUM STEP). K5 STEP picks '
          'the step (1-16); the white keys from F3 to G5 (the FM-1&rsquo;s 16 white keys, the same keys PERFORM uses: kick, snare, '
          'clap, closed hat, open hat, low / mid / high tom, rim, cowbell, clave, low / mid / high conga, ride, crash) switch '
          'that voice on or off at that step; K6 CHANCE sets the last-touched hit to 100, 75, 50 or 25 %. The other keys, '
          'the black keys and C3-E3 / G#5-C6, do nothing on the page, and no key plays the synth there. The first edit copies the '
          'playing pattern into USER; PAD REC&rsquo;s working groove follows each DRUM STEP edit, so PAD REC SAVE stores it. '
          'Pad STEP mode on PAD REC is unchanged. The chances are RAM only: PAD REC SAVE stores the hits, not the chances '
          '(the 408-byte slot format is unchanged). The drum Drift, fills and HAT BUSY never write USER; a hit at 100 % '
          'plays exactly as before. The audio interrupt, the synth render and every second-core function disassemble '
          'identically to the PAD REC build.</p>\n<p class="untested">HARDWARE FLASH UNTESTED')
row = ('<tr><td>This build vs PAD REC (Drum-Step, 22 Nov 2026)</td><td>volt.bin <strong>162,336 bytes</strong> [M] '
       '(PAD REC 160,304 B; +2,032 B: the DRUM STEP page, its grid, the chance roll, the Elite key map and the page&rsquo;s '
       'words in both languages); spare <strong>457,184 B</strong> [M] (PAD REC 459,216 B); RAM .data+.bss 44,524 B of '
       '98,304 [M] (PAD REC 44,428 B; +96 B: the chance per hit, 2 bits a step, the last-touched voice, alignment). '
       'Limited-scope score <strong>597 [M]</strong> = 37 + 11 + 549, the same as PAD REC with the same checker. The audio '
       'interrupt, polivoks_render, USB audio, MIDI in and all xf_c1_* second-core functions disassemble identically '
       '(address loads compared by symbol); the Felucca loader ota.bin is byte-identical. Host tests (normal and UBSan): '
       'every suite passes, 731 checks each (PAD REC 696; +34 new DRUM STEP checks on the Elite keys, including PAD REC '
       'following an edit, its pad STEP mode and CLEAR resetting the chance, SAVE / LOAD; +1 test_padrec order check: '
       'DRUMS, DRUM STEP, PAD REC). All 63 factory presets render byte-identical (SMK and the tree&rsquo;s FM-1 build, 64 '
       'files each); 32 / 32 nav frames, the FILTER / AMP / generator pages and the PAD REC page are byte-identical; an '
       '8,247-line scripted drum-hit trace is byte-identical. The FM-1 volt.bin of this tree now also has DRUM STEP, so '
       'it is no longer the 8a88186c… image; it is not part of this package. Nothing ran on an SMK-37 Elite.</td></tr>')
cfg = {
  'parent': '/workspace/artifacts/Polivoks-SMK37-Elite-PadRec-Flash-20261122.html',
  'package': '/workspace/scratch/polivoks-drumstep-smk37-20261122/pkg/Polivoks-SMK37-Elite-DrumStep-20261122.fwsc',
  'out': '/workspace/artifacts/Polivoks-Flash-DrumStep-SMK37-20261122.html',
  'replace': [
    [OLD_PKG, NEW_PKG, 2],
    ['c2f2f5ae…3269e8d', '1b201102…438ff24', 1],
    [OLD_APP, NEW_APP, 2],
    ['d57bc492…83b49a', '850e5857…a42082', 1],
    ['APP_SIZE = 160304,', 'APP_SIZE = 162336,', 1],
    ['160,304', '162,336', 4],
    ['459,216', '457,184', 3],
    ['459216', '457184', 1],
    ['<title>Polivoks SMK-37 Elite pad-record (22 Nov 2026) — 16-pad drum record,',
     '<title>Polivoks SMK-37 Elite DRUM STEP (22 Nov 2026) — white-key drum step page with per-hit chance, on the pad-record build — 16-pad drum record,', 1],
    ['<h1>Polivoks — SMK-37 Elite PAD REC (22 Nov 2026):',
     '<h1>Polivoks — SMK-37 Elite DRUM STEP (22 Nov 2026): the white keys program the USER drum pattern step by step, with a chance per hit of 100 / 75 / 50 / 25 %, on the PAD REC build. PAD REC (22 Nov 2026):', 1],
    ['<p class="untested">HARDWARE FLASH UNTESTED', banner, 1],
    ['<strong>PAD REC</strong>, sits one click of K2 after DRUMS.',
     '<strong>PAD REC</strong>, sits one click of K2 after DRUMS (Drum-Step: now one click after DRUM STEP, two after DRUMS).', 1],
    ['The FM-1 <code>volt.bin</code> in the same tree is byte-identical to 8a88186c…d145e1 (142,964 B, score 596 [M]). SMK volt.bin is 162,336 B [M], spare 457,184 B [M].',
     'PAD REC: the FM-1 <code>volt.bin</code> in that tree was byte-identical to 8a88186c…d145e1 (142,964 B, score 596 [M]); SMK volt.bin was 160,304 B [M], spare 459,216 B [M]. Drum-Step: SMK volt.bin is 162,336 B [M], spare 457,184 B [M].', 1],
    ['I understand this Polivoks SMK-37 Elite firmware is an untested prototype: ',
     'I understand this Polivoks SMK-37 Elite firmware is an untested prototype: its DRUM STEP page and per-hit chance (ADDED) were never played or seen on an Elite, ', 1],
    ['<tr><td>App image</td>', row + '<tr><td>App image</td>', 1],
  ]}
p = here / 'flash_page_smk.json'
json.dump(cfg, open(p, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
subprocess.run([sys.executable, str(here / 'derive_flash_page.py'), str(p)], check=True)
