See the refreshed [same-image conversion timings for all three modes](jpeg-current-performance.md), in seconds, with ARM-model and projected results explicitly separated.

# JPEG viewer v0.6: single-image program and HDMI transition fix

The menu now explicitly labels **B: MEGABANK CACHE + FAST LOOP**.
HDMI activation is deferred until the requested hidden page has been fully drawn
and its page selection has latched. This prevents a previous image appearing
briefly between the menu and the new image, including first MegaBank playback.

`JPGVIEW.TAP` provides an ECMVIEW-style single-image program. Load it from the
JPEG directory; it prompts for a filename and display seconds. **0 waits for a
keypress; 1�65535 waits that many seconds**, with any key ending the timed display
early. The best detected graphics mode is selected automatically. After display,
it restores normal graphics and BASIC workspace, then returns to BASIC.

After the first load, the resident program can be called without reloading:

```basic
LET f$="1665_Girl_with_a_Pearl_Earring.jpg": LET t=5: GO SUB 100
LET f$="landscape.jpg": LET t=0: GO SUB 100
```

`f$` is the filename (1�189 characters), `t` is an integer number of seconds, and
`r` receives the result (zero means success). `i` and `d` are scratch variables.
The routine starts at line 100. Filenames are resolved in the current TSPico
directory; the program does not change directory. Literal filenames avoid a
second directory scan. Reload after using another program that replaces the
resident code or its workspace. No firmware or JPEG APC change is needed for
v0.6 relative to v0.5; only the Z80/BASIC clients change.

Validation executes the real Z80 client: literal filename/key wait, one-second
delay, keypress interrupting a delay, full 32-bit 70-second timer comparison,
normal menu/slideshow, and MegaBank return. HDMI pages initially containing
unrelated data are checked when mode 9 becomes visible: the complete selected
image must already be present. These are emulator checks; physical confirmation
of the reported flash fix is still needed.

# JPEG viewer v0.5: MegaBank PUSH cache demo

Press **B** in the combined menu to decode/convert the current directory once,
compile its images into executable PUSH pages, and cache those pages in MegaBank.
The selected ECM/ULA+/HDMI mode is used. After staging finishes, playback loops
at maximum speed without SD access or JPEG decoding. **SPACE** cancels staging
or stops playback and returns to the menu; **M** changes mode for the next run.
The menu shows the number cached, and SRAM FULL when a larger directory is limited.

This replaces MegaBank SRAM contents. Requires 4 MiB SRAM, controller v4+, inactive
expansion mappings and disabled write protection. Identity/capacity/ownership are
checked before SRAM writes, and every staged page is read back and compared.
PicoCart is physically parked whenever MegaBank drives a mapped window. Mapping,
BASIC workspace and graphics registers are restored on exit/error. The directory
name cache is rebuilt because its HOME workspace is reused for staging.

The new `PicoCart JPEG.apc` adds JPEG packet 10: densely compiled 8 KiB pages.
No firmware update is involved; the existing overclocked runtime is unchanged.
Each page has an 80-byte header (palette, final-page flag, mode) and PUSH code.
A scanline can continue on the next page, with destination SP/window re-established;
the real stack and return trampoline stay in HOME. Playback executes from MegaBank
at 8050h; a page restores the real SP before returning to the resident client.

At most 25 pages (200 KiB) are needed per HDMI image, or four pages (32 KiB) per
ECM/ULA+ image. The supplied 20-image HDMI collection fits in 500 of 512 pages
(4,096,000 bytes, with 96 KiB spare). A whole-frame budget is checked before its
JPEG is opened; directories exceeding capacity replay the complete images that
fit and show SRAM FULL. Partial images are never added to playback.

| Mode | Z80-model image interval | Images/s | Effective uncompressed image bytes/s |
| --- | ---: | ---: | ---: |
| Standard ECM | 38.34 ms | 26.1 | about 313 KiB/s |
| ECM ULA+ | 40.84 ms | 24.5 | about 294 KiB/s |
| HDMI 512x192x256 | 333.33 ms | 3.0 | about 288 KiB/s |

These are emulator results at a 3.528 MHz Z80 clock, including mappings/palettes
and HDMI synchronization, not physical hardware measurements or a raw SRAM bus
benchmark. They execute actual PUSH pages emitted by the actual ARM JPEG module;
image bytes, per-image palettes, ordering and repeat behavior are checked. The
module was exercised on ARM with two photos in each of the three graphics modes.

