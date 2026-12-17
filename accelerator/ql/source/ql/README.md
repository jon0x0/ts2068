# QL2068 boot experiment

This is a separate bootable QL emulator target. It preserves the existing
PicoCart menu and uses the green-tested experimental v2.3 firmware. The earlier
MEMTEST/RSCHECK release remains available unchanged.

## Install and start

Copy **both** `QL2068.DCK` and `QL2068.APC` from `build/ql-boot` to the PicoCart
microSD card, in the same folder. Select QL2068 in the normal cartridge menu.
Use the v2.3 experimental firmware already used for the two green diagnostics;
no additional firmware change is needed for this cartridge.

The border is blue while the client streams the 48 KiB QL ROM into the ARM
module. It becomes black when emulation starts. A red border indicates a client
or mailbox failure. ROM boot then reaches the QL F1/F2 selection screen.

Press **Caps Shift + 2** for F2 (TV layout), then allow boot to finish. The
emulator treats both microdrives as empty, so the ROM's automatic search for a
boot file has to time out. Type `PRINT 2+2` and Enter: the result should be `4`.

## Keyboard and display

- Letters, numbers, Space and Enter map to QL keys.
- Caps Shift + 1 through 5 send F1 through F5.
- Caps Shift + 6/7/8/9 send Down/Up/Right/Left.
- Symbol Shift + K/J/L send `+`, `-`, `=`.
- Symbol Shift + N/M/V/C send comma, period, slash, question mark.
- Caps Shift + Symbol Shift + Space exits to TS2068 BASIC. Use PicoCart MENU
  to select another cartridge.

The **standard build uses native TS2068 ECM (mode 2): 256x192 with 8x1
ink/paper colour attributes**, without requiring PicoVideo. It reduces the
QL's horizontal pixel pairs and fits 256 guest rows into 192 output rows.
Use F2 (Caps Shift + 2) for the more readable QL 40-column TV layout.

The alternative **PicoVideo mode 7 build uses 512x192 with 8x8 ink/paper
colour attributes**. It fits all 256 QL rows vertically into 192 display rows.
Each display file receives its 6144-byte bitmap and 768-byte attributes.
Cells with more than two QL colours are approximated; white text is preserved
at window boundaries. The QL uses its eight base colours through the bright
attribute palette. Physical palette shades depend on PicoVideo settings.

Only the mode 7 build requires PicoVideo firmware supporting that mode.
ECM uses the native TS2068 display hardware. No PicoCart firmware change
or accelerator ABI change is needed. VGA/HDMI output still needs physical
confirmation. The prior monochrome boot ZIP is retained unchanged as a
fallback. Mode 9 (512x192, 256 colours) remains a planned second colour
backend; see the [backend design](../docs/ql-video-backends.md).

This is a boot milestone, with 128 KiB emulated RAM and a 48 KiB ROM. Storage,
audio, exact 68008 bus timing and real-time speed are not yet implemented or
validated. The RTC starts at the QL epoch and follows emulated time. There is
no claim yet that QL software runs at original-machine speed.

## Build and test

Provide your own 49152-byte QL system ROM. QLRun's MIT licence explicitly
excludes system ROMs. ROM-containing DCKs are local testing artifacts; the
source tree contains no QL ROM. The screenshot regression uses the JS ROM.

With the dependencies described in the project's BUILD.md:

```sh
QL_ROM=/path/to/js.rom bash tools/build_ql.sh
python tools/test_ql.py
```

For the PicoVideo client, build with `VIDEO_MODE=7` as well. The default is
`VIDEO_MODE=2` (ECM). Each ZIP contains a complete matching DCK/APC pair.
Install one pair at a time, or give both files of one pair the same new stem
to keep variants alongside each other on the card.

The first command runs a native C integration test using the real ROM and
the same CPU/hardware implementation, builds the ARM ABI-2 APC, assembles
the Z80 client, and packs the ROM into six DOCK pages. The second executes
the Z80 cartridge against the actual relocated ARM module and firmware.

The ARM module uses 206608 bytes of the existing 212992-byte arena, leaving
6384 bytes. Its APC is 23728 bytes, within the 32768-byte file limit. The
client uses mailbox commands 12/13 to
stream ROM and input without publishing intermediate buffers, then command
3 to publish the two 6144-byte bitmap planes.

The colour client uses application operation 10 for the two bitmap planes,
then operation 11 for the two attribute planes, without running the guest
between them. Operation 12 reports guest cycle timing. Control packets now
clear only their 64-byte status header; bytes beyond the declared payload
are unspecified. This avoids clearing 12 KiB on every CPU timeslice.

The standard ECM client uses operation 13 for a complete 12288-byte output:
6144 bitmap bytes for DF1 followed by 6144 per-scanline attribute bytes for
DF2. Both use TS2068 bitmap address order. It does not need a separate
attribute request or PicoVideo control registers.

## Speed measurement

The combined test records guest cycles and modeled ARM/Z80 cycles in
`build/ql-boot/arm-results.json`. Its clock-equivalent ratio compares guest
68000 timing at 7.5 MHz with serialized ARM work at 150 MHz plus Z80 work at
3.528 MHz. It includes startup and full-screen colour refresh overhead.
It is a model estimate, not a measured real-QL performance percentage: the
core does not reproduce the 68008's 8-bit bus timing, and physical bus waits
and contention are not modeled. A wall-clock hardware benchmark on the
TS2068 and a real QL is still required. Do not use the guest DATE clock for
that comparison: this experiment's RTC follows emulated time.

IPC keyboard protocol and display decoding are adapted from Josef Jelinek's
QLRun under MIT; see `third_party/qlrun/LICENSE`. The CPU is rocket68 under
MIT; see `third_party/rocket68/LICENSE`.
