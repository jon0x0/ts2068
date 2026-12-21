# DOOM on the Timex Sinclair 2068 + PicoCart

Experimental v0.3, 21 December 2026. The DOOM engine runs on PicoCart's
RP2354B; the Timex handles keyboard/joystick input, AY output and the screen.
The shareware episode and 55 harmonic sound effects fit in the cartridge's
internal 2 MiB flash and SRAM. No external RAM, external flash, TSPico or
MegaBank is required. This is dedicated firmware rather than a DCK/APC service.

## Downloads

**Before flashing: this DOOM firmware replaces the PicoCart firmware and its
filesystem. Back up all files on the PICOCART drive first.** Returning to
normal PicoCart use requires reflashing regular firmware and restoring your
backed-up files.

- [252 MHz DOOM UF2 — lower-clock starting point](downloads/picocart-doom-252mhz-experimental.uf2)
- [300 MHz DOOM UF2 — faster experimental profile](downloads/picocart-doom-300mhz-experimental.uf2)
- [Both firmware profiles, source and instructions](downloads/PicoCart-DOOM-v0.3.zip)
- [Complete engine and PicoCart adaptation source](downloads/PicoCart-DOOM-Source-v0.3.zip)
- [Build instructions](BUILD.md)
- [Checksums](SHA256SUMS.txt)

**Use 252 MHz as the starting point. Earlier 300 MHz builds had intermittent
boot failures. v0.3 adds boot recovery; repeated physical cold starts are still
needed to establish whether the issue is resolved.**
Both builds are overclocks; a lower clock is an option, not a stability
guarantee. The ECM improvement is user-confirmed on the 300 MHz build. The
matching 252 MHz build has software validation. Hardware FPS is unmeasured.

## Changes in v0.3

- A small verified loader runs from Timex RAM, verifies the frontend before
  executing it, and retries corrupted copies automatically.
- About 47% fewer cartridge reads during a clean startup than the old copy
  loop alone. A red border indicates a copy retry.
- Ten consecutive power-good samples are required before connecting the bus.

## Retained from v0.2

- Sierra Lite RGB error diffusion for standard ECM, with integer arithmetic,
  cached colour-pair selection and three selectable settings.
- Temporary mode, output resolution and source resolution labels.
- PUSH transfers for ECM/ULA+ and memory-window PUSH for both Mode 9 sizes.
- Exact per-page unchanged-band skipping for full Mode 9.
- Guarded video-sync waits with fallback when no usable signal is detected.

## Install

Back up the normal PICOCART drive before changing firmware. Enter RP2350
BOOTSEL and copy ONE DOOM UF2 to its boot volume. The image includes the game
assets and frontend; no separate WAD, DCK/APC or SD-card files are needed.
It uses almost all internal flash and replaces the ordinary cartridge
firmware/filesystem. To return to normal use, reflash your regular firmware
through BOOTSEL and restore your backed-up files. Do not assume a firmware-only
rollback restores the cartridge filesystem after installing DOOM.

## Play

- Q/A: forward/back; O/P: turn. Joystick directions work too.
- Enter or joystick fire: select a menu item; fire during play.
- Space or U: open/use. Face the first door and press Space; it needs no key.
- Caps Shift: run; Symbol Shift: strafe; 1–7: weapons; H: menu/back.
- M: cycle all supported display modes.
- V: cycle ULA+ horizontal resolutions, 256 → 128 → 64.
- C: change standard ECM style: Sierra 256, Block 128, Bright 256.

ULA+ starts at full resolution when detected. Its 128x192 and 64x192 block
modes trade detail for speed; 64x192 sends only 6 KiB of attributes per frame.
Standard ECM works without ULA+ and now starts with Sierra Lite colour mapping.
The setting label disappears three seconds after the last mode/style change.
SRC identifies the rendered resolution; full Mode 9 shows 512x192 output
and 256x192 source, while Fast uses a centred 256x96 output window.
Mode 9 full looks best but is slow; Mode 9 Fast uses a smaller centred window.
An ECM-capable display path is required; ULA+ and Mode 9 require matching
PicoVideo capabilities.

AY sound effects use speech2ay harmonic synthesis at about 60 updates/second.
One effect plays at a time. Music, saves, networking and normal cartridge USB
storage are disabled. Quit restarts the game. This is an early playable port;
display quality and speed still vary substantially by mode.

## Video modes, resolutions and estimated frame rates

| Mode | Output resolution | Rendered resolution | Colours | 252 MHz FPS | 300 MHz FPS |
| --- | --- | --- | ---: | ---: | ---: |
| ECM Sierra | 256x192 | 256x192 | 15 | 9.0 | 10.2 |
| ECM Block | 256x192 | 128x192 | 15 | 11.0 | 12.3 |
| ECM Bright | 256x192 | 256x192 | 15 | 8.9 | 10.0 |
| ULA+ full | 256x192 | 256x192 | 64 | 11.7 | 12.9 |
| ULA+ two-pixel units | 256x192 | 128x192 | 64 | 15.5 | 16.8 |
| ULA+ four-pixel units | 256x192 | 64x192 | 25 | 20.1 | 22.5 |
| Mode 9 Fast | 256x96 window | 128x96 | 256 | 12.0 | 12.5 |
| Mode 9 full | 512x192 | 256x192 | 256 | 4.6 | 4.7 |

These add separate ARM and Z80 costs from E1M1 fixtures without render/transfer
overlap credit. They are scene-dependent modeled estimates, not measured
hardware frame rates or whole-game averages. Full Mode 9 uses warmed page
history. The Fast window is centred within a 512x192 framebuffer.
ECM and ULA+ retain two colours per 8x1 cell. Four-pixel ULA+ currently uses
25 distinct colours from 32 palette slots. Sierra preserves more shading
at a speed cost versus the earlier clean ECM fit. ULA+ and Mode 9 require
corresponding video support.

## Screenshots and technical notes

The comparison below is decoded output from the functional ARM/Z80 tests,
not a camera capture or a hardware FPS measurement.


[Detailed implementation and validation](TECHNICAL.md).
