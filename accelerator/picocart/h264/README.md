## Clock choice: 252 or 300 MHz

Start with the **252 MHz UF2**, especially if the 300 MHz build has been
unstable on your PicoCart. Both contain the same JPEG/H264 services and bus
fixes. Both are overclock profiles; the lower clock is an alternative rather
than a guarantee of stability on every board. Keep the 300 MHz build available
for boards that run it reliably. MENU opens the cartridge menu at the selected
clock; it does not select a slower speed.

The new 252 MHz shared build passed image-layout/SRAM checks and actual ARM
firmware tests with JPEG in all three modes and H264 in ECM and Mode 9.
It has not received new physical hardware qualification. The original 300 MHz
physical boot/storage checks remain specific to that build. Functional-model
timings are not hardware frame rates. The 150 MHz recovery download remains
available through BOOTSEL.

These are regular shared media firmware images, distinct from dedicated DOOM
firmware, which replaces normal cartridge storage.

# H264 video acceleration — release v0.5

One loadable `PicoCart Video Services.dck/.apc` pair plays every converted video.
TinyH264 decodes restricted H264 on the RP2350; the Z80 executes compiled PUSH
instructions into ECM or the hidden Pico Video page. TSPico loads compressed data into
4 MiB MegaBank SRAM first. Playback loops from SRAM, with black border and
SPACE returning to BASIC. No direct Pico-to-Pico DMA or audio is implemented.

## Setup and conversion

Install the shared media runtime once, copy both matching Video Services files
to PICOCART, and select that cartridge (it leaves HOME BASIC available).
Disable TSPico's cartridge responder with `SAVE "tpi:dock" CODE 0,3` while keeping
its disk/tape services. Use ROM 2.5+, modern TSPico firmware and MegaBank v4+.
Both JPEG and H264 use the same firmware; select the appropriate service pair.

The browser converter works locally: choose your video, output mode, crop/contain,
size, fps cap and directory. It validates the output with TinyH264 WebAssembly
and creates the numbered TAPs. Your input video stays on your computer.
Copy the generated folder to TSPico's `TAP` directory and run `START.TAP` there:

```basic
SAVE "tpi:cd /MYVIDEO"
LOAD "tpi:START.TAP"
LOAD ""
```

Y authorizes SRAM replacement; loading shows elapsed time and estimated time
remaining, with page readback. SPACE cancels loading or stops playback. Clips
loop without reloading TAPs. Existing RAM-disk contents in used pages are replaced.

| Output | Decode size | Display | Palette |
|---|---|---|---|
| Standard Timex ECM | 128x96, 176x144, 256x96 or 256x192 | Up to 256x192, 8x1 cells | Native colours; ULA+ off |
| ECM ULA+ | Same | Up to 256x192, 8x1 cells | Four trained per-video banks / 64 programmable slots |
| Pico Video 512x192x256 color mode | 256x96 or 256x192 | 512x192, duplicated columns | Fixed 256-colour GRB332 |

Balanced 256x96 doubles scanlines. Native 256x192 uses intra-only encoding.
6 fps is the default input/cap, not a promise of hardware playback speed.
The player retains every frame and slows playback if it misses the cap.
Pico Video requires registers 50h–53h / the memory write window, dual pages and VSYNC.
Conversion matches gamma 1.3 by default; it does not change EEPROM/card gamma.

Desktop equivalent:

```text
python tools/build_picocart_video.py input.mp4 --mode hdmi256 --size 256x192 --directory MYVIDEO --output build/my-video
```

Use `--mode ecm` for ULA+ or `--mode ecm-standard` for native Timex colours.
Unsupported H264 is re-encoded to Baseline/CAVLC with a single reference, no
B-frames, one slice, AUD boundaries and bounded access units. TinyH264 is a
deliberately restricted decoder, not an arbitrary H264-file player.

## Performance and overclocking

### Estimated uncapped FPS by mode and resolution

