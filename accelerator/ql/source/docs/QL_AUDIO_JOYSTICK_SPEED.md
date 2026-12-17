# QL audio, joystick and fast display mode

Use the matching `build/ajtaji/storage/QL2068.DCK` and `QL2068.APC` pair.
These changes work with the installed v2.10 CPU firmware; no new UF2 is needed.

## Controls

- The TS2068 **left** joystick socket defaults to QL CTL1: cursor keys and Space.
- The right socket maps to CTL2: F4/F2/F1/F3/F5 for up/down/left/right/fire.
- Caps Shift + Symbol Shift + J swaps the sockets. The setting lasts until exit.
- Caps Shift + Symbol Shift + T toggles fast display mode. It presents one current
  screen per three CPU/input rounds, discarding the intermediate screens.
  Normal refresh is the startup default; changing the view forces a fresh screen.
  Input polling and emulated CPU/interrupt/microdrive activity continue on skipped
  rounds. This is an unthrottled frameskip option, not a guaranteed real-time lock.

For Chess, use CTL1 (left socket), directions to move the board cursor and fire
as Space. The native Chess test verifies the right-direction cursor movement;
physical joystick testing is still needed.

## Sound

Sound defaults on through the TS2068 AY chip, channel A. Test in QL BASIC:

```
BEEP 10000,50
BEEP 0,50
BEEP
```

These produce a timed tone, a continuous tone, then stop. IPC sound-active status
tracks the guest duration. AY pitch approximates the original IPC speaker's
frequency; finite duration uses nominal 72-microsecond QL units in guest time.
Gradient sweeps, wrap, random and fuzzy effects are not yet synthesized. This is
basic BEEP support, not complete 8049 sound emulation.

Audio metadata shares unused display-palette bytes, avoiding an additional
frame transfer. Tone changes and stopping reach AY at presentation boundaries,
so fast display mode also lowers audio update cadence. A newly completed short
beep plays for one presentation interval rather than being lost entirely.
Opening the media browser mutes AY; resuming updates it with the next screen.
All fourteen AY sound registers are restored on normal emulator exit.

Pitch reference: the IPC's 11 MHz / 15 machine-cycle clock and parameter layout,
as documented in [esp32ql's IPC sound implementation](https://github.com/rlucencic/esp32ql/blob/main/components/ql/beep.c).
The Z80 implementation here uses its own period table and frame-boundary output.
Joystick mappings follow the [QL manual](https://www.sinclairql.net/djw/docs/ebooks/olqlug/QL%20Manual%20-%20Concepts.htm).

## CPU work

Idle CPU batches increase from 128 to 512 guest clocks, bounded by the next frame
interrupt. While a microdrive is selected they retain the 128-clock budget.
This reduces repeated CPU service-call and state synchronization overhead.
At 150 MHz, modeled boot CPU work fell from 1.874 to 1.476 seconds (21.3% less),
with identical guest instructions, clock count, PC and complete screen hash.
It excludes upload, display, Z80 work and physical cartridge-bus waits.

A separate `-O2` firmware candidate saved only about 1% of the same workload;
it is not needed for this update. No overclock has been applied. RP2350 is
[specified at 150 MHz](https://www.raspberrypi.com/products/rp2350/).
Higher clocks would require physical USB, flash, cartridge-bus and sustained-load
tests. They cannot speed up the TS2068 Z80 itself.

## Checks

- Assembled Z80: 2048 paired joystick combinations, keyboard merge, release,
  socket swap debounce and register restoration.
- Assembled Z80: all 256 pitch bytes with finite/indefinite duration, short-tone
  latch, explicit stop, mute/resume, invalid metadata and AY restoration.
- Stock QL ROM: actual BEEP commands, pitch encoding, continuous sound, stop and
  finite expiration through published metadata.
- Complete ARM/Z80 cartridge tests exercise F2 startup and PRINT 2+2.

Hardware listening and wall-clock measurements remain necessary; modeled checks
do not establish analogue audio quality or real-time hardware performance.

## Final measured result and installation

The final matched DCK/APC pair passed both full ARM/Z80 runs. For the same
39.983 guest seconds, modeled serial time was 25.256 seconds at normal refresh
and 20.886 seconds with frameskip: respectively 1.583x and 1.914x guest speed.
The earlier sound-enabled, 128-clock-batch baseline took 29.629 seconds.
Frameskip reduces the final normal-mode modeled cost by 17.3% on this workload.
These numbers exclude physical cartridge-bus waits and are not measured FPS.

The final native storage suite passed boot, DIR, SAVE, flush/eject/remount,
FORMAT and reload. Copies on F: were verified by SHA-256. No UF2 was flashed.
The previous installed pair is backed up in
`build/ql-audio-joystick-speed/previous-installed`.
