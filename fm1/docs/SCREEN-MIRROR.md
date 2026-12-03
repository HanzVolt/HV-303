# Screen mirror over USB (v1.3-3030)

The HV-303 screen (240 × 240) can be shown live on an iPhone or iPad with **FM1Mirror** (davidpryan/FM1Mirror), on a
computer with fm1-base's `tools/fm1_mirror.py`, or on fm1-base's web mirror page. It works the same on the FM-1 and the
SMK-37 Elite builds. It uses the USB cable only: no Bluetooth, no app on the device, nothing to switch on in a menu.
The music always comes first. The mirror only uses USB time that is left after MIDI, and it never runs in the audio
interrupt.

## iPhone / iPad

1. **Connect the cable.** Use a USB-C to USB-C cable from the FM-1 (or SMK-37) to the iPhone or iPad. On a Lightning
   model, use Apple's Lightning to USB 3 Camera Adapter. The TB-303 firmware is always a USB device, so there is no
   "USB PORT" setting to change.
   - If the keyboard does not power up from the phone, use the camera adapter with its power input, or a powered USB-C
     hub.
2. **Open FM1Mirror.** It picks the device by its USB name, **"Felucca"**. If it does not, choose "Felucca" from the
   device menu.
3. **Tap Mirror.** The whole screen comes first, in about a third of a second. After that, only what changes is sent.
   If a piece goes missing, the app sees the gap and asks for the whole screen again.
4. Tap the picture for a clean full-screen view.

The panel controls in the app (FM-1 cmd 0x54) and the panel reports (0x53) are **not** supported by this firmware:
it mirrors the screen only. FM1Mirror does not use them yet either.

## Computer

`python3 tools/fm1_mirror.py screen.png` (fm1-base) saves one picture. fm1-base's web page (`web/mirror/`, Chrome or
Edge with Web MIDI) shows it live. Its "Control" tab stays greyed out, because the device says it is version 1
(screen only).

## How it works (for developers)

The code is in `common/tb303_mirror.c` (GPL-3.0-only, written independently from the protocol description; no
fm1-base code is copied). The hooks are in `lcd.c` and `ota.c`, the TX ring is in `usb.c`, and the wiring is in each
board's `platform.c`.

- **Wire format.** It is the same as the M-UPGRADE updater's: `F0 pack7(00 59 cmd len24le body ~sum8(body)) F7`.
- **Host requests (0x50).** The host sends 0x50 with `op`:
  - 0 = off
  - 1 = on, which is also the keep-alive
  - 2 = refresh

  Every request is answered with the hello `0x50 [1, on, 239, 239]`. The mirror switches off after 6 s without a
  request, on a USB bus reset or re-plug, and when an update session starts.
- **Device frames.**
  - `0x51` rect: `[x, y, w, h, seq, pixel code]`. The pixel code is run / 64-entry cache / literal on logical RGB565,
    with cache index `(c*40503)>>10 & 63`.
  - `0x52` fill: `[x, y, w, h, seq, hi, lo]`.
  - `seq` counts both kinds, mod 256.
- **Change tracking.** A shadow copy of the screen (115 KB in `.pool`) is kept by the LCD hooks. In the main loop,
  rows that were drawn are hashed in 30-px segments (FNV-1a), and only the segments that changed are sent.
- **The TX ring.** The mirror has its own 4 KB TX ring. It is sent after the update SysEx and the MIDI notes, whole
  messages only, so it is never cut into the middle of another message. When the ring is full, rows wait and are sent
  later from the shadow copy, so nothing is lost and the app never has to redraw.
- **The update path is unchanged.** 0x11 still answers the identity, the `F0 22 24 35 7F F7` kick still starts the
  update, and during an update session 0x50 is ignored.

Measured on the host emulator (`tests-host/mirror.sh`, drained at 96 B/ms):

| Case | Bytes on the wire |
|---|---|
| Full screen | ≈ 31 KB (≈ 0.32 s) |
| A knob turn | ≈ 0.5 KB |
| Playing (the playhead) | ≈ 6 KB/s |
| The ORIGINAL ↔ DEVILFISH switch | ≈ 20 KB |

The real USB rate on the device has not been measured.
