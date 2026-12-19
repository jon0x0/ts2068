# JPEG acceleration v0.6

JPEG decoding, fit-to-screen scaling and image conversion run on a loadable
PicoCart ARM module. The Z80 remains responsible for drawing, using generated
PUSH code. Border is black. Standard ECM, ECM ULA+ and HDMI mode 9 are supported.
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
colours; HDMI uses the fixed GRB332 256-colour cube (not a custom palette).
HDMI's 512x192 pixels are half-width; 512x384 input bounds preserve image shape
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
HDMI needs at most 25 pages / 200 KiB per image: 20 images fit in 500/512 pages.
ECM/ULA+ use at most four pages / 32 KiB per image. Larger directories report SRAM
FULL and play the prefix that fits. SPACE cancels preparation or stops playback.

| Mode | Z80-model interval | Images/s | Effective image data |
|---|---:|---:|---:|
| Standard ECM | 38.34 ms | 26.1 | 313 KiB/s |
| ECM ULA+ | 40.84 ms | 24.5 | 294 KiB/s |
| HDMI full 512x192 | 333.33 ms | 3.0 | 288 KiB/s |

These are real PUSH-code execution results in a 3.528 MHz Z80 model, not measured
hardware rates. Playback performs no SD reads or JPEG decoding. Staging uses
LDIR plus readback and can take substantially longer than opening one image.

The original Pearl Earring hardware run took 67.272 s read+convert, of which
97.024 ms was decode and 2491.461 ms conversion. Native streaming is working,
but a new end-to-end hardware time has not been recorded. HDMI quantization was
separately optimized with byte-identical output on 20 photos: ARM-model conversion
fell from 4.46 s to 0.315 s at 150 MHz (about 0.158 s projected at 300 MHz).
That CPU projection excludes transfer/setup and must not be called a load time.

## Status, source and licenses

v0.6 defers HDMI activation until the new image is complete and latched, fixing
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
