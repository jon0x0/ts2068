# Dedicated PicoCart DOOM firmware

Self-contained RP2354B PicoCart firmware, using internal flash and SRAM. The
compressed DOOM 1.9 shareware episode and 55 harmonic AY sound effects are
embedded. No external flash/RAM, TSPico or MegaBank is required. v0.3 adds
verified boot-copy recovery and stricter power qualification. Earlier 300 MHz
builds had intermittent startup; repeated cold-start reliability with v0.3
remains unconfirmed. Start with 252 MHz. The retained Sierra ECM improvement
is user-confirmed on the physical 300 MHz cartridge. The matching 252 MHz
build has software validation; neither clock has measured hardware FPS or a
stability guarantee.

## Installation and build

Choose `picocart-doom-252mhz-experimental.uf2` or
`picocart-doom-300mhz-experimental.uf2` through RP2350 BOOTSEL.
Start with 252 MHz, especially if 300 MHz has been unstable on your board.
Both are overclock profiles; 252 MHz is a lower-clock alternative, not a
guarantee of stability. The two builds have the same game, controls and modes.
This replaces the normal PicoCart firmware/filesystem. A verified backup of the
original PICOCART files was saved before the first installation. The cartridge
frontend is embedded; no WAD or separate DCK needs copying to the device.

The image occupies 2,094,388 of 2,097,152 flash bytes, including 31,900 bytes of
harmonic data. See `build/doom/firmware-layout.json` for exact code size, SRAM
and checksum information. The ordinary cartridge menu, USB mass storage,
saved games and networking are disabled. Quit restarts the firmware.

For a clean build, extract shareware DOOM1.WAD into `build/doom`. The expected
MD5 is `f0cefca49926d00903cf57551d901abe`. The supplied `Doom (v1.9) (Demo).zip`
is the correct source. The compressed map/graphics asset is upstream
`third_party/rp2040-doom/doom1.whx`.

```powershell
python tools/prepare_doom_audio.py
```

This uses NumPy and the sibling `speech2ay` checkout. Then, in WSL:

```sh
bash tools/build_doom_firmware.sh 300
```

Profiles 150, 200, 252 and 300 MHz are supported, using existing PicoCart voltage,
flash-divider and bus-kernel settings. Hardware frame rates remain unmeasured.

## Display choices

Startup selects full-resolution ULA+ when available, otherwise standard ECM.
M cycles the following list, skipping unavailable capabilities. V cycles only
the three ULA+ resolutions: 256 -> 128 -> 64 -> 256, for quick comparison.

| M cycle | ID | Logical picture | Display / palette | Per-frame screen bytes |
| --- | ---: | --- | --- | --- |
| ULA+ full | 1 | 256x192 | Two colours per 8x1 cell, 64 global slots | 12 KiB |
| ULA+ two-bit blocks | 4 | 128x192 | Four two-pixel positions, two colours per cell | 12 KiB |
| ULA+ four-bit blocks | 3 | 64x192 | Two four-pixel positions, fixed F0 bitmap | 6 KiB attributes |
| Mode 9 fast window | 5 | 128x96 | Centred 256x96 physical-pixel window, 256 colours | 24,576 pixel writes |
| Mode 9 full | 2 | 256x192 | 512x192 physical pixels, columns doubled | 98,304 pixel writes |
| Standard ECM | 0 | 256x192 | Native normal/bright colours, two per 8x1 cell | 12 KiB |

A ULA+ pair must use a legal ink/paper combination in the same palette bank;
64x192 units are not arbitrary independently chosen 64-colour pixels. The
attribute-only mode duplicates eight colours into both halves of each bank,
providing up to 32 global colours (some shared grey/primary entries reduce the
unique count; the current palette has 25 distinct colours). This prevents stripes on flat-colour areas and permits a fixed
bitmap installed only on entry. Only the attributes cross the bus afterwards.
The palette reserves neutral greys and common game colours.

The 128x192 mode samples the centre of each two-pixel source group. It searches
both orientations of the nearest endpoint banks, reducing work compared with
full ULA+. It trades horizontal detail and some colour-fit accuracy for speed.
Full ULA+ retains its existing cached endpoint fit.

Full-screen Mode 9 is primarily limited by Z80 presentation traffic. Coarser
logical pixels stretched to the same full framebuffer would still require all
98,304 writes. The fast option instead reduces visible area to one quarter.
Both pages are cleared on entry, giving a one-time delay; subsequent updates
write only the centred window. Full-screen output remains available for detail.

The v0.1 pixel-port path uses bounded Z80 code packets in immutable DOCK 0000;
the optimized PUSH path uses DOCK 8800. Frequent colours are cached in registers; the HOME interrupt handler
preserves them. Full mode has 24 eight-row packets; the small window has 12.
Page flips occur only after the complete page/window is ready.