| Mode | Decode size | Display | PicoCart 150 MHz | PicoCart 300 MHz OC | Future local decode 150 MHz | Future local decode 300 MHz |
|---|---|---|---:|---:|---:|---:|
| ECM ULA+ window | 128x96 | 128x96 window on 256x192 | 8.2 | 11.3 | 15.2 | 30.4 |
| ECM ULA+ window | 176x144 | 176x144 window on 256x192 | 5.5 | 8.1 | 8.7 | 17.4 |
| ECM ULA+ balanced | 256x96 | 256x192; rows doubled | 5.4 | 7.5 | 9.9 | 19.8 |
| ECM ULA+ native | 256x192 | 256x192 | 4.0 | 6.1 | 6.0 | 12.1 |
| Pico Video 512x192x256 color mode | 256x96 | 512x192; columns/rows doubled | 2.2 | 2.8 | 12.1 | 24.2 |
| Pico Video 512x192x256 color mode | 256x192 | 512x192; columns doubled | 2.1 | 2.7 | 8.8 | 17.6 |
| RGB565 local framebuffer (future) | 256x96 | 256x192 proposed | — | — | 12.2 | 24.3 |
| RGB565 local framebuffer (future) | 256x192 | 256x192 proposed | — | — | 8.8 | 17.7 |

These are estimates from the earlier matched 24-frame / four-second segment,
**not physical playback measurements**. 150 MHz is the stock-clock comparison;
the 300 MHz performance UF2 is available alongside a 252 MHz alternative. Only the ARM part
is scaled for overclocking: `fps = 1000 / (fixed_Z80_ms + ARM_ms_at150 * 150 / MHz)`.
The fixed portion includes compressed-input transfers and Z80 presentation;
the ARM portion includes decoding/fitting and compilation/publication. Initial
SD staging and deliberate frame pacing are excluded. Encoder settings differ
by resolution; this is not an isolated pixel-count comparison.

Future columns assume a separate full decoding core, a local framebuffer,
compressed input already available and independent scanout. They remove Z80
output transfer; they are an architectural estimate, not current PicoCart
functionality. RGB565 is not implemented by this player. If compressed data
still uses the current Z80 feed, those future rates will be lower.

Standard Timex ECM is also supported at the four listed decode sizes, with
native colours and ULA+ disabled, but it was not separately timed in this
comparison; the ECM numbers above are the palette-enabled ULA+ benchmark.
Existing 6 fps clips remain capped at 6 fps even when the estimate is higher.


### CPU-only comparison

| CPU workload | 150 MHz ARM model | 300 MHz projection |
|---|---:|---:|
| Balanced 256x96 decode + ECM fit, matched 24 frames | ~101 ms average | ~50.5 ms |
| Original encoding, same comparison | ~125 ms average | ~62.5 ms |
| Native 256x192 intra decode + ECM fit | ~164 ms average | ~82 ms |

These are CPU-model/projection figures and exclude SRAM-to-cart input, PUSH
publication, Z80 drawing and scanout. They are not end-to-end fps. The larger
Pico Video picture transfers 98,304 bytes per frame; its Z80 drawing cost remains
even when the PicoCart decoder is overclocked. A 300 MHz PicoCart does not
increase the TS2068's 3.528 MHz clock.

The 300 MHz performance firmware uses 300 MHz / 1.20 V and the strobe-qualified server,
including MENU-held boots. 150 MHz recovery is provided. The 300 MHz build has
verified physical boot/clock and USB writes; original H264 playback was user-
confirmed, while latest profile-specific sustained fps still needs measurement.
Both H264 Pico Video and JPEG decode/convert/PUSH cache passed actual ARM tests on
the same exact shared firmware binary. Functional/model tests do not qualify
every board, power supply or overclock.

## Samples, source and licenses

The screenshots/GIFs are short decoded-output excerpts from Star Wars and Back
to the Future Part III, published with the user's authorization to illustrate
the converter. Film imagery retains its original rights. GIFs preview the
6 fps source cap; they are not camera recordings or hardware-speed evidence.
The full movies and local movie TAP bundles are not in these public downloads.

TinyH264/integration and browser decoder/converter are GPL-3.0; other components
retain their notices. Browser FFmpeg is the vendored single-thread core 0.12.10;
the converter's licenses page links its source and build recipe. Source includes
the actual service/player code, local TinyH264 fixes, browser integration,
protocol tests, build tools and a runtime source snapshot.
Firmware source: https://github.com/jon0x0/2068PicoCart/tree/feature/jpeg-h264-fast-default
