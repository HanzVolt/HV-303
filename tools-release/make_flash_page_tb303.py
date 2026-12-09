#!/usr/bin/env python3
"""TB-303 flash page, derived from the board's last P-Vox flash page (read only), as P-Vox pages were derived
(ds-tools/derive_flash_page.py): the embedded .fwsc is swapped and every package constant is replaced with a counted,
asserted replacement; the P-Vox description blocks (title, h1, banners, note, facts, untested) are replaced with
TB-303 text. The OTA protocol code, the port selection and the 23 in-page simulations are not touched.
usage: make_flash_page_tb303.py fm1|smk37 PACKAGE.fwsc APP.bin OUT.html [IDENTITY] [VERSION] [DATE]"""
import base64, hashlib, re, sys, html
board, pkg_path, app_path, out = sys.argv[1:5]
IDENT = sys.argv[5] if len(sys.argv) > 5 else {"fm1": "FM-1_3030", "smk37": "SMK-37 Elite_3030"}[board]
VER = sys.argv[6] if len(sys.argv) > 6 else "1.4-3030"
DATE = sys.argv[7] if len(sys.argv) > 7 else "26 Nov 2026"
PARENT = {"fm1": "/workspace/pvox-rel/fm1/Polivoks-Flash-Parity-7869.html",
          "smk37": "/workspace/pvox-rel/smk/Polivoks-Flash-PlayGen-SMK37-20261124.html"}[board]
s = open(PARENT, encoding="utf-8").read()
pkg, app = open(pkg_path, "rb").read(), open(app_path, "rb").read()
m = re.search(r"(data:application/octet-stream;base64,)([A-Za-z0-9+/=]{1000,})", s)
assert m and len(re.findall(r"[A-Za-z0-9+/=]{100000,}", s)) == 1
old_pkg = base64.b64decode(m.group(2))
s = s[:m.start(2)] + base64.b64encode(pkg).decode() + s[m.end(2):]

def const(name):
    mm = re.search(r"const " + name + r" = '?([^',;]+)'?", s); assert mm, name; return mm.group(1)
o_sha, o_app_sha = const("EXPECTED_SHA"), const("APP_SHA")
o_app_size = int(re.search(r"const APP_SIZE = (\d+)", s).group(1))
slot = int(re.search(r"APP_SLOT = (\d+)", s).group(1))
o_prod = const("EXPECTED_PRODUCT")
assert hashlib.sha256(old_pkg).hexdigest() == o_sha and len(old_pkg) == len(pkg), "same package size expected"
n_sha, n_app_sha = hashlib.sha256(pkg).hexdigest(), hashlib.sha256(app).hexdigest()
n_prod = IDENT
o_spare, n_spare = slot - o_app_size, slot - len(app)
dev = {"fm1": "FM-1", "smk37": "SMK-37 Elite"}[board]

def sub(pat, rep, lo=1, regex=False):
    global s
    n = len(re.findall(pat, s)) if regex else s.count(pat)
    assert n >= lo, f"{pat[:70]!r}: {n} found"
    s = re.sub(pat, rep, s) if regex else s.replace(pat, rep)
    return n
counts = {}
counts["pkg sha"] = sub(o_sha, n_sha)
counts["pkg sha short"] = sub(re.escape(o_sha[:8]) + "…([0-9a-f]{4,6})", lambda mm: n_sha[:8] + "…" + n_sha[-len(mm.group(1)):], 0, True)
counts["app sha"] = sub(o_app_sha, n_app_sha)
counts["app sha short"] = sub(re.escape(o_app_sha[:8]) + "…([0-9a-f]{4,6})", lambda mm: n_app_sha[:8] + "…" + n_app_sha[-len(mm.group(1)):], 0, True)
counts["APP_SIZE"] = sub(f"const APP_SIZE = {o_app_size},", f"const APP_SIZE = {len(app)},")
counts["app size text"] = sub(f"{o_app_size:,}", f"{len(app):,}", 0)
counts["spare"] = sub(f"{o_spare:,}", f"{n_spare:,}", 0) + sub(str(o_spare), str(n_spare), 0)
# the running-app identity only: a loader name ("ota-...") keeps its value (OUR_LOADER tests)
if o_prod != n_prod: counts["identity"] = sub(r"(?<!ota-)" + re.escape(o_prod), n_prod, 1, True)
counts["button"] = sub("FLASH POLIVOKS", "FLASH TB-303")
counts["app sha comment"] = sub(r"(const APP_SHA = '[0-9a-f]{64}';)[^\n]*", r"\1 // volt.bin, the TB-303 circuit model (ORIGINAL / DEVILFISH)", 1, True)
if board == "smk37":   # (v1.6: the inherited port-picker placeholder named the wrong device)
    counts["picker placeholder"] = sub("Select the spare FM-1…", "Select the spare SMK-37 Elite…", 1)
