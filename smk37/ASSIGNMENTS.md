# Tentative assignments (NAV-WINDOWS-v2)

The recommended tables are wired. These items were still open in the design and are decided only as noted.

| Item | Choice in this scratch | Status |
| --- | --- | --- |
| Section buttons | HOME filter, ENV amp, EDIT both generators plus mixer, LFO modulator, GLO global | Recommended table |
| Same section button again | Opens that section's first window | The written rule, not "next window" |
| OSC3 | Not a third VCO. The modulator is the one LFO. Confirmed against the manual page: two generators, a noise source, and a modulator block | Recommended |
| Gen II own modulation (Q5) | GEN II K3 is a second LFO-to-pitch amount. Defaults match generator I (2048). The depth law is the existing stand-in, not a traced pot. The legacy setter still writes both | Implemented as two amounts, not a third oscillator |
| Mute-all modulation | Not added. Modulator SELECT says there is no switch | Undecided |
| Bass support | FILTER MOD SELECT. Default ON. The core sidechain is unchanged; the voice slews between the wet tap and the supported tap, before the amp envelope | Provisional. The table left this switch empty |
| ВКЛ. key-hold (Q9) | AMP MOD SELECT latches the last note so key-off does not release. Panic and CC 120 clear the latch. The switch is a model of the manual's key-imitation control, not a traced analog node. It is not release-rate 0 | Deliberate hold, separate from release |
| External level | MIXER K4 shows EXT and does not call the level setter | Not mapped |
| Glide on/off | GLOBAL SELECT, separate from the rate knob | Table, marked extra |
| Keyboard base (Q12) | Bit 0 remains MIDI note 65. OCT− / OCT+ add −2..+2 octaves on the keybed only; both together reset | Undecided base preserved |
| Language | ALGORITHM turn toggles EN / RU, one toggle per gesture, no hold | Provisional. ALGORITHM is unused in the table |
| FX | Message only: no effects | Table |
| ARP, SEQ, PLAY, REC, SAVE, PRESETS | Reserved messages. Not implemented | Absent from this baseline |
| Rate lamp, pedal CC | Not implemented | Open |
| Seq / arp / drum | Absent. Not added | Disclose |
| FM-1_960 | Measurement identity from `BOARD_PREFIX` + `0`. Not a vintage model number. Help text for `--release` says FM-1_96Y. Loader id and package logic were not changed | Locked |

Pot positions on screen are 0–127, or a name. They are not Hertz, volts, or a traced taper. LFO rate is a phase-increment stand-in. ADSR times are the existing core stand-ins.