`LD HL,nn` + `PUSH HL` emits two arbitrary bytes in 21 T-states: a theoretical
336,000 bytes/s (328.125 KiB/s). `LDIR` takes approximately 21 T-states per byte:
168,000 bytes/s (164.0625 KiB/s). PUSH can target SRAM too, but the instruction
stream must already be available and bus ownership must be correct. A cached
image replay is an ideal use because compilation happens only once. Staging
currently uses safe LDIR copies plus complete readback verification; no measured
PUSH-to-SRAM staging speedup is claimed. Generating/transferring a separate writer
stream can offset its faster stores. PicoCart's 300 MHz clock affects conversion
and compilation, not the Z80 transfer clock.

Staging is deliberately separate from playback and can take substantially longer
than opening one image: every executable page is copied and verified. A progress
count is shown. Hardware timings for both staging and playback remain outstanding.

# JPEG viewer v0.4: combined modes and debounced controls

Load `MENU.TAP` for the single combined viewer. It automatically chooses HDMI
mode 9 if supported, otherwise ECM ULA+, otherwise standard ECM. Reversible
palette/page/segment register echo probes restore the values they test. Hardware
detection still needs confirmation on physical HDMI, ULA+ and plain ECM systems.

Press **M** to cycle through detected modes. The title shows the active mode;
the choice persists across images, directory refreshes and repeating slideshows
until the viewer exits. No disk or firmware settings are changed. Arrow keys
select/page, ENTER views one image (any key returns), L loops all images, SPACE
returns/exits and R refreshes. Only MENU.TAP is needed for normal use.

Input changes must be stable for two video frames (about 33 ms at 60 Hz). Cursor
repeat starts after 18 frames and then repeats every five frames. Brief press
and release bounce cannot create extra steps or restart the initial delay.

The combined client is under 6 KiB and shares the existing decoder APC/DCK.
No firmware update or clock change is required. The earlier per-mode launchers
remain build artifacts for regression diagnostics; the v0.4 user package omits
them. Earlier usage details below describe the legacy launchers where named.

# PicoCart JPEG viewer v0.3 — fast input and cursor browser

Live TSPico directory viewer and separate MegaBank prestaging demos for TS2068.
Software execution tests pass; the combined physical system still needs a trial.
The viewer updates client files only; it does not flash firmware.

## Live installation

Use the existing **bus-yield video runtime v0.2.2 or later**, with `YLD1`, bulk
packet command 29 and raw publication format 3. The original ABI-2-only runtime
is insufficient. No UF2 is included. Clock/voltage settings belong to the separate
H.264 project: this viewer uses the runtime's current clock without changing it.

TSPico needs modern SYNC/status transport and `chopen`, `chrd`, `chclose`, including
`d:` directory channels. This is not the legacy TAP-only protocol. HDMI needs mode
9, dual pages and the registers 50h–53h memory window. MegaBank is needed only for
the prestaging demo; the live viewer does not use MegaBank SRAM.

1. Copy both files in the archive's `PICOCART` folder to PicoCart's USB storage.
   Select **PicoCart JPEG** in the menu; its DCK leaves you at HOME BASIC.
2. Copy `TAP/JPGVIEW` onto TSPico's SD `TAP` folder, or put its `MENU.TAP`
   into your own directory of `.jpg` files. The prepared personal-image package
   uses the directory name `jpgview`.
3. From clean HOME BASIC, for example:

   ```basic
   SAVE "tpi:cd /JPGVIEW"
   LOAD "tpi:MENU.TAP"
   LOAD ""
   ```

Enumeration uses `d:*.jpg` in the current TSPico directory. Physical compatibility
of this directory/channel path is part of the outstanding hardware trial.

The normal v0.4 package contains only `MENU.TAP`. Separate SHOW/FAST/WAIT/SINGLE
and per-mode launchers are legacy diagnostic build outputs. The combined menu
provides single-image viewing and the repeating slideshow directly.

At a filename prompt, ENTER selects the first matching JPEG. SPACE stops a
slideshow. It is checked between input chunks and while waiting; a synchronous
native conversion must finish before the stop is handled. BASIC memory/stack,
changed palette/display registers and cartridge bus ownership are restored.
The border remains black. `RUN 30` reruns a loaded live client.

`MENU.TAP` is a native bitmap browser: **UP/DOWN** move the highlighted image,
**LEFT/RIGHT** change pages, and **ENTER** opens the selection. Any key after
viewing returns to the browser. **L** starts a repeating slideshow of all images
from the beginning; SPACE returns to the browser. **SPACE** in the browser exits
to BASIC. **R** refreshes the directory. CAPS SHIFT+5/6/7/8 are the Timex cursor
keys; bare 5/6/7/8 and Q/A also work, with key repeat.

