# Install the experimental C64 cartridge

1. Use the QLEmu2068 PicoCart experimental firmware **v2.7 or later** with
   generic STORAGE and module-owned PUSH enabled. The previously used
   `PicoCart_IO_PUSH_2.7_Experimental.uf2` is suitable. This package does not
   replace firmware. Older v2.6 lacks the required storage/PUSH services.
   If ordinary overwrites leave a stale cartridge loaded, see the
   [PicoCart USB-reload firmware fix](docs/PICOCART_USB_RELOAD.md).
2. Copy **C64.DCK and C64.APC together** to the root of the PICOCART drive,
   side by side (for example F:\C64.DCK and F:\C64.APC).
   Also copy the supplied **C64/C64CORE.DAT** to `/C64/C64CORE.DAT`.
   This matching emulator runtime file is required by every new cartridge pair.
3. Create `/C64` on the PICOCART volume. Supply your own ROMs with these
   names and exact sizes:

   | File | Bytes |
   |---|---:|
   | `/C64/BASIC.ROM` | 8192 |
   | `/C64/KERNAL.ROM` | 8192 |
   | `/C64/CHAR.ROM` | 4096 |

4. Put `.PRG`, `.D64` and supported `.CRT` / `.BIN` media directly in `/C64` on PICOCART, using ASCII filenames. Eject PICOCART from the
   PC before starting the emulator; it cannot claim a PC-owned filesystem.
5. Select C64 in the PicoCart menu. It boots directly to the C64 BASIC
   startup. Auto starts in mode 7 with its C64 ULA+ palette and follows
   suitable four-color multicolor screens into mode 3. Performance varies
   by software and audio mode; see docs/VALIDATION.md. Hardware speed is unmeasured.

For experimental autonomous AY sound, copy the **C64AY.DCK / C64AY.APC**
pair and see [the AY experiment](docs/AY_EXPERIMENT.md). The included
C64/AYTEST.PRG provides an original sound test.

For a 512x192 attribute-colour PicoVideo board without 256-colour mode 9,
the included **C64V7.DCK / C64V7.APC** pair forces mode 7 at startup and
adds progress border colours. See `docs/VIDEO_STARTUP_FIX.md`.

A red border indicates a startup/transport failure. Check the firmware,
ROM filenames/sizes and whether the PC has ejected the volume. Hold
Caps Shift + Symbol Shift + Space to return to TS2068 BASIC, correct the
files on the PC, then launch again. No C64 ROM is included here.

See the [complete public guide](https://jon0x0.github.io/ts2068/accelerator/c64/)
for the PICOCART folder tree, exact ROM download/rename links, menu keys,
loading examples, performance and future PicoVideo possibilities.

## Controls

Hold **Caps Shift + Symbol Shift** for the following local controls:

| Key | Action |
|---|---|
| M | Cycle native ECM 2 -> native hires 6 -> PicoVideo 7 -> quad colour 3 -> mode 9, skipping unavailable extensions |
| A | Return to automatic mode selection |
| V | Toggle Smart Fit / Viewport |
| 7 / 6 | Scroll viewport up / down |
| 5 / 8 | Top / bottom viewport |
| D | Open the media menu (T switches disks/CRT, E ejects, Q resumes) |
| S | Cycle DAC SID audio / experimental AY synthesis / mute |
| J | Swap the two joystick mappings |
| Space | Exit to TS2068 BASIC and release storage |

Load files after the C64 reaches READY. Mounting a D64 does not reset the
guest or automatically run its contents. Use `LOAD "*",8,1` then `RUN`,
or `LOAD "$",8` then `LIST`. With no disk mounted, use an exact host PRG
name, such as `LOAD "GAME.PRG",8,1`; a missing `.PRG` extension is tried
automatically. `SAVE "NEW.PRG",8` creates a new file in `/C64`.

For CRTs, press T inside the media menu and use 6/7 to highlight a cartridge, then Enter.
It resets and boots the C64. E ejects the selected media type. Standard
8K/16K/Ultimax and read-only EasyFlash are supported; other hardware IDs
are rejected. See [CRT support](docs/CRT_SUPPORT.md).

Letters, digits, Enter and Space use the TS2068 keyboard. Symbol Shift
provides BASIC punctuation, including P = quote, K = plus, J = minus,
L = equals, N = comma and M = full stop. Symbol Shift + Space sends C=.

| Guest key | TS2068 combination |
|---|---|
| F1-F4 | Caps Shift + 1-4 |
| F5-F8 | Caps Shift + Symbol Shift + 1-4 |
| Cursor left/down/up/right | Caps Shift + 5/6/7/8 |
| RUN/STOP | Caps Shift + 9 |
| Delete | Caps Shift + 0 |
| RESTORE | Caps Shift + Enter |
| Home | Caps Shift + Symbol Shift + 0 |
| CTRL | Caps Shift + Symbol Shift + Enter |

Auto uses mode 7 for text/detail and mode 3 for suitable four-color
multicolor screens. Both use matched C64 colors; see
[adaptive video](docs/ADAPTIVE_VIDEO.md). Mode 9 gives the most complete colours but is slow: a full 98,304-byte
page takes about 0.6 seconds at the Z80 pixel-port rate. Try mode 7 or
quad colour for faster presentation. SID output is experimental block
playback through the AY DAC, so graphics transfers cause gaps. Toggle
SID playback off with the local S shortcut if preferred. Mode 9's even
pixel ports can still cause ULA speaker buzz independently of the AY output.

This package has passed native and instruction-model tests. Physical
PicoCart boot, USB/storage ownership, display compatibility, sound quality,
and sustained speed still require testing on your TS2068.

The right TS2068 joystick defaults to C64 port 2; the left defaults to port 1.
See [disk menu and joystick controls](docs/DISK_MENU_AND_JOYSTICKS.md).

For cartridges, copy `.CRT` or supported 8K/16K `.BIN` images into `/C64`.
Press Caps Shift + Symbol Shift + D, then T for the cartridge list and
6/7 to highlight an image and Enter to insert. E ejects. Larger banked BIN files require hardware-specific
support; see [cartridge formats and limits](docs/CRT_SUPPORT.md).
