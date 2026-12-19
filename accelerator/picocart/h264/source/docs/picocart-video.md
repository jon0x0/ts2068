Current [FPS by mode/resolution, 150 MHz and 300 MHz](h264-fps-by-mode.md) includes the original modeled comparison and assumptions.

Current [FPS by mode/resolution, 150 MHz and 300 MHz](h264-fps-by-mode.md) includes the original modeled comparison and assumptions.

# PicoCart H.264 video — experimental v0.3

An additional [regular Timex ECM option](picocart-video-standard-ecm.md) disables
ULA+ and uses native Timex colours. Its sample folders are `SWECM` and `BTECM`.
Use desktop `--mode ecm-standard` or the browser's “Regular ECM” selector.

The v0.4 shared service adds optional [HDMI 256-colour output](picocart-video-hdmi.md)
while retaining the ECM profiles and their API described below.

The current format is **TAP-controlled**. Install one `PicoCart Video Services`
DCK/APC pair for all clips. Its DCK does not autostart: selecting it leaves
HOME BASIC available. Each video's `START.TAP` contains its loader/player,
dimensions, palette and subdirectory paths. Install the v0.3 shared DCK/APC
pair once for the larger pictures. Keep the working bus-yield v0.2.2 UF2;
no additional firmware flash is needed. Historical per-clip cartridges are
superseded by this format.

This is the combined TSPico → Megabank → PicoCart → TS2068 → PicoVideo
experiment. The PC converts an MP4vid into restricted H.264. TSPico loads numbered
TAP parts into Megabank SRAM. The Z80 copies compressed access units to PicoCart;
TinyH264 decodes them, the module fits ECM/ULA+ cells, and the existing firmware
compiler generates PUSH instructions for the Z80 to execute into HOME display RAM.
There is no direct DMA between boards.

The default decodes **256×96**, doubles its scanlines, and displays **256×192**.
The **native 256×192** option retains full vertical detail with intra-only
encoding. Both use the existing bitmap-and-attribute PUSH compiler. The old
128×96 and 176×144 profiles remain available. Default source/cap is **6 fps**,
silent. Every frame is retained; actual playback can be slower.

Videos **loop from staged SRAM**, resetting the decoder at EOF without loading
TAPs again. Playback selects BORDER 0, with ULA+ PAPER 0 reserved as black.
SPACE stops and restores BASIC. Loading shows elapsed time and an
estimated remaining time based on verified pages. The Pico's real clock includes
time spent with Z80 interrupts disabled and SD mount delays. Playback pacing also
uses this clock, avoiding unnecessary waits when decoding is already late.

The user confirmed physical playback of both original clips with bus-yield
v0.2.2. The new v0.3 quality profiles are software-verified pending a hardware
trial. ARM instruction-model measurements exclude transfers, PUSH compilation,
Z80 drawing and display scanout; consult the bundled validation reports.

On a matched 24-frame Star Wars segment, balanced full-pixel/fastdecode encoding
averaged **101 ms** for decode plus ECM fitting versus **125 ms** with the original
encoder settings (about 19% less time). Native 256×192 averaged **164 ms**.
These are 150 MHz ARM instruction-model measurements, not hardware frame rates.
The four-bank palette reduced active-image RGB squared error by about **16%**
on that balanced segment compared with the old repeated-colour palette.

## Installation

Use TSPico firmware 2.5.8 with ROM 2.5, stock Megabank controller v4+ with 4 MiB SRAM, PicoCart,
and PicoVideo supporting ECM/ULA+. Disable **TSPico's cartridge handling** using
its cartridge-off feature, while retaining HOME ROM and tape/file support.
PicoCart must be the cartridge responder. The v0.2.2 player explicitly parks
PicoCart's physical buffer while Megabank is mapped; BE alone does not silence
the cartridge. Both original clips now play on the physical four-board setup.