The first 36 full names are cached in HOME RAM, so your 20-image collection pages
without directory reads, and returning from an image does not re-read the list.
Larger directories retain a paged-scan fallback. Names are shortened only on
screen; loading uses the full name (up to 189 characters). The footer shows last
read-plus-convert and conversion CPU times, plus FAST or CHANNEL. Replace the
JPEG APC and client TAPs for v0.3; no firmware or clock change is required.

The current photograph stays in display RAM while the next image is read,
decoded and converted. A late image extends the current hold. HDMI completes a
hidden page before flipping; ECM has no separate physical display page, so a
brief transfer tear or palette transition remains possible.

On exit BASIC prints last decode CPU milliseconds, conversion CPU milliseconds,
and JPEG read-plus-convert wall milliseconds. The wall figure starts at decoder
BEGIN, before file open: it includes native-file preparation and transfer but
excludes directory enumeration, display transfer and the eight-second hold.
These reports enable actual-board comparisons
before and after overclocking. The microsecond-clock hold stays eight seconds.

Result 0 is normal exit; 20 means file/channel/directory error; 21 means runtime,
transport or preflight error. Results 128–136 are 128 plus TJpgDec status. 136
commonly means unsupported JPEG, including progressive JPEG. An empty directory
returns an error rather than silently looping.

## Conversion and limits

Modes are standard 256×192 ECM, 256×192 ECM ULA+, and HDMI 512×192. Border is black.
Images fit without cropping and preserve physical aspect ratio; HDMI pixels are
half width. Standard ECM has fixed colours. Each ULA+ image has a custom 64-register
palette; an 8×1 cell still uses only a legal ink/paper pair. HDMI mode 9 has fixed
GGGRRRBB colours and cannot have a custom palette.

Brightness **60**, contrast **70**, saturation **60** follow RPC's linear-light
adjustments. Palette selection, legal-pair projection fitting and serpentine
Sierra Lite diffusion are adapted from RetroPixelConverter into C. This is **not
bit-identical RPC JavaScript output**: a packed RGB444 intermediate fits the
screen-sized working image into RAM, including at 512×192. The module uses about
195 KB of its 208 KiB allowance, including its private streaming stack.

TJpgDec R0.03 supports baseline YCbCr/grayscale JPEG. Progressive and CMYK JPEG
are unsupported, and native decoding does not apply EXIF rotation. Scaling uses
JPEG descaling plus pixel-centre nearest sampling. Optional desktop preparation
uses Lanczos, applies EXIF orientation and makes new small baseline copies:

```text
python tools/prepare_jpeg_images.py C:/photos build/my-prepared-photos
```

Copies are at most 512×384 to retain useful HDMI horizontal detail. Originals are
untouched, and existing output filenames are rejected. Copy the generated `.jpg`
files to a live viewer directory.

Add `--also-source "SECOND DIRECTORY"` to combine top-level JPEGs from multiple
directories; repeat the flag for more inputs. Subdirectories are never scanned.
`--size 256x192` selects another bounding size, and `--rename-collisions` adds
numeric suffixes for duplicate basenames instead of rejecting them.

The HDMI converter currently assumes a **gamma-1.0 GRB332 DAC model**. It never
changes the card's gamma register or EEPROM. Another card gamma will look different;
this is a quality limitation for the hardware comparison.

## Timing

The actual APC executes through the ARM firmware's loader, relocations and mailbox.
For a 6,776-byte, 128×192 baseline fixture at the model's **150 MHz**:

| Mode | Decode + packet CPU | Conversion CPU |
| --- | ---: | ---: |
| Standard ECM | 0.043 s | 1.47 s |
| ECM ULA+ | 0.043 s | 5.08 s |
| HDMI 512×192, v0.3 | 0.053 s | 0.315 s |

A second 26,075-byte, 256×384 prepared photo took about 0.18 s decode plus 5.08 s
ULA+ conversion in the ARM model. These are **CPU-model results, not hardware or
end-to-end measurements**. JSON reports record cycles and assumed clock. A higher
clock may reduce processing time; use the BASIC timing report for real results.

### v0.3 performance changes

