# Dedicated PicoCart DOOM firmware

Self-contained RP2354B PicoCart firmware, using internal flash and SRAM. The
compressed DOOM 1.9 shareware episode and 55 harmonic AY sound effects are
embedded. No external flash/RAM, TSPico or MegaBank is required. The previous
300 MHz build, including the block modes and render/transfer overlap, is running
on the physical cartridge and has been accepted for this first experimental
release. The 252 MHz build has software validation; no hardware FPS claim is made.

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

| M cycle | ID | Logical picture | Display / palette | Per-frame transfer |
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

Full-screen Mode 9 is primarily limited by Z80 pixel-port traffic. Coarser
logical pixels stretched to the same full framebuffer would still require all
98,304 writes. The fast option instead reduces visible area to one quarter.
Both pages are cleared on entry, giving a one-time delay; subsequent updates
write only the centred window. Full-screen output remains available for detail.

All Mode 9 updates are bounded generated Z80 code packets executed from immutable
DOCK 0000. Frequent colours are cached in registers; the HOME interrupt handler
preserves them. Full mode has 24 eight-row packets; the small window has 12.
Page flips occur only after the complete page/window is ready.

## Standard ECM styles

C cycles three genuinely different styles in standard ECM:

- Clean 256x192 colour fit (default): actual ink/paper endpoints, no halftone.
- Clean 128x192 two-bit blocks: coarser, with less colour-fitting work.
- Legacy halftone: the previous ordered-dither and contour renderer.

The clean styles retain sharper shapes and avoid the checkerboard texture, at
the cost of shadow gradations that the native palette cannot directly represent.
Neutral RGB332 source greys are corrected before fitting, reducing false yellow
colouration. The hue-preserving shadow lift remains in all modes.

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


Measured steady-state fixture costs (cold palette/bitmap/page setup excluded):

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