The current TSPico cartridge-slot command, issued from HOME BASIC, is:

```basic
SAVE "tpi:dock" CODE 0,3
```

It tells TSPico to leave DOCK reads to the cartridge slot. Configure that before
starting the PicoCart DCK; it is separate from selecting a PicoCart cartridge.

1. Back up PicoCart files and any Megabank RAM disk. Keep the TS2068 off while
   changing hardware. Loading replaces the used video SRAM pages and page 511,
   which temporarily preserves BASIC. It can destroy an existing RAM disk.
2. Install `picocart-video-runtime-experimental.uf2` through PicoCart **BOOTSEL**.
   This is a development firmware, not an upstream release. Do not copy it to
   the normal PICOCART data volume. No board is flashed by the build tools.
3. Copy `PicoCart Video Services.dck` and `PicoCart Video Services.apc` together
   to the root of the normal PICOCART volume, then safely eject it. Keep this
   same pair when changing clips.
4. Copy the generated `sdcard/TAP/PCVIDEO` folder to the TSPico SD card's `TAP`
   directory. Keep all files inside that subdirectory. The player uses
   a separate `tpi:cd /PCVIDEO` command, then mounts `PVnn.TAP` by filename.
   The selected video directory remains current after playback.
5. Select **PicoCart Video Services** from the PicoCart menu. It leaves HOME
   BASIC available. Mount and load the selected video's START.TAP below.
   Press **Y** to authorize SRAM replacement. The white progress bar advances as
   pages are loaded and read back. SPACE cancels during loading or stops playback
   between frames. Playback loops without reloading. An error screen reports STAGE, CODE, PC and board registers;
   SPACE restores HOME state.

From HOME BASIC, with the shared service selected:

```basic
SAVE "tpi:cd /PCVIDEO"
LOAD "tpi:START.TAP"
LOAD ""
```

For Star Wars use `STARWARS` instead of `PCVIDEO`. SPACE returns to BASIC;
load another folder's START.TAP to change videos. The TAP launcher cannot select
a PicoCart cartridge or open an APC by name; select the shared service once.

The v0.2.1 launcher fixes v0.2's first-part mount failure (stage 02/code 000D).
TSPico LOAD_TPI resolves filenames from the current listing, not absolute paths.
The player now enters the video directory explicitly and reports the installed
ROM identity. Diagnostics add T (1/2: CD preheader/reply, 3: tape mount) and S
(last TSPico status; FF means no reply yet).

The v0.2.2 update addresses the next physical failure, stage 03/code 0007.
PicoCart's buffer is gated by ROSCS/MREQ/BUS_OFF, not Megabank ownership or BE.
The original model incorrectly assumed exclusive SRAM reads. With the new
UF2, the player parks the physical cartridge buffer before every SRAM window
and resumes it afterwards. FDh=1Fh/FCh=A5h parks; FCh=00h resumes. Megabank
register 1Fh is unassigned and ignores these markers. PicoCart only watches
this explicit opt-in in the video profile. Power/menu disable still wins over
resume, with gate changes serialized between cores. Parked cycles do not read
or write PicoCart's cartridge image. No existing opcode is repurposed.

The new YLD1 feature signature at B128–B12B lets the player refuse an older
runtime before loading (stage 04/code 0019). VID1 and old packet APIs remain.
Readback errors now show source address, expected/read bytes and bank base.
The correction is software-tested and the user confirmed both original movies play.

## Convert your MP4

Run from this source tree with FFmpeg/FFprobe on PATH, Python with Pillow/NumPy,
Node 18+, and Linux/WSL providing ARM GNU GCC, native g++, and Pasmo:

```text
python tools/build_picocart_video.py "C:/video/my-video.mp4" --output build/my-video
```

Useful options:

```text
--start 30 --duration 120
--directory MOVIE2
--size 256x192 --fps 6
--fit crop
--decode-tune fullpel --bitrate 192
--size 176x144 --fps 6
--test-pattern --duration 60
```

