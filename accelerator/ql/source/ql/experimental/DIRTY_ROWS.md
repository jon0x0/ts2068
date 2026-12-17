# Changed-row colour clients

The original QL has a 7.5 MHz 68008 with an 8-bit external data bus. It is
not a fixed-speed equivalent of a 7 MHz 68000: the difference depends on
instruction mix, memory accesses and video contention. Our timing model
uses 68000 cycle counts, so its clock-equivalent ratios are not hardware
percentages of a real QL.

This update uses spare module SRAM to retain the previous rendered screen
and copies only changed rows to the TS2068/PicoVideo. Pixel conversion and
the guest CPU are unchanged. It preserves the standard ECM and 512x192
PicoVideo mode 7 colour paths.

## Install

If the PicoCart AJCPU firmware from the previous experiment is already
installed, **no further UF2 update is needed**. Its identical UF2 is included
for users who have not installed it yet. It is PicoCart firmware, not a
PicoVideo update. The normal PicoCart menu remains available.

Copy the matching pairs from `cartridges/` to the PICOCART drive:

- **QLAD.DCK / QLAD.APC:** native 256x192 ECM colour, no PicoVideo required.
- **QLAD7.DCK / QLAD7.APC:** PicoVideo mode 7, 512x192 with 8x8 attributes.

Select one in the usual menu. Caps Shift + 2 sends QL F2; wait for the empty
microdrive search, then type `PRINT 2+2`. Caps Shift + Symbol Shift + Space
exits to TS2068 BASIC. The old QLAJ/QLAJ7 pairs may stay on the drive for
comparison; those full-copy pairs are included as fallbacks. The base AJCPU
instructions and limitations are in AJCPU.md.

## Result

On the same 100-checkpoint boot/keyboard/PRINT workload:

| | Previous AJCPU | Changed rows |
|---|---:|---:|
| ECM modeled serialized time | 23.50 s | 17.61 s |
| ECM screen bytes written | 1216512 | 76224 |
| ECM clock-equivalent ratio | 0.756 | 1.009 |
| Mode 7 modeled serialized time | 27.35 s | 20.93 s |
| Mode 7 screen bytes written | 1368576 | 120960 |
| Mode 7 clock-equivalent ratio | 0.650 | 0.849 |

That is about 33% / 31% more throughput in these model workloads, with
94% / 91% fewer screen writes. The captured screens match the full-copy
baselines byte for byte. These are not physical-board benchmarks: exact
68008 timing, flash/cache costs and bus contention are not modeled, and
the test hardware timer is uninitialized. See AJCPU.md for the timing method.
Games that change the whole screen will save much less transfer work.

The module now uses 204704 of its 212992 arena bytes, leaving 8288. The
firmware, its SRAM allocations and the private CPU-service ABI are unchanged.

## Transport and checks

Application operations 14 and 15 return the existing raw ECM/mode 7 bitmaps.
The otherwise unused native palette buffer carries `QD01`, then 24 bytes
of row flags: bit y%8 of byte 4+y/8. Pixel and attribute changes both count.
Mode 7 attribute changes mark all eight affected pixel rows. Its separate
attribute request is skipped if the entire display is unchanged.

The first frame, a format switch and reset force a full copy. Every 64th
render also forces a full refresh to resynchronize display data. Failed
transfers stop the client; the next reset starts with a full copy. Use one
dirty client consistently for a session; the metadata is not a general
multi-consumer graphics protocol.

Native address/undefined-behaviour sanitizer checks cover first/static
frames, reset, format changes, attribute-only changes and periodic refresh.
Actual Z80 plus relocated ARM firmware tests check both colour formats,
keyboard input, the PRINT result, screen equality and reduced copy traffic.
Upstream Thumb-2 CPU fast paths and avoiding full pixel conversion remain
future optimization candidates.

Build with `bash tools/build_ajtaji_dirty.sh`; first capture the full-copy
baselines with `python tools/test_ql.py --resident` and `--resident7`, then test with
`python tools/test_ql.py --dirty` and `--dirty7`. The existing AJCPU firmware
build is a prerequisite. Native cache checks are in
`bash tools/test_ajtaji_dirty_native.sh`.
