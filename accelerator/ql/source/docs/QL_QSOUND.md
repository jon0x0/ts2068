# QSound AY passthrough for Bruce Lee

The later [animation update](QL_ANIMATION_SPEED.md) retains this sound mapping,
adds cached Mode 9 output and larger CPU batches, and supplies the current pair.
The sizes and performance figures below describe the earlier QSound-only build.

Use the rebuilt matching `build/ajtaji/storage/QL2068.DCK` and `QL2068.APC`.
The installed PicoCart firmware can remain at **300 MHz**. This change does
not replace the UF2 or change any hardware clocks. The TS2068 AY remains at
1.76475 MHz, while the emulated original QSound AY uses the QL's 750 kHz E clock.

The supplied `qlsoftware/brucelee.mdv` checks `$C0000` for `$4AFB0001`, initializes
the MC6821 at `$C2000..$C2003`, and writes AY registers through its parallel ports.
The old emulator implemented IPC BEEP only, so this game's AY writes were lost.

The new interface models PIA data/direction/control registers, the AY address
latch, readback, register masks and repeated envelope-shape writes. Palette
metadata forwards registers 0..13 to the TS2068 client. Tone, noise and envelope
periods are rounded after multiplication by 2353/1000. Values above the physical
AY register range saturate; low-frequency noise and very long envelopes therefore
cannot always be reproduced exactly. Guest I/O registers 14/15 remain virtual;
the TS2068 joystick input and original port B direction are preserved.

The client preserves envelope phase between unchanged snapshots and retriggers
it on another guest register-13 write, even if its value is unchanged. Original
BEEP playback, mute/resume and restoration of all sound registers remain intact.
QSound is prioritized once a game starts using it; simultaneous IPC BEEP mixing
is not implemented. This is the original QSound direct-register interface, with
a valid no-op expansion header for QDOS boot, not the QSound extension
ROM/BASIC command set, printer,
QSound2 FM or a general expansion ROM implementation.

## Execution speed and timing

Ordinary guest ROM/RAM accesses keep their original fast paths; QSound address
decoding runs only for accesses outside them. No software AY waveform synthesis
runs on PicoCart: the physical TS2068 AY produces the sound. Period conversion
runs at display publication. The client sends at most 14 register writes per
presented frame, with register 13 written only when needed.

The application still fits the fixed 208 KiB arena. The storage display compiler
buffer is 1280 bytes rather than 2048; large updates can use more transfer pages.
The firmware clock increase helps ARM execution, while Z80 output and cartridge
bus transfers retain their own costs. Older 150 MHz benchmark percentages must
not be treated as measurements of the present 300 MHz hardware.

Audio currently uses the existing display metadata transfer. It samples the
latest AY register state at each presentation, not every guest write. Fast display
mode presents one screen per three CPU/input rounds, so intermediate notes and
multiple envelope strobes can be lost. Playback tempo follows the unthrottled
guest, and no real-time music guarantee or hardware listening result is claimed.
A queued audio stream independent of video would be a separate firmware change.

## Reproduce validation

```
python tools/inspect_brucelee_sound.py
wsl --exec bash -c 'gcc -std=c11 -Wall -Wextra -Werror ql/test_qsound.c -o build/test-qsound && build/test-qsound'
wsl --exec bash tools/build_ql_storage.sh
node ql/test_audio.js
node ql/test_joystick.js
wsl --exec bash -c 'QL_MEDIA_CFLAGS="-O2 -DQL_TEST_HOOKS" QL_MEDIA_TEST_SOURCE=ql/experimental/test_brucelee_sound.c QL_MEDIA_EXEC=build/ql-storage/test-brucelee-sound QL_MEDIA_LOG=build/ql-storage/brucelee-sound.log bash tools/test_ql_media_native.sh'
```

The private routine test executes the supplied game's actual initialization,
song-start, 1000 music ticks and stop routines through the 68000 emulator. It
observes 21 audible snapshots and 10 changing register snapshots for song 0.
The Z80 test executes the assembled client and checks all three tone channels,
noise/envelope register forwarding, envelope retrigger/phase, joystick isolation,
mute/resume, BEEP fallback and restoration. These are functional model tests.
No game bytes belong in a distributable emulator package.

## Final validation and speed result

The supplied microdrive booted through QDOS to Bruce Lee's menu with QSound
active in 255 later samples. The complete load/menu check also passed native
AddressSanitizer and UndefinedBehaviorSanitizer. This is a model result, not a
physical listening or gameplay-speed measurement.

The final ARM/Z80 cartridge test passed 100 rounds, 8750 mailbox exchanges and
verified the displayed `PRINT 2+2` result. At an estimated 300 MHz ARM / 3.528 MHz
Z80, the existing fast-display BASIC workload changes from 11.107 to 11.145
modeled seconds for approximately 39.983 guest seconds: **0.34% more cost**.
The ratio changes from 3.600x to 3.588x guest clock-equivalent speed. This is a
BASIC workload with QSound idle, not Bruce Lee FPS, and does not model physical
bus waits or overclock-dependent flash/cache timing. Active QSound output takes
1971 Z80 T states per repeated snapshot, approximately **0.559 ms** at the stock
TS2068 clock; this cost is unaffected by the PicoCart overclock.

The final application arena footprint is 212896 / 212992 bytes. The paired
DCK/APC and evidence are collected in `build/ql-qsound/QL2068_QSound.zip`.
Only the paired cartridge files need updating; keep the current 300 MHz UF2.
