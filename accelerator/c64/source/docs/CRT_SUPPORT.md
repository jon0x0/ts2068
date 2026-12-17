# C64 cartridge images (CRT and BIN)

The emulator boots into C64 BASIC with directory device 8 as before.
To attach a cartridge, put its `.CRT` or `.BIN` file in `/C64`, press Caps Shift +
Symbol Shift + D, then press T to switch the menu to CRT / BIN cartridges.
Use 6/7 to highlight a file, then press Enter to insert it. Loading a
cartridge resets the emulated C64, as inserting a physical cartridge would.

Open the menu again and press E while cartridges are selected to detach
the cartridge and reset back to BASIC. D64 attachment is independent: use T
to return to disks, then insert/eject an image as before. Ejecting a D64
returns device 8 to the `/C64` filesystem. Q resumes without changing media.

## Required runtime file

Install the cartridge pair **and** the supplied `/C64/C64CORE.DAT` from
the same ZIP. This file contains emulator code, not C64 ROMs or a game.
The small APC loads it through the existing storage API, validates its
decoded hash and module bounds, relocates it, and initializes the core.
Missing, truncated or mismatched files stop startup. An explicit startup
error asks you to check the core file and ROMs. Do not rename this file.

This arrangement keeps the APC within the unchanged 32-KiB firmware limit
while making room for CRT support. No replacement PicoCart firmware is
required beyond the storage/module-PUSH firmware already used here.

## Supported profiles

Raw `.BIN` images are read directly; no conversion or modification is needed.
Supported dumps are exactly 8 or 16 KiB. A CBM80 autostart signature at offset
4 selects standard 8K/16K mapping. Without that signature, a reset vector in
E000-FFFF selects Ultimax: an 8K dump supplies ROMH, and a 16K dump supplies
ROML followed by ROMH. This is a detection rule, not hardware metadata; use
a correctly typed CRT for ambiguous or unusual cartridges. Files with no
recognized mapping or other sizes are rejected without replacing the active
cartridge. Small images needing extra hardware can resemble standard images
and still fail to run; the signature cannot prove compatibility. Bank-switching
BIN hardware is not implemented. In particular, a large BIN is not
automatically an EasyFlash image. Renaming BIN to CRT does not convert it.

The local `c64 software/c64carts` directory is a source collection, not a
PicoCart menu path. Copy selected images into `/C64` on PicoCart. Subdirectories
are not scanned. Filenames/extensions are matched without regard to case.

BIN uses the same read-only page cache and eject/reset behavior as CRT.
The companion `/C64/C64CORE.DAT` must match the installed APC, as above.

| CRT hardware ID | Support |
|---|---|
| 0 | Standard 8-KiB and 16-KiB ROM cartridges; basic Ultimax mapping |
| 32 | Read-only EasyFlash games: banking, mode control, I/O RAM and Ultimax boot |
| Other IDs | Rejected as unsupported; the active cartridge is preserved |

The header and CHIP packets are parsed according to the
[VICE CRT format](https://vice-emu.sourceforge.io/vice_17.html#SEC380).
All multibyte container fields are big endian. The parser checks signatures,
version, packet lengths, bank/address limits, duplicate slots and required
boot banks before committing a new image. Standard ROMs accept separate
8-KiB CHIP packets or a combined 16-KiB packet at 8000. EasyFlash accepts
8-KiB ROM/flash packets at 8000 and A000/E000, up to 64 banks per side.
Missing EasyFlash banks read as erased FF data.

Flash programming/erasure, cartridge save persistence, freezer buttons,
Action Replay, Ocean, Magic Desk and other hardware are not implemented.
This is not universal CRT compatibility. Existing Frodo line-based timing
limitations still apply. No private cartridge image is included in releases.

## Bank cache and memory

The complete EasyFlash image stays on PicoCart storage. A 16-KiB cache holds
1-KiB CPU pages, indexed by bank/side/page. In Ultimax mode, the last 4 KiB
is reserved for a contiguous VIC ROMH window. Cache misses use bounded
storage reads; cache hits need no filesystem operation. A current-bank
pointer map makes sequential cached ROM fetches inexpensive. Bank writes update
the CPU configuration and VIC pointers. The 256-byte EasyFlash I/O RAM is
separate, and write-only control registers read as open bus.

Space comes from an additional exact dictionary layer on the SID waveform
tables: repeated eight-sample index blocks are shared. The generator verifies
all 4096 samples of every original table byte for byte. No waveform values
are approximated or removed.

## Validation

Native sanitizer tests run real 6510 instructions for 8K/16K/Ultimax ROM
visibility, the EasyFlash reset vector, bank switching, RAM beneath ROM,
I/O RAM (including DFF9), repeated cache hits, invalid images and eject.
Ultimax code at FFD5 is verified not to trigger the KERNAL LOAD trap.

The user's FastKaratekaLizsCopy.crt was identified as EasyFlash (796240 bytes,
97 CHIP packets). A private native test ran it for 2000 PAL frames with
joystick/keyboard input and reached the game scene. The page cache reduced
storage reads from 48,947,200 to 9,040,896 bytes in that same run, with an
identical final framebuffer. The separate complete ARM/Z80 test selects the
image through the actual menu and presents mode-7 graphics. Physical
hardware timing and sound quality still need testing.

Build/test scripts run under WSL Python. No Windows Python installation or
GUI is needed. The native test takes an optional private CRT path:

```sh
bash tools/test.sh build/test-roms 'c64 software/FastKaratekaLizsCopy.crt'
```