`--directory` uses 1–8 uppercase letters/digits. Each clip gets its own TAP
subdirectory and uses the same shared PicoCart service. One conversion at a time:
the native build workspace is shared under `build/picocart-video`.

The static browser converter lives in `web/picocart-video/dist`. It runs on
GitHub Pages without a backend or cross-origin isolation. FFmpeg mounts the
local File using WORKERFS, converts it in a worker, selects a palette and
validates every frame through the same TinyH264/ECM code compiled to WebAssembly.
It generates a ZIP containing only the clip's TAP folder, README and manifest.
No user video is uploaded. Serve with a local HTTP server for development.

The converter preserves aspect ratio with letterboxing, or crops to fill the
screen with `--fit crop`. Cinemascope footage keeps black bars unless cropped.
It normalizes new encodes to limited-range BT.601, matching the Pico's integer
YUV conversion, and samples the encoded result for palette training.

All profiles use Annex-B **H.264 Baseline/CAVLC**, 4:2:0, one slice, no B-frames,
CABAC, weighted prediction or 8×8 transforms. The fastdecode tune disables
deblocking. Balanced 256×96 additionally uses full-pixel motion and no small
inter partitions (`subme=0:partitions=none`); it retains inter-frame compression.
Native 256×192 uses GOP 1 and a decoder mode that allocates no reference picture.
It rejects P slices instead of risking arena overflow. SEI and identical repeated
SPS/PPS are removed from the packaged stream; initial headers remain for looping.
The original encoder tune is available for matched comparisons.

ULA+ has **64 programmable slots selected from 256 GRB332 colours**, but an ECM
8×1 cell still has one legal ink/paper pair from a single bank. The old converter
repeated a small set of colours. The new optimizer trains four banks separately,
each with eight inks and eight papers, using sampled cell colour pairs. Black
letterbox samples do not consume a learned bank. Duplicate colours are allowed
when useful; 64 slots does not mean 64 distinct colours help every clip.
A packed 4 KiB nearest-colour table, shared chroma calculations and uniform-cell
fast paths reduce fitting work. Full-width modes use fixed spatial mixing in flat
areas to improve intermediate shades without temporal shimmer. The palette is
uploaded once, and its fitting caches survive loop resets.

Preview PNG/MP4 files come from **TinyH264's actual ECM output**. Publication
preserves the first 16 bitmap bytes despite their use for bulk-operation status.

It reduces target bitrate automatically when necessary to fit the whole clip in
511 × 8 KiB SRAM pages (the final page protects BASIC). It rejects clips too long
to fit at 16 kbps, access units over 16 KiB, unsupported dimensions, and streams
the actual decoder cannot decode. This version stages the complete compressed
clip before playing; it does not refill a rolling cache from SD during playback.

TAP parts have seven 8 KiB blocks: at most **57,519 bytes including headers**,
below 64 KiB. Partial final parts are supported. TAP block checksums, expected
names/order/addresses and SRAM readback guard loading. Frame packets may cross
any SRAM page boundary. A manifest records sizes, codec arguments and hashes.

## Firmware and API compatibility

`tools/prepare_video_runtime.py` applies the extension to runtime revision
`122fbbe33945e908c384d0214b5ac9a94622875a` of
`https://github.com/jon0x0/2068PicoCart` (feature/loadable-accelerator-abi2).
The working source snapshot is `build/video-runtime`.

```sh
git clone https://github.com/jon0x0/2068PicoCart.git build/video-runtime
git -C build/video-runtime checkout 122fbbe33945e908c384d0214b5ac9a94622875a
git clone https://github.com/pschatzmann/TinyH264.git third_party/TinyH264
git -C third_party/TinyH264 checkout f106c67d468063b45ee168662ec3480a2a315ff3
bash tools/build_video_runtime.sh
```

