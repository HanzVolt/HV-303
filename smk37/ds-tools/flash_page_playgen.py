#!/usr/bin/env python3
# PLAY GEN (24 Nov 2026): the SMK-37 Elite flash page, from the NoText SMK page
# (derive_flash_page.py: package swap + counted text replacements). NOT YET HARDWARE-TESTED.
import json, subprocess, sys, pathlib
here = pathlib.Path(__file__).resolve().parent
OLD_PKG = '8dd561f35b9af7cc68ec5432b1f65b48369a24e894a7e94fa7bf28d6466b6e3d'
NEW_PKG = 'a682272541a8cf3e15c8c729ad60ad6b5e6cc46bafbe40b3e60ea36123e66c07'
OLD_APP = '15bdf15e95059ef9fee814fff332e2a567353458cb5f5560687f8bb9cf78ad90'
NEW_APP = 'be932dc2cbd192e4a9693f85a49d138306eb939dc0d46975d3dedfea3dcc06d2'
banner = (
    '<p class="untested">NOT YET HARDWARE-TESTED: this SMK-37 Elite PlayGen package (24 Nov 2026) has never been '
    'flashed to or run on any SMK-37 Elite. It is the NoText build plus a DRUM STEP K7 toggle, labelled '
    '<strong>ONPLAY</strong> / <strong>АВТО</strong>: when it is on, each PLAY writes a fresh generated drum loop '
    'into the playing copy only. Saved USER patterns, DRUM STEP chance, the PATTERN knob and PAD REC flash slots stay '
    'untouched. LOCK on GENERATE still blocks it. The NoText screens, the sound, the presets, the 64-step sequencer '
    'and key transpose behave as in NoText.</p>\n'
    '<p class="untested">NOT YET HARDWARE-TESTED: this SMK-37 Elite NoText package (23 Nov 2026)'
)
row = (
    '<tr><td>This build vs NoText (PlayGen, 24 Nov 2026)</td><td>volt.bin <strong>162,780 bytes</strong> [M] '
    '(NoText 162,408 B; +372 B: DRUM STEP K7 ONPLAY, a fresh generated loop on every PLAY written only to the playing '
    'copy); spare <strong>456,740 B</strong> [M] (NoText 457,112 B); RAM .data+.bss 44,556 B of 98,304 [M] (unchanged: '
    'the two PLAY-GEN bytes fit in existing tail padding). Limited-scope score <strong>597 [M]</strong> = 37 + 11 + 549, '
    'the same as NoText with the same checker and scope (sha 80f18ee7…e424). Host tests (make test): '
    '<strong>765 PASS, 0 FAIL</strong> (NoText 752; +13 PLAY GEN checks). make test-san: the same 765 plus '
    'test_playgen under ASan, 13 / 13 PASS, 0 FAIL, 0 warnings. All 63 factory presets render byte-identical '
    '(64 files; SMK and the tree&rsquo;s FM-1 build, and both match NoText). The 8,247-line drum trace and both '
    'synth-sequencer traces (2,489 / 2,479 lines) are byte-identical with K7 off. The tree&rsquo;s FM-1 volt.bin is '
    'byte-identical to NoText&rsquo;s FM-1 image. All 24 audio-interrupt, synth, USB and core-2 functions disassemble '
    'identically; ramtext, c1text and the loader are byte-identical. DRUM STEP keeps its 16&times;16 grid at 5 px row '
    'height; K7 lives in the footer only (EN ONPLAY 48 px, RU АВТО 32 px, no overlap). Nothing ran on an SMK-37 Elite.</td></tr>'
)
cfg = {
  'parent': '/workspace/artifacts/Polivoks-Flash-NoText-SMK37-20261123.html',
  'package': str(here.parent / 'pkg' / 'Polivoks-SMK37-Elite-PlayGen-20261124.fwsc'),
  'out': '/workspace/artifacts/Polivoks-Flash-PlayGen-SMK37-20261124.html',
  'replace': [
    [OLD_PKG, NEW_PKG, 2],
    ['8dd561f3…6b6e3d', 'a6822725…e66c07', 1],
    [OLD_APP, NEW_APP, 2],
    ['APP_SIZE = 162408,', 'APP_SIZE = 162780,', 1],
    ['Decrypted app slot starts with volt.bin 162,408 B', 'Decrypted app slot starts with volt.bin 162,780 B', 1],
    ["'Spare 457,112 B after", "'Spare 456,740 B after", 1],
    ['t.length === 457112', 't.length === 456740', 1],
    ['volt.bin <strong>162,408 bytes</strong> [M] (SHA-256 15bdf15e…78ad90)',
     'volt.bin <strong>162,780 bytes</strong> [M] (SHA-256 be932dc2…cc06d2)', 1],
    ['<strong>457,112 bytes spare</strong>', '<strong>456,740 bytes spare</strong>', 1],
    ["This build's volt.bin (162,408 B [M])", "This build's volt.bin (162,780 B [M])", 1],
    ['<title>Polivoks SMK-37 Elite NOTEXT (23 Nov 2026)',
     '<title>Polivoks SMK-37 Elite PLAYGEN (24 Nov 2026) — DRUM STEP K7 ONPLAY: a fresh loop on every PLAY, saved USER untouched — on the NOTEXT build (23 Nov 2026)', 1],
    ['<h1>Polivoks — SMK-37 Elite NOTEXT (23 Nov 2026):',
     '<h1>Polivoks — SMK-37 Elite PLAYGEN (24 Nov 2026): DRUM STEP K7 (ONPLAY / АВТО) writes a fresh generated drum loop on every PLAY into the playing copy only; saved USER patterns stay untouched. NOTEXT (23 Nov 2026):', 1],
    ['<p class="untested">NOT YET HARDWARE-TESTED: this SMK-37 Elite NoText package (23 Nov 2026)', banner, 1],
    ['untested prototype: its NoText screens were never seen on an Elite, ',
     'untested prototype: its PlayGen K7 control and the fresh-on-PLAY drum loop were never heard on an Elite, its NoText screens were never seen on an Elite, ', 1],
    ['<tr><td>This build vs Seq64 (NoText, 23 Nov 2026)</td>',
     row + '<tr><td>NoText vs Seq64 (23 Nov 2026)</td>', 1],
  ]
}
p = here / 'flash_page_playgen.json'
p.write_text(json.dumps(cfg, ensure_ascii=False, indent=1), encoding='utf-8')
sys.exit(subprocess.call([sys.executable, str(here / 'derive_flash_page.py'), str(p)]))