## Standard ECM styles

C cycles three styles in standard ECM:

- Sierra 256x192 (default): RGB error diffusion using legal ink/paper pairs.
- Block 128x192: the same mapper with two-pixel horizontal units.
- Bright 256x192: Sierra with an additional hue-preserving shadow lift.

Error diffusion preserves midtones that the earlier clean fit lost to black.
Neutral RGB332 source greys are corrected before fitting to reduce false yellow
colouration. The three-second label identifies each style and resolution.
Historical clean/halftone timings below describe earlier builds.

## Gameplay and audio

- Q/A: forward/back; O/P: turn.
- Enter or joystick fire: attack in-game, confirm menus/title screens.
- Space or U: use/open; H: Escape/menu.
- 1-7: weapons; Caps Shift: run; Symbol Shift: strafe.
- Native joystick: directions and fire.
- M: all available display choices; V: ULA+ resolutions; C: standard ECM style.

Short action taps remain latched until an actual game command consumes them.
The 1 ms alarm samples the mailbox during rendering. The first E1M1 door needs
no key; native regressions open it with a short Space tap despite extra polls,
and verify release before the next use.

Sound uses speech2ay harmonic3 tone/noise frames at 60.1145 Hz: one effect at a
time on all three AY channels. Music, panning and pitch variation are not
implemented. ARM timing is independent of rendering; a private HOME IM2 handler
updates AY at the video interrupt rate, including during screen copies. Joystick
reads are serialized with AY writes. A 50 Hz video system consumes the latest
frame at 50 Hz.

## Overlapping rendering and transfer

The last packet of a frame publishes without waiting for ACK. The next game
frame renders into private buffers while the Z80 consumes that immutable packet.
Before converting/publishing again, ARM waits for ACK. This overlaps engine work
with screen transfer without allocating another DOCK buffer. Multi-packet Mode 9
continues to wait between intermediate packets.

The native pipeline regression runs the real publisher, withholds ACK, advances
to the next completed private render, and checks packet bytes and palette remain
unchanged during the wait. It then acknowledges and checks output can advance.
This verifies ownership, not hardware frame rate.


Published v0.1 steady-state fixture costs (cold palette/bitmap/page setup excluded):

| Mode | ARM cycles for second frame | Z80 cycles for second frame |
| --- | ---: | ---: |
| ULA+ 256x192 | 14,859,519 | 205,730 |
| ULA+ 128x192 | 9,969,514 | 205,730 |
| ULA+ 64x192 | 8,370,184 | 104,111 |
| Mode 9 fast window | 7,583,470 | 424,371 |
| Mode 9 full | 8,545,947 | 1,308,501 |
| Standard clean | 11,710,496 | 207,083 |

These are separate processor measurements, not combined hardware FPS. The
render/transfer overlap is validated for ownership but is not included as a
speedup in this table. Mode 9 fast has a one-time two-page clear on entry.

## Validation

```sh
bash tools/test_doom.sh
bash tools/build_doom_runner.sh --test
bash tools/test_doom_native.sh
node tests/test_doom_client.cjs --native
python tools/render_doom_native.py
```

The strict ASan/UBSan tests cover colour conversion, fixed-bit block semantics,
bounds and generated code. The Cortex-M33 fixture runs all six modes, actual
input/door logic, harmonic AY playback and the snapshot pipeline. Compiler-emitted
layout constants keep test accesses consistent with the target ABI. The real Z80
bootstrap/client executes captured packets with AY interrupts, verifies exact
pixels/palettes, clears window margins, respects page latching, copies the fixed
bitmap once and checks M/V/C capability filtering/debouncing.

Native CPU execution and Z80 timing are measured separately. They do not model
both processors and the physical bus running together. Current results and
previews are under `build/doom`; see `block-modes-report.json` and native logs.

The renderer uses hardware interpolators. Keep the local picoem Cortex-M33 and
interpolator corrections when updating it. Upstream engine source remains in
`third_party/rp2040-doom`; adapted files are generated under `build/doom`.
Retain upstream GPL and other notices when distributing source and binaries.

## Future DCK/APC work

The filesystem-backed WAD reader and portable-engine adapter remain in
`modules/doom`. The portable engine exceeds current module code/RAM limits.
Extending APC limits remains a separate route; this dedicated firmware does not
change the general-purpose runtime ABI or provide a DOOM APC.

## Optimized local candidates

`build/doom/picocart-doom-252mhz-optimized.uf2` and the matching 300 MHz file
contain the following optimizations. These are local hardware-test candidates;
the posted v0.1 release remains a separate build.

- Exact colour-fit caching for repeated full-width and 128-pixel ECM cells,
  with complete key checks and invalidation on palette/fitter changes.
