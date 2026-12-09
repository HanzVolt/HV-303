#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Streamlined HV-303 flash page (v2.2-3030; the TCM-18 v2.0 template, text updated for v2.2: sections, LIVE, RADIO, PAD DUCK), one page per device, never combined.

The standard page of the same version (tools-release/make_flash_page_tb303.py output, read only) is the parent. Everything from
<script id="production-libraries"> to the end of the file (production libraries, the embedded .fwsc, the helper with the
OTA protocol and the 24 simulations (v2.2.11: + the loader-window check), the progress spinner script on the FM-1) is copied byte for byte, except ONE UI
label string in the helper (the button text after the MIDI permission step: 'FLASH SELECTED TARGET'), which is counted and asserted.
Only the head (CSP gets font-src data:), the CSS and the visible markup change.

Layout and flow follow the P-Vox Soviet flash page (hero header, what's-new ribbon, two numbered cards, collapsed
Details, licence footer; /workspace/artifacts/pvox-flashpage-soviet-20261202) and the HV-GTAR page (version badge,
panel-knob strip, 80s hero; guitar-fw tools/flash_theme). Fonts: Bungee and Barlow Condensed (SIL OFL 1.1, subset).

usage: TB303_VER=2.2-3030 make_flash_page_streamlined.py fm1|smk37 PARENT_STANDARD.html OUT.html"""
import base64, hashlib, html, re, sys
from pathlib import Path

board, parent, out = sys.argv[1:4]
HERE = Path(__file__).resolve().parent
FONTS = HERE / "flash_fonts"
b64 = lambda n: base64.b64encode((FONTS / n).read_bytes()).decode()
s = open(parent, encoding="utf-8").read()

# ---------------------------------------------------------------- what is kept byte for byte
k = s.index('<script id="production-libraries">')
tail = s[k:]
OLD_LABEL = "$('flash').textContent='FLASH TB-303 — CONFIRM TARGET';"
NEW_LABEL = "$('flash').textContent='FLASH SELECTED TARGET';"
assert tail.count(OLD_LABEL) == 1
tail = tail.replace(OLD_LABEL, NEW_LABEL)
assert tail.count("FLASH TB-303") == 0

def const(name):
    m = re.search(r"const " + name + r" = '?([^',;]+)'?", tail); assert m, name; return m.group(1)
PKG_SHA, APP_SHA, IDENT = const("EXPECTED_SHA"), const("APP_SHA"), const("EXPECTED_PRODUCT")
PKG_SIZE = int(re.search(r"const EXPECTED_SIZE = (\d+)", tail).group(1))
APP_SIZE = int(re.search(r"const APP_SIZE = (\d+)", tail).group(1))
APP_SLOT = int(re.search(r"APP_SLOT = (\d+)", tail).group(1))
m = re.search(r"data:application/octet-stream;base64,([A-Za-z0-9+/=]{1000,})", tail)
assert hashlib.sha256(base64.b64decode(m.group(1))).hexdigest() == PKG_SHA

# pieces of the parent's text reused as they are
steps_ol = re.search(r"<ol><li>Use desktop.*?</ol>", s, re.S).group(0)
prov = re.search(r"<details><summary>Production library provenance.*?</details>", s, re.S).group(0)
pkg_name = re.search(r"<strong>(TB303-[^<]+\.fwsc)</strong>", s).group(1)

DEV = {"fm1": "FM-1", "smk37": "SMK-37 Elite"}[board]
import os
VER = os.environ.get("TB303_VER", "2.2-3030")
SPARE = APP_SLOT - APP_SIZE
store = {"fm1": "one 4 KiB flash sector, blob 2 at 0xF6000 (SAVE pressed twice, plus blob 3 for the v2.2.9 SH-101 settings at 0xF7000; v2.2.8: also once about 2 bars after RADIO stops, only if the RADIO MIX levels were changed, never while RADIO plays; nothing is written otherwise)",
         "smk37": "one 4 KiB flash sector, blob 2 at 0xA0000 of the SMK store, plus blob 3 at 0xA1000 for the v2.2.9 SH-101 settings (SAVE pressed twice; v2.2.8: also once about 2 bars after RADIO stops, only if the RADIO MIX levels were changed, never while RADIO plays), and the platform's SMK owner-tag check at boot (family VOLT: data of other VOLT-family firmware is not cleared)"}[board]
if board == "fm1":
    caution = "<b>SPARE FM-1 ONLY.</b> Flashing replaces the firmware. Save a backup first."
    plug = "Plug the FM-1 into your computer with a USB <b>data</b> cable (no hub) and leave it switched on. Close DAWs and other MIDI apps."
    pick = "Pick your FM-1 in the list, press the button again, and keep the cable plugged in until the button says <b>COMPLETED</b>."
    ack = "I am using my <b>spare</b> FM-1."
    sk = ""
else:
    caution = "<b>SPARE SMK-37 ELITE ONLY.</b> Flashing replaces the firmware. Take a full 1&nbsp;MiB flash backup first."
    plug = "Plug the SMK-37 Elite into your computer with a USB <b>data</b> cable (no hub) and leave it switched on. Close DAWs and other MIDI apps. Unplug any FM-1 or SMK-37 Pro."
    pick = "Pick your SMK-37 Elite in the list, press the button again, and keep the cable plugged in until the button says <b>COMPLETED</b>."
    ack = "I am using my <b>spare</b> SMK-37 Elite."
chip_pkg = f"{pkg_name} &middot; {PKG_SIZE:,} B"

# ---------------------------------------------------------------- CSS
CSS = r'''
@font-face{font-family:HVDisplay;src:url(data:font/woff;base64,@@BUNGEE@@) format("woff");font-weight:400;font-style:normal;font-display:block}
@font-face{font-family:HVLabel;src:url(data:font/woff;base64,@@BARLOW@@) format("woff");font-weight:700;font-style:normal;font-display:block}
@font-face{font-family:HVLabel;src:url(data:font/woff;base64,@@BARLOWI@@) format("woff");font-weight:700;font-style:italic;font-display:block}
:root{--ink:#0a0612;--panel:rgba(20,11,36,.86);--acid:#d4ff3a;--acid2:#8fbf10;--orange:#ff7a1a;--orange2:#c24f00;--pink:#ff2d95;--cream:#f4efe3;--dim:#b9b0c9;--silver:#c9ccd4;--ok:#9be39b;--bad:#ff8a7a}
*{box-sizing:border-box}
[hidden]{display:none!important}
html{background:#0a0612}
body{margin:0;color:var(--cream);font:15px/1.4 system-ui,"Segoe UI",Roboto,Arial,sans-serif;min-height:100vh;
 background:radial-gradient(900px 480px at 88% -6%,rgba(255,45,149,.20),transparent 70%),radial-gradient(800px 520px at 0% 22%,rgba(212,255,58,.10),transparent 70%),linear-gradient(180deg,#120a24,#0a0612 45%,#0a0612)}
.page{max-width:1240px;margin:0 auto;padding:12px 22px 10px}
h1,h2,h3{margin:0}
.disp{font-family:HVDisplay,Impact,"Arial Black",sans-serif;font-weight:400;text-transform:uppercase}
.lab{font-family:HVLabel,"Arial Narrow","Roboto Condensed",Impact,sans-serif;font-weight:700;letter-spacing:.14em;text-transform:uppercase}
/* header */
.hdr{position:relative;display:flex;align-items:center;gap:24px;min-height:86px;padding:8px 26px;overflow:hidden;border:3px solid var(--acid);background:linear-gradient(100deg,#2a0c3d 0,#1a0a2e 60%,#0e0818 100%);box-shadow:0 6px 0 #000}
.hdr::before{content:"";position:absolute;left:-30px;top:-30px;bottom:-30px;width:150px;transform:skewX(-24deg);background:linear-gradient(90deg,var(--pink) 0 34%,transparent 34% 44%,var(--orange) 44% 56%,transparent 56% 66%,var(--acid) 66% 74%,transparent 74%);opacity:.9}
.hdr>*{position:relative;z-index:1}
.hl{margin-left:120px}
.by{font:700 13px/1 HVLabel,sans-serif;letter-spacing:.42em;color:var(--dim);text-transform:uppercase}
.by span{color:var(--pink)}
.logo{font:400 50px/1 HVDisplay,Impact,sans-serif;letter-spacing:.01em;transform:skewX(-8deg);transform-origin:left bottom;margin:4px 0 2px;color:var(--cream);text-shadow:3px 3px 0 #000,0 0 18px rgba(255,45,149,.55)}
.logo .dash{color:var(--orange)}
.tag{font:700 17px/1.1 HVLabel,sans-serif;letter-spacing:.3em;color:var(--acid);text-transform:uppercase}
.board{margin-left:auto;text-align:right}
.board .b1{font:400 26px/1 HVDisplay,Impact,sans-serif;color:var(--cream);text-shadow:3px 3px 0 #000;text-transform:uppercase}
.board .b2{display:inline-block;margin:8px 0 6px;padding:3px 14px;background:var(--acid);color:var(--ink);font:400 19px/1.2 HVDisplay,Impact,sans-serif;transform:skew(-8deg);box-shadow:3px 3px 0 #000}
.board .b2 span{display:inline-block;transform:skew(8deg)}
.board .b3{display:block;font:700 12px/1 HVLabel,sans-serif;letter-spacing:.2em;color:var(--dim);text-transform:uppercase}
/* the 303 faceplate strip */
.face{display:flex;justify-content:center;gap:46px;align-items:flex-start;height:40px;padding:4px 12px 0;border:3px solid var(--acid);border-top:0;margin:0 0 0;background:linear-gradient(180deg,#d9dce3,#9aa0ad);box-shadow:0 5px 0 #000}
.knob{position:relative;flex:none;width:20px;height:20px;border-radius:50%;background:radial-gradient(circle at 36% 30%,#fff,#9ba0ad 45%,#2a2d3b 100%);box-shadow:0 2px 0 #0007,0 0 0 2px #1b1d28}
.knob::after{content:"";position:absolute;left:50%;top:2px;width:3px;height:8px;margin-left:-1.5px;background:var(--orange);border-radius:2px;transform-origin:50% 8px;transform:rotate(var(--r,0deg))}
.knob em{position:absolute;top:23px;left:50%;transform:translateX(-50%);font:700 9px/1 HVLabel,sans-serif;letter-spacing:.16em;font-style:normal;color:#2a1a08;white-space:nowrap}
/* ribbon */
.ribbon{display:flex;align-items:center;gap:14px;margin:12px 0 10px;padding:4px 16px;background:#000;border-left:10px solid var(--pink);border-right:10px solid var(--acid);font-size:14px}
.ribbon b{font:700 13px/1 HVLabel,sans-serif;letter-spacing:.2em;color:var(--acid);white-space:nowrap}
.ribbon .r2{margin-left:auto;font:700 13px/1 HVLabel,sans-serif;letter-spacing:.2em;color:var(--orange);white-space:nowrap}
/* cards */
.cards{display:grid;grid-template-columns:minmax(380px,5fr) minmax(480px,6fr);gap:18px;align-items:start}
.card{background:var(--panel);border:3px solid var(--acid);box-shadow:6px 6px 0 #000;padding:12px 16px 12px}
.card.c2{border-color:var(--orange)}
.ch{display:flex;align-items:center;gap:12px;margin:0 0 8px}
.num{flex:none;width:38px;height:38px;display:grid;place-items:center;background:var(--pink);color:#fff;font:400 22px/1 HVDisplay,Impact,sans-serif;box-shadow:3px 3px 0 #000;border:2px solid var(--cream);transform:skew(-8deg)}
.card.c2 .num{background:var(--orange);color:var(--ink)}
.ch h2{font:400 22px/1 HVDisplay,Impact,sans-serif;text-transform:uppercase;color:var(--cream)}
.ch .sub{margin-left:auto;align-self:flex-start;margin-top:4px;font:700 12px/1 HVLabel,sans-serif;letter-spacing:.2em;color:var(--acid);text-transform:uppercase}
.card.c2 .ch .sub{color:var(--orange)}
.caution{margin:0 0 10px;padding:9px 12px 9px 14px;color:var(--ink);font-size:13.5px;font-weight:600;line-height:1.35;background:repeating-linear-gradient(135deg,var(--acid) 0 14px,#e6ff7a 14px 28px);border:2px solid #000}
.steps{list-style:none;margin:0 0 10px;padding:0;counter-reset:s}
.steps li{counter-increment:s;position:relative;padding:2px 0 2px 40px;min-height:30px;font-size:14px;line-height:1.35}
.steps li::before{content:counter(s);position:absolute;left:0;top:2px;width:28px;height:28px;display:grid;place-items:center;background:var(--cream);color:#3a0f4a;font:400 16px/1 HVDisplay,Impact,sans-serif;transform:rotate(-4deg);box-shadow:2px 2px 0 var(--pink)}
.ackl{display:flex;align-items:center;gap:12px;margin:0 0 6px;padding:8px 12px;background:rgba(244,239,227,.08);border:2px solid var(--dim);cursor:pointer;font-size:15px}
.ackl input{flex:none;width:22px;height:22px;accent-color:var(--pink);margin:0}
label#target-label{display:block;margin:8px 0 0;font-size:13px;color:var(--dim)}
select{font:inherit;color:var(--cream);background:#1a0f2c;border:2px solid var(--dim);padding:6px 8px;border-radius:0}
label#target-label select{width:100%;margin-top:4px;padding:10px;font-size:15px}
button{font-family:HVDisplay,Impact,"Arial Black",sans-serif;text-transform:uppercase;letter-spacing:.02em;cursor:pointer;border:0;border-radius:0}
button:disabled{opacity:.42;cursor:not-allowed}
#flash{display:block;width:100%;margin:8px 0 8px;padding:14px 10px;font-size:22px;line-height:1.1;color:#fff;background:var(--pink);border:3px solid var(--cream);box-shadow:6px 6px 0 #000;transition:transform .08s,box-shadow .08s}
#flash:not(:disabled):hover{background:#ff4aa6;transform:translate(-2px,-2px);box-shadow:8px 8px 0 #000}
#flash:not(:disabled):active{transform:translate(4px,4px);box-shadow:2px 2px 0 #000}
progress{display:block;width:100%;height:16px;-webkit-appearance:none;appearance:none;border:2px solid var(--dim);background:#1a0f2c}
progress::-webkit-progress-bar{background:#1a0f2c}
progress::-webkit-progress-value{background:repeating-linear-gradient(135deg,var(--acid) 0 10px,#aacf1c 10px 20px)}
progress::-moz-progress-bar{background:var(--acid)}
progress:indeterminate::-webkit-progress-bar{background:repeating-linear-gradient(135deg,var(--orange) 0 10px,#7a3000 10px 20px);background-size:28px 28px;animation:barber .7s linear infinite}
@keyframes barber{to{background-position:28px 0}}
#status{margin:8px 0 0;font-size:14px;font-weight:600;color:var(--cream)}
#env{margin:4px 0 0;font-size:11.5px;color:var(--dim)}
#simsum{margin:6px 0 0;font-size:12.5px;color:var(--ok)}
pre{margin:8px 0 0;white-space:pre-wrap;overflow-wrap:anywhere;background:rgba(0,0,0,.55);border:1px solid #fff3;padding:8px 10px;font:12px/1.35 ui-monospace,Menlo,Consolas,monospace;color:var(--dim);max-height:58px;overflow:auto}
pre:empty{display:none}
.knobspin-wrap{display:none;justify-content:center;align-items:center;margin:4px 0 8px;pointer-events:none}
.knobspin-wrap.trefoil-on{display:flex}
#trefoil{width:84px;height:84px;overflow:visible;transform-origin:center center;transform-box:fill-box;will-change:transform;filter:drop-shadow(0 0 6px #ff7a1a99) drop-shadow(0 0 16px #ff2d9588)}
/* build card */
.chips{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin:0 0 12px}
.chip{background:rgba(255,255,255,.05);border:1px solid #fff2;border-left:4px solid var(--acid);padding:6px 10px;min-width:0}
.chip span{display:block;font:700 11px/1.2 HVLabel,sans-serif;letter-spacing:.24em;color:var(--dim);text-transform:uppercase}
.chip b{display:block;font:700 16px/1.25 HVLabel,sans-serif;letter-spacing:.04em;color:#fff;overflow-wrap:anywhere}
.chip.hot{border-left-color:var(--orange)}.chip.hot b{color:#ffb070}
.tiles{display:grid;grid-template-columns:1fr 1fr;gap:8px}
.tile{background:rgba(255,255,255,.04);border:2px solid #ffffff22;padding:8px 11px 9px}
.tile h3{font:400 14px/1.1 HVDisplay,Impact,sans-serif;text-transform:uppercase;color:var(--orange);margin:0 0 4px;letter-spacing:.02em}
.tile p{margin:0;font-size:13px;line-height:1.38;color:var(--cream)}
.tile.new{border-color:var(--pink)}.tile.new h3{color:var(--pink)}
.fine{margin:10px 0 0;font-size:12px;color:var(--dim)}
/* details + footer */
.foot{margin:16px 0 8px;font-size:11.5px;color:var(--dim);text-align:center}
.foot b{color:var(--acid)}
details#hv-details{margin:16px 0 4px;background:rgba(8,4,14,.94);border:3px solid var(--dim);box-shadow:5px 5px 0 #000}
details#hv-details>summary{cursor:pointer;list-style:none;padding:12px 18px;font:400 17px/1.2 HVDisplay,Impact,sans-serif;text-transform:uppercase;letter-spacing:.03em;color:var(--cream);background:linear-gradient(90deg,#3a0f4a,rgba(10,4,14,.2))}
details#hv-details>summary::-webkit-details-marker{display:none}
details#hv-details>summary::before{content:"\25B6";display:inline-block;margin-right:12px;color:var(--acid);transition:transform .15s}
details#hv-details[open]>summary::before{transform:rotate(90deg)}
details#hv-details>summary small{font:12px system-ui,sans-serif;text-transform:none;letter-spacing:0;color:var(--dim);margin-left:10px}
.dbody{padding:6px 20px 20px;font-size:13.5px;overflow-wrap:anywhere}
.dbody h2{margin:22px 0 8px;font:400 15px/1.2 HVDisplay,Impact,sans-serif;text-transform:uppercase;color:var(--acid)}
.dbody .banner{background:#3b0b27;border:2px solid var(--pink);color:var(--cream);font-size:13.5px;font-weight:600;padding:10px 12px;margin:8px 0}
.dbody .warning{border:2px solid var(--acid);padding:10px 12px}
.dbody table.facts{border-collapse:collapse;width:100%}
.dbody table.facts td{border-top:1px solid #fff2;padding:6px 6px;vertical-align:top}
.dbody table.facts td:first-child{width:150px;font:700 13px/1.3 HVLabel,sans-serif;letter-spacing:.12em;text-transform:uppercase;color:var(--orange)}
.dbody ol{padding-left:22px}
.dbody ol#sims{font-size:12.5px}.dbody li.pass{color:var(--ok)}.dbody li.fail{color:var(--bad)}
.dbody details{margin-top:14px}.dbody details summary{cursor:pointer;color:var(--acid)}
.dbody pre{max-height:320px}
@media (max-width:900px){.cards{grid-template-columns:1fr}.hl{margin-left:70px}.face{gap:20px}.logo{font-size:44px}.board .b1{font-size:20px}}
'''
CSS = CSS.replace("@@BUNGEE@@", b64("bungee-subset.woff")).replace("@@BARLOW@@", b64("barlow-condensed-bold-subset.woff")).replace("@@BARLOWI@@", b64("barlow-condensed-bolditalic-subset.woff"))

# ---------------------------------------------------------------- markup
KNOBS = [("TUNING", -60), ("CUT OFF", 35), ("RESONANCE", 80), ("ENV MOD", -20), ("DECAY", 20), ("ACCENT", -75)]
face = '<div class="face" aria-hidden="true">' + "".join(f'<span class="knob" style="--r:{r}deg"><em>{n}</em></span>' for n, r in KNOBS) + '</div>'

SPIN = ('<svg id="trefoil" viewBox="0 0 120 120" role="img" aria-label="A 303 knob, spinning while the update is written">'
        '<defs><radialGradient id="kg" cx="38%" cy="30%" r="75%"><stop offset="0" stop-color="#ffffff"/><stop offset=".45" stop-color="#a3a8b6"/><stop offset="1" stop-color="#2a2d3b"/></radialGradient></defs>'
        '<circle cx="60" cy="60" r="56" fill="#0a0612" stroke="#d4ff3a" stroke-width="3"/>'
        '<g stroke="#ff7a1a" stroke-width="2" stroke-linecap="round">'
        + "".join(f'<line x1="{60+50*__import__("math").cos(a*0.5236):.2f}" y1="{60+50*__import__("math").sin(a*0.5236):.2f}" x2="{60+55*__import__("math").cos(a*0.5236):.2f}" y2="{60+55*__import__("math").sin(a*0.5236):.2f}"/>' for a in range(12)) +
        '</g><circle cx="60" cy="60" r="38" fill="url(#kg)" stroke="#1b1d28" stroke-width="3"/>'
        '<rect x="57" y="26" width="6" height="26" rx="3" fill="#ff7a1a"/><circle cx="60" cy="60" r="8" fill="#1b1d28"/></svg>')
spin = ('<div id="trefoil-wrap" class="knobspin-wrap" hidden aria-hidden="true">' + SPIN + '</div>') if board == "fm1" else ""

if board == "fm1":
    BT = dict(snd="HOME", pat="SEQ", drm="EDIT", pad="ARP", fx="FX", seq="ENV", setup="LFO", k1="K1", k2="K2", k3="K3", k4="K4", sel="SEL")
else:
    BT = dict(snd="PATCH", pat="SEQ", drm="PARA", pad="ARP", fx="FX", seq="CHORD", setup="NOTE REPEAT", k1="K5", k2="K6", k3="K7", k4="K8", sel="SCALE")
NEW_RIBBON = (f"One button per part: {BT['snd']} the 303 sound, {BT['pat']} its pattern, {BT['drm']} drums, {BT['pad']} GHOST, {BT['fx']} effects. "
              f"LIVE (hold GLO): mute, throw, break and drop. RADIO: the box plays its own acid show. PAD DUCK, a louder GHOST top. 2.2.5: clearer page names with a hint on every page, SEQ opens NEW MELODY, and GOA joins RADIO. 2.2.8: RADIO MIX, press FX while RADIO plays and the four knobs ({'K1-K4' if board == 'fm1' else 'K5-K8'}) set DRUMS, 303, PAD and KICK DRIVE, and RADIO's snare rolls only come as the build into a drop or a short fill at a phrase end; 2.2.7: in RADIO the drums sit up front and every song gets its own kick; KICK DRIVE (SWING+FILL {'K4' if board == 'fm1' else 'K8'}) darkens and thickens the kick in normal play, 0 = the clean kick.")
if board == "fm1":
    GHOST_TILE = "A generative pad that listens to the 303 and picks its own chords. 4 pages: PAD PLAY, PAD RHYTHM, PAD MELODY, PAD TONE. SEL on PAD RHYTHM freezes it. Off until you turn it on."
    GHOST_RIBBON = "(2.1:) GHOST replaces the SCENES pad: a generative pad that listens to the 303. 4 pages, FREEZE on SEL. Off until you turn it on."
    GHOST_ROW = ('<tr><td>GHOST (v2.1)</td><td>Replaces the SCENES pad. ARP &rarr; PAD PLAY 1/4 (LEVEL, MOOD, FOLLOW, COLOR), PAD RHYTHM 2/4 (EVERY, VOICES, SPREAD, LOOPS; '
                 'SEL = FREEZE), PAD MELODY 3/4 (LINE, LOCK, LENGTH, PULSE; SEL = new seed), PAD TONE 4/4 (TONE, SHAPE, MOTION, TIDE; SEL = mutate). Up to 8 voices of 2 oscillators; '
                 'chords picked from what the 303 is about to play, voiced with the least movement. Off by default. Runs on core 1 after the drums, mixed on core 0.</td></tr>')
else:
    GHOST_TILE = "A generative pad that listens to the 303 and picks its own chords. 6 pages: PAD PLAY, PAD RHYTHM, PAD MELODY, PAD TONE, PAD SPACE (ensemble, grain freeze, MIDI out) and PAD SCENES (A/B morph). Off until you turn it on."
    GHOST_RIBBON = "(2.1:) GHOST replaces the SCENES pad: a generative pad that listens to the 303, with ensemble, grain freeze, A/B scenes and MIDI out. Off until you turn it on."
    GHOST_ROW = ('<tr><td>GHOST (v2.1)</td><td>Replaces the SCENES pad. ARP &rarr; PAD PLAY 1/6 (LEVEL, MOOD, FOLLOW, COLOR), PAD RHYTHM 2/6 (EVERY, VOICES, SPREAD, LOOPS; '
                 'SEL = FREEZE), PAD MELODY 3/6 (LINE, LOCK, LENGTH, PULSE; SEL = new seed), PAD TONE 4/6 (TONE, SHAPE, MOTION, TIDE; SEL = mutate), PAD SPACE 5/6 '
                 '(ENSEMBLE, GRAIN, MIDI OUT channel; SEL = FREEZE), PAD SCENES 6/6 (EDIT A/B, MORPH; SEL copies the scene). Up to 8 voices of 2 oscillators. MIDI out sends the chords as notes on USB MIDI. '
                 'Off by default. Runs on core 1 after the drums, mixed on core 0.</td></tr>')
def tile(h, p, new=False): return f'<div class="tile{" new" if new else ""}"><h3>{h}</h3><p>{p}</p></div>'
tiles = "".join([
    tile("303 voice", "Saw + square core, 24&nbsp;dB diode ladder, MEG / VEG, accent and slide. ORIGINAL or DEVILFISH, with a BASS control that gives back the low end."),
    tile("Sequencer", "16 patterns with NOTE / TIE / REST, a random acid generator, EVOLVE, and MIDI clock follow (INT / EXT / AUTO)."),
    tile("Drums", f"8 lanes, ACID / HOUSE / TECHNO / TRANCE, 48 factory + 16 USER patterns. 26 of Hanz Volt&rsquo;s own 808 / 909 recordings."),
    tile("LIVE &middot; new in 2.2", f"Hold GLO: {BT['snd']}, {BT['drm']} and {BT['pad']} mute the 303, drums and GHOST; hold {BT['fx']} to throw delay and reverb; {BT['pat']} for break, build and drop; {BT['k1']}-{BT['k4']} on two layers; SELECT sets the tempo.", True),
    tile("RADIO &middot; new in 2.2", f"OCT&minus; then OCT+: the box plays an endless acid show of its own, built like house tracks (fills on phrase ends, builds, drops). {BT['k1']} = INTENSITY, {BT['k2']} KEY, {BT['k3']} SCALE, {BT['k4']} a new pad; {BT['pat']} = next track. 2.2.5: a fifth style, GOA (143&ndash;146 BPM, PHRYGIAN or ACID, rolling 303, 16-bar filter rides), drawn with ACID, HOUSE, TECHNO and TRANCE. 2.2.4: a calm pad under the 303, and the robot DJ on screen plays along in poses drawn from his picture. Your patterns are never overwritten.", True),
    tile("GHOST", GHOST_TILE + " 2.2: up to +9&nbsp;dB louder at the top of LEVEL, and PAD DUCK tucks it under the 303."),
    tile("Delay", "On the 303 only, tempo-synced (1/16 to 1/2, with triplets and dotted). FEEDBACK, MIX, TONE."),
    tile("Reverb", "SIZE and DECAY, with a separate send for the 303 and for GHOST. The drums stay dry."),
    tile("303 EQ", "10 bands, 31&nbsp;Hz to 16&nbsp;kHz, &plusmn;12&nbsp;dB, right after the 303 and before the effects. Has an on/off switch that keeps your settings."),
    tile("Screen &amp; saves", "The HV-303 panel with big knobs, the 303 pattern row and a KEY plate when transposed; P1* means unsaved changes. SAVE (pressed twice) keeps your settings; older saves load."),
])
chips = (f'<div class="chip"><span>Identity</span><b>{IDENT}</b></div>'
         f'<div class="chip"><span>Package</span><b>{chip_pkg}</b></div>'
         f'<div class="chip"><span>App</span><b>{APP_SIZE:,} of {APP_SLOT:,} B</b></div>'
         f'<div class="chip hot"><span>Hardware</span><b>v{VER.split("-")[0]}: not yet confirmed on {"an " if board=="fm1" else "an "}{DEV}</b></div>')

HW_LINE = ("HV-303 has run on Hans&rsquo;s own FM-1 since v1.8; each release is played on hardware before it is published." if board == "fm1" else
           "Each HV-303 release is played on hardware by Hans before it is published.")
facts = (f'<table class="facts">'
 f'<tr><td>Package</td><td><strong>{html.escape(pkg_name)}</strong>, {PKG_SIZE:,} bytes, SHA-256 {PKG_SHA[:8]}…{PKG_SHA[-4:]} (full: <small>{PKG_SHA}</small>), identity <strong>{IDENT}</strong>, the platform&rsquo;s update loader unchanged.</td></tr>'
 f'<tr><td>App</td><td>volt.bin {APP_SIZE:,} B of the {APP_SLOT:,} B app slot ({SPARE:,} B spare), SHA-256 {APP_SHA[:8]}…{APP_SHA[-6:]}.</td></tr>'
 f'<tr><td>303 voice</td><td>One TB-303 voice modelled from the service notes and the circuit reference: saw core + Q8 square, 24 dB diode ladder (C18 ratio), MEG / VEG, BA662 VCA, accent (R119/C36 path, C13 sweep), slide (C35 RC), ORIGINAL / DEVILFISH toggle (GLO), BASS (resonance bass compensation, on/off, saved).</td></tr>'
 f'<tr><td>Sequencer</td><td>16 patterns with NOTE / TIE / REST, random acid generator, EVOLVE, and MIDI clock follow (24 PPQN, Start / Continue / Stop / Song Position Pointer; CLOCK INT / EXT / AUTO, default AUTO). Cubase set-up is in docs/CONTROLS.md.</td></tr>'
 f'<tr><td>Drums</td><td>An 8-lane drum lane (ACID / HOUSE / TECHNO / TRANCE, 48 factory patterns, 16 USER patterns). The drum sounds are 26 of Hanz Volt&rsquo;s own Roland TR-808 / TR-909 recordings, built into the firmware (this page does not load or replace sounds).</td></tr>'
 f'{GHOST_ROW}'
 f'<tr><td>Sections (v2.2)</td><td>One button per part: {BT["snd"]} 303 FILTER, 303 TONE, DF GRIT, DF DECAYS, BASS+MODEL (1/5&ndash;5/5), {BT["pat"]} 303 PATTERN (NEW MELODY, MELODY FEEL, EVOLVE, EDIT NOTES), {BT["drm"]} drums (BEAT 1/8 &hellip; DRUM SOUND 8/8), {BT["pad"]} GHOST pad, {BT["fx"]} FX (DELAY, REVERB, EQ LOW / MID / HIGH; {BT["sel"]} = on/off with the amounts kept), {BT["seq"]} TEMPO+PATTERN, {BT["setup"]} SETUP and SYSTEM INFO. PLAY, REC, SAVE, PRESETS, ALGORITHM, OCT and the keys are unchanged.</td></tr>'
 f'<tr><td>LIVE (v2.2)</td><td>GLO tapped = ORIGINAL / DEVILFISH (on release); held 0.45 s = LIVE on / off. In LIVE: {BT["snd"]} / {BT["drm"]} / {BT["pad"]} mute the 303 / drums / GHOST, {BT["fx"]} held throws the delay and reverb (eased back on release), {BT["pat"]} = BREAK, BUILD, held = DROP, {BT["setup"]} = knob layer A (CUTOFF, RESONANCE, ENV MOD, DECAY) / B (ACCENT, DELAY MIX, REVERB SEND, SWEEP), {BT["sel"]} = GHOST FREEZE, REC held = drum FILL, SELECT = tempo.</td></tr>'
 f'<tr><td>RADIO (v2.2)</td><td>In LIVE, OCT&minus; then OCT+ within 0.4 s starts or stops it (both together still sets the middle octave). It picks style (ACID, HOUSE, TECHNO, TRANCE or GOA), tempo, key, sound, drums and GHOST and plays INTRO, BUILD, DROP, BREAK and OUTRO sections, track after track. {BT["k1"]} = INTENSITY, {BT["pat"]} = SKIP to the next track on a phrase line; the other controls rest. It plays from scratch slots 15 / 16 and puts your patterns 15 / 16 back afterwards; SAVE waits until RADIO stops. Resonance is guarded (at most 63, 70 at the top of a build, 59 or less on the drop).</td></tr>'
 f'<tr><td>RADIO knobs, HOUSE (v2.2.3)</td><td>{BT["k2"]} = KEY (AUTO, C&hellip;B) and {BT["k3"]} = SCALE (AUTO, MIN PENT, MINOR, PHRYGIAN, DORIAN, BLUES, ACID): a lock re-keys the playing line at once and holds for new tracks. {BT["k4"]} = PAD ROLL: every click a new GHOST pad, faded in, level-matched. All back to AUTO at each RADIO start. The show follows house song structure: fills planned on phrase ends (bigger on longer phrases, never twice in a row), drum groups coming in and out through intros and outros, the 303 resting at the start of long intros and some breaks, one switch-up per 8 drop bars.</td></tr>'
 f'<tr><td>RADIO pad, robot DJ (v2.2.4)</td><td>RADIO&rsquo;s GHOST pad is calm: fewer, longer chords from about C4 up, rootless, with a low cut and slow fades, sparser when the 303 is busy and on drops; some tracks and phrases go without it ({BT["k4"]} brings it back). The robot DJ screen (both boards) now moves in 12 poses drawn from his own picture: a hand on CUTOFF (two grips), RESONANCE, ENV MOD or ACCENT, both hands, three hits on the step keys during fills, a fist in the air on a drop and the hands back while the 303 rests. Each pose is whole (only the changed pixels are stored; everything else is his picture) and blends into the next in 80&ndash;170 ms, starting on a 16th and held at least 2 beats (the keys and fists are quicker); the knob pose is the knob RADIO is turning. The sound is unchanged by the screen, bit for bit.</td></tr>'
 f'<tr><td>GHOST level, PAD DUCK (v2.2)</td><td>GHOST LEVEL 0&ndash;80 is unchanged; above 80 it rises smoothly to +9 dB at 127, with a soft limiter on the pad. drums &rarr; DRUM PUNCH {BT["k4"]} PAD DUCK 0&ndash;127 ducks GHOST under the 303 (fast attack, about 150 ms release; up to &minus;12 dB). The kick DUCK now ducks GHOST as deep as the 303 (was 1.5&times;). Old saves load with PAD DUCK 0.</td></tr>'
 f'<tr><td>Effects (v2.0)</td><td>{BT["fx"]} button: DELAY (303 only), REVERB (303 send and pad send, which feeds GHOST; the drums stay dry), 303 EQ 3/5&ndash;5/5 (10 bands, 31 Hz&ndash;16 kHz, &plusmn;12 dB; 5/5 K3 EQ ON/OFF). The EQ sits right after the 303, before the delay and reverb. Everything is off by default. Saved with SAVE (save format 8 in v2.1).</td></tr>'
 f'<tr><td>Screen (v2.2)</td><td>One HV-303 panel drawn in code (LARGE; the CLASSIC skin and the SETUP 3/3 DISPLAY page are gone, a CLASSIC save opens in LARGE). The 303 pattern row on the pattern pages, a KEY plate while transposed, P1* while changes are unsaved. The screen says HV-303 everywhere.</td></tr>'
 f'<tr><td>Fix (2.1.1)</td><td>Fixed a faint tone that kept sounding after accented notes: in v1.8 to v2.1 the accent sweep capacitor stopped draining a little above zero, so after STOP the 303 stayed faintly open and its oscillator leaked through (about -54 dBFS in the default pattern, louder with delay, reverb or EQ on). The capacitor now drains to zero (kept in 2.2).</td></tr>'
 + ("<tr><td>RADIO 101 TIERS (v2.2.14, FM-1)</td><td>Each RADIO song now gives its HV-101 one of three roles: QUIET (about 5 dB lower, darker, fewer notes), SUPPORT (the v2.2.12 part, its filter opened a step at each drop and held there) or FEATURED (in one window, the break and its build or the middle of the second drop, the 101 comes forward about 2.5 dB with bold moves while the 303 steps back about 1.25 dB and a little darker, then hands back over one bar, landing on the drop). ACID 20 / 55 / 25 %, HOUSE 40 / 50 / 10 %, TECHNO 25 / 55 / 20 %, TRANCE 25 / 60 / 15 %, GOA 10 / 55 / 35 %, never FEATURED two songs in a row. Each genre has its own movement: ACID a slow PWM sweep, HOUSE PWM breathing over 8 bars, TECHNO filter and resonance rides on the stabs, TRANCE a filter counter-ride and decay swells, GOA PWM on a filtered square bass; the 101 holds still in bars where the 303 snaps or twists. Some songs play the break in half-time (held notes), some add 1-bar triplet runs (GOA: an 8-bar triplet roll in its second drop), always landing back on the bar line. The 303, drums and pad play the same show as before outside the FEATURED windows. <strong>Risks / unproven:</strong> tested on the host model only; not yet heard on a real FM-1.</td></tr>" if board == "fm1" else "") +
 + ("<tr><td>KEYS 101 (v2.2.13, FM-1)</td><td>OCT+ then OCT- (within 0.4 s) switches the keys between the 303 and the HV-101; the screen says KEYS: 101 / KEYS: 303 and the hint line keeps KEYS 101 while it is on. On the 101 the keys and MIDI notes (USB and TRS) play it live, mono, playing or stopped, with its glide (PORTA MODE), even with 101 ON off; while PLAY runs a held key takes the 101 over and its own line comes back when you let go. The switch opens the nine HV-101 pages (K1-K4 + SELECT edit all 34 settings) and goes back to the 303 page you came from. A lone OCT+ now moves the octave 0.4 s late. Not saved: the FM-1 always starts with the keys on the 303. RADIO's OCT- then OCT+ is unchanged; in RADIO the switch does nothing. <strong>Risks / unproven:</strong> tested on the host model only; the key-to-sound timing, the core-1 load of the live 101 and the 0.4 s OCT+ delay have not been felt on a real FM-1; the 101 has no accent (velocity does nothing on it).</td></tr>" if board == "fm1" else "") +
 f"<tr><td>RADIO 101 (v2.2.12)</td><td>Every RADIO song now has an HV-101 part next to the 303, written for that song from its key, scale, tempo and sections: ACID an octave bass, HOUSE a deep sub bass, TECHNO short stabs above the 303, TRANCE an offbeat bass, GOA a rolling bass. Silent in the intro, it enters in the build, plays fully in the drops and thins in the break. KEY / SCALE locks and INTENSITY apply to it; SEQ skip and the mix carry it into the next song. RADIO MIX&rsquo;s fourth knob (FX while RADIO plays) is now 101 LEVEL in place of KICK DRIVE: 64 is the balanced level, 0 mutes RADIO&rsquo;s 101, 127 is +6 dB, and RADIO&rsquo;s kick stays on AUTO. RADIO&rsquo;s other controls and pages are unchanged; with RADIO off the sound is v2.2.10&rsquo;s, sample for sample on the host model.</td></tr><tr><td>SH-101 (v2.2.9)</td><td>A second voice next to the 303, modelled from the Roland SH-101 service notes (1982): CEM3340-style VCO (saw, pulse with PWM from the slider, the LFO or the envelope), the CD4013 sub-oscillator (&minus;1 oct, &minus;2 oct, &minus;2 oct 25 % pulse), noise, a four-slider mixer, an IR3109-style four-pole filter with resonance up to self-oscillation, ADSR, VCA (ENV or GATE), LFO (triangle, square, random, noise), portamento (OFF / ON / AUTO) and its own step line or arpeggio, in time with the 303. It is OFF until you switch it on: from SETUP press LFO{' (NOTE REPEAT)' if board == 'smk37' else ''} twice more for the nine 101 pages; on 101 PLAY, SEL{' (SCALE)' if board == 'smk37' else ''} turns it on, on 101 LINE SEL makes a new line. It plays on the second core; with it off the sound is v2.2.8&rsquo;s, sample for sample on the host model. v2.2.11: RADIO writes its own 101 part for every song (your 101 settings come back when RADIO stops). Its settings are saved with SAVE in their own flash sector (blob 3).</td></tr>"
 f'<tr><td>RADIO drums (v2.2.7)</td><td>In RADIO only, the drum bus is 6 dB louder with a soft clip at the ceiling, the 303 is 4 dB lower and the pad sits behind it (5 dB lower; EARLY 9 dB lower, darker and wetter; ARP 8 dB lower), with the v2.2.2 pad sound and a pad style picked for each genre; every style has the same ceiling headroom (c = 22300). Every song gets its own kick for the whole song, never the last song&rsquo;s: CLEAN +1 dB, CLEAN +2 dB, LIGHT DRIVE or HEAVY DRIVE (ACID and TECHNO lean to the driven ones, HOUSE and TRANCE to the clean ones, GOA in between).</td></tr><tr><td>RADIO MIX (v2.2.8)</td><td>While RADIO plays, press FX: the robot steps aside for the RADIO MIX page and the FX light comes on. The four knobs ({"K1, K2, K3, K4" if board == "fm1" else "K5, K6, K7, K8"}) are DRUMS, 303, PAD and KICK DRIVE. DRUMS, 303 and PAD: all the way down is mute, the middle (64) is RADIO&rsquo;s own level (0 dB, the v2.2.7 sound bit for bit on the host model), up to +6 dB; changes glide over a few milliseconds, no clicks. KICK DRIVE 0 = AUTO (each song picks its own kick); turned up, your drive is used on every song. Press FX again for the robot and RADIO&rsquo;s own knobs (INTENSITY, KEY, SCALE, PAD ROLL). The mix is stored about 2 bars after you stop RADIO, never while it plays (with no save on the device yet, press SAVE to keep it).</td></tr><tr><td>KICK DRIVE (v2.2.7)</td><td>SWING+FILL 3/8, {"K4" if board == "fm1" else "K8"}: 0..127, a dark drive on the kick only (the sub under about 180 Hz stays clean, the driven part is low-passed at 2.2 kHz). 0, the default, is the clean kick: normal play is v2.2.6&rsquo;s sound bit for bit on the host model. Saved with SAVE.</td></tr>'
 f'<tr><td>Clearer pages (v2.2.5)</td><td>Every page title names its job and counts its pages (NEW MELODY 1/4, MELODY FEEL 2/4, EVOLVE 3/4, EDIT NOTES 4/16 &hellip; BEAT 1/8 &hellip; MUTE LANES 6/8 &hellip; PAD RHYTHM 2/4 &hellip; EQ LOW 3/5), and a one-line hint says what {BT["sel"]} and REC do on that page. {BT["pat"]} now opens NEW MELODY first (EDIT NOTES is the 4th page; with REC lit, {BT["pat"]} writes a tie only on EDIT NOTES). The sound is unchanged. RADIO adds a fifth style, GOA: 143&ndash;146 BPM, PHRYGIAN or ACID on C / E / F, 12&ndash;25 % accents, 16-bar filter rides; the tempo glides 2 BPM a bar into and out of it.</td></tr>'
 f'<tr><td>Flash writes</td><td>{store}.</td></tr>'
 f'<tr><td>Tested</td><td>{HW_LINE} v{VER.split("-")[0]} itself: host model (DSP checks, the whole app on the host board model, screens, simulated MIDI clock, RADIO shows) and the offline page simulations; not yet confirmed on a {DEV}. With the factory settings the audio is v2.1.1&rsquo;s, bit for bit, on the host model (GLO now switches the model on release, so a tap lands a few ms later).</td></tr></table>')

hw_banner = (f'<p class="banner">v{VER.split("-")[0]} NOT YET CONFIRMED ON HARDWARE: {HW_LINE} Hans flashes and plays this package on a {DEV} first. THIS FIRMWARE WRITES TO {DEV.upper()} FLASH only when SAVE is pressed twice or (v2.2.8) after RADIO stops with a changed RADIO MIX: {store}. That write path has only run against a computer model.</p>')
body = f'''<div class="page">
<header class="hdr"><div class="hl"><div class="by">HanzVolt <span>presents</span></div><h1 class="logo"><span>HV</span><span class="dash">-</span><span>303</span></h1><div class="tag">90s Acid Dream Box</div></div>
<div class="board"><div class="b1">M-VAVE {DEV}</div><div class="b2"><span>v{VER}</span></div><span class="b3">identity {IDENT}</span></div></header>
{face}
<div class="ribbon"><b>WHAT&rsquo;S NEW IN 2.2</b><span>{NEW_RIBBON}</span><span class="r2">ONE-CLICK UPDATE</span></div>
<main class="cards">
<section class="card c1" aria-labelledby="h-flash">
<div class="ch"><span class="num">1</span><h2 id="h-flash">Flash firmware</h2><span class="sub">Plug in &middot; click &middot; done</span></div>
<p class="caution">{caution}</p>
<ol class="steps"><li>Use desktop <b>Chrome or Edge</b>. {plug}</li><li>Tick the box below, press the big button and allow <b>MIDI SysEx</b> when the browser asks.</li><li>{pick}</li></ol>
<label class="ackl"><input type="checkbox" id="ack"><span>{ack}</span></label>
<label id="target-label" hidden>{DEV} MIDI target (input ↔ output)<select id="target"><option value="">Select the spare {DEV}…</option></select></label>
<button id="flash" disabled>FLASH HV-303</button>
{spin}
<progress id="progress" max="1" value="0"></progress>
<p id="status" role="status" aria-live="polite">Checking embedded package…</p>
<p id="env">Checking…</p>
<p id="simsum"></p>
<pre id="log"></pre>
</section>
<section class="card c2" aria-labelledby="h-build">
<div class="ch"><span class="num">2</span><h2 id="h-build">What&rsquo;s in this build</h2><span class="sub">HV-303 v{VER}</span></div>
<div class="chips">{chips}</div>
<div class="tiles">{tiles}</div>
<p class="fine">Standalone firmware for the {DEV} only (identity {IDENT}); a separate build exists for the other device.</p>
</section>
</main>
<details id="hv-details"><summary>Details <small>hashes, sizes, test notes, instructions, licences</small></summary>
<div class="dbody">
<h2>Before you flash</h2>
{hw_banner}
<p class="warning">{caution.replace("<b>","<strong>").replace("</b>","</strong>")}{"" if board=="fm1" else " The kit&rsquo;s advice, which this page does not itself perform: check <code>trimdat</code> at offset 0xC1224. Do not use M-VAVE&rsquo;s own update loader with this package: on an SMK-37 Pro, Skiff recorded that M-VAVE&rsquo;s loader erased BTIF and USRTRIM. This page stages the package&rsquo;s own Felucca loader instead."}</p>
<h2>Full instructions</h2>
{steps_ol}
<h2>This build (facts and their limits)</h2>
{facts}
<h2>24 offline simulations</h2><p><small>These run in this page against mock MIDI objects and the embedded package. They check the package and the transfer logic. No MIDI permission is requested and nothing is sent while they run.</small></p><ol id="sims"></ol>
<p><small>Progress shows actual device read-request counts, not invented percentages. The device controls erase/write; the protocol has no separate erase acknowledgement. &ldquo;Done&rdquo; requires the rebooted device identity, never a timer. Device presence, MIDI permission and port choice are checked only after you press the button.</small></p>
<h2>Provenance and licences</h2>
{prov}
<p><small>Page design: CSS and inline SVG only, no images, no network. Layout after the P-Vox and HV-GTAR flash pages. Fonts embedded as data (subsetted): Bungee, &copy; The Bungee Project Authors, and Barlow Condensed, &copy; The Barlow Project Authors, both under the SIL Open Font License 1.1.</small></p>
</div></details>
<p class="foot"><b>HV-303 90s Acid Dream Box</b> v{VER} by HanzVolt &middot; firmware source and this page: GPL-3.0-only &middot; notices under Details</p>
</div>
'''

TITLE = f"HV-303 90s Acid Dream Box v{VER} flash page for the M-VAVE {DEV}, identity {IDENT}"
head = ('<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">'
        "<meta http-equiv=\"Content-Security-Policy\" content=\"default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; font-src data:; connect-src 'none'; img-src 'none'; object-src 'none'; base-uri 'none'; form-action 'none'\">"
        f"<title>{html.escape(TITLE)}</title>\n<style>{CSS}</style>\n")
page = head + body + tail
Path(out).write_text(page, encoding="utf-8")
# ---- self-checks: scripts kept, ids present, nothing else claims the other device
ps = re.findall(r"<script\b.*?</script>", s, re.S); pn = re.findall(r"<script\b.*?</script>", page, re.S)
assert len(ps) == len(pn)
diff = [i for i, (a, b) in enumerate(zip(ps, pn)) if a != b]
assert len(diff) == 1 and 'id="helper"' in ps[diff[0]][:30], diff
for i in ("ack", "target", "target-label", "flash", "progress", "status", "log", "env", "sims", "simsum"):
    assert f'id="{i}"' in page, i
if board == "fm1": assert 'id="trefoil"' in page and 'id="trefoil-wrap"' in page
assert ("SMK" not in body) if board == "fm1" else True
print("wrote", out, len(page.encode()), "B", hashlib.sha256(page.encode()).hexdigest())
print("scripts:", len(pn), "changed:", len(diff), "(helper, one label string)")
