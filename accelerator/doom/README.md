# DOOM on the Timex Sinclair 2068 + PicoCart

First experimental release, 20 December 2026. The DOOM engine runs on PicoCart's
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
- [Both firmware profiles, source and instructions](downloads/PicoCart-DOOM-v0.1.zip)
- [Complete engine and PicoCart adaptation source](downloads/PicoCart-DOOM-Source-v0.1.zip)
- [Build instructions](BUILD.md)
- [Checksums](SHA256SUMS.txt)

Use 252 MHz first if 300 MHz is unstable on your board. Both builds are
overclocks; a lower clock is an option, not a stability guarantee. The latest
300 MHz build is user-confirmed running on hardware. The matching 252 MHz
build has software validation. Hardware frame rates have not been measured.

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
- C: change standard ECM style: clean 256, clean 128, legacy halftone.

ULA+ starts at full resolution when detected. Its 128x192 and 64x192 block
modes trade detail for speed; 64x192 sends only 6 KiB of attributes per frame.
Standard ECM works without ULA+ and now starts with clean colour fitting.
Mode 9 full looks best but is slow; Mode 9 Fast uses a smaller centred window.
An ECM-capable display path is required; ULA+ and Mode 9 require matching
PicoVideo capabilities.

AY sound effects use speech2ay harmonic synthesis at about 60 updates/second.
One effect plays at a time. Music, saves, networking and normal cartridge USB
storage are disabled. Quit restarts the game. This is an early playable port;
display quality and speed still vary substantially by mode.

## Screenshots and technical notes

The comparison below is decoded output from the functional ARM/Z80 tests,
not a camera capture or a hardware FPS measurement.


[Detailed implementation and validation](TECHNICAL.md).
