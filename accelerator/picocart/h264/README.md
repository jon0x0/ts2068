# H264 video acceleration — release v0.5

One loadable `PicoCart Video Services.dck/.apc` pair plays every converted video.
TinyH264 decodes restricted H264 on the RP2350; the Z80 executes compiled PUSH
instructions into ECM or the hidden HDMI page. TSPico loads compressed data into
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
| HDMI mode 9 | 256x96 or 256x192 | 512x192, duplicated columns | Fixed 256-colour GRB332 |

Balanced 256x96 doubles scanlines. Native 256x192 uses intra-only encoding.
6 fps is the default input/cap, not a promise of hardware playback speed.
The player retains every frame and slows playback if it misses the cap.
HDMI requires registers 50h–53h / the memory write window, dual pages and VSYNC.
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

| CPU workload | 150 MHz ARM model | 300 MHz projection |
|---|---:|---:|
| Balanced 256x96 decode + ECM fit, matched 24 frames | ~101 ms average | ~50.5 ms |
| Original encoding, same comparison | ~125 ms average | ~62.5 ms |
| Native 256x192 intra decode + ECM fit | ~164 ms average | ~82 ms |

These are CPU-model/projection figures and exclude SRAM-to-cart input, PUSH
publication, Z80 drawing and scanout. They are not end-to-end fps. The larger
HDMI picture transfers 98,304 bytes per frame; its Z80 drawing cost remains
even when the PicoCart decoder is overclocked. A 300 MHz PicoCart does not
increase the TS2068's 3.528 MHz clock.

The new default firmware uses 300 MHz / 1.20 V and the strobe-qualified server,
including MENU-held boots. 150 MHz recovery is provided. The default build has
verified physical boot/clock and USB writes; original H264 playback was user-
confirmed, while latest profile-specific sustained fps still needs measurement.
Both H264 HDMI and JPEG decode/convert/PUSH cache passed actual ARM tests on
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