- A native-width sampling shortcut that preserves the original pixels.
- Generated PUSH transfers for standard ECM and every ULA+ resolution.
  Full screens use four 3 KiB bands; attribute-only mode uses two.
- Memory-window PUSH for both Mode 9 sizes, with pixel-port fallback.
- Visible-sample-only colour-cache training for Mode 9 Fast.
- A guarded video-sync wait in place of the unconditional 30 ms page hold.
  It validates a complete 50/60 Hz period before trusting the signal and
  caches the fixed-delay fallback for absent, stuck or implausibly fast input.
  The AY service latches short sync pulses that occur during an interrupt.

Generated packets execute in DOCK 8800..AFFF, preserving the reset bootstrap
at 8000..87FF. Interrupts are masked while SP addresses the screen/window.
Generated code restores the HOME stack before its return trampoline disables
window capture and services the stable AY mailbox. Normal IM2 updates continue
between packets. Controls are polled at packet boundaries. Code remains
immutable until ACK while the next frame renders into private buffers.

HOST B114 selects raw/port output (0), Mode 9 window PUSH (1), or native ECM
PUSH (2). B115 advertises the memory-window capability. Each code packet fits
the existing 10 KiB code slot, and no additional framebuffer is allocated.
The colour-fit cache consumes 11,268 bytes beyond v0.1; BSS is 364,692 bytes.
This reduces game-zone memory and needs physical playtesting across levels.
Both images still fit the cartridge's internal 2 MiB flash and SRAM.

Estimated FPS in the warmed E1M1 fixture:

| Mode | Logical resolution | 252 MHz | 300 MHz |
| --- | --- | ---: | ---: |
| Standard ECM clean | 256x192 | 13.7 | 15.1 |
| ULA+ full | 256x192 | 11.8 | 13.1 |
| ULA+ two-pixel blocks | 128x192 | 15.7 | 17.1 |
| ULA+ four-pixel blocks | 64x192 | 20.2 | 22.6 |
| Mode 9 Fast | 128x96, centred window | 11.3 | 11.9 |
| Mode 9 full | 256x192, doubled columns | 4.3 | 4.4 |

These estimates add separate ARM and Z80 costs without credit for render/transfer
overlap. Mode 9 uses modeled 50 Hz sync. Without a valid sync signal, fixed-delay
fallback estimates at 300 MHz are about 9.1 FPS for Fast and 4.0 FPS for full.
They are not physical hardware rates or whole-game averages. Scene complexity,
flash/bus timing and the physical display affect actual results.

All six native output images compare byte-for-byte against v0.1. Validation
executes actual ARM-generated code on the Z80 and covers stack restoration,
50/60 Hz sync, stuck/rapid signal fallback, capability fallback, bounded AY
update gaps, reset-bootstrap preservation, no-key door input and withheld-ACK
ownership for full ECM, attributes and Mode 9. See
`build/doom/optimized-report.json` for exact costs and artifact checksums.

### Mode 9 unchanged-band candidate

The local history candidate compares the bottom 32 logical rows against the
previous contents of each full Mode 9 video page. Identical eight-row bands
need no screen writes. Elsewhere, repeated solid-colour bands can also be
skipped. Comparisons are exact, with no hashes or visual approximation.
The first band always draws so the frontend can acknowledge its target page.
Mode changes and frontend restarts invalidate the history.

History reuses the existing 16 KiB low DOCK buffer, with 76 bytes of metadata;
no additional framebuffer is allocated. The first two frames populate both
pages. Mode 9 Fast keeps its existing transfer path: the prototype saved writes
there but display-sync timing absorbed the saving and comparisons added CPU cost.

In the moving/firing E1M1 fixture, full Mode 9 skipped 8.9% of screen writes
over warmed frames 3–16. Estimated serial ARM/Z80 FPS rose from 4.31 to 4.60
at 252 MHz and 4.41 to 4.71 at 300 MHz. These are modeled 50 Hz figures,
not hardware measurements; the gain depends on the scene. Exact page output,
frontend restart invalidation, AY servicing and stack restoration are checked
by `tools/test_doom_history.py`; results are in
`build/doom/mode9-history-report.json`. Local candidates use the filename
`picocart-doom-{252,300}mhz-history.uf2`; published v0.1 is unchanged.

### Temporary setting labels

The label candidate shows a white-on-black label at startup and after a video
mode, rendered resolution or active ECM style changes. It disappears three
seconds after the last setting change; normal movement does not keep it open.
Text scales with the sampling units so it remains readable in 64-column ULA+
and Mode 9 Fast. `SRC` identifies the rendered source resolution.

