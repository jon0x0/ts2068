# Accelerated-build validation â€” 15 December 2026

The grouped-video APC bootstrap is 1,076 bytes and its matching companion
C64CORE.DAT is 35,278 bytes. Its declared arena footprint is
212,704 bytes, leaving 288 of 212,992 bytes free. The existing firmware
and its validator are unchanged.

Native address/undefined-behaviour sanitizer tests pass for 6510 execution,
VIC crop, SID synthesis, ROM loading, storage ownership, PRG/D64
LOAD/VERIFY/SAVE, malformed/cyclic chains, directories, KERNAL hooks,
function keys and generated Z80 PUSH execution. They verify that C64
colours 6 and 14 remain distinct despite sharing their low three bits,
that unchanged combined mode-7 frames emit an eight-byte return page,
and that the HOME audio count/data and return envelope are correct.

Private-ROM BASIC tests boot with 38911 BASIC BYTES FREE and type PRINT 2+2
through the TS2068 row mapping, checking result 4. The same calculation
passes through the actual Z80 client, relocated ARM APC, existing v2.7
PicoCart firmware/FatFs, and private FAT12 volume.

Before CRT support, the optimized full mode-7 run reached 211 presentation boundaries and executed
4.19 guest seconds. The clock-scheduled ARM-150-MHz/Z80-3.528-MHz model
measures 5.405 seconds with playback enabled (77.5% real time), versus
5.933 seconds before this optimization (70.6%). The forced-mode-7 muted
build measures 4.100 seconds (102.2%), versus 5.368 seconds before (78.0%).
The last BASIC-idle sample is 78.3% with playback and 96.1% muted. These
are BASIC startup/typing results, not a full-speed-game guarantee.

The renderer tracks twenty 16-pixel source blocks per scanline and only
reconverts intersecting mode-7 cells. PUSH compilation rejects unchanged
rows before per-word work, and compares changed words directly. Aligned
word memory routines reduce frame/history copying overhead. The playback
split is now 3/4 under emulation and 1/4 under conversion; SID quality and
16-kHz sample rate are unchanged. Muting still synthesizes SID samples.

Average ARM work per guest frame (210 frames):

| Stage | Before (ms) | After (ms) |
|---|---:|---:|
| CPU/VIC/CIA/SID and framebuffer | 14.527 | 14.714 |
| Bitmap conversion and first PUSH compile | 6.267 | 1.286 |
| Attributes and first PUSH compile | 0.723 | 0.135 |
| Further PUSH compilation | 0.165 | 0.135 |
| PUSH acknowledgement/history | 0.868 | 0.248 |

Both versions perform exactly 78,836 screen writes in this workload.
Tests compare 48 sparse updates against forced full conversion byte for
byte, including source-block and destination-cell boundaries. Sanitized
memory tests cover every source/destination alignment modulo 8 and copy/
fill lengths 0 through 64, with surrounding bytes checked for corruption.
The generic PUSH and memory improvements also apply to future video modes.

For each mailbox job the model starts an ARM completion deadline and
keeps the old response visible until that deadline. Z80 HOME playback
runs in the meantime. Polling waits are counted and concurrent work is
not summed twice. Electrical bus contention is excluded. The runner also
enforces the firmware's 2 KiB core-0 stack bound.

Mode-7 tests compare every uploaded ULA+ entry and restore the original
palette on exit. Mode-switch tests cover 7, 3, 9, 2 and 6, legacy zero-valued
unsupported registers, pixel ports, AY restoration, paging and exit.
Mode 9 remains slow and is no longer automatically selected.

ZIP evidence JSON files bind results to exact current binaries. Physical
boot, flash durability, display compatibility, sound quality and sustained
game speed still require board measurement. No physical board was flashed.

The native-border correction follows VIC $D020 through a reserved ULA+
entry 8. Tests check light-blue BASIC (index 14, GGGRRRBB 0x83), preserved
black screen pixels, dynamic palette upload, and restoration on exit.

Before the menu/joystick addition, the AY build's DAC fallback measured
77.4% real time and C64AY BASIC measured 101.4%, with a 95.7% idle window.
The current AYTEST run boots BASIC, types PRINT 2+2 and LOAD/RUN for the
original SID test PRG through the TS2068 keyboard and directory device 8,
then verifies nonzero AY tone and noise outputs. It executes 8.978 guest
seconds in 9.064 modeled seconds (99.0% real time); the late window is 97.8%.
Neither is a claim of hardware speed or sound fidelity.

