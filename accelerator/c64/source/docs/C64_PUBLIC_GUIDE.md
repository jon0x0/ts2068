# Commodore 64 on the TS2068 + PicoCart accelerator

**Start here: [PicoCart Quickstart — firmware, required files and two example demos](quickstart.html).**

C64Emu2068 runs a PAL Commodore 64 environment on a Timex Sinclair 2068 with
an RP2350 PicoCart accelerator. The ARM runs the FRANK/Frodo 6510, VIC-II,
CIA and SID emulation; the Timex supplies keyboard, joysticks, display writes
and AY sound. Boot to C64 BASIC, load PRGs or D64 disks, or insert supported
CRT/BIN cartridges through the media menu.

This is experimental software. Performance below is measured in an ARM/Z80
instruction model, not on a physical board. Software compatibility varies.

[Project and source](https://github.com/jon0x0/ts2068/tree/main/accelerator/c64)
· [PicoCart accelerator](../picocart/)
· [QL emulator](../ql/)
· [2068 projects](../../)

## Downloads

Example software comes from the [Zimmers C64 cartridge archive](https://www.zimmers.net/anonftp/pub/cbm/firmware/misc/c64carts/)
(Omega Race) and the [Internet Archive Christmas demo entry](https://archive.org/details/sxchristmasdemo).
The [Quickstart](quickstart.html#1-download-the-files) links the exact files and explains how to install them.

- [C64Emu2068 experimental package and source](downloads/C64Emu2068-experimental.zip):
  matching C64, C64AY and C64V7 cartridge pairs, shared runtime, original
  AYTEST program, source, build scripts and component licenses.
- [PicoCart 2.7.1 USB-reload firmware](downloads/PicoCart_IO_PUSH_2.7.1_USB_Reload_Experimental.uf2)
  and [firmware source/fix package](downloads/PicoCart-USB-Reload-Fix.zip).
- [Download SHA-256 checksums](SHA256SUMS.txt).
- [Browse emulator source](https://github.com/jon0x0/ts2068/tree/main/accelerator/c64/source),
  [build instructions](source/README.md#build) and [validation history](source/docs/VALIDATION.md).

No C64 ROMs or commercial games are included. The linked emulator is GPL v2
or later; component notices and upstream source are included.

## Installation: paths on the PICOCART drive

You need a TS2068 and RP2350 PicoCart with experimental **v2.7 or later
STORAGE and module-owned PUSH services**. The supplied 2.7.1 build fixes
stale cartridge selection after ordinary USB overwrites. The older general
accelerator v2.1 download is not sufficient. PicoVideo is optional; mode 7
is the preferred colour display when supported. Native Timex modes are available.

1. Extract the emulator ZIP on your PC.
2. Copy **C64.DCK and C64.APC to the root of the PICOCART drive**, side by side.
   Copy the supplied **C64 folder to that same root**, giving
   `/C64/C64CORE.DAT` and `/C64/AYTEST.PRG`.
3. Add the three ROM files below to **that C64 folder on PICOCART**.
4. Put your `.PRG`, `.D64`, `.CRT` and supported `.BIN` images **directly in
   `/C64` on PICOCART**. Use ASCII filenames. Subfolders are not scanned.
   C64 cartridge BINs belong here, not beside the TS2068 boot cartridges.
5. Safely eject the PICOCART volume from the PC, then select C64 from the
   PicoCart cartridge menu. It boots straight into C64 BASIC, with `/C64`
   directory mode selected as device 8. The emulator cannot take storage
   ownership while the PC owns the filesystem.

For example, if Windows assigns PICOCART drive **F:** (your letter may differ):

```text
F:\                         PICOCART drive root
  C64.DCK                   TS2068 client cartridge
  C64.APC                   matching ARM bootstrap
  C64AY.DCK                 optional AY-startup client
  C64AY.APC                 matching bootstrap
  C64V7.DCK                 optional forced-mode-7 diagnostic client
  C64V7.APC                 matching bootstrap
  C64\
    C64CORE.DAT             REQUIRED emulator runtime from the same ZIP
    BASIC.ROM               8192 bytes, supplied separately
    KERNAL.ROM              8192 bytes, revision 3, supplied separately
    CHAR.ROM                4096 bytes, supplied separately
    AYTEST.PRG              included original sound test
    GAME.PRG                your loose program
    DEMO.D64                your disk image
    GAME.CRT                your supported cartridge image
    GAME.BIN                your supported raw 8K/16K cartridge
```

Always update the DCK/APC pair **and `/C64/C64CORE.DAT` together**. The DAT
is emulator code, not a guest ROM; missing or mismatched versions stop startup.
Do not extract the whole source tree onto PicoCart.

The normal C64 pair starts with DAC audio. C64AY starts with experimental AY
synthesis; C64V7 starts in forced mode 7, muted, with diagnostic progress colours.
All use the same core and can switch audio at runtime.

If a firmware update is needed, back up PICOCART, turn the Timex off, hold
the RP2350 **BOOTSEL** button while connecting USB, and copy the UF2 to its
bootloader drive. **UF2 files do not go on the normal PICOCART data drive.**
See the [firmware installation notes](source/docs/PICOCART_USB_RELOAD.md).

### Exact ROM files and download links

The [Zimmers C64 firmware archive](https://www.zimmers.net/anonftp/pub/cbm/firmware/computers/c64/)
lists these standard images. Download each binary, rename it as shown, and
copy it to the **PICOCART** destination. The package does not download ROMs
automatically. Use ROMs you are entitled to use.

| Download filename | Rename and place on PICOCART | Exact size |
| --- | --- | ---: |
| [basic.901226-01.bin](https://www.zimmers.net/anonftp/pub/cbm/firmware/computers/c64/basic.901226-01.bin) | `/C64/BASIC.ROM` | 8192 bytes |
| [kernal.901227-03.bin](https://www.zimmers.net/anonftp/pub/cbm/firmware/computers/c64/kernal.901227-03.bin) | `/C64/KERNAL.ROM` | 8192 bytes |
| [characters.901225-01.bin](https://www.zimmers.net/anonftp/pub/cbm/firmware/computers/c64/characters.901225-01.bin) | `/C64/CHAR.ROM` | 4096 bytes |

Use the standard revision-3 KERNAL. A combined 16K C64C ROM, ZIP archive,
downloaded HTML page or a file named `BASIC.ROM.bin` is not the required file.
Enable file extensions in Windows Explorer before renaming.

## Keyboard commands

For local emulator controls, **hold Caps Shift + Symbol Shift**, tap the key,
then release the chord before the next command. These commands are handled
by the TS2068 client.

| Key with both shifts | Action |
| --- | --- |
| D | Open the paused media menu |
| M | Cycle native ECM 2, native hires 6, PicoVideo 7, quad-colour 3, mode 9; unavailable extensions are skipped |
| A | Return to automatic video selection |
| V | Toggle Smart Fit / Viewport |
| 7 / 6 | Scroll viewport up / down |
| 5 / 8 | Move viewport to top / bottom |
| S | Cycle DAC SID playback, experimental AY synthesis, mute |
| J | Swap the two joystick port mappings |
| Space | Exit to TS2068 BASIC, release storage and restore host display/AY state |

Letters, digits, Enter and Space type into the C64. The guest key mappings are:

| C64 key | TS2068 combination |
| --- | --- |
| F1–F4 | Caps Shift + 1–4 |
| F5–F8 | Caps Shift + Symbol Shift + 1–4 |
| Cursor left / down / up / right | Caps Shift + 5 / 6 / 7 / 8 |
| RUN/STOP | Caps Shift + 9 |
| Delete | Caps Shift + 0 |
| RESTORE | Caps Shift + Enter |
| Home | Caps Shift + Symbol Shift + 0 |
| CTRL | Caps Shift + Symbol Shift + Enter |
| Commodore C= | Symbol Shift + Space |

Useful BASIC punctuation uses **Symbol Shift**:

| Symbol | TS2068 key with Symbol Shift |
| --- | --- |
| `"` | P (or 2) |
| `,` / `.` | N / M |
| `*` / `$` | B / 4 |
| `+` / `-` / `=` | K / J / L |
| `:` / `;` / `/` / `?` | Z / O / V / C |
| `(` / `)` | 8 / 9 |

The right TS2068 joystick socket defaults to **C64 port 2**, the left to
**port 1**. Both support directions, diagonals and fire. Swap with both shifts
+ J if a game expects the other port.

## Media menu

Press both shifts + D, then **release both shifts**. Emulation pauses and
audio is muted. The native mode-0 menu lists eight images per page in
filesystem order, with the selected row highlighted.

| Menu key | Action |
| --- | --- |
| 6 / 7 | Move down / up; wraps within the page |
| Enter | Insert the highlighted image |
| N | Next page |
| T | Switch between D64 disks and CRT/BIN cartridges |
| E | Eject the currently selected media type |
| Q | Resume without changing media |

Release keys between moves; holding a key does not auto-repeat. The displayed
row numbers are labels, **not numeric selection shortcuts**.

Inserting a **D64** mounts it as device 8; it does not reset the C64, load a
program or run it. Ejecting a disk returns device 8 to the loose files in
`/C64`. Inserting a **CRT/BIN** resets and boots the C64 cartridge; ejecting
an attached cartridge resets back to BASIC. Disk and cartridge selections
are independent. Failed insertion leaves the previous selection intact.

## Sample LOAD and SAVE commands

Wait for `READY.`. To list the current device-8 directory (mounted disk or
loose files):

```basic
LOAD "$",8
LIST
```

After mounting a D64, load its first program at the address stored in the file:

```basic
LOAD "*",8,1
RUN
```

Or choose the program's **name inside the D64**, as shown by its directory:

```basic
LOAD "PROGRAM",8,1
RUN
```

For a loose PRG, first eject any mounted D64 using E in the disk list:

```basic
LOAD "GAME.PRG",8,1
RUN
```

The included sound test is:

```basic
LOAD "AYTEST.PRG",8,1
RUN
```

These examples assume a BASIC/autostart loader; some machine-code programs
require their documented `SYS` address instead of `RUN`. `,8,1` respects the
file's stored load address; `,8` is appropriate for a relocatable BASIC program.
With directory mode selected, a missing `.PRG` suffix is tried automatically.
Do not use `LOAD "DEMO.D64",8,1` to mount a disk: use the menu.

To save a BASIC program as a **new loose file** in `/C64`:

```basic
10 PRINT "HELLO FROM THE TIMEX"
SAVE "HELLO.PRG",8
```

Use directory mode for SAVE. Existing host files are not overwritten; D64
writes are not supported. KERNAL LOAD/VERIFY/SAVE is accelerated through
PicoCart storage, without emulating original 1541 transfer delays.

### Try the Commodore Christmas demo

[Download the Commodore SX-64 Christmas demo disk](https://archive.org/download/sxchristmasdemo/sxchristmasdemo.d64)
([Internet Archive page](https://archive.org/details/sxchristmasdemo)). This is
the **same disk image we tested**, verified byte-for-byte against our local
`sxchristmasdemo.d64` (174,848 bytes; SHA-256
`121769c90941cee83eb1f606dc0cdf1d7dfc668388e92da5d50e2f030d90305c`).

Copy it to **`/C64/sxchristmasdemo.d64` on PICOCART**. Safely eject the drive
from the PC, start C64, open the media menu with both shifts + D, and select
the disk with 6/7 and Enter. At BASIC READY, type:

```basic
LOAD "*",8,1
RUN
```

Follow the demo's prompts; continuous play was exercised in the regression
test. Its loader chains several files, so keep this D64 mounted. The emulator
tests reach the seasonal greeting and the PRESS ANY KEY TO START prompt;
the subsequent blank/snow animation is part of the demo, not continuing disk
loading. See [LOAD compatibility notes](source/docs/LOAD_COMPATIBILITY.md).
The disk is an external download and is not bundled with the emulator.

## Video system and display limitations

The emulated VIC produces a **320×200** active picture. Frodo renders it on
the ARM, converts it to a host format, and compiles changed words into Z80
PUSH transfers. The Z80 writes the Timex/PicoVideo display. Dirty blocks,
cached conversion and unchanged-row rejection reduce work in static scenes;
scrolling and animated scenes require more conversion and traffic.

| Backend | Presentation and trade-off |
| --- | --- |
| PicoVideo mode 7, default Auto starting point | 512×192 with a custom C64 ULA+ palette. A cell selects two C64 colours; additional colours within it are approximated. Wide text is legible, but horizontal pixel expansion is uneven. |
| PicoVideo mode 3, Auto when suitable | 256×192 packed 2bpp, four global colours. Exact four-colour selection for qualifying scenes, not arbitrary C64 multicolour graphics. |
| PicoVideo mode 9, manual | 256-colour backend with the most complete colour representation, but very expensive pixel uploads. Not automatically selected. |
| Native hires 6 | 512×192 monochrome alternative without PicoVideo colour extensions. |
| Native ECM 2 | 256×192 Timex extended-colour alternative; narrower presentation and native colour constraints. |

Auto enters mode 3 only after four consecutive multicolour frames with paired
horizontal pixels and at most four colours across the complete source image.
A fifth colour or fine detail returns immediately to mode 7. Manual mode 3
maps extra colours to the nearest of its selected four. C64 multicolour modes
can use more than four colours across a screen, so they do not all qualify.

**Smart Fit** removes eight uniform background rows from the top/bottom when
possible, preserving character scanlines. Otherwise it resamples all 200
rows into 192, which can lose fine vertical detail. **Viewport** shows a
192-row crop that you can scroll over the remaining eight rows. The current
512-pixel expansion repeats source pixels unevenly; it is not pixel-exact
320×200 output. A future native 320×200 mode could avoid these compromises.

The C64 palette is quantized to PicoVideo's GGGRRRBB output levels. Mode 7
cannot reproduce arbitrary four-colour C64 cells, and the line-based core
cannot reproduce all mid-scanline raster effects. The border follows VIC
`$D020`; this is not full emulation of C64 border-opening effects.

DAC audio plays 16 kHz SID samples through the AY volume DAC. Large display
transfers can leave gaps. Experimental AY synthesis keeps the AY generators
running between updates and reduces Z80 playback overhead, but approximates
SID timbre and omits filters, sync, ring modulation and sampled speech.
Mode 9's even pixel ports can also cause ULA speaker buzz independently of
the selected AY audio mode. Mute is therefore not a cure for that port effect.

## Performance: original C64, prototype and display overhead

Here **100% means one guest second per elapsed second**, the timing target of
the emulated PAL C64 (approximately 50.125 frames/s, 0.985 MHz CPU). A physical
C64 is the real-time reference, not a board benchmark performed for this page.
The model uses ARM **150 MHz** and Z80 **3.528 MHz**, includes mailbox waits
and overlapping HOME audio work, and excludes electrical contention and
physical storage latency. The current software has evolved since several
of these historical measurements; they are not all measurements of this ZIP.

| Recorded workload/version | Real-time speed | Interpretation |
| --- | ---: | --- |
| Original cycle-based chips prototype | about 5% | Historical baseline; roughly 20 seconds for one guest second |
| Frodo mode-7 BASIC, before CRT support, DAC audio | 77.5% | 4.19 guest seconds in 5.405 modeled seconds |
| Same pre-CRT BASIC run, muted | 102.2% | 4.19 guest seconds in 4.100 modeled seconds |
| AY BASIC benchmark, before menu/joystick additions | 101.4% | 4.190 guest seconds in 4.131 modeled seconds |
| Original AYTEST sound workload | 99.0% | 8.978 guest seconds in 9.064 modeled seconds |
| CRT neutral-input intro workload, 1200 frames | 90.9% | Workload-specific modeled result |
| CRT Karateka game-entry workload, 650 frames | 73.9% | Includes fire/Space input; not a sustained gameplay guarantee |

The 77.5% result is roughly **15.5 times the original prototype's 5%**;
the near-100% results are roughly 20 times that baseline. These are historical
comparisons, not controlled same-build speedups or promises for every game.
At 73.9%, one guest second takes approximately 1.35 modeled seconds.

The mode-7 optimization measured these **average ARM milliseconds per guest
frame**, over 210 BASIC frames:

| ARM stage | Before | After |
| --- | ---: | ---: |
| CPU/VIC/CIA/SID and framebuffer | 14.527 | 14.714 |
| Bitmap conversion and first PUSH compilation | 6.267 | 1.286 |
| Attributes and first PUSH compilation | 0.723 | 0.135 |
| Further PUSH compilation | 0.165 | 0.135 |
| PUSH acknowledgement/history | 0.868 | 0.248 |
| Display preparation subtotal (last four rows) | **8.023** | **1.804** |

That is a **77.5% reduction in measured ARM display-preparation work**.
It does not mean total display cost is 1.804 ms: Z80 transfers, polling and
audio scheduling still matter, and VIC rendering is included in the core row.
Both versions issued exactly 78,836 screen writes in this workload. Muting
still synthesizes SID internally; the DAC-versus-muted difference is not a
measurement of all SID emulation cost.

Mode 3 uses two 6144-byte pixel planes; mode 7 additionally has 1536 bytes
of attributes. Changed-word PUSH transfers usually send less than a full
screen. Mode 9 can require a **98,304-byte page**, about **0.6 seconds** at
the modeled Z80 pixel-port rate for a complete upload—roughly 1.7 such full
uploads per second before other work. This is a transfer-cost illustration,
not a measured frame rate for every scene. Static screens are much cheaper.

See [validation history and methodology](source/docs/VALIDATION.md) and
[adaptive-video details](source/docs/ADAPTIVE_VIDEO.md). Physical speed,
display transitions and audio quality still need board measurements.

## Compatibility and troubleshooting

- PRG files and streamed 35/40-track D64 directories/programs are supported.
  No 1541 CPU, custom fastloaders, general IEC channels, D64 writes,
  G64/D81/TAP loading or REU is implemented.
- CRT hardware IDs 0 (standard 8K/16K and basic Ultimax) and 32 (read-only
  EasyFlash) are supported. Flash programming, persistent cartridge saves,
  freezer functions and other banking hardware are not implemented.
- Raw BINs must be recognized 8K/16K layouts. A CBM80 signature selects
  standard mapping; a suitable reset vector selects Ultimax. This heuristic
  cannot guarantee compatibility. Large banked BINs are not automatically
  EasyFlash; renaming BIN to CRT does not convert it.
- On startup failure or a red border, check the matching core file, ROM names
  and sizes, firmware services and PC storage ownership. Exit with both
  shifts + Space before changing the files and relaunching.
- If the menu is empty, check that media is directly in PICOCART's `/C64`
  directory and select the correct list with T. If a loose PRG cannot be
  found, eject the mounted D64 first.
- For distorted text, try Smart Fit, Viewport, or another video backend.
  For sound gaps, try AY synthesis or mute. For a game that ignores joystick
  input, try the right socket or swap ports with both shifts + J.

## Future PicoVideo possibilities

A future PicoVideo with suitable processing capacity, memory and firmware
could host this emulator directly and generate its display locally. That
could eliminate much of the present ARM-to-Z80-to-video transfer path and
some format-conversion overhead, leaving the Timex to provide input and host
integration. This is a possible port, **not an implemented feature of the
current PicoVideo boards or this release**.

Custom video modes could present native **320×200**, retain all sixteen C64
colours per pixel, and avoid the 512-wide scaling, 192-line crop and mode-7
cell-colour compromises. Direct framebuffer access or a board-side renderer
could reduce upload overhead; a separate SID backend could improve audio
continuity. Accurate SID offload would need timestamped register writes,
not the already lossy AY snapshots.

Memory, storage access, input transport, synchronization and timing still
need design and measurement. Removing display overhead alone would not
fix Frodo's raster-timing limitations, implement a 1541, or guarantee full
speed for all games. The existing renderers remain useful fallbacks.

## Sources and development

The core derives from [FRANK/Frodo](https://github.com/rh1tech/frank-c64)
revision `6ac2537a5864a74cb16d1efd455e163aff1c2151`; the retained keyboard
utility comes from [chips](https://github.com/floooh/chips) revision
`7ef8776f637a6424ac615da64de6b968b06de791`. See
[licenses and notices](source/NOTICES.md), [protocol](source/docs/protocol.md),
[cartridge support](source/docs/CRT_SUPPORT.md) and
[AY synthesis](source/docs/AY_EXPERIMENT.md).

Source development remains in C64Emu2068. This hub holds a publication snapshot;
the ZIP includes the required upstream source and adaptations. Build with
Python 3, ARM GCC/G++ and newlib, host GCC/G++, and Pasmo under Linux/WSL.
Hardware tests and private ROM/game fixtures are separate from the public package.
