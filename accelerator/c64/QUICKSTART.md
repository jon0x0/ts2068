# C64 on PicoCart: Quickstart

Install the C64 emulator on a **TS2068 + RP2350 PicoCart**, then try an Omega
Race cartridge and the Commodore Christmas disk demo. PicoVideo is optional;
its mode 7 provides the preferred colour display. No compiling is required.

[Full guide and controls](index.html) · [Project source](https://github.com/jon0x0/ts2068/tree/main/accelerator/c64/source)

## 1. Download the files

| Get this | What it supplies |
| --- | --- |
| **[Ready-to-copy C64 Quickstart ZIP](downloads/C64-PicoCart-Quickstart.zip)** | `C64.DCK`, `C64.APC`, optional `C64AY.DCK` / `C64AY.APC`, `C64/C64CORE.DAT` and the original `C64/AYTEST.PRG`. All emulator runtime files needed below. |
| **[C64-tested PicoCart firmware v2.7.1](downloads/PicoCart_IO_PUSH_2.7.1_USB_Reload_Experimental.uf2)** | Experimental STORAGE/module-PUSH firmware, including the USB cartridge-reload fix. Use this for the tested C64 setup. |
| [Full emulator/source package](downloads/C64Emu2068-experimental.zip) | Source, licenses, detailed notes and the optional forced-mode-7 diagnostic cartridge. Not needed just to run. |
| [Checksums](SHA256SUMS.txt) | SHA-256 values for these downloads. |

**Latest published accelerator firmware:** the hub currently also provides
**v2.10** in the [QL experimental package](../ql/downloads/QL2068-experimental-2026-12-16.zip),
under `firmware/PicoCart_CPU_Fast_2.10_Experimental.uf2`.
See the [current QL download page](../ql/#downloads) for updates. That newer
build was validated with QL; this C64 package's recorded firmware validation
is with **v2.7.1**. Do not assume a stock ROM-only PicoCart firmware or the
older general accelerator v2.1 provides the services required here.

Download the three C64 ROMs separately from the
[Zimmers archive](https://www.zimmers.net/anonftp/pub/cbm/firmware/computers/c64/).
Rename each file exactly as shown. These links were verified against the
ROM bytes used in our tests.

| Download | Rename to | Bytes |
| --- | --- | ---: |
| [basic.901226-01.bin](https://www.zimmers.net/anonftp/pub/cbm/firmware/computers/c64/basic.901226-01.bin) | `BASIC.ROM` | 8192 |
| [kernal.901227-03.bin](https://www.zimmers.net/anonftp/pub/cbm/firmware/computers/c64/kernal.901227-03.bin) | `KERNAL.ROM` | 8192 |
| [characters.901225-01.bin](https://www.zimmers.net/anonftp/pub/cbm/firmware/computers/c64/characters.901225-01.bin) | `CHAR.ROM` | 4096 |

For the two examples, download:

- **[Omega Race cartridge BIN](https://www.zimmers.net/anonftp/pub/cbm/firmware/misc/c64carts/C64614_Omega_Race-8000.bin)**
  — rename `C64614_Omega_Race-8000.bin` to **`OMEGA.BIN`**. This 8192-byte
  standard C64 cartridge matches our local `omegarce.bin`; its header uses
  a supported mapping. No BIN-to-CRT conversion is needed.
  Source: [Zimmers C64 cartridge archive — browse the collection](https://www.zimmers.net/anonftp/pub/cbm/firmware/misc/c64carts/).
- **[Commodore Christmas demo D64](https://archive.org/download/sxchristmasdemo/sxchristmasdemo.d64)**
  ([Internet Archive source page](https://archive.org/details/sxchristmasdemo)) — keep the name
  **`sxchristmasdemo.d64`**. This is the exact 174,848-byte disk we tested.

ROMs and these third-party examples are external downloads, not bundled in
the ZIP. Use copies you are entitled to use. In Windows, enable file extensions
before renaming, so you do not accidentally create `BASIC.ROM.bin`.

## 2. Install the PicoCart firmware if needed

Keep an existing matching v2.7.1 installation. To install the linked C64-tested
firmware:

1. Back up your PICOCART files and turn the TS2068 **off**.
2. Hold PicoCart's **BOOTSEL** button while connecting USB to your PC. This
   is the firmware-update button, not the cartridge **MENU** button.
3. Copy `PicoCart_IO_PUSH_2.7.1_USB_Reload_Experimental.uf2` to the RP2350
   **bootloader drive** that appears. The board reboots after the copy.
4. Reconnect normally if needed; the normal **PICOCART** data drive should appear.

**Do not copy the UF2 to PICOCART or its C64 folder.** The bootloader drive is
used only for firmware. All remaining steps use the normal PICOCART drive.

## 3. Copy the emulator, ROMs and examples onto PICOCART

Extract the **Quickstart ZIP**, then copy its contents to the **root of
PICOCART**, not into an extra enclosing folder. Put the three renamed ROMs
and both example images directly in its **C64** folder.

If PICOCART is `F:` in Windows, the finished layout is:

```text
F:\
  C64.DCK
  C64.APC
  C64AY.DCK                 optional AY-sound startup choice
  C64AY.APC
  C64\
    C64CORE.DAT             required; supplied in the ZIP
    AYTEST.PRG              supplied original sound test
    BASIC.ROM              download and rename above
    KERNAL.ROM              download and rename above
    CHAR.ROM                download and rename above
    OMEGA.BIN               Omega Race example
    sxchristmasdemo.d64     Christmas example
```

Your drive letter may differ. The **DCK/APC pairs go at the drive root**;
**ROMs, C64CORE.DAT and C64 media go in `/C64`**. Do not put `OMEGA.BIN` at
the root: it is a C64 cartridge image, not a TS2068 boot cartridge.
Subfolders inside `/C64` are not scanned. Always update the DCK/APC pairs
and `C64CORE.DAT` from the same package.

Safely **eject PICOCART from the PC** before starting emulation. The emulator
needs exclusive access to its filesystem.

## 4. Start C64 BASIC

With PicoCart installed and the Timex off, hold PicoCart **MENU** while
switching the Timex on. Select **C64** and press Enter. You should reach the
C64 BASIC screen with `READY.`. No disk is mounted initially.

The alternative **C64AY** entry starts with experimental AY synthesis, which
reduces Z80 sound-playback overhead but approximates SID sound. Either entry
can cycle DAC / AY / mute with **Caps Shift + Symbol Shift + S**.

## 5. Try Omega Race — cartridge example

1. Hold **Caps Shift + Symbol Shift**, tap **D**, then release both shifts.
2. Press **T** to switch the media menu to **CRT/BIN cartridges**.
3. Use **6 / 7** to highlight `OMEGA.BIN` and press **Enter**. Use N for the
   next page if necessary. Row numbers are labels, not selection shortcuts.
4. The C64 resets and starts the cartridge. **No LOAD or RUN command is needed.**
   Follow the game's title-screen prompts. C64 function keys F1–F4 map to
   **Caps Shift + 1–4**. The right Timex joystick is C64 port 2; both shifts
   + J swaps the two joystick ports if needed.

To leave Omega Race, open the media menu again, select the **cartridge list**
with T if necessary, and press **E** to eject it and return to C64 BASIC.
This also prepares the machine for the disk example below. Download/header
verification is not a claim of sustained hardware gameplay validation.

## 6. Try the Christmas demo — disk example

1. Eject Omega Race as above if it is still attached.
2. Open the media menu with **Caps Shift + Symbol Shift + D**, release the
   shifts, and use **T** if needed to show **D64 disks**.
3. Highlight `sxchristmasdemo.d64` with **6 / 7** and press **Enter**.
4. At C64 `READY.`, type these two commands, pressing Enter after each:

```basic
LOAD "*",8,1
RUN
```

On the Timex keyboard, **Symbol Shift + P** types `"`, **Symbol Shift + B**
types `*`, and **Symbol Shift + N** types `,`.

Follow the demo's prompts and choose continuous play if desired. Leave the
D64 mounted: the demo loads several files from it. The greeting and PRESS
ANY KEY TO START prompt were verified in the emulator tests. Its subsequent
blank/snow animation is part of the demo, not continuing disk loading.

## Useful keys and quick fixes

| Action | Keys |
| --- | --- |
| Open media menu | Caps Shift + Symbol Shift + D |
| Media menu navigation | 6/7, Enter; T changes type; N next page; E ejects; Q resumes |
| Cycle sound: DAC / AY / mute | Caps Shift + Symbol Shift + S |
| Cycle display modes | Caps Shift + Symbol Shift + M |
| Return to automatic video | Caps Shift + Symbol Shift + A |
| Exit to TS2068 BASIC and release storage | Caps Shift + Symbol Shift + Space |

Release the chord between commands. For startup failure, check ROM names
and sizes, `/C64/C64CORE.DAT`, matching cartridge pairs, accelerator firmware,
and that the PC has ejected PICOCART. For an empty media list, check `/C64`
placement and the selected disk/cartridge list. For sound gaps, try AY mode.

[Continue to the full guide](index.html) for all keyboard commands, video
limitations, compatibility and modeled performance. Physical-board timing
and compatibility remain separate from the recorded emulator tests.