for a, b in (("// Polivoks graphical adapter", "// TB-303 page adapter"), ("// Polivoks SMK-37 Elite adapter", "// TB-303 SMK-37 Elite page adapter"),
             ("The Polivoks SMK-37 Elite adapter", "The TB-303 SMK-37 Elite page adapter"), ("The Polivoks adapter", "The TB-303 page adapter")):
    counts["wording " + a[:14]] = sub(a, b, 0)

# P-Vox description blocks -> TB-303 text
TITLE = f"TB-303 v{VER} circuit model (ORIGINAL / DEVILFISH) for the M-VAVE {dev}, identity {n_prod}: v{VER.split('-')[0]} not yet confirmed on hardware"
HW_LINE = ("HV-303 has run on Hans's own FM-1 since v1.8; each release is played on hardware before it is published." if board == "fm1" else
           "Each HV-303 release is played on hardware by Hans before it is published.")
store = {"fm1": "one 4 KiB flash sector, blob 2 at 0xF6000 (SAVE pressed twice, plus blob 3 for the v2.2.9 SH-101 settings at 0xF7000; v2.2.8: also once about 2 bars after RADIO stops, only if the RADIO MIX levels were changed, never while RADIO plays; nothing is written otherwise)",
         "smk37": "one 4 KiB flash sector, blob 2 at 0xA0000 of the SMK store, plus blob 3 at 0xA1000 for the v2.2.9 SH-101 settings (SAVE pressed twice; v2.2.8: also once about 2 bars after RADIO stops, only if the RADIO MIX levels were changed, never while RADIO plays), and the platform's SMK owner-tag check at boot (family VOLT: data of other VOLT-family firmware is not cleared)"}[board]