Apply the included TinyH264 deblocking patch after checking out that revision.
Set `PICO_SDK_PATH` and `CMAKE` if needed; CMake 3.16 is too old for this SDK.
The included source archive contains the modified TinyH264 files already.

Native ABI 2, the 64-byte service prefix, 48-byte call descriptor, 208 KiB arena,
64-byte legacy packets and commands 1–28 retain their contracts. The existing
storage, memory, generic presenter, attribute PUSH and optional resident 68000
services are retained. Old modules do not receive bulk input unless the host
explicitly issues the new command. No existing demo files are rewritten.

The video build adds private `VID1` discovery at B12C–B12F and **command 29**:
length B114/B115 is 4–4096, data is copied from DOCK 8000, and one module RUN
executes without changing the live compiled stream. B130–B13F returns module
status after completion. The host must await the matching request ACK before
reusing that input. Prepared frames reject bulk writes. Byte zero remains
reserved; byte 1 is reset/append/decode (1/2/3), bytes 2–3 are payload length.
The module bounds accumulated access units and reports decoding/allocation errors.

Only `EXPERIMENTAL_VIDEO_STREAM` raises the complete module file allowance to
69,632 bytes. Other build profiles retain 32 KiB. Module upload shares transient
menu/cartridge staging space: any pending next-boot cartridge is copied into
its persistent snapshot first; the separate live bus image is untouched.
Invalid module replacement still retains the active module. The video build
has 4 KiB core stacks and about 26 KiB between linker `__end__` and `__HeapLimit`;
that is static capacity, not measured interrupt-inclusive heap/stack headroom.

The v0.3 shared module occupies 209,392 bytes including code, its bounded decoder
pool, metadata, input buffer and state. No general heap allocation occurs
during playback. A 128×96 stream uses about 43,200 decoder-pool bytes; 176×144
uses about 89 KiB. Balanced 256×96 uses 86,400 bytes and native
256×192 intra-only uses 99,072 bytes of the 104,448-byte bounded decoder pool. Operation 4 supplies a 72-byte PVC1 configuration:
magic, little-endian width/height and 64 palette bytes. The VSV1 status identifies
the generic service. Per-clip metadata no longer requires recompiling the APC.

TSPico supplies ordinary SD TAP bytes to HOME RAM. The Z80 player copies them
to Megabank through explicit page mappings and verifies the copy, unmapping
before requesting the next block. It does not invoke TSPico's `r:` filesystem
or its 89h RAM-disk mover. Loading replaces video SRAM and page 511; it can
overwrite an existing RAM disk. Active bank owners cause preflight refusal.
The complete compressed clip is staged before playback; continuous SD refill
and cooperation with RAM-disk allocation are future work.

## Verification and licensing

Tests cover actual ARM activation/relocation and decoded-frame comparison,
the Z80's real PUSH instructions, page-crossing input, every generated TAP,
SRAM reconstruction, checksum/order failures, SPACE, missing extension,
decoder errors, VSYNC timeout and BASIC/palette restoration. The default and
extended legacy regression suites also run separately. Instruction models do
not certify real /BE, /ROSCS, display contention, USB ownership or scanout timing.
The loader installs its own IM2 handler before enabling tape interrupts, so
cartridge autostart does not depend on BASIC's IY/IM1 initialization. A failed
probe preserves another application's SRAM ownership registers.

TinyH264 revision `f106c67d468063b45ee168662ec3480a2a315ff3` is GPL-3.0.
The H.264 integration module is GPL-3.0; its corresponding source and the vendor
license accompany the binary. Local changes replace two signed negative shifts in deblocking with equivalent
multiplication, removing sanitizer UB. An opt-in intra-only mode skips reference
allocation/copies and rejects non-I slices; default library behaviour is unchanged.
PicoCart/runtime sources retain their existing licenses. The local train clip
is user-supplied media; this package does not grant redistribution rights to it.
