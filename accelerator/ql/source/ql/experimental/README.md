# PicoCart AJCPU experiment

This package tries the generated 68000 core from ajtaji's
AmigaEmulatorPicoSeries in QLEmu2068. It includes a **new matching PicoCart
firmware** and two cartridge pairs. It is ready for physical evaluation,
not a hardware-validated release. Nothing is flashed automatically.

## Install

1. Keep your green-tested v2.3 firmware for rollback. Disconnect PicoCart
   from the TS2068 and use its normal BOOTSEL/USB update procedure to install
   `firmware/PicoCart_AJCPU_Experimental.uf2`.
2. Copy the matching DCK/APC pairs from `cartridges/` onto the PICOCART drive,
   keeping each pair in the same folder. Eject cleanly.
3. Use the normal PicoCart menu to select **QLAJ** for native TS2068 ECM
   colour (256x192, 8x1 attributes; no PicoVideo required), or **QLAJ7** for
   PicoVideo mode 7 (512x192, 8x8 attributes).
4. Press **Caps Shift + 2** for the QL's F2 TV layout. Wait for its empty
   microdrive search to finish, then type `PRINT 2+2` and Enter.

The normal PicoCart menu and existing cartridge support remain in the
firmware. The new UF2 stays below the existing 512 KiB firmware boundary;
the storage partition layout is unchanged. Rollback firmware is included
in `rollback/`. The prior standalone rocket68 cartridges remain available
separately and do not require this experimental CPU service.

The old v2.3 firmware cannot execute QLAJ/QLAJ7: the client checks for service
availability and shows a red border on failure. Always install this UF2
with these pairs. A blue border indicates ROM upload, black starts emulation.

## Keyboard

Letters/numbers, Space and Enter map directly. Caps Shift + 1..5 sends
F1..F5. Caps Shift + 6/7/8/9 sends Down/Up/Right/Left. Symbol Shift + K/J/L
sends plus/minus/equals; Symbol Shift + N/M/V/C sends comma/period/slash/question
mark. Caps Shift + Symbol Shift + Space exits to TS2068 BASIC; use the
PicoCart MENU button to select another cartridge.

## What changed

The upstream semantic generator now has an experimental GNU C output adapter.
It uses threaded dispatch, word-swapped guest memory and bounded batched CPU
execution. **The upstream hand-written Thumb-2 fast paths are not yet ported.**
The interpreter code and immutable dispatch tables reside in firmware flash.
All mutable CPU state is in the application arena, alongside the 128 KiB
guest RAM, 48 KiB ROM and video buffers. A private optional native service
provides the entry points. The accelerator remains ABI 2; this private service
is an experimental binary contract, not a finalized public CPU API.

The QL application occupies **190352 of 212992 arena bytes**, leaving 22640.
The final linker map shows **164 additional main-SRAM bytes** versus v2.3,
with 4228 bytes left in the firmware heap region. It does not borrow the
menu, USB or live DOCK buffers. The UF2 uses 252928 flash bytes.

## Validation and speed

- Native real-ROM boot, keyboard, PRINT, ECM and mode 7 checks pass.
- 896 seeded arithmetic/logic/flags cases agree with rocket68.
- Existing packet/exception/STOP tests and native address/undefined-behaviour
  sanitizer checks pass. This is not the upstream million-case test suite.
- Actual Z80 client plus relocated ARM module and flash-resident firmware
  passes 100 loop checkpoints and the rendered `4` check in each colour mode,
  with the runner checking its 2 KiB firmware stack boundary.
- MEMTEST and RSCHECK pass on the new firmware model and exit to reset.
- The service's absence on the old firmware is rejected without an ARM fault.

The actual-firmware model's small 4096-instruction CPU loop is about **8.0x**
faster than rocket68. The full boot/keyboard/display workload gives 0.756
clock-equivalent speed in ECM and 0.650 in mode 7, versus 0.175 and 0.169
previously: about **4.3x / 3.8x** faster in those model workloads.

These are model estimates, not measured percentages of a real QL. Flash/cache
timing, physical bus contention and precise 68008 bus timing are not modeled.
The firmware-model tests do not initialize the board's hardware timer, so the
4096-instruction cap, rather than the physical 2 ms advisory timer, bounds
those calls. The real board's timer can change the instruction count per call
and the balance between CPU work and display refresh. Hardware timing and
real-QL benchmark comparisons remain to be done. Sound and media are still
unfinished; mode 9 remains a planned backend.

## Rebuild

With the dependencies in source/BUILD.md and your own 48 KiB JS QL ROM at
`build/js.rom`:

```sh
bash tools/build_ajtaji_resident.sh
bash tools/build_ajtaji_video7.sh
bash tools/test_ajtaji_differential.sh
python tools/test_ql.py --resident
python tools/test_ql.py --resident7
```

The source includes upstream MIT notices and exact source blob identities in
`third_party/ajtaji68k/UPSTREAM.json`. Guest ROMs are excluded from the source
tree. The DCKs contain the locally supplied ROM; upstream's code licence does
not grant rights to QL system ROMs.