facts = (f"<h2>What is inside (facts and their limits)</h2><table class=\"facts\">"
         f"<tr><td>Package</td><td><strong>{html.escape(pkg_path.split('/')[-1])}</strong>, {len(pkg):,} bytes, SHA-256 {n_sha[:8]}…{n_sha[-4:]}, identity <strong>{n_prod}</strong>, the platform's update loader unchanged.</td></tr>"
         f"<tr><td>App</td><td>volt.bin {len(app):,} B of the {slot:,} B app slot ({n_spare:,} B spare), SHA-256 {n_app_sha[:8]}…{n_app_sha[-6:]}.</td></tr>"
         f"<tr><td>Sound</td><td>One TB-303 voice modelled from the service notes and the circuit reference: saw core + Q8 square, 24 dB diode ladder (C18 ratio), MEG / VEG, BA662 VCA, accent (R119/C36 path, C13 sweep), slide (C35 RC), 16-pattern sequencer with NOTE / TIE / REST, random acid generator, ORIGINAL / DEVILFISH toggle (GLO). v1.4: BASS (resonance bass compensation, default 0 = the v1.3 sound).</td></tr>"
         f"<tr><td>Drums (v1.4)</td><td>An 8-lane drum lane with the drum controls of the earlier drum firmware (ACID / HOUSE / TECHNO / TRANCE, 48 factory patterns, 16 USER patterns). The drum sounds are 26 of Hans Volt's own Roland TR-808 / TR-909 recordings (909 sounds by default for ACID / TECHNO / TRANCE, 808 for HOUSE).</td></tr>"
         f"<tr><td>MIDI clock (v1.4)</td><td>Follows MIDI clock (24 PPQN, Start / Continue / Stop / Song Position Pointer; CLOCK INT / EXT / AUTO, default AUTO; EXT on screen), for Cubase as in docs/CONTROLS.md. Tested in simulation only.</td></tr>"
         f"<tr><td>BASS ON/OFF (v1.5)</td><td>On HOME (SMK: PATCH) &rarr; BASS+MODEL 5/5 (v2.2; FX before), SEL (SMK-37: SCALE) switches BASS on or off. OFF sounds exactly like BASS 0 and keeps the amount; the switch is saved. Saves from v1.4 and v1.3 load with BASS OFF.</td></tr>"
         f"<tr><td>Screen (v2.2)</td><td>One HV-303 panel drawn in code (LARGE: the page's four controls as big silver knobs, selectors and buttons; DEVILFISH mode: the Devil Fish plate, pots, toggles, MEG and Gate LEDs). The CLASSIC skin and the DISPLAY page are gone in v2.2; a CLASSIC save opens in LARGE. The screen says HV-303 everywhere.</td></tr>"
         f"<tr><td>GHOST (v2.1)</td><td>A generative pad that listens to the 303 and picks its own chords; it replaces the v1.7-v2.0 pad (SCENES). ARP (v2.2; EDIT before): {'PAD PLAY 1/4, PAD RHYTHM 2/4 (SEL = FREEZE), PAD MELODY 3/4 (SEL = new seed), PAD TONE 4/4 (SEL = mutate)' if board == 'fm1' else 'PAD PLAY 1/6, PAD RHYTHM 2/6 (SEL = FREEZE), PAD MELODY 3/6 (SEL = new seed), PAD TONE 4/6 (SEL = mutate), PAD SPACE 5/6 (ENSEMBLE, GRAIN freeze, MIDI OUT), PAD SCENES 6/6 (A / B and MORPH)'}. Up to 8 voices of 2 oscillators. OFF by default; with it OFF the sound is v2.0&#39;s, bit for bit (host model), except the 2.1.1 fix below. It runs on core 1 after the drums and is mixed on core 0; REVERB PAD SEND feeds it. Saves from v1.9 / v2.0 load with the pad mapped to GHOST (a pad that was OFF stays OFF); save format 8.</td></tr>"
         f"<tr><td>Fix (2.1.1)</td><td>Fixed a faint tone that kept sounding after accented notes: in v1.8 to v2.1 the accent sweep capacitor stopped draining a little above zero, so after STOP the 303 stayed faintly open and its oscillator leaked through (about -54 dBFS in the default pattern, louder with delay, reverb or EQ on). The capacitor now drains to zero. Kept in v2.2.</td></tr>"
         f"<tr><td>v2.2</td><td>Section buttons (HOME/PATCH 303 FILTER / 303 TONE / DEVILFISH, SEQ 303 PATTERN, EDIT/PARA drums, ARP GHOST pad, FX FX, ENV/CHORD TEMPO+PATTERN, LFO/NOTE REPEAT SETUP), LIVE (hold GLO), RADIO (in LIVE: OCT- then OCT+), PAD DUCK (DRUM PUNCH), GHOST LEVEL up to +9 dB at 127. See docs/CONTROLS.md.</td></tr>"
         + ("<tr><td>RADIO 101 TIERS (v2.2.14, FM-1)</td><td>Each RADIO song now gives its HV-101 one of three roles: QUIET (about 5 dB lower, darker, fewer notes), SUPPORT (the v2.2.12 part, its filter opened a step at each drop and held there) or FEATURED (in one window, the break and its build or the middle of the second drop, the 101 comes forward about 2.5 dB with bold moves while the 303 steps back about 1.25 dB and a little darker, then hands back over one bar, landing on the drop). ACID 20 / 55 / 25 %, HOUSE 40 / 50 / 10 %, TECHNO 25 / 55 / 20 %, TRANCE 25 / 60 / 15 %, GOA 10 / 55 / 35 %, never FEATURED two songs in a row. Each genre has its own movement: ACID a slow PWM sweep, HOUSE PWM breathing over 8 bars, TECHNO filter and resonance rides on the stabs, TRANCE a filter counter-ride and decay swells, GOA PWM on a filtered square bass; the 101 holds still in bars where the 303 snaps or twists. Some songs play the break in half-time (held notes), some add 1-bar triplet runs (GOA: an 8-bar triplet roll in its second drop), always landing back on the bar line. The 303, drums and pad play the same show as before outside the FEATURED windows. <strong>Risks / unproven:</strong> tested on the host model only; not yet heard on a real FM-1.</td></tr>" if board == "fm1" else "") +
         + ("<tr><td>KEYS 101 (v2.2.13, FM-1)</td><td>OCT+ then OCT- (within 0.4 s) switches the keys between the 303 and the HV-101; the screen says KEYS: 101 / KEYS: 303 and the hint line keeps KEYS 101 while it is on. On the 101 the keys and MIDI notes (USB and TRS) play it live, mono, playing or stopped, with its glide (PORTA MODE), even with 101 ON off; while PLAY runs a held key takes the 101 over and its own line comes back when you let go. The switch opens the nine HV-101 pages (K1-K4 + SELECT edit all 34 settings) and goes back to the 303 page you came from. A lone OCT+ now moves the octave 0.4 s late. Not saved: the FM-1 always starts with the keys on the 303. RADIO's OCT- then OCT+ is unchanged; in RADIO the switch does nothing. <strong>Risks / unproven:</strong> tested on the host model only; the key-to-sound timing, the core-1 load of the live 101 and the 0.4 s OCT+ delay have not been felt on a real FM-1; the 101 has no accent (velocity does nothing on it).</td></tr>" if board == "fm1" else "") +
         f"<tr><td>RADIO 101 (v2.2.12)</td><td>Every RADIO song now has an HV-101 part next to the 303, written for that song from its key, scale, tempo and sections: ACID an octave bass, HOUSE a deep sub bass, TECHNO short stabs above the 303, TRANCE an offbeat bass, GOA a rolling bass. Silent in the intro, it enters in the build, plays fully in the drops and thins in the break. KEY / SCALE locks and INTENSITY apply to it; SEQ skip and the mix carry it into the next song. RADIO MIX&rsquo;s fourth knob (FX while RADIO plays) is now 101 LEVEL in place of KICK DRIVE: 64 is the balanced level, 0 mutes RADIO&rsquo;s 101, 127 is +6 dB, and RADIO&rsquo;s kick stays on AUTO. RADIO&rsquo;s other controls and pages are unchanged; with RADIO off the sound is v2.2.10&rsquo;s, sample for sample on the host model.</td></tr><tr><td>SH-101 (v2.2.9)</td><td>A second voice next to the 303, modelled from the Roland SH-101 service notes (1982): CEM3340-style VCO (saw, pulse with PWM from the slider, the LFO or the envelope), the CD4013 sub-oscillator (&minus;1 oct, &minus;2 oct, &minus;2 oct 25 % pulse), noise, a four-slider mixer, an IR3109-style four-pole filter with resonance up to self-oscillation, ADSR, VCA (ENV or GATE), LFO (triangle, square, random, noise), portamento (OFF / ON / AUTO) and its own step line or arpeggio, in time with the 303. It is OFF until you switch it on: from SETUP press LFO{' (NOTE REPEAT)' if board == 'smk37' else ''} twice more for the nine 101 pages; on 101 PLAY, SEL{' (SCALE)' if board == 'smk37' else ''} turns it on, on 101 LINE SEL makes a new line. It plays on the second core; with it off the sound is v2.2.8&rsquo;s, sample for sample on the host model. v2.2.11: RADIO writes its own 101 part for every song (your 101 settings come back when RADIO stops). Its settings are saved with SAVE in their own flash sector (blob 3).</td></tr>"
         f"<tr><td>v2.2.8</td><td>RADIO MIX: press FX while RADIO plays; {'K1-K4' if board == 'fm1' else 'K5-K8'} become DRUMS, 303, PAD (0 = mute, 64 = 0 dB as before, 127 = +6 dB) and a fourth level (v2.2.12: 101 LEVEL; before, KICK DRIVE). FX again goes back. Stored about 2 bars after RADIO stops, never while it plays.</td></tr>"
         f"<tr><td>v2.2.8</td><td>RADIO snare rolls: only as the build into a drop and as a short fill at the end of a phrase or section. The full 16th roll grooves no longer play in RADIO as a beat, so no more rolls through a whole intro, groove, drop, break or outro; no roll runs longer than 4 bars. Normal play is unchanged.</td></tr>"
         f"<tr><td>v2.2.7</td><td>RADIO: drums up front (bus +6 dB with a soft clip, 303 &minus;4 dB, pad behind it; EARLY and ARP lower still), G2 pad sound, and one kick flavour per song (clean +1 / +2, light or heavy drive; never the last song's). Outside RADIO: KICK DRIVE on SWING+FILL {'K4' if board == 'fm1' else 'K8'} (0 = the clean kick).</td></tr>"
         f"<tr><td>v2.2.5</td><td>Clearer pages: every page title names its job (NEW MELODY, MELODY FEEL, EDIT NOTES, BEAT, MUTE LANES, PAD RHYTHM, EQ LOW...), n/N counts the pages, and a one-line hint says what SEL (SMK: SCALE) and REC do. The first press of SEQ opens NEW MELODY (EDIT NOTES is its 4th page). RADIO gets a fifth style, GOA (143-146 BPM, PHRYGIAN or ACID, 12-25 % accents). See docs/CONTROLS.md.</td></tr>"
         f"<tr><td>Flash writes</td><td>{store}.</td></tr>"
         f"<tr><td>Tested</td><td>{HW_LINE} v{VER.split('-')[0]} itself: host model only so far (DSP checks, the whole app on the host board model, screens, simulated MIDI clock); not yet confirmed on a {dev}.</td></tr></table>")
