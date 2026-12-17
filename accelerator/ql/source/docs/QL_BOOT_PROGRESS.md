# QL boot milestone

The user reported green borders on MEMTEST and RSCHECK on December 13, 2026.
This validates those two hardware diagnostic paths; it does not validate QL
boot or speed on the physical machine. Their completed v2.3 release archive
has been retained unchanged.

The new `ql/` target boots a real 48 KiB JS QL ROM using the rocket68 68000
core, 128 KiB guest RAM, a ZX8302 frame interrupt, IPC bit-serial keyboard,
empty-drive selection/gap timeout and an emulated-time RTC. No guest ROM
patches or shortcuts into BASIC are used.

The native integration test selects F2, types `PRINT 2+2` through the same
keyboard matrix and IPC queue, and checks the guest-rendered digit 4. Its
full-colour guest screenshot is `build/ql-print.png` after rendering.

The Z80 client runs from HOME C000+. Its bootstrap copies the last 16 KiB
of ROM from DOCK C000-FFFF into HOME 4000-7FFF, then copies the client into
HOME C000+. During upload it selects DOCK 0000-7FFF for the first 32 KiB,
then HOME 4000-7FFF for the remaining 16 KiB. Only DOCK 8000-BFFF remains
mapped during emulation. A 64-byte input packet carries at most 56 ROM bytes.

The display uses two TS2068 high-resolution planes, with 512 horizontal
pixels and a vertical fit from 256 QL lines to 192 TS2068 lines. This keeps
full text width within the existing 12288-byte native output buffer. Physical
VGA/HDMI behaviour and usability are the next hardware checks.

New application commands 8 (high-resolution monochrome render) and 9
(eight QL keyboard rows plus modifiers) are local QL protocol additions.
No accelerator ABI, service API or firmware change is required. Sound and
media remain unimplemented; original-machine performance is unverified.
