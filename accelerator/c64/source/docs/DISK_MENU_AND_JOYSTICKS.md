# Device 8 menu and TS2068 joysticks

Device 8 normally treats `/C64` as its disk contents. Put loose PRG files
and D64 images there. The emulator boots directly into the normal C64 BASIC
screen with directory mode selected. The menu opens only through its key
shortcut; Q returns without changing the device. Once an image is inserted,
device 8 reads that D64 until ejected.

Hold Caps Shift + Symbol Shift and tap D to open the menu again, as in QLEmu2068.
Emulation pauses and audio is muted while it is open. Inside the menu,
release the shift chord and use ordinary keys:

| Key | Action |
|---|---|
| 6 / 7 (with or without Caps Shift) | Move highlight down / up, wrapping within the page |
| Enter | Insert the highlighted image |
| N | Next page of D64 files |
| E | Eject the image and use `/C64` files as device 8 |
| Q | Return, preserving the current disk/directory selection |
| T | Switch the list between D64 disks and CRT / BIN cartridges |

In CRT mode E detaches the cartridge and resets to BASIC. Disk attachment
remains independent. See [CRT support](CRT_SUPPORT.md) for supported types
and the required companion emulator file.

The menu shows device 8's current mode and mounted filename. Images are
listed in filesystem order, eight per page. The selected row uses black
text on bright yellow paper, matching the QL menu. Each new page or media
type starts with its first item highlighted; empty lists have no highlight.
Each arrow press moves immediately once. Holding the key does not repeat;
all keyboard rows must remain released for about 25 ms before another move.
A failed insertion leaves the
previous device selection intact. A separate native menu font avoids any
C64 ROM dependency. The menu uses standard mode 0, the same setup as QLEmu's
browser, with bitmap at 4000 and attributes at 5800. It does not use ECM.
The initial loading and filesystem-scanning messages are drawn before
waiting for their respective operations. Returning restores the chosen video mode and forces a
complete display refresh so menu pixels do not remain behind.

Insertion does not reset the C64 or run a program. At BASIC READY:

```basic
LOAD "$",8
LIST
LOAD "*",8,1
RUN
```

With directory mode selected, use an exact PRG filename, for example
`LOAD "AYTEST.PRG",8,1`, then `RUN`. Existing new-file SAVE support applies
to `/C64`; D64 image writes are not implemented. This remains the existing
KERNAL/device-8 disk backend, not a 1541 CPU or custom-fastloader emulator.
Normal KERNAL LOAD messages now execute through the guest ROM so
screen-editor scripts such as the SX Christmas demo can chain files;
see [LOAD compatibility](LOAD_COMPATIBILITY.md).

## Joystick mapping

| TS2068 socket | Default C64 port |
|---|---|
| Left / player 1 | Port 1 |
| Right / player 2 | Port 2 |

Hold Caps Shift + Symbol Shift and tap J to swap the two mappings. Tap it
again to restore the default. Up/down/left/right, diagonals and fire are
supported on both sockets. Keyboard and joystick input remain combined
through the C64 CIA's normal port/keyboard logic. Reset initializes the CIA
joystick inputs to released; the next input packet supplies current contacts.

The Z80 polls AY register 14 through ports 01F6 and 02F6 each guest frame.
TS2068 fire bit 7 is converted to C64 fire bit 4; all contacts remain active
low. Keyboard packet operation 9 now requires 12 bytes: eight matrix rows
at offsets 2-9 and left/right mapped C64 contact masks at 10-11. The default
bridge sends byte 10 to C64 port 2 and byte 11 to port 1.

AY port A must be input (R7 bit 6 cleared). DAC, mute and harmonic playback
keep it as input, preserve R7 bit 7, and never write joystick registers
R14/R15. The original R7 value is restored on exit. The read sequence is also
used by QLEmu2068; hardware details follow the
[TS2068 Technical Manual](https://device.report/m/1dc234a90e0a0a4909414d23f9dbfa619954ecb352b23266185180d4a7e167b5.pdf).

## Verification

Native tests run actual 6510 reads of DC00/DC01 for every direction and fire,
both sticks together, diagonal combinations and release. Complete cartridge
tests check both TS2068 socket reads, fire-bit conversion, the J swap chord,
and input direction across AY/mute/DAC changes. The saved AY state restores
exactly, including an initial output-direction bit in the test fixture.

Menu tests decode the actual rendered bitmap back through its font and check
filenames. They check direct boot with no menu, insert a D64 through the
shortcut, switch to another image, cancel
without changing it, eject to directory mode and insert again. Native media
tests separately cover D64 PRG loading, directories and malformed chains.
Physical joystick connectors and board timing still need hardware testing.
