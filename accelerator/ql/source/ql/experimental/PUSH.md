# QL generated-PUSH display experiment

This replaces display LDIR loops with PicoCart-generated Z80 PUSH strips for both
ECM planes and Mode 7's bitmap and attribute planes. Firmware compares bitmaps and
emits changed spans rounded to words. Mode 7 sends only changed attribute rows.
Register reuse reduces instruction fetches for repeated words. Bootstrap, ROM
upload and small keyboard-packet operations still use LDIR; the display loop does not.

## Install

**A new PicoCart UF2 is required, even with AJCPU v2.4 installed.** Flash
`firmware/PicoCart_AJPUSH_Experimental.uf2` (v2.5 AJ-PUSH). The normal PicoCart menu
is retained. This is a PicoCart update, not a PicoVideo update.

Copy the matching pairs from `cartridges/` to the PICOCART drive:

- `QLAP.DCK` / `QLAP.APC`: standard 256x192 ECM colour, no PicoVideo required.
- `QLAP7.DCK` / `QLAP7.APC`: PicoVideo mode 7, 512x192 with 8x8 colour attributes.

Select through the usual menu. Caps Shift + 2 sends F2; wait for the empty
microdrive search, then try `PRINT 2+2`. Caps Shift + Symbol Shift + Space exits to
TS2068 BASIC; MENU selects another cartridge. Previous QLAD/QLAD7 pairs are included
as fallbacks. For firmware rollback, use the included AJCPU v2.4 UF2 under
`rollback/` with those QLAD pairs. The new QLAP pairs require v2.5 AJ-PUSH.

## Results

Same 100-checkpoint actual Z80/ARM firmware-model boot, keyboard and PRINT workload:

| | Full-copy LDIR | Dirty-row LDIR | Generated PUSH |
|---|---:|---:|---:|
| ECM modeled serialized time | 23.50 s | 17.61 s | 16.02 s |
| Mode 7 modeled serialized time | 27.35 s | 20.93 s | 18.55 s |
| ECM screen bytes written | 1216512 | 76224 | 44536 |
| Mode 7 screen bytes written | 1368576 | 120960 | 52550 |

PUSH gives about **10% / 13% more throughput than dirty-row LDIR**, or **47% / 47%**
more than full-copy LDIR. Total Z80 work falls by **49% / 55%** versus dirty-row.
Captured screens match the full-copy baselines byte for byte, including attributes.

These are model estimates, not physical-board speeds or measured percentages of
a real QL. They use ARM cycles / 150 MHz plus Z80 T-states / 3.528 MHz. Exact 68008
bus timing, flash/cache effects and physical bus waits are not modeled. The test
hardware timer is uninitialized, so the instruction cap bounds CPU calls; board
timing can differ. Sound/media remain unfinished. The future 512x192x256 backend
remains planned. Mode 7 retains two colours per 8x8 cell.

The module uses 190576 of 212992 arena bytes, leaving 22416: 14128 more free than
the dirty-row module. Main firmware SRAM ends at 0x2007ef84, leaving 4220 bytes;
the two 2 KiB stacks have separate scratch-bank reservations. Menu, USB and DOCK
buffers are retained.

## Interface and checks

`EXPERIMENTAL_PUSH_ATTRIBUTES` defaults OFF. In this firmware, mailbox command 11
retains formats 0 (two ECM planes) and 1 (one bitmap), adds format 2 (two packed
768-byte attribute planes to HOME 5800/7800), and format 3 (disable compiled output
and invalidate history). Bitmap history survives attribute publications. Bitmap
format/range changes and every 64th bitmap publication force a refresh.

QL operation 17 returns the Mode 7 bitmap and `QP01` palette metadata. Bytes 28..30
contain 24 dirty attribute-row flags. First frame, reset and every 64th Mode 7
render mark all attribute rows dirty. Operation 16 returns 1536 raw attribute bytes
at frame offset zero. Attribute compilation uses the preceding bitmap publication's
metadata. This is a single-consumer protocol.

The HOME client saves SP, maps DOCK chunks 0/1 and 4/5, and jumps into the stream.
The compiler restores SP and jumps back to HOME before DOCK is unmapped. Interrupts
remain disabled. Tests execute randomized streams, a worst-case region transition,
attributes and preserved bitmap history. Address/undefined-behaviour sanitizers pass.
Combined tests execute actual Z80 instructions and linked ARM firmware with 2 KiB
firmware-stack checks. Legacy modules/compiled-display compatibility, MEMTEST and
RSCHECK pass. Evidence hashes identify tested artifacts. Physical testing is pending.

## Build

With BUILD.md's toolchain and a locally supplied 48 KiB JS ROM at build/js.rom:

```sh
bash tools/build_ajtaji_push.sh
bash tools/test_ajtaji_push_native.sh
gcc -O1 -g -fsanitize=address,undefined -no-pie runtime/tests/test_push_compiler.c -o build/ajtaji/push/test-compiler
ASAN_OPTIONS=handle_segv=0 build/ajtaji/push/test-compiler
python tools/test_ql.py --push
python tools/test_ql.py --push7
```

Pixel-comparison tests expect the earlier resident/resident7 builds. AJCPU.md has
the baseline build instructions and CPU-source notices. DCKs contain the locally
supplied ROM; code licences do not grant rights to guest ROMs.
