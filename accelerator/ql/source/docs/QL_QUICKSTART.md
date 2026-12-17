# QL on PicoCart: quickstart

[Full QL guide](./) · [C64 guide](../c64/) · [2068 projects](../../)

Use a TS2068 and an **RP2350 PicoCart**. PicoVideo is optional; its mode 7
provides the preferred colour display. These downloads are experimental.

## 1. Download the files

**[Download the complete QL starter package](downloads/QL2068-experimental-2026-12-16.zip).**
It includes the matching cartridge builder and template, ARM module, PicoCart
firmware, two microdrive images, and notices. The QL ROM is supplied separately.

**[Download the latest PicoCart firmware in use: v2.10 CPU Fast UF2](downloads/PicoCart_CPU_Fast_2.10_Experimental.uf2).**
This firmware works with **both QL and C64**. Install it once; you do not need
to change firmware when switching between those cartridges. Keep an existing
matching v2.10 installation. This is PicoCart firmware; no PicoVideo update is included.

| Emulator | Supporting files |
| --- | --- |
| QL | [QL starter ZIP](downloads/QL2068-experimental-2026-12-16.zip), [complete source including firmware](downloads/QL2068-source-2026-12-16.zip) |
| C64 | [C64 emulator ZIP](../c64/downloads/C64Emu2068-experimental.zip), [C64 quickstart](../c64/quickstart.html), [C64 setup and ROM links](../c64/#installation-paths-on-the-picocart-drive) |

[QL download checksums](SHA256SUMS.txt) · [C64 download checksums](../c64/SHA256SUMS.txt)

## 2. Install the PicoCart firmware

1. Back up the files on the normal **PICOCART** drive and turn the Timex off.
2. Hold the PicoCart RP2350 **BOOTSEL** button while connecting its USB cable
   to the PC. Release BOOTSEL when the USB bootloader drive appears.
3. Copy **`PicoCart_CPU_Fast_2.10_Experimental.uf2`** to that bootloader drive.
   It disconnects/restarts after programming. Reconnect normally if necessary
   to access the PICOCART data drive.

The UF2 goes on the **BOOTSEL drive**, not the normal PICOCART drive. Do not
format the normal data drive. The following cartridge and media files go on
PICOCART after firmware installation.

## 3. Get the exact QL ROM and make the cartridge

1. Extract the starter ZIP to a folder **on your PC**.
2. Download [the tested Sinclair JS ROM archive, jsrom.zip](https://www.sinclairql.net/djw/qlrom/jsrom.zip).
   Read the [archive's usage notice](https://www.sinclairql.net/djw/qlrom/index.html):
   it describes European permission and requests permission for download/use
   in North America. The ROM is not included in our package.
3. Extract **`js.rom`**, exactly **49,152 bytes**, beside `make_cartridge.py`
   and `QL2068.DCK.template` in the starter folder on your PC.
4. With [Python 3 installed](https://www.python.org/downloads/), open a terminal
   in that folder and run:

```text
python make_cartridge.py js.rom
```

On Windows, `py make_cartridge.py js.rom` also works if Python's launcher is installed.
The result is **`QL2068.DCK`**, with the ROM embedded. The builder refuses to
overwrite an existing output; move an old generated DCK aside before rebuilding.
Enable filename extensions in Explorer so `js.rom` does not become `js.rom.rom`.

Tested `js.rom` SHA-256:

```text
fc6a683e44570d7e4a144580729e25ff4b3bd293a9eff5313cfdae11520d5efc
```

## 4. Copy the cartridge and microdrives

Copy the generated **QL2068.DCK**, supplied **QL2068.APC**, and supplied **QL**
folder to the root of PICOCART. If its drive letter is F:, the layout is:

```text
F:\QL2068.DCK
F:\QL2068.APC
F:\QL\DEMO.MDV
F:\QL\BLANK.MDV
F:\QL\your-game.mdv
```

Keep the DCK/APC pair matched. The separate ROM, Python builder and template
stay on the PC; **there is no separate ROM file to copy onto PicoCart**.
Avoid accidentally creating `F:\QL\QL\`. Other microdrive images belong in
`F:\QL\` and must be writable **QLAY-format** images; renaming another format
to `.MDV` does not convert it. See the [media guide](./#menus-and-microdrives).

Safely eject the PICOCART volume from the PC before starting the emulator so
the emulator can take ownership of storage.

## 5. Boot and run the supplied demo

1. Hold PicoCart **MENU** during Timex power-up to select **QL2068**.
   In that menu, **Q or 7** moves up, **A or 6** moves down, and **Enter or 0** selects.
2. At the QL prompt, press **Caps Shift + 2** for **F2 TV**, or **Caps Shift + 1**
   for **F1 Monitor**. Allow the startup microdrive search to finish.
3. Press **both Shift keys + D** to open the microdrive browser.
   Use **6/7** for next/previous, **1** to choose MDV1, highlight **DEMO.MDV**,
   and press **Enter** to mount it. Enter also opens a highlighted folder;
   **B** goes to its parent. Press **Q** to return to QL.
4. Type these commands, pressing Enter after each:

```text
DIR mdv1_
LRUN "mdv1_boot"
```

For an underscore, use **Symbol Shift + 0**; for a double quote, use
**Symbol Shift + P**. `DEMO.MDV` is the PC image filename; **`boot`** is the
QL program inside it. `DIR mdv1_` lists the guest filenames.

The included original demo prints **QL STORAGE OK**. It is deliberately small
so the first run verifies the ROM, media browser and BASIC loading:

```text
10 POKE 250000,123
20 PRINT "QL STORAGE OK"
```

The POKE sets a harmless RAM marker used by the automated loading test.
[Download DEMO.MDV](downloads/DEMO.MDV) · [Download the BASIC source](downloads/boot.bas)
· [Download BLANK.MDV](downloads/BLANK.MDV).
All are also in the starter ZIP. You can inspect the program with
`LOAD "mdv1_boot"`, then `LIST`, then `RUN`. Mounting DEMO.MDV in MDV1
before selecting F1/F2 also lets the ROM load `boot` automatically.

For a quick sound check, enter `BEEP 10000,50`; the QL's basic BEEP is mapped
to the 2068 AY sound chip. The left joystick socket is the default.

## Useful controls and first-run fixes

| Action | Keys / remedy |
| --- | --- |
| Change host display backend | Both Shifts + M |
| Toggle SmartFit / viewport | Both Shifts + V |
| Toggle faster display / frameskip | Both Shifts + T |
| Flush/eject a microdrive | Both Shifts + D, then E for the selected drive |
| Exit normally and flush media | Both Shifts + Space |
| Missing `/QL` | Create `QL` directly at the PICOCART root and copy the images there |
| Media I/O error | Safely eject the PC volume; check the image is writable QLAY format and try the supplied DEMO.MDV |
| No cartridge boot | Check the DCK/APC pair is at the drive root and the QL v2.10 PicoCart firmware is installed |

SmartFit improves the boot prompt, but host colour modes can still approximate
QL colours and lose fine detail. [Full controls, video limitations and performance](./)
are documented in the main guide.
