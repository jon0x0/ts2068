# Video startup correction

The original automatic probe accepted mode 9 whenever registers 0x50 and
0x51 returned values 0 or 1. Firmware without those registers can return
zero, so that probe could select an unsupported pixel-port display and
leave a black picture. This is a possible explanation for the reported
white-border/black-screen symptom, not yet a confirmed hardware diagnosis.

The corrected client requires the existing PicoVideo probe, a firmware
version of at least BCD 4.7, plausible page registers, and successful
write-page-bit readback before enabling mode 9. Older PicoVideo firmware
stays on mode 7. Manual cycling also excludes unconfirmed mode 9.

`tools/build_video7.py` additionally produces `build/video7/C64V7.DCK`
and `C64V7.APC`. This diagnostic starts explicitly in mode 7 and starts
with SID playback muted. Its ARM module is byte-identical to C64.APC.
Keep both files together, eject the PC volume, and select C64V7 from the
PicoCart menu. Its startup border identifies progress:

| Border | Last confirmed stage |
|---|---|
| Blue | Z80 client entered |
| Magenta | PicoCart mailbox handshake completed; starting ROM load |
| Cyan | ROM load and C64 initialization completed; guest execution starts |
| Red | Client detected a startup/transport error |

The picture can remain black during the guest RAM test. The model first
reaches BASIC READY after approximately 2.14 million guest clocks, The accelerated replacement executes much faster than the original
prototype; startup is now expected on the order of a few seconds in the
model. Hardware timing remains to be measured. On PicoVideo the visible
border may follow the selected video firmware's border handling.

If cyan remains without a picture after that time, try the local mode
cycle shortcut (Caps Shift + Symbol Shift + M) or the exit chord (those
two shifts plus Space) and report which responds. If the border never
changes from the menu's white, report that separately: the client may not
have reached its first instruction.

The 512x192 attribute-colour mode 7 is distinct from mode 9's 256-colour
pixel pages. The accelerated replacement now adds the custom C64 ULA+ palette.
