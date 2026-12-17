# Native application packets

ABI-2 and the optional ACX v1 STORAGE and MODULE_PUSH tables are unchanged.
Input is the normal 64-byte packet: byte 0 is reserved by transport, byte 1
is the application operation. All multibyte integers below are little endian.
Application operations are not firmware mailbox commands.

| Operation | Input / result |
|---|---|
| 0 | Status |
| 1 | Claim storage, load ROMs, initialize C64 |
| 3 | Guest reset |
| 4 | Tick count u16 at 2, capped at 19656; sub-line remainder retained |
| 9 | Eight active-high TS2068 rows at 2–9: FE, FD, FB, F7, EF, DF, BF, 7F |
| 18 | Mode-9 RGB: top at 2 (0–8), Fit at 3 (0/1/2), first row at 4, count at 5 (1–24); raw rows at output 0 |
| 19 | Begin module PUSH: top at 2, Fit at 3, shape at 4, saved Z80 SP u16 at 6 |
| 20 | Compile next page, after previous token ACK |
| 21 | Commit acknowledged generation |
| 22 | Select next PRG/D64/CRT from `/C64`; selected path at output 64 |
| 23 | Load PRG and type RUN, mount D64, or attach CRT and reset C64 |
| 24 | Eject D64 |
| 25 | Drain AY DAC samples: count u16 at output 0, bytes at output 64 |
| 26 | Invalidate display histories and reset media iterator |
| 27 | Debug read guest RAM: address u16 at 2, count u16 at 4, maximum 256; bytes at output 64 |
| 28 | Detach CRT and reset C64; device-8 disk selection is preserved |
| 30 | Release/flush the filesystem lease before normal exit, including partial boot failure |

Normal status: `C640` at output 0, signed ACX result at 4, ready at 8,
guest ticks u32 at 12, synthesized sample count u32 at 16, core-state size
u32 at 20, and dropped audio samples u32 at 24. That size covers the shared
machine structure, not all Frodo objects/code; total arena use is recorded
separately in build/sizes.json. CRT cache fills and data-read bytes are u32
at output 28 and 32 respectively.

The APC bootstrap reads /C64/C64CORE.DAT during initialization under a
temporary read-only storage lease, releases it, validates/relocates the
decoded core, and invokes its INIT. The normal operation-1 storage lease
is claimed subsequently. The core file must match the APC's compiled
hash/size expectations; ROMs and game images remain external.

Shapes are 13 = native ECM, 8 = hires monochrome, 17 = mode-7 bitmap and
attributes grouped into complete four-cell updates, 16 = legacy separate
mode-7 attribute diagnostic, 14 = mode-3 quad colour, and 25 = PUSH audio
to HOME E000 (count u16 followed by samples). The normal client no longer
sends a separate shape-16 pass. Shape 17 acknowledges matching bitmap and
attribute history only after its complete transfer.
Normal status byte 9 recommends mode 3 only for enabled VIC multicolor
frames with paired horizontal pixels and at most four global colors;
otherwise it recommends mode 7. The client follows it only in Auto mode.
Palette byte 63 indicates the final PUSH page; bytes 0–3 hold mode-3
GGGRRRBB palette entries. Commands 26/27/28 of the firmware publish,
acknowledge and abort module pages using the existing MP01 transport.

Palette bytes 60/61/62 carry VIC $D020 index, GGGRRRBB border value, and
nearest native border code. In mode 7, ULA+ entry 8 is reserved for this
dynamic border. Black-paper/low-ink cells swap ink/paper roles, preserving
their pixels while avoiding that reserved entry. The original palette is
restored on exit.

Use mailbox 12 + 13 for unpublished execution, as with RUN and PUSH.
Use mailbox 12 + 3 for operations that must execute once and publish a raw
result. In particular, **do not invoke 13 then 3 for the audio drain**:
mailbox 3 invokes the module again and would drain the queue twice.

The frame buffer remains the source of a pending display generation.
RUN, keyboard updates and file operations are blocked by the client until
all pages are acknowledged and committed. Aborts invalidate history.
The implementation retains a prior 12 KiB bitmap and 1536-byte attribute history and uses
an independently bounded 2 KiB generated-code page and 2048-write budget.

The bootstrap uses a standard validated MBN2 outer image. Its linker
intentionally overlaps the initialized compressed payload and its own
NOLOAD arena; `--no-check-sections` is limited to that link. Expansion
scratch is in the arena tail, disjoint from the expanded initialized
image/fixups. Before execution it checks the complete decompressed checksum,
entry bounds, exact payload length, relocation alignment/ranges and memory
size. Core BSS clearing erases the scratch after relocation. No runtime
file/RAM limit is relaxed.

The current client requests a native guest frame asynchronously and plays
part of the old HOME audio block. The tail plays while the bitmap compiler
runs. Shape 25 uses register-reusing PUSH to write HOME E000-E201 under the
existing trusted-code contract; MP01 ACK/commit rules still apply. Raw
operation 25 remains for debugging, but the client no longer publishes a
12 KiB audio frame. LZ4 expands byte planes into scratch and interleaves
them before validating/relocating the core. No firmware limits are relaxed.

Experimental audio: shape 25 input byte 3 selects 0=mute, 1=DAC, 2=AY.
AY payload at HOME E000 is tag/count 0x800E plus 14 register bytes.
The client writes R0-R12 only, clears R7 bit 6 for joystick input and
preserves bit 7. The saved R7 value is restored on exit.
See AY_EXPERIMENT.md for limitations and future SID transport separation.

Input operation 9 now requires 12 bytes: keyboard rows at 2-9 and active-low
C64 contact masks at 10/11 (default port 2/1). Operation 22 menu enumeration
requires RUN/publication (command 3) to read the selected name at frame+64;
COMPUTE-only command 13 does not publish it. Operation 26 invalidates bitmap
and attribute histories and resets the media iterator after menu display.
Menu HOME buffers occupy F000-F3BF. See DISK_MENU_AND_JOYSTICKS.md.