The hardware v0.2 Pearl Earring report was 97.024 ms decode, 2491.461 ms conversion,
and 67272 ms read-plus-convert: about 64.68 seconds outside native processing.
In TSPico v2.5.8, each `chrd` calls SD_CALL, mounts the card, opens/seeks/reads and
closes the file, then unmounts it. Approximately 117 small reads repeat this cost.
See the pinned [TSPico source](https://github.com/timex-sinclair-projects/tspico-firmware-build/blob/992c4309b3091e46305542198eaff4a559de876c/src/TS/tspico.py).

The v0.3 client instead uses existing `tpi:fopen` CODE support: TSPico prepares the
ordinary JPEG once as a native one-shot transfer; the Z80 consumes one header and
one data block, passing 4092-byte chunks to PicoCart. No companion TAPs or firmware
update are needed. Byte reads remain paced (about 60 µs/data byte); CRC is checked
before conversion/display, and cancellation resets the active transfer. A private
session ID prevents an abandoned JPEG load from hijacking a later BASIC LOAD.

The native format has a **65533-byte JPEG limit**. Unsupported/failed native opens
fall back to the old reader. `SLOW.TAP` explicitly selects that original reader
for comparison. Failed data checksums do not silently fall back or show an image.
Use `--max-bytes 60000` with the preparation tool to keep all files on the fast
path. The supplied 20-image update retains 512×384 bounds; two JPEGs use quality
80 instead of 85 to fit, with no source changes. The largest is 58618 bytes.

HDMI colour selection now uses the separable R/G/B midpoint boundaries of the
GRB332 colour cube instead of searching 256 colours for every pixel. Sierra Lite
and the resulting bytes are unchanged on all 20 reference photos. ARM-model
conversion fell from 4.46 s to 0.315 s at 150 MHz (roughly 0.158 s projected at
300 MHz). The exact Pearl JPEG models at 0.218 s decode plus 0.316 s conversion
at 150 MHz. These are model results; the optimized end-to-end hardware time
still needs measurement. The installed overclocked runtime remains untouched.

The old 75 µs/channel-byte estimate omitted the repeated mount/command cost and
was too optimistic. Further clock increases cannot remove that cost. Steady
eight-second slides need read-plus-convert preparation within eight seconds.

## MegaBank speed demos

`JPGECM`, `JPGULA` and `JPGHDMI` contain **preconverted** demonstrations. They load
compiled full-screen PUSH pages into MegaBank, then replay without JPEG decoding
or SD reads. The JPEG service is unnecessary. An installed PicoCart must support
bus parking to coexist with MegaBank. For example:

```basic
SAVE "tpi:cd /JPGHDMI"
LOAD "tpi:FAST.TAP"
LOAD ""
```

The loader asks for Y before replacing the indicated prefix of MegaBank SRAM,
including any RAM disk there. Back it up first. TAP parts contain at most seven
8 KiB pages and remain below 64 KiB. `RUN 180` replays without reloading.

| Demo launcher | Behaviour |
| --- | --- |
| `START.TAP` | Eight-second repeating slideshow |
| `FAST.TAP` | Repeat at maximum complete-image transfer speed |
| `WAIT.TAP` | First staged image; wait for any key; return |
| `SINGLE.TAP` | First staged image; eight seconds; return |

Z80-model fast intervals are approximately **39–42 ms for ECM** and **317–333 ms
for full HDMI**. These are not physical measurements; contention and hardware
bus timing remain unmeasured. The prestaged demo assumes 60 Hz for its 480-refresh
hold. HDMI always completes a hidden image and waits for the flip boundary.

Rebuild a gallery from baseline JPEGs:

```text
python tools/build_image_viewer.py build/my-prepared-photos --mode ulaplus --output build/my-gallery --directory MYJPGS
```

Other modes are `ecm` and `hdmi`. Build the service with
`wsl --exec bash tools/build_jpeg_service.sh`, then live clients with
`python tools/build_live_jpeg_viewer.py`. ARM GCC, Pillow, WSL and Pasmo are needed.
The vendored file reader avoids a build dependency on the skill or RPC checkouts.

## Verification and licenses

`tests/test_jpeg_core.py`: tiny/odd/large scaled images, all modes, rejected
formats and truncated input under ASan/UBSan. `tests/test_jpeg_service.py`: actual
ARM APC, streaming stack bounds, ECM bytes and all HDMI bands. All three ARM
outputs match the desktop C core on the shared fixture.

`tests/test_image_viewer.cjs` executes actual staged Z80 PUSH pages and checks
pixels, looping, hidden-page writes, single/key exit and restoration.
`tests/test_live_jpeg_viewer.cjs` executes the live Z80 directory/file/scheduling
client against mocked TSPico and service endpoints. Its ECM presenter boundary
is mocked; independent ARM and staged-PUSH checks cover conversion and PUSH
execution. A combined physical test is still outstanding.

RPC-derived conversion and the standalone JPEG accelerator are GPL-3.0-or-later;
see `modules/jpeg-LICENSE.txt`. The generic runtime retains its existing license.
TJpgDec retains ChaN's source notice. The TSPico reader derives from MIT
AISkill_TS2068 examples. Source and notices accompany the archive.