| Label | Display output | Source |
| --- | --- | --- |
| ECM SIERRA | 256x192 | 256x192 |
| ECM BLOCK | 256x192 | 128x192 |
| ECM BRIGHT | 256x192 | 256x192 |
| ECM ULA+ | 256x192 | 256x192, 128x192 or 64x192 |
| MODE 9 | 512x192 | 256x192 |
| MODE 9 FAST | centred 256x96 window | 128x96 |

HOST B117 advertises label support from the frontend. The renderer overlays
only the private source frame; existing transfer ownership, Mode 9 history
comparison and generated PUSH paths remain in use.

### Standard ECM Sierra Lite colour candidate

The default ECM mapper selects one legal ink/paper pair for each 8x1 cell,
then applies Sierra Lite RGB error diffusion inside that constraint. The
error travels across cell boundaries, retaining natural midtones rather than
clipping them to black. This replaces the old hue-only ordered halftone.
The kernel sends half the error right, a quarter down-left and a quarter down;
fixed-point rounding remainder goes down to conserve error. See the
[reference implementation's kernel](https://pkg.go.dev/github.com/makeworld-the-better-one/dither#SierraLite).

The implementation uses integer arithmetic, a single 1,548-byte stack row,
precomputed mixture-fit costs, and a 512-entry exact source-cell pair cache.
Existing converter storage holds both the lookup tables and cache, with no
additional framebuffer or persistent RAM allocation. Diffusion always runs,
even on a cache hit, so incoming error is respected. Each frame starts with
zero error, giving identical output for a static source.

`C` cycles Sierra at 256x192, Sierra at 128x192 in two-pixel blocks, and a
brighter 256x192 variant. Bright uses a hue-preserving shadow lift. The source
RGB colours remain natural; the experimental blue/cyan neutral ramp was
replaced by this mapper before installation. Actual native/Z80 previews and
checks are generated by `tools/test_doom_ecm_colour.py`.

The diffusion translation unit uses `-O3`; the rest of the firmware remains
size optimised. The final build reproduces every pixel from the first Sierra
implementation while reducing full-width ARM frame cost from 25.53 to 19.27
million cycles in the two-frame E1M1 fixture. Modeled serial rates are:

| Sierra setting | 252 MHz estimate | 300 MHz estimate |
| --- | ---: | ---: |
| 256x192 | 9.04 FPS | 10.17 FPS |
| 128x192 blocks | 11.03 FPS | 12.26 FPS |
| Bright 256x192 | 8.93 FPS | 10.03 FPS |

These are separate ARM/Z80 costs, with no render/transfer overlap credit,
not hardware FPS or whole-game averages. Sierra preserves tones at a speed
cost versus the previous clean colour fit (about 15.1 FPS modeled at 300 MHz).
Both 252 and 300 MHz Sierra profiles are packaged for v0.2, as
`build/doom/picocart-doom-{252,300}mhz-sierra.uf2`. The 300 MHz colours are
user-confirmed; intermittent startup remains an open hardware issue.
See `build/doom/ecm-colour/sierra-speed-report.json` for
the 300 MHz checksum, costs and pixel-equivalence checks; release metadata
contains checksums for both clock profiles. The user reports improved ECM
visibility on the physical monitor.

### v0.3 boot recovery

The user reports intermittent 300 MHz startup in earlier builds. v0.3 adds
two targeted changes, packaged for both 252 and 300 MHz:

- ROM first copies a 53-byte loader into HOME DF00 and verifies two modulo-256
  sums before executing it. That loader copies the frontend from DOCK 8100
  to HOME C000 and verifies it before entering C000. Each stage retries a bad
  copy automatically. A red border indicates a retry; success restores black.
- The cartridge buffer requires ten consecutive ADC samples above the existing
  power-on threshold. Previously, samples in the hysteresis band did not reset
  the startup counter, allowing scattered good readings to accumulate.

The longer copy/verification loop executes from Timex RAM. A clean startup
uses 2,098 ROM reads versus at least 3,933 in the previous ROM-resident LDIR
copy alone, about 47% fewer. Total verified startup is 103,933 Z80 T-states
(about 29 ms at 3.528 MHz). The 16 KiB cart, PUSH slot and final client addresses
are preserved; DF00 is temporary bootstrap storage below the HOME stack.

Fault injection corrupts every loader/frontend byte individually, multiple
consecutive copies, and opposing errors which cancel the first sum. Successful
recovery always produces the exact frontend. Persistent corruption stays in
the retry loader. All six Z80 video paths, AY, input and stack checks pass.
Power qualification, threshold boundaries and brownout behaviour pass sanitizer
tests. These checks do not reproduce physical propagation, initial cartridge
header detection or CPU overclock instability; repeated hardware cold starts
are still required. Clock, voltage, and running cartridge kernels are unchanged.
The 300 MHz v0.3 image has been installed for hardware testing. Repeated
cold-start reliability is not yet confirmed; 252 MHz remains the starting point.
