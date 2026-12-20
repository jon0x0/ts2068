# QL write-tracked Mode 9 candidate

The candidate is `build/ql-spans/QL_WriteSpans_300MHz_Candidate.zip`.
It contains a matched DCK/APC pair and new 300 MHz firmware. The firmware has
**not been flashed**. The ordinary storage cartridge also has the new display
and joystick defaults and continues to work with existing firmware.

## Defaults

Automatic selection now prefers Mode 9 when the PicoVideo probe confirms it.
Otherwise it selects Mode 7 when detected, or native TS2068 mode 2.
The default joystick assignment is reversed: the right socket drives QL CTL1;
the left drives CTL2. Shift+Symbol Shift+J still swaps them. Display cycling and
return-to-auto controls are unchanged.

## Tracked output

The resident 68000 core marks changed framebuffer words at its direct byte and
word stores, including the stores used by longword, read-modify-write and MOVEM
instructions. Callback writes are tracked too. Identical stores do not mark
words. Tracking covers both QL source screens and both physical Mode 9 pages.
Each dirty word represents eight expanded pixels. Adjacent words become one
span; aligned larger spans use a compact tile header.

Two firmware-owned bitmaps use 8192 bytes. Output uses the existing pixel ports,
with unrolled OUTI loops and eight-pixel tails. This is a generic framebuffer
optimization; it does not depend on recognizing Bruce Lee's drawing routines.
The guest pauses during a multi-packet presentation. Continuation requests
acknowledge preceding output, and a final acknowledgement commits the last
packet before the page flip. An abandoned presentation retains its changes.
Changing source screen, view or backend causes the necessary complete redraw.

The service extension is appended to version 1. Existing cartridges accept its
original prefix. The new tracked APC requires the extension and refuses older
firmware; install its matched firmware before using that cartridge. Native
display modes retain their existing PUSH presenter.

## Measurements and validation

In the ARM model, comparing the old tile cartridge with tracking disabled and
the new tracked cartridge on the same new firmware:

| Case | Tile output | Tracked output |
|---|---:|---:|
| First full screen | 98,304 pixels | 98,304 pixels |
| Unchanged page | 512 pixels | 0 pixels |
| One word changed in each of 16 rows | 2,560 pixels | 128 pixels |

The narrow case sends 95% fewer pixel bytes. Its ARM display work fell by about
27–28%, including mailbox publication and final acknowledgement. Tracking adds
work to stores: the 17-instruction update measured 6074 versus 5436 ARM cycles
with tracking disabled. Full-screen display work increased about 11–12%.
These are modeled operation costs, not measured game FPS or hardware bus time.

Validation includes ASan/UBSan native direct-store and packet tests; actual Z80
word/tile packets, short tails, continuations, 16-bit counts and page flips;
complete pixel comparisons for Mode 4/8; and a 100-round ARM/Z80 QDOS boot and
PRINT 2+2 test. The 896-case CPU differential suite still passes. Automatic
selection checks include absent, legacy, unknown and Mode 9 devices, and the
joystick test covers all 2048 two-port input combinations.

The firmware preserves 300 MHz, 1.20 V, flash divider 6 and the strobe-qualified
bus server, with experimental 68008 timing disabled as in the installed profile.
Its linked BSS is 501,968 bytes. The map places the heap at 0x2007b870 inside
the main 512 KiB RAM; the two 4 KiB core stacks remain in scratch banks.
Application text/data/BSS total 212,255 bytes versus the 212,992-byte limit.

Build and test with:

```
wsl --exec bash tools/build_ql_spans.sh
wsl --exec bash tools/build_ql_spans_firmware.sh
wsl --exec bash tools/test_write_spans.sh
node ql/test_write_spans.js
wsl --exec python3 runtime/tests/benchmark_write_spans.py
```

The firmware script uses the staged actual PicoCart clock-profile checkout in
`build/cpu-next/clock-source` and its existing configured compiler runtime.
It does not edit the external PicoCart project. Retain the rollback firmware
and ordinary cartridge pair in the package when trying the candidate.
