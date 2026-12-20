# Sinclair QL on the TS2068 + PicoCart accelerator

Run a Sinclair QL environment on a Timex Sinclair 2068, with the PicoCart's RP2350
executing the emulated CPU and the Timex providing keyboard, joysticks, AY sound
and display output. QDOS/SuperBASIC boots from the JS ROM embedded in the supplied cartridge. Two virtual
microdrives provide directory access, loading, saving and formatting.

This is an experimental hardware project. The current package includes SmartFit,
selectable video backends, a microdrive browser, paired joystick support,
QSound three-channel AY sound and an optional frameskip mode. It is not a browser-playable QL
and is not a claim of universal QL software compatibility.

[Project and source](https://github.com/jon0x0/ts2068/tree/main/accelerator/ql)
· [PicoCart accelerator](../picocart/)
· [2068 projects](../../)

## December 19 update

The standard cartridge adds QSound AY output, larger CPU batches, faster pixel
conversion and cached/coalesced Mode 9 tile updates. It now starts in Mode 9
when detected, otherwise Mode 7 or native ECM. The **right joystick socket is
CTL1 by default**; both shifts + J still swaps the sockets. Replace the matched
DCK/APC pair together; these changes do not require replacing existing compatible
PicoCart firmware. The current development hardware runs its PicoCart at 300 MHz.

An additional **write-tracked eight-pixel span candidate** is available separately.
It requires its matched **new 300 MHz firmware**; its APC will not run on older
firmware. Do not mix it with the standard cartridge. It passed native, Z80 and
full ARM/Z80 boot tests, but has not been flashed or measured for hardware FPS.
[Candidate package](downloads/QL_WriteSpans_300MHz_Candidate.zip) ·
[Design, measurements and build notes](source/docs/QL_WRITE_SPANS.md).

The synthetic narrow-sprite test reduces transfers from 2,560 to 128 pixel bytes
with tracking; unchanged frames send no pixels. Full-screen uploads require
about 11–12% more ARM work, so this is a sparse-update tradeoff. These modeled
costs are not Bruce Lee hardware frame-rate measurements.

## Downloads

- **[Start here: installation quickstart](quickstart.html)** — the latest PicoCart
  firmware for both QL and C64, file placement, support files and a simple QL demo.
- [QL2068 experimental package](downloads/QL2068-experimental-2026-12-19.zip):
  ready-to-use DCK/APC pair, v2.10 PicoCart firmware,
  original BASIC test media, instructions and component notices.
- [Complete source snapshot](downloads/QL2068-source-2026-12-19.zip), also
  [browseable on GitHub](https://github.com/jon0x0/ts2068/tree/main/accelerator/ql/source).
- [Download checksums](SHA256SUMS.txt) and [build instructions](source/BUILD.md).

- Direct cartridge downloads: **[QL2068.DCK](downloads/QL2068.DCK)** and
  **[QL2068.APC](downloads/QL2068.APC)**. Copy both to the PICOCART drive root.

The supplied DCK includes the tested 48 KiB Sinclair QL JS ROM. No Python,
cartridge assembly or separate ROM download is needed for installation.
Commercial QL games are not included. ROM provenance and the original archive's
usage notice are linked in [component notices](source/NOTICES.md).

![SmartFit reference render preserving the boot-prompt character rows](images/boot-smartfit.png)

SmartFit decoder reference capture, enlarged with nearest-neighbour pixels.
Actual colour output depends on the selected host backend; mode 7 can approximate
the colours in these cells.

## Installation and first boot

### Install the cartridge

You need a TS2068 and an RP2350 PicoCart with the accelerator firmware. PicoVideo
is optional: native Timex colour and high-resolution monochrome work without it.
PicoVideo mode 7 gives the more legible full-width colour display used in current
hardware evaluation. The package does not update PicoVideo firmware.

1. Download and extract the **experimental package ZIP** on your PC, or download
   **QL2068.DCK** and **QL2068.APC** directly using the links above.
   The supplied DCK already contains the tested JS ROM.
2. If needed, install the supplied **v2.10** UF2 using PicoCart BOOTSEL. Keep an
   existing matching v2.10 installation. The older v2.1 accelerator download on
   the hub is not the firmware for this QL package. Do not copy the UF2 onto the
   normal PICOCART data volume.
3. Copy **both** `QL2068.DCK` and `QL2068.APC` to the PICOCART drive root. Copy the
   supplied `QL` folder there too. This supplies `DEMO.MDV` and `BLANK.MDV`.
4. Safely eject the PICOCART volume from the PC. Power-cycle the 2068. Hold the
   PicoCart MENU button during power-up to select QL2068 if another cartridge starts.
   Pressing MENU during operation requests the cartridge menu at the next restart.
5. At the QL prompt, **Caps Shift + 1** selects F1 Monitor; **Caps Shift + 2**
   selects F2 TV. These are QL desktop layouts, separate from the host video mode.
   Allow the QL's startup microdrive search to finish, then try `PRINT 2+2`.

To demonstrate automatic loading, mount DEMO.MDV in MDV1 using the browser before
selecting F1/F2. Its original BASIC boot program prints `QL STORAGE OK`.

### File locations at a glance

On the **normal PICOCART drive** (F: is an example; use your assigned drive letter):

```text
F:\
  QL2068.DCK             <- ready-to-use file from the download
  QL2068.APC             <- matching file from the same package
  QL\
    DEMO.MDV
    BLANK.MDV
    QLChess.mdv          <- optional, your own converted QLAY image
    other-game.mdv      <- optional, your own compatible image
```

Keep the names **`QL2068.DCK`** and **`QL2068.APC`** and place them directly in the
drive root, not inside `QL`. Put microdrive images in **`F:\QL\`** (shown as `/QL`
in the browser), not in a doubly nested `F:\QL\QL\` folder. Create `QL` if needed.
Image filenames may vary; select the actual filename in the media browser.
Copying an image there does not mount it automatically: open both shifts + D,
choose target 1 or 2, highlight the image and press Enter, then Q to resume.

`QLChess.mdv` is a **PC image filename**. `mdv2_chess` in a QL command is the
**guest program named `chess` inside the image mounted in MDV2**. Use `DIR mdv2_`
to see names inside that image. Renaming the PC image does not rename its contents.
No separate ROM file is needed on PicoCart. The UF2 goes
only on the separate **BOOTSEL drive** when updating firmware, never in `/QL`.

For a **source build**, the ROM location is different: place your ROM at
**`source/build/js.rom`**, relative to the extracted source ZIP, before running
the build commands from `source/`. See the [build instructions](source/BUILD.md).

## Keyboard commands

Letters, numbers, Enter and Space go to the QL. Caps Shift provides QL Shift for
ordinary letters. Function and editing keys use these mappings:

| TS2068 keys | QL action |
| --- | --- |
| Caps Shift + 1, 2, 3, 4, 5 | F1, F2, F3, F4, F5 |
| Caps Shift + 6 / 7 / 8 | Down / Up / Right |
| Caps Shift + 0 | Delete to the left (QL Ctrl+Left) |
| Caps Shift + 9 | Escape |
| Symbol Shift + 0 | Underscore `_`, needed in microdrive names |
| Symbol Shift + P | Double quote `"` |
| Symbol Shift + K / L | Plus / equals |
| Symbol Shift + N / M | Comma / full stop |
| Symbol Shift + A, S, D, F, G, Q, W, E, R, T, Y, U | Corresponding QL Ctrl-letter |

Caps+5 is F5, not the Spectrum-style Left key. The left joystick supplies the
QL Left contact. The compact keyboard mapping does not expose every QL key or
every Ctrl chord; in particular Ctrl+Space is not mapped by this release. Do not
confuse the emulator exit chord below with QL Break.

### Emulator shortcuts

Hold **Caps Shift + Symbol Shift**, then press a command key. These chords are
handled locally and do not type into the QL. Release before repeating a toggle.

| Key with both shifts held | Action |
| --- | --- |
| D | Pause QL execution and open the microdrive browser |
| M | Cycle available display backends: ECM, high-resolution mono, PicoVideo 7, PicoVideo 9 |
| A | Return to Auto: detected Mode 9, then Mode 7, otherwise ECM |
| V | Toggle SmartFit / unscaled vertical viewport |
| 7 / 6 | Move viewport up / down by eight QL rows |
| 5 / 8 | Jump to the top / bottom of the QL screen |
| J | Swap the left/right joystick assignments |
| T | Toggle fast display: present one current screen per three CPU/input rounds |
| Space | Flush/eject media and exit through the TS2068 reset/BASIC path |

Startup defaults are SmartFit, normal refresh and right joystick as CTL1. Changes
last for the current session; there is no saved preference or automatic cursor
following. Display changes preserve guest RAM and CPU state. The T toggle has no
persistent on-screen indicator in this release.

## Menus and microdrives

The PicoCart cartridge-selection menu chooses which Timex cartridge to run.
Use Q / 7 to move up, A / 6 to move down, and Enter / 0 to start the selection.
Its entry 0 starts the 2068 without a cartridge.
The **QL media browser**, opened with both shifts + D, chooses which disk-image
file is inserted into each emulated microdrive. It starts at `/QL`.

| Browser key | Action |
| --- | --- |
| 6 / 7 | Next / previous entry |
| Enter | Open the selected folder or mount the selected MDV file |
| 1 / 2 | Choose MDV1 / MDV2 as the target drive |
| E | Flush and eject the target drive |
| B | Go to the parent folder |
| Q | Resume the QL |

The **bright yellow row** is selected. The numbered mounted paths above the list
describe what is already in each drive; moving the highlight alone does not
change a mount. QL execution pauses and AY sound mutes while the browser is open.

Images must be writable QLAY-format `.MDV` files (686-byte records). A filename
ending in `.mdv` does not establish its format. Files beginning `Mdv*Dump` need
conversion using the supplied source tool:

```text
python source/tools/convert_mdump.py input.mdv converted.mdv
```

Create `/QL` if it is missing. A busy-volume error means the PC still owns the
filesystem: safely eject the PC volume before using QL storage. For media I/O
errors, verify image format, write access and free space; renaming an unsupported
image is not conversion. The emulator stops on a storage error and retains dirty
cache data for retry. Eject images or exit normally before returning the volume
to the PC. Writes are not transactional; keep backups of images you modify.

### Sample QL commands

More programs are available from the **[Sinclair QL software library](https://www.sinclairql.net/djw/downloads.html)**:
games, applications, utilities and documentation in the Sinclair QL Pages collection
originally created by Dilwyn Jones. Downloads may be ZIP archives or disk images;
they are not necessarily ready-to-mount QLAY `.MDV` files. Check each program's
requirements and prepare compatible microdrive media before copying it to `/QL`.

These are QL SuperBASIC commands, entered after leaving the browser:

```basic
DIR mdv1_
LRUN "mdv1_boot"
```

`DIR` lists a mounted cartridge; it can take time because it follows the ROM's
emulated microdrive path. `LRUN` loads and runs a BASIC program. To inspect it first:

```basic
LOAD "mdv1_boot"
LIST
RUN
```

For your own BASIC program on a writable mounted cartridge:

```basic
10 PRINT "HELLO FROM THE QL"
SAVE "mdv1_hello"
LRUN "mdv1_hello"
```

The supplied BLANK.MDV must be formatted before use. Mount it in MDV2, then:

```basic
FORMAT mdv2_work
SAVE "mdv2_hello"
DIR mdv2_
```

**FORMAT destroys the contents of the selected image.** Use the blank test image
or a disposable copy. Compiled QDOS executables use `EXEC`/`EXEC_W`, not `LRUN`;
follow each program's instructions and memory requirements.

For the tested QLChess master, convert its Mdump image to QLAY, mount it in
**MDV2**, then use `LRUN "mdv2_chess"`. At the backup prompts select N, then Space.
This master rejects MDV1. The native test reached the board and YOUR MOVE and
verified a cursor move; the commercial game is not included.

## Joystick and AY sound

The standard cartridge also supports the original QSound register interface
used by Bruce Lee: three AY channels, noise and envelopes are forwarded to the
TS2068 AY chip, with periods scaled from 750 kHz to 1.76475 MHz. Joystick inputs
remain available. Sound is still updated at presentation boundaries; simultaneous
QSound/IPC mixing is not implemented. [Sound implementation and validation](source/docs/QL_QSOUND.md).


The **right TS2068 socket is QL CTL1** by default: directions share the cursor keys
and fire shares Space. The left socket is CTL2: up/down/left/right/fire map to
F4/F2/F1/F3/F5. Both can be used alongside the keyboard; both shifts + J swaps them.

Basic QL sound plays through **AY channel A**, enabled by default. Try:

```basic
BEEP 10000,50
BEEP 0,50
BEEP
```

These produce a timed tone, a continuous tone and stop. Pitch is an approximation
of the original QL IPC speaker. Duration follows guest time; gradients, wrap,
random and fuzzy effects are not synthesized yet. Sound updates share display
metadata, so starts/stops are quantized to presentation boundaries and fast
display mode makes them less immediate. A newly completed short beep gets one
audible presentation interval. Normal exit restores the fourteen AY sound registers.

## Video system and display limitations

The emulated QL retains its 256-row screen: mode 4 is 512 pixels wide with four
colours; mode 8 is 256 pixels wide with eight colours and is expanded horizontally
by the decoder. The current host paths all show **192 rows**.

| Host backend | Output | Compromise |
| --- | --- | --- |
| Native TS2068 ECM, mode 2 | 256×192, two colours per 8×1 attribute cell | Reduces QL high-resolution width; mixed-colour cells are approximated |
| Native TS2068 high resolution, mode 6 | 512×192 monochrome | Preserves width, but nonblack colours become solid white; colour distinctions disappear |
| PicoVideo mode 7 | 512×192, ink/paper per 8×8 cell | Full-width text, but cells containing more than two colours are approximated |
| Compatible PicoVideo mode 9 | 512×192 RGB332 byte pixels | Represents all base QL pixel colours; substantially larger transfers |

Auto prefers Mode 9 when detected, then Mode 7, then native ECM. M skips unavailable mode 9; its
page-register probe is not proof that every board revision works. The mode 9
client is modeled/tested against the documented interface, not physically verified
scanout in this project. See the [PicoVideo interface](https://github.com/timex-sinclair-projects/PicoVideo/blob/main/docs/mode9.md)
and [HDMI project](https://github.com/timex-sinclair-projects/PicoVideoHDMI).

**SmartFit** first removes 64 uniformly blank rows from the top/bottom margins.
For the tested JS boot screen it removes 60 above and four below, keeping every
row of the F1/F2 prompt and copyright text. If there are not enough safe margins,
it centre-samples 256 rows into 192. That fallback can drop fine strokes.
Viewport mode shows 192 consecutive rows without vertical reduction; scroll it
to see the remaining rows. No row blending is used.

The green parts of red letters or apparent colour displacement around the
Sinclair boot banner can result from mode 7's shared 8×8 ink/paper cells. This is
a conversion limitation, not an intentional QL graphic effect. A photograph alone
does not rule out an additional physical display issue. Try high-resolution mono
to separate colour fitting from geometry, or compatible mode 9 for per-pixel colour.

The ARM module decodes QL screen RAM and prepares updates. Mode 7 bitmap updates
use generated Z80 PUSH instructions and changed-byte history; attributes are
transferred separately. The guest pauses while a consistent snapshot is emitted.
Mode 7 has no atomic page flip, so partial updates can be visible. Mode 9 sends cached/coalesced changed tiles to the hidden page before flipping;
the optional tracked build narrows those updates to word-aligned spans. Pixel-port writes can also affect Timex speaker/MIC/border
signals; restoring FE does not establish buzz-free hardware operation.

## Historical December 16 performance: original QL and earlier emulator versions

The historical comparison baseline is **guest clocks / 7.5 MHz**, including the implemented
68008 bus and QL RAM waits. A nominal original QL is **1×** on this clock-equivalent
scale. We have not timed the same program on an original physical QL: these are
execution-model estimates, not measured hardware speed ratios or screen FPS.

The full ARM/Z80 test boots F2 and verifies `PRINT 2+2`. For about **39.983 seconds
of guest time**, with RP2350 modeled at 150 MHz and Z80 at 3.528 MHz:

| Configuration | Modeled serial time | Clock-equivalent speed |
| --- | ---: | ---: |
| Nominal original-QL clock reference | 39.983 s | 1.00× |
| Before larger CPU batches, normal refresh | 29.629 s | 1.35× |
| Current 512-clock idle batches, normal refresh | 25.256 s | 1.58× |
| Current batches, fast display / frameskip | 20.886 s | 1.91× |

Serial time adds modeled ARM execution and Z80 work. It excludes physical
cartridge-bus waits, real flash/cache effects and scheduling overlap; the runner
uses a deterministic clock rather than reproducing the real cooperative timer.
The workload includes startup and BASIC idle time. It cannot establish a game's
speed, sustained hardware real time, or a steady display frame rate.

The December 16 CPU change amortized service-call/state synchronization overhead over
512 guest clocks when no microdrive is selected. Active microdrives retain
128-clock batches; the next frame interrupt still bounds execution. CPU-only
reset-to-verified-prompt work fell **1.874 → 1.476 modeled seconds (21.3% less)**,
with identical guest instructions, clocks, PC and full screen hash.

Historically the earlier v2.7 core took 0.966 modeled seconds for the same boot
instruction count, but it lacked the later 68008/QL wait model and accumulated
different guest clocks. v2.9 took 2.939 seconds after timing corrections; v2.10
reduced that to 1.874 before the latest batching change. The old figure is not an
accuracy-equivalent original-QL benchmark. A separate `-O2` CPU firmware experiment
saved only about 1%; it is not the supplied firmware. Those historical measurements used stock clocks; current development hardware uses a 300 MHz PicoCart.

### Current display updates

The standard Mode 9 path caches both display pages and coalesces adjacent
128-pixel tiles. The narrow-animation model sends 2,560 rather than 8,704 pixel
bytes with the former row cache. [Tile results](source/docs/QL_TILE_DISPLAY.md).
The optional firmware candidate adds word-write tracking and eight-pixel spans.
[Span results](evidence/write-spans-benchmark.json). Neither result measures real game FPS.

### Historical December 16 display overhead

Frameskip reduces the current full-test modeled cost by **4.370 seconds, or 17.3%**
(25.256 → 20.886 s), while executing essentially the same guest work. This is the
measured benefit of fewer presentations on this workload, not all display overhead:
it still renders one in three rounds, and changed screens cost different amounts.
Skipped images are discarded; the next presentation renders current guest memory.
Keyboard/joystick polling continues each round. It is not an adaptive real-time pacer.

An earlier isolated mode 7 renderer comparison fell **70.2 → 59.5 ms** at the
modeled 150 MHz, with identical bitmap/attribute hashes. That measures conversion
work only, on those historical artifacts; it is not current end-to-end frame time.

A full mode 7 image contains **13,824 bytes** of bitmap/attributes. Mode 9 needs
**98,304 bytes**, 7.1 times as much pixel data. At an ideal Z80 OTIR rate near
168,000 bytes/s, mode 9's pixel upload alone takes about **0.585 seconds** before
decoding, mailbox, page management or bus waits. Changed-byte PUSH updates often
move much less in mode 7, but cannot eliminate colour fitting or host transfer work.

[Normal-mode evidence](evidence/display-normal.json) ·
[Fast-mode evidence](evidence/display-fast.json) ·
[CPU boot evidence](evidence/boot-batch512.json) ·
[Renderer comparison](evidence/render-after.json).

## A future PicoVideo-hosted QL

A future PicoVideo with suitable CPU, RAM, storage access and firmware could host
the emulator and render directly into its own display memory. This is a proposed
architecture, not a feature of today's PicoVideo firmware. The TS2068 could remain
the keyboard/joystick front end, with AY commands returned to it.

Co-locating execution and video would remove much of the current guest-screen
conversion/mailbox/Z80 transfer path, leaving more CPU time for the emulated QL.
Custom **512×256 four-colour** and **256×256 eight-colour** QL modes could retain all
256 rows and eliminate the present 8×8 colour restriction. Direct decoding of QL
screen memory could also preserve flash and improve update timing. Storage and
input/audio transport would still need design and testing; moving the emulator
alone does not guarantee these gains or cycle-exact behavior.

Nearer-term work includes independent audio cadence, more IPC sound effects,
broader keyboard coverage, hardware profiling and wider
software compatibility testing. The current module is effectively at its 208 KiB
arena limit, so larger features need memory reuse or platform changes.

## Status and project links

Stock-ROM tests cover boot, keyboard input, directory access, SAVE, FORMAT,
flush/eject/remount and reload. Assembled Z80 tests cover paired joysticks, basic
AY output and local controls. Both final normal/fast full-cartridge tests verify
the BASIC result. Physical boot/display and software observations exist from
development; a measured hardware performance table and listening/joystick matrix
are still outstanding. There is no floppy, WIN image, ZIP mount, host-directory
QDOS driver, networking or full IPC implementation.

- [PicoCart hardware](https://github.com/timex-sinclair-projects/2068PicoCart)
  and [accelerator background](../picocart/).
- [PicoVideo](https://github.com/timex-sinclair-projects/PicoVideo) and
  [PicoVideo HDMI](https://github.com/timex-sinclair-projects/PicoVideoHDMI).
- [QLRun](https://github.com/josef-jelinek/QLRun), the hardware/display reference;
  [source notices](source/NOTICES.md) identify CPU, runtime and test dependencies.
- [Original QL manual](https://www.sinclairql.net/djw/docs/ebooks/olqlug/QL%20Manual%20-%20Concepts.htm)
  for QL commands and concepts; the Timex mappings above are specific to this port.

Published development snapshot: 19 December 2026. Historical performance figures are labeled above. The source retains historical
experiment notes; this guide describes the supplied package.
