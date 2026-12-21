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

# JPEG acceleration v0.6

JPEG decoding, fit-to-screen scaling and image conversion run on a loadable
PicoCart ARM module. The Z80 remains responsible for drawing, using generated
PUSH code. Border is black. Standard ECM, ECM ULA+ and Pico Video 512x192x256 color mode are supported (HDMI mode 9).
The menu defaults to the best detected hardware; **M** changes mode for the session.

## Install and controls

Install the shared media firmware once (see ../media-firmware/). Copy the matching
`PicoCart JPEG.dck` and `.apc` to the PICOCART root and select PicoCart JPEG.
Copy `TAP/JPGVIEW` to TSPico's `TAP` directory, add baseline RGB JPEGs, enter that
directory and load `MENU.TAP`. Modern TSPico 2.5/native CODE support is needed.
The package includes the same 20 prepared sample JPEGs installed on the test SD
card, so the menu, single-image viewer, slideshow and MegaBank demo run immediately.
They are scaled baseline JPEGs, each below the native CODE-load size limit.

- Arrows: select/page; ENTER: view; any key returns.
- L: loop every JPEG, holding each image for at least eight seconds.
- B: convert and PUSH-compile the directory into MegaBank, then loop at full speed.
- M: graphics mode; R: refresh; SPACE: stop/back/exit.
- Cursor changes are debounced; held keys repeat after a delay.

`JPGVIEW.TAP` accepts a filename and display seconds. **0 waits for a key**;
1–65535 waits that long, with any key ending the delay early. It returns to BASIC.
After loading it once: `LET f$="1665_Girl_with_a_Pearl_Earring.jpg": LET t=5: GO SUB 100`.

## Conversion and formats

The RPC-derived linear-light conversion uses brightness 60, contrast 70,
saturation 60 and serpentine Sierra Lite dithering. Scaling preserves aspect
ratio. ECM ULA+ uses per-image custom palettes. Standard ECM uses native Timex
colours; Pico Video uses the fixed GRB332 256-colour cube (not a custom palette).
Pico Video's 512x192 pixels are half-width; 512x384 input bounds preserve image shape
and horizontal detail. The viewer handles smaller inputs without stretching.

Use `python converter/prepare_jpeg_images.py INPUT OUTPUT --max-bytes 60000`.
The portable converter is nonrecursive, applies EXIF orientation, scales to fit
512x384, writes baseline RGB JPEGs and records hashes. It does not alter originals.
Native CODE streaming has a 65,533-byte payload limit; larger/unsupported files
fall back to the slower file channel. It uses one prepared transfer, paced byte
reads and checksum verification, rather than remounting SD every 255 bytes.
See [TSPico issue #524](https://github.com/timex-sinclair-projects/tspico-firmware-build/issues/524).

## MegaBank demo and performance

B stages all complete images that fit before playback. Changing graphics mode
requires recaching. It replaces the used MegaBank SRAM; it checks identity,
mapping ownership and write protection, and verifies each written page.
4 MiB/controller v4+ is required for this optional demo, not normal JPEG viewing.
Pico Video needs at most 25 pages / 200 KiB per image: 20 images fit in 500/512 pages.
ECM/ULA+ use at most four pages / 32 KiB per image. Larger directories report SRAM
FULL and play the prefix that fits. SPACE cancels preparation or stops playback.

| Mode | Z80-model interval | Images/s | Effective image data |
|---|---:|---:|---:|
| Standard ECM | 38.34 ms | 26.1 | 313 KiB/s |
| ECM ULA+ | 40.84 ms | 24.5 | 294 KiB/s |
| Pico Video 512x192x256 color mode | 333.33 ms | 3.0 | 288 KiB/s |

These are real PUSH-code execution results in a 3.528 MHz Z80 model, not measured
hardware rates. Playback performs no SD reads or JPEG decoding. Staging uses
LDIR plus readback and can take substantially longer than opening one image.

The original Pearl Earring hardware run took 67.272 s read+convert, of which
97.024 ms was decode and 2491.461 ms conversion. This exposed the **TSPico
file-channel bottleneck**: each small read repeated SD initialization/mounting
and file open/seek/close. We reported it as
[TSPico issue #524](https://github.com/timex-sinclair-projects/tspico-firmware-build/issues/524).
The working workaround uses `tpi:fopen` CODE mode to prepare the JPEG once,
then streams one native header/data transfer from Pico flash into bounded chunks
for PicoCart, with paced reads and checksum validation. It avoids roughly 117
separate 255-byte channel reads for this JPEG and needs no TSPico firmware change.
The fast path supports up to 65,533 JPEG bytes; larger/unsupported files fall
back to channels. **The 67.272 seconds is the old channel result**, not a current
native-streaming load time; a new end-to-end hardware time has not been recorded.
Pico Video quantization was
separately optimized with byte-identical output on 20 photos: ARM-model conversion
fell from 4.46 s to 0.315 s at 150 MHz (about 0.158 s projected at 300 MHz).
That CPU projection excludes transfer/setup and must not be called a load time.

### Current Pearl Earring conversion times (seconds)

All rows use the same `1665_Girl_with_a_Pearl_Earring.jpg`: **324x384, 29,619 bytes**.
These refreshed results execute the current v0.6 JPEG module on the published
shared firmware in the ARM instruction model. Conversion includes palette/
cell fitting where applicable and Sierra Lite. The 300 MHz column scales
CPU cycles from the 150 MHz model; it is a projection, not a new hardware run.

| Conversion type | Full display size | Convert at 150 MHz (s) | Convert at 300 MHz (s, projected) | Decode + convert at 150 MHz (s) | Decode + convert at 300 MHz (s, projected) |
|---|---|---:|---:|---:|---:|
| Standard ECM / native colours | 256x192 | 1.127 | 0.563 | 1.359 | 0.680 |
| ECM ULA+ / custom palette | 256x192 | 4.536 | 2.268 | 4.769 | 2.385 |
| Pico Video 512x192x256 color mode | 512x192 | 0.315 | 0.157 | 0.532 | 0.266 |

Decode, SD/native preparation, paced transfer, Z80 drawing and page flips are
separate costs. Even the decode+convert columns are CPU-only, not image-load
times. ULA+ palette search/cell fitting is substantially more expensive than
the optimized fixed-cube Pico Video conversion. A new end-to-end physical timing
for the native-streaming workaround remains outstanding.


## Status, source and licenses

v0.6 defers Pico Video activation until the new image is complete and latched, fixing
the likely source of a stale-image flash. Automated tests cover this; physical
confirmation is outstanding. Hardware JPEG display is user-confirmed; automatic
mode detection and latest cache modes still need broader hardware validation.
The shared 300 MHz firmware was installed and its clock/USB writes verified.

RPC-derived JPEG conversion is GPL-3.0-or-later; TJpgDec retains ChaN's notice.
The generic runtime and other sources keep their original licenses. Full source
and notices are included. Photographic illustrations: Vermeer's Pearl Earring
and Earth images from the user's test collection; they are converted output.
The slideshow GIF uses one second per preview, not a measured device cadence.
Firmware source: https://github.com/jon0x0/2068PicoCart/tree/feature/jpeg-h264-fast-default
