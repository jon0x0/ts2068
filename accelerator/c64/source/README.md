# C64Emu2068 â€” accelerated Frodo build

**[Start here: PicoCart Quickstart, firmware and sample demos](https://jon0x0.github.io/ts2068/accelerator/c64/quickstart.html)**

Bootable TS2068/PicoCart C64 emulator using FRANK/Frodo's RP2350-oriented
line-based CPU, VIC-II, CIAs and SID renderer. This replaces the slow chips
CPU/VIC/SID prototype. PicoCart v2.7+ STORAGE and module-PUSH firmware is
unchanged. See [installation](START_HERE.md) and the [public guide and downloads](https://jon0x0.github.io/ts2068/accelerator/c64/).

Auto starts in **512x192 mode 7 with a custom C64 ULA+ palette** and follows
suitable four-color multicolor scenes into **256x192 2bpp mode 3**, with a
matched global palette. See [adaptive video](docs/ADAPTIVE_VIDEO.md).
Mode 9 remains manual because its pixel upload is slow.

## Performance

The original prototype measured about 5% real time. Before CRT support,
the mode-7 BASIC benchmark reached approximately **77% with DAC audio** and **101%
with experimental AY synthesis**, at modeled ARM 150 MHz / Z80 3.528 MHz.
The original SID sound-test workload reached about 99% with AY playback.
Current CRT workload measurements and limits are recorded in docs/VALIDATION.md.
These are modeled workloads, not physical-board or full-speed-game claims.
See [the AY experiment](docs/AY_EXPERIMENT.md) for the C64AY cartridge,
runtime audio switching, audition program and synthesis limitations.

The model delays mailbox responses according to ARM cycle counts while
allowing Z80 HOME audio work to proceed, includes polling waits, and avoids
adding concurrent work twice. Electrical bus contention, physical storage
latency and audible sound quality remain unmeasured.

The improvement comes from instruction/scanline Frodo execution, a single
VIC scanline buffer, packed active-area pixels with dirty-row tracking,
cached bitmaps and attributes, and register-reusing PUSH audio transfers.
The Z80 splits playback of its previous HOME block across native CPU
execution and display conversion. No full 12 KiB audio publication is needed.

FRANK's SID sample renderer and combined waveforms are retained. Waveform
tables use lossless byte-index dictionaries, not approximated waveforms.
The TS2068 plays 16 kHz samples through its logarithmic AY volume DAC.
Heavy display transfers can still cause audio gaps.

## Video and palette

Four ULA+ groups duplicate the low/high halves of the sixteen C64 colours
into their ink/paper slots. Each mode-7 cell can therefore select any C64
ink/paper pair. Colours are quantized to PicoVideo's GGGRRRBB hardware levels;
extra colours within a cell are assigned to the nearer selected colour.
A cell still has two colours, not four independent C64 multicolour values.
The user's ULA+ palette and AY state are restored on exit.

Supported backends: mode 7 (default), four-global-colour mode 3, manually
selected 256-colour mode 9, native hires 6, and native ECM 2. Smart Fit trims
eight uniform background rows from the edges when possible, preserving
glyph scanlines; otherwise it fits all 200 rows into 192. Viewport scrolls
over the eight extra rows.
Mode 9 requires firmware/version/write-page readback checks and can buzz the
ULA speaker through its even pixel ports. The write-only font/quad index
is reset to zero on exit.

## Storage and compatibility

ROMs and media live in /C64. The existing ACX lease excludes PC filesystem
ownership; one file is open at a time and reads/writes are at most 512 bytes.
KERNAL device-8 LOAD/VERIFY/SAVE, BASIC directory listings, and streamed
35/40-track D64 directory/PRG loads are supported. SAVE creates a new host
PRG exclusively and flushes/closes it. Existing files are not overwritten.

D64 writes, IEC channels, 1541 CPU/custom fastloaders, G64/D81/TAP and
REU are not implemented. Standard CRT ROMs and read-only EasyFlash are now
supported, along with recognized raw 8K/16K BIN cartridges; see [cartridge support](docs/CRT_SUPPORT.md). Native joysticks and the media menu are
supported; see [controls](docs/DISK_MENU_AND_JOYSTICKS.md). The line core cannot
reproduce mid-scanline effects as accurately as the cycle-based core.
These limits do not inherit FRANK's complete board-build compatibility.

## Build

Linux/WSL needs Python 3, ARM GCC/G++ with newlib, host GCC/G++, and Pasmo.
Set PASMO if it is not installed or in the sibling assembler checkout.

    bash tools/build.sh
    bash tools/test.sh
    python3 tools/make_fixture.py --rom-directory /path/to/your/roms
    bash tools/test.sh /path/to/your/roms
    python3 tools/build_video7.py
    python3 tools/release.py

Copy the supplied C64/C64CORE.DAT along with the chosen DCK/APC pair.
The small APC reads this companion through STORAGE, uses bounded LZ4
decoding and lossless Thumb byte-plane rearrangement, then validates and
relocates the core. The unchanged 32 KiB APC cap and
208 KiB arena are enforced. Sizes/hashes are in build/sizes.json.

## Licence and sources

The linked program is GPL v2 or later because it incorporates FRANK/Frodo.
Required upstream source, adaptations and build scripts are in the ZIP;
MIT and zlib component notices remain intact. FRANK revision:
6ac2537a5864a74cb16d1efd455e163aff1c2151. The chips keyboard utility is
retained at 7ef8776f637a6424ac615da64de6b968b06de791.

No guest ROM or private FAT fixture is distributed. Supply BASIC.ROM (8192),
KERNAL.ROM (8192, standard revision 3) and CHAR.ROM (4096). The optional
reference-ROM fixture flag requires the full local reference checkout;
those ROMs are excluded from the ZIP.

See [notices](NOTICES.md), [protocol](docs/protocol.md),
[validation](docs/VALIDATION.md) and [startup notes](docs/VIDEO_STARTUP_FIX.md).

The mode-7 border follows the emulated VIC $D020 colour (light blue at
BASIC), replacing the diagnostic startup colour after rendering begins.