blocks = [(r"<title>.*?</title>", f"<title>{TITLE}</title>"),
          (r"<h1>.*?</h1>", f"<h1>TB-303 for the M-VAVE {dev} — ORIGINAL / DEVILFISH circuit model v{VER} ({DATE}), identity {n_prod}</h1>"),
          (r"<p class=\"note\">.*?</p>\n", f"<p class=\"note\">Standalone TB-303 firmware for the <strong>M-VAVE {dev}</strong>: one monophonic TB-303 voice, a 303-style pattern sequencer, a random acid pattern generator, (v1.4) a drum lane with 808 / 909 sounds that follows MIDI clock, and (v2.1) GHOST, a generative pad that follows the 303. Built on the box from /workspace/tb303-firmware/{board}; a separate image for this board only.</p>\n"),
          (r"<h2>What is inside \(facts and their limits\)</h2><table class=\"facts\">.*?</table>", facts)]
for pat, rep in blocks:
    n = len(re.findall(pat, s, flags=re.S)); assert n == 1, (pat, n); counts[pat[:12]] = n
    s = re.sub(pat, lambda _m, r=rep: r, s, count=1, flags=re.S)
# banners: all P-Vox ones go; one TB-303 banner (flash write warning first)
bn = re.findall(r"<p class=\"banner\">.*?</p>\n", s, flags=re.S); assert bn
first = s.index(bn[0])
for b in bn: s = s.replace(b, "", 1)
s = s[:first] + (f"<p class=\"banner\">v{VER.split('-')[0]} NOT YET CONFIRMED ON HARDWARE: {HW_LINE} Hans flashes and plays this package on a {dev} first. "
                 f"THIS FIRMWARE WRITES TO {dev.upper()} FLASH only when SAVE is pressed twice or (v2.2.8) after RADIO stops with a changed RADIO MIX: {store}. That write path has only run against a computer model.</p>\n") + s[first:]
