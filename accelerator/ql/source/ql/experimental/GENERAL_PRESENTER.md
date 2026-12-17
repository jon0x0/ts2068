# Generic PUSH presenter: experimental PicoCart v2.6

The shared presenter now runs in firmware and is used by both QL display clients.
It accepts plane geometry and converted screen bytes instead of QL-specific screen
formats. It supports linear and TS bitmap row layouts, source/destination strides,
odd byte widths, bounded batches, acknowledged dirty history and cancellation.
The shared Z80 runner is video/presenter_client.inc; the compiler is
video/push_presenter.c. Neither contains a QL guest operation number.

## Install

**Flash the included firmware/PicoCart_GeneralPresenter_Experimental.uf2.** This
v2.6 build is required for QLGP clients. The normal PicoCart menu remains available;
this is not a PicoVideo firmware update. Copy the matching cartridge pairs to the
PICOCART drive and select them through the menu:

- QLGP.DCK / QLGP.APC: native 256x192 ECM colour; no PicoVideo needed.
- QLGP7.DCK / QLGP7.APC: PicoVideo mode 7, 512x192 with 8x8 colour attributes.

Caps Shift + 2 sends F2. Wait for the empty microdrive search, then type PRINT 2+2.
Caps Shift + Symbol Shift + Space exits to TS2068 BASIC; MENU selects another cart.
QLAP/QLAP7 pairs are included for comparison/fallback and work on this firmware.
The previous v2.5 AJ-PUSH UF2 is included for rollback; use QLAP pairs with it.
MEMTEST/RSCHECK cartridge pairs are included for checking the new firmware.

## Results and limits

Same actual Z80/ARM firmware-model 100-checkpoint boot/keyboard/PRINT workload:

| Output | Dirty-row LDIR | QL-specific PUSH v2.5 | General PUSH v2.6 |
|---|---:|---:|---:|
| ECM | 17.61 s | 16.02 s | 16.39 s |
| Mode 7 | 20.93 s | 18.55 s | 19.14 s |

The general interface incurs some additional configuration/acknowledgement work.
Both final screens match the earlier full-copy baselines byte for byte and print
4 correctly. These are model times, not measurements on hardware or percentages
of a real QL: physical bus/flash/cache effects and precise 68008 timing are absent.
The test hardware timer is uninitialized, so the instruction cap bounds CPU work.

The actual linked firmware also passed 1303 generated-code batches covering
multiple planes, C64-style 160-byte rows with padded stride, odd edges, TS row
mapping, static suppression, disjoint attribute updates, ownership locks, stale
ACK rejection, invalid configurations and abort/restart. Native compiler tests
pass address/undefined-behaviour sanitizers, including full C64/Williams-sized
staged inputs. Legacy firmware/display compatibility, MEMTEST and RSCHECK pass.
Combined QL tests check the firmware's 2 KiB stack boundary. Physical testing is
still pending. Evidence is bound to the tested artifacts by SHA-256.

The module is unchanged from QLAP: 190576 bytes of the 212992-byte arena, leaving
22416. Firmware main SRAM ends at 0x2007f0cc, leaving 3892 bytes before the main
RAM limit, with stacks in separately reserved scratch banks. Flash image: 258504
bytes. No second full-frame allocation is added to firmware.

A C64 emulator can use this presenter after rendering its modes/sprites/raster
effects into image bytes. This release does not include a C64 CPU/machine emulator.
Future Williams modes and 512x192 byte-colour output still need real video-board
adapters. The staging transport does not itself implement their bank/port/palette
interfaces. The current source staging buffer stays 12288 bytes and destination
window stays HOME 4000..7FFF. Larger inputs must be converted/staged in strips.
Mode 7 retains its two-colours-per-8x8-cell conversion; audio/media remain unfinished.

## Developer contract and build

See docs/presenter-mailbox.md for commands 21..25, the 80-byte plane descriptor,
frame ownership and generation/page ACK tokens. include/presenter_mailbox.h defines
the wire layout. This is an optional experimental mailbox endpoint; it does not
advertise the broader proposed ACX VIDEO service table. Legacy command 11 formats
remain supported. The source package contains the general presentation design.

With BUILD.md's tools and a locally supplied 48 KiB JS ROM at build/js.rom:

```sh
bash tools/build_general_presenter.sh
bash tools/test_push_presenter.sh
python3 runtime/tests/test_general_presenter.py
python tools/test_ql.py --general
python tools/test_ql.py --general7
```

The generic ARM firmware test is run under WSL/Linux; the combined launcher runs
from Windows with Node and launches its ARM worker through WSL. Pixel comparisons
expect the previous resident/resident7 baseline artifacts. To reproduce legacy
comparisons, follow AJCPU.md. Code licences do not grant guest ROM rights.