The current client includes a shortcut-only D64 menu and both native
TS2068 joysticks. Directory contents in /C64 are the default device-8 mode.
Tests cover inserting/switching/canceling/ejecting images, actual rendered
menu filenames, both socket reads, direction/fire conversion, joystick
port swapping, AY/mute/DAC cycling, port-A input direction, no R13
retriggers and exact AY restoration. Native tests read the real C64 CIA
ports through 6510 instructions for each direction, fire, diagonals and
release. See DISK_MENU_AND_JOYSTICKS.md and AY_EXPERIMENT.md.

Startup compatibility investigation: the card's C64AY pair and three ROM
hashes matched the release. The menu now uses QLEmu's standard mode-0
display rather than ECM mode 2, and shows loading/scanning text before
waiting. A private fixture using the exact card ROMs and single D64 passed
image selection, BASIC startup and PRINT 2+2 with mode-7 AY playback. This
does not establish the physical cause of the reported blue striped screen;
the new early messages distinguish client entry, handshake, ROM load and
menu enumeration on the board.

Direct boot is restored: no disk menu appears during startup, and device 8
starts with /C64 directory contents. Tests assert the menu is inactive at
the first emulation boundary and only insert an image after the D chord.

CRT support adds standard 8K/16K/Ultimax mapping and read-only EasyFlash.
Native sanitizer tests include ROM/RAM visibility, banking, I/O RAM, cache
hits, invalid/unsupported images, eject, and cartridge code at FFD5 which
must not be mistaken for KERNAL LOAD. The private Karateka image reaches
the game scene after 2000 PAL frames with joystick/keyboard input. The
1-KiB page cache reduces data reads from 48,947,200 to 9,040,896 bytes in
the same run with a byte-identical final framebuffer. All original SID
wave-table samples are preserved by the new block dictionary.

The complete ARM/Z80 private-image run executes 1200 frames, selects the
CRT through the media menu, presents mode-7 graphics, and successfully
ejects/reset it through E. This neutral-input intro workload measures
90.9% real time in the model. Missing and corrupted C64CORE.DAT fixtures
stop before emulation. See CRT_SUPPORT.md for installation and limits.

The final 650-frame Karateka game-entry workload supplies joystick fire
and Space, verifies mode-7 output and ejects the cartridge back to BASIC.
It measures 73.9% real time at modeled ARM 150 MHz / Z80 3.528 MHz. This is
not a full-speed gameplay guarantee. The final BASIC test also ejects an
empty cartridge slot while typing PRINT 2+2, checking that the guest is
preserved rather than reset. Media, joystick/audio cycling and all-mode
restoration checks passed against that CRT release's DCK/APC/core hashes.

BIN extension tests add case-insensitive file enumeration, standard 8K and
16K ROM reads, 8K and 16K Ultimax reset-vector execution, and transactional
rejection of unsupported sizes or unrecognized layouts. Native ASAN/UBSAN
tests also ran the private Avenger (8K Ultimax) and Spy Hunter (16K standard)
images for 2000 PAL frames each with joystick/keyboard input. This is not
a compatibility claim for every BIN in the collection.

The BIN-capable release also passes a 180-frame complete ARM/Z80 test using
ALPHABLD.BIN: direct BASIC startup, Caps+Symbol+D, T, actual rendered BIN
filename, insertion, emulation, display modes 7/3/2/6, E eject/reset, and
exact host palette/AY restoration. This deliberately cycles slow video
modes and is not a mode-7 performance benchmark. Evidence is bound to the
new DCK/APC/core hashes. The source collection has 210 recognized layouts
and 50 unsupported sizes/layouts; no private game files enter the ZIP.

Smart Fit tests verify that eight blank edge rows can be removed without
discarding any nonblank rows, including source y=12 inside BASIC's first
header line. Occupied edges retain full-frame Fit; explicit Viewport and
browser overlays are preserved. A real-ROM mode-7 capture preserves all
eight glyph rows and is compared visually with the former resampling.
The matching module also passes the complete ARM/Z80 AY/joystick/palette
check against the 2.7.1 USB-reload firmware. Physical display validation is
still required. The original uneven 320-to-512 horizontal expansion remains.