counts["banners removed"] = len(bn)
un = re.findall(r"<p class=\"untested\">.*?</p>", s, flags=re.S)
for u in un: s = s.replace(u, f"<p class=\"untested\">v{VER} {n_prod} package ({DATE}): built and checked on the box; not yet confirmed on hardware.</p>", 1)
counts["untested"] = len(un)
# ---- v2.2.11 (Hans, Dec 7 2026): the page itself refuses an image the update loader cannot write whole. The window is the board's own
# loader code (<board>/firmware/loader/ldr_core.c LDR_APP_LO / LDR_APP_HI); app.bin starts 0x120 into the app area (fm1pkg_make.py);
# at least 4,096 B must stay free under LDR_APP_HI. Checked twice in the page: as an offline simulation (a FAIL keeps FLASH disabled)
# and again on the click, before MIDI permission is asked, from the decrypted package bytes (the app's last byte that is not 0xFF).
import pathlib as _pl
_core = (_pl.Path(__file__).resolve().parent.parent / board / "firmware/loader/ldr_core.c").read_text()
W_LO = int(re.search(r"#define LDR_APP_LO (0x[0-9a-fA-F]+)u", _core).group(1), 16)
W_HI = int(re.search(r"#define LDR_APP_HI (0x[0-9a-fA-F]+)u", _core).group(1), 16)
W_MARGIN = 4096
w_end = W_LO + 0x120 + len(app)
G_CONST = (f"\n// v2.2.11 window guard: {board}/firmware/loader/ldr_core.c writes ONLY flash [0x{W_LO:X}, 0x{W_HI:X}) (LDR_APP_LO / LDR_APP_HI); app.bin starts at 0x{W_LO + 0x120:X}.\n"
           f"const LDR_APP_LO = 0x{W_LO:X}, LDR_APP_HI = 0x{W_HI:X}, WINDOW_MARGIN = {W_MARGIN};\n"
           "function windowCheck(img) { // the app's real end, from the decrypted package (the last byte of the app slot that is not 0xFF)\n"
           "  const a = sfcDecode(img.subarray(FLASH_BIN_AT + AREA_AT), 0x120 + APP_SLOT, CHIP_KEY);\n"
           "  let e = 0x120 + APP_SLOT; while (e > 0x120 && a[e - 1] === 0xFF) e--;\n"
           "  const end = LDR_APP_LO + Math.max(e, 0x120 + APP_SIZE), margin = LDR_APP_HI - end;\n"
           "  return { end, margin, ok: margin >= WINDOW_MARGIN };\n}\n")
