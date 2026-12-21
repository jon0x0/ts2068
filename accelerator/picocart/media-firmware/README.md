# Shared media firmware v0.3 — 252 and 300 MHz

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

This is the common PicoCart runtime for the current H264 and JPEG applications.
Install one UF2, then choose either matching DCK/APC service pair. There is no
per-algorithm firmware flash. This experimental media release is separate from
other applications' tested QL/C64/Fireplace firmware requirements.

## Current cartridge requirement and future standard services

The accelerators currently rely on **selecting the specific cartridge image**
for the desired function: **PicoCart JPEG** for JPEG decoding/conversion, or
**PicoCart Video Services** for H264. The matching `.dck` and `.apc` files must
be present on PicoCart. Installing this fast firmware alone does not make those
functions available as always-on standard PicoCart commands.

We plan to investigate making these accelerators part of the **standard PicoCart
services**, callable without first selecting a dedicated cartridge image. That
integration is future work; the cartridge-selection requirement remains today.

| Profile | Core | Flash | Server | MENU held at boot |
|---|---|---|---|---|
| 252 MHz alternative | 1.20 V | Divider 4 / 63 MHz | Strobed | Still 252 MHz; shows cartridge menu |
| 300 MHz performance | 1.20 V | Divider 6 / 50 MHz | Strobed | Still 300 MHz; shows cartridge menu |
| Recovery 150 MHz | 1.10 V | Divider 2 / 75 MHz | Original | Stock clock |

The 300 MHz build contains the successful H264 bus timing changes: strobe-
qualified read/release and final active write sample, physical cartridge park/
resume for MegaBank coexistence, bulk packet command 29, raw publication format
3, ABI-2 loadable modules and the existing 208 KiB module RAM limit.
PLL/setup failure retains safe stock-clock fallback; MENU no longer requests it.

Enter RP2350 BOOTSEL and copy the chosen 252 or 300 MHz UF2 to the boot volume, not the normal
PICOCART file drive. The firmware writes only below 0x10080000. The installed
update preserved the 1.5 MiB storage/config region byte-for-byte. The board then
reported 300 MHz / 1200 mV / strobed; USB file writes/readbacks succeeded.
Both JPEG and H264 services passed actual ARM functional tests on that binary.
MENU-held behavior has startup unit-test coverage; broader physical clock,
mode-switching and sustained-video qualification remains work to do.

To revert, use BOOTSEL and copy the 150 MHz recovery UF2. BOOTSEL runs in ROM
and does not require the application overclock to work. Back up cartridge data
before any firmware change. These UF2s do not contain the user's cartridge files.

Firmware source and build instructions: https://github.com/jon0x0/2068PicoCart/tree/feature/jpeg-h264-fast-default
The fork retains its original upstream/license attribution. See the source ZIP
or GitHub branch for complete corresponding source and Pico SDK dependencies.