k = s.index("const FLASH_BIN_AT = 0x400, AREA_AT = 0x4000;"); k = s.index("function crc16x(", k); k = s.index("\n", k) + 1
s = s[:k] + G_CONST.lstrip("\n") + s[k:]
SPARE_T = re.search(r"    \['Spare [\d,]+ B after the app is all 0xFF[^\n]*\n", s); assert SPARE_T, "spare test"
W_TEST = (f"    ['volt.bin ends at flash 0x{w_end:X}: inside the update loader window [0x{W_LO:X}, 0x{W_HI:X}) of ldr_core.c with at least 4,096 B to spare "
          f"({W_HI - w_end:,} B)', async () => {{ const w = windowCheck(ctx.image); return w.ok && w.end === 0x{w_end:X}; }}],\n")
s = s[:SPARE_T.end()] + W_TEST + s[SPARE_T.end():]
CLICK = "    if (!$('ack').checked) throw new Error('Tick the confirmation box first. No MIDI permission was requested and nothing was sent.');\n"
assert s.count(CLICK) == 1, "click guard anchor"
s = s.replace(CLICK, CLICK + "    { const w = windowCheck(image); if (!w.ok) throw new Error('Refused: this image ends at flash 0x' + w.end.toString(16).toUpperCase() + ', ' + (w.margin < 0 ? (-w.margin) + ' B past' : 'only ' + w.margin + ' B under') + ' the end of what the update loader writes (0x' + LDR_APP_HI.toString(16).toUpperCase() + '); 4,096 B must stay free. Nothing was sent.'); }\n")
counts["window guard"] = 3
for a, b in (("Running 23 offline simulations", "Running 24 offline simulations"), ("all 23 offline simulations", "all 24 offline simulations")):
    counts["sims " + a[:8]] = sub(a, b, 0)
assert s.count("windowCheck(") == 3
left = [w for w in ("Polivoks", "P-Vox", "POLIVOKS", "ПОЛИВОКС", "PVox", "pvox") if w in s]
assert not re.search(r"(?<!ota-)" + re.escape(o_prod), s) or o_prod == n_prod, "old identity left"
open(out, "w", encoding="utf-8").write(s)
print("parent", PARENT, "package", len(old_pkg), o_sha)
print("new package", len(pkg), n_sha, "app", len(app), n_app_sha, "identity", n_prod)
print("replacements", counts)
print("P-Vox words left anywhere in the page:", left)
print("other-device text left:", [w for w in (["spare FM-1"] if board == "smk37" else ["spare SMK"]) if w in s])
print(f"window: app.bin ends flash 0x{w_end:X}, loader window end 0x{W_HI:X} (ldr_core.c), {W_HI - w_end:,} B free (gate {W_MARGIN:,}):", "PASS" if W_HI - w_end >= W_MARGIN else "FAIL (the page refuses to flash it)")
print("wrote", out, len(s.encode()), "B")
