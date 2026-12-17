# Fireplace Sim on PicoCart: Quickstart

Install Fireplace Sim v0.9 on a **TS2068 + RP2350 PicoCart**, using the ready-made files below. You need compatible **ULA+ ECM video** for this demo, a USB data cable and a Windows, macOS or Linux computer. No compiler, Python, ROM download or emulator installation is needed to run the cartridge.

[Accelerator project](https://jon0x0.github.io/ts2068/accelerator/picocart/) · [Fireplace release](https://github.com/jon0x0/ts2068/releases/tag/fireplace-sim-v0.9) · [Full controls](https://jon0x0.github.io/ts2068/accelerator/picocart/fireplace.html#controls)

## 1. Download the files

| Download | What you need it for |
| --- | --- |
| **[All-in-one Fireplace PicoCart Quickstart ZIP](https://jon0x0.github.io/ts2068/accelerator/picocart/downloads/Fireplace-Sim-PicoCart-Quickstart.zip)** | Recommended starting point: the Fireplace-tested firmware, matching DCK/APC, this guide and notices. Includes the v0.9 menu-hide update. |
| [Fireplace-tested firmware v2.1 UF2](https://jon0x0.github.io/ts2068/accelerator/picocart/downloads/picocart-runtime-v2.1.uf2) | Install once if you need the accelerator runtime. The all-in-one ZIP already includes it under `firmware/`. |
| [Firmware v2.1 ZIP with notices](https://jon0x0.github.io/ts2068/accelerator/picocart/downloads/picocart-runtime-v2.1.zip) | Alternative firmware download, with its installation notes and licenses. |
| [Fireplace Sim v0.9 ZIP](https://jon0x0.github.io/ts2068/accelerator/picocart/downloads/fireplace-sim-v0.9.zip) | Alternative program download: matching DCK/APC, optional upload TAP and program sources. |
| [Checksums](https://jon0x0.github.io/ts2068/accelerator/picocart/SHA256SUMS.txt) | SHA-256 values for the published files; the quickstart ZIP also has its own internal checksum list. |

**Latest published accelerator firmware, checked 16 December 2026:** **[Download v2.10 CPU Fast UF2 directly](https://jon0x0.github.io/ts2068/accelerator/ql/downloads/PicoCart_CPU_Fast_2.10_Experimental.uf2)**, or obtain the same file inside the [QL experimental download](https://jon0x0.github.io/ts2068/accelerator/ql/downloads/QL2068-experimental-2026-12-16.zip) under `firmware/`. This firmware is also used by the current QL/C64 quickstarts. See the [QL download page](https://jon0x0.github.io/ts2068/accelerator/ql/#downloads) for current updates. This newer firmware has QL/C64 validation; the recorded Fireplace Sim tests use **v2.1**. This quickstart supplies v2.1 for that tested combination, rather than claiming that Fireplace has been verified with every newer runtime. If you also use QL or C64, follow that application's firmware requirements before switching versions.

The [upstream PicoCart project](https://github.com/timex-sinclair-projects/2068PicoCart) has the board documentation and [stock firmware installer](https://timex-sinclair-projects.github.io/2068PicoCart/). Its stock cartridge firmware is separate from this project's accelerator firmware. For Fireplace Sim, install the accelerator UF2 linked above.

## 2. Install the accelerator firmware if needed

If PicoCart already has the matching accelerator runtime v2.1, skip to step 3. Otherwise:

1. Back up the files on the normal **PICOCART** USB drive, then turn the TS2068 **off**. Keep your previous firmware file if you want to restore it later.
2. Hold PicoCart's **BOOTSEL / BOOT** button while connecting USB to your computer. This is the firmware-update button, not **MENU**.
3. A separate RP2350 **bootloader drive** appears. Copy `picocart-runtime-v2.1.uf2` from the quickstart ZIP's `firmware` folder onto that drive. The board reboots after the copy completes.
4. Release BOOTSEL and reconnect normally if necessary. The regular **PICOCART** data drive should appear.

The **UF2 goes on the bootloader drive**. The **DCK/APC go on the normal PICOCART drive** in the next step. This UF2 updates the firmware region; it is not a disk image to format or copy onto the normal data volume.

## 3. Copy the program onto PICOCART

Extract the quickstart ZIP. Open its **PICOCART** folder and copy these two files directly to the **root of the PICOCART drive**:

```text
PICOCART/
  Fireplace Sim.dck
  Fireplace Sim.apc
```

On Windows, if the drive is `F:`, those paths are `F:\Fireplace Sim.dck` and `F:\Fireplace Sim.apc`. Do not copy the enclosing ZIP or put the pair inside another folder. Keep both filenames and their shared basename; do not rename only one of them. When updating, replace **both files from the same package**.

The DCK contains the Z80 client and digitized castle artwork; the APC contains the ARM fire application. All five scenes and AY sound support are included. There are no extra photo, ROM, data or sound files to obtain. USB file copying and ZIP extraction are the only computer-side programs required for this route.

Safely eject the PICOCART data drive and disconnect USB before using it in the TS2068.

## 4. Start Fireplace Sim

1. With the TS2068 switched **off**, seat PicoCart correctly in the DOCK connector.
2. Hold PicoCart **MENU** while powering on the TS2068 to open the cartridge list. Use Q/A or the menu cursor keys and Enter to select **Fireplace Sim.dck**. The APC is a companion file, not a separate menu entry.
3. The fire starts with the decorations off. A brief delay when selecting the original castle is its photo layer being uploaded.
4. Press **H** to leave the cartridge client and return to BASIC standby. Use MENU and a power cycle to select another cartridge.

PicoCart runs from the TS2068's power during normal use; USB is for loading files. Use the [upstream board guide](https://github.com/timex-sinclair-projects/2068PicoCart#install) for board-specific button details.

## 5. Controls and parameters

| Key | Action |
| --- | --- |
| Q / A | Previous / next parameter; selection wraps |
| O / P | Decrease / increase its value; select previous / next scene |
| Space | Stoke and throw embers without revealing the menu |
| S | Cycle Off → Ember pops → Crackle + pops → Off |
| H | Return to BASIC standby |

Tap Q/A to select; hold O/P for numeric changes, but tap O/P for each scene. The six bars follow the table below. The selected label/value and bars hide after three seconds. Sound starts off. Native TS2068 joystick directions/fire also provide controls.

| Parameter | Range / choices |
| --- | --- |
| Draft | −2 to +2 |
| Fuel | 0 to 2 |
| Air / burn rate | 0 to 2 |
| Turbulence | 0 to 8 |
| Dynamics speed | 0.5× to 4×; affects fire behavior, not display fps |
| Scene | Standard → Original castle → Generated castle → Stone with snow → Festive |

## Other programs and optional routes

| Program / route | Download and instructions |
| --- | --- |
| Terrain Flight and Pattern | [Ready-made examples ZIP](https://jon0x0.github.io/ts2068/accelerator/picocart/downloads/terrain-flight-picocart-abi2.zip). Uses the same general-purpose v2.1 runtime; copy each desired matching DCK/APC pair to the drive root. |
| Accelerated VU-3D | [VU-3D v0.12 ZIP](https://jon0x0.github.io/ts2068/accelerator/picocart/downloads/VU-3D-PicoCartAccel-v0.12.zip) and [guide](https://jon0x0.github.io/ts2068/accelerator/picocart/source/docs/VU-3D-PicoCartAccel.md). Uses the same v2.1 runtime. |
| Tape-device loading | The Fireplace ZIP includes `fireplace-sim-picocart.tap`, also available [directly](https://jon0x0.github.io/ts2068/accelerator/picocart/examples/fireplace/fireplace-sim-picocart.tap). Use a TS2068-compatible TAP playback device such as TSPico, with compatible PicoCart accelerator firmware already active. The tape embeds its ARM module and photo; a loose APC beside a TAP is not read. No tape device is needed for the USB cartridge route above. |
| AI/browser development emulator | [ARM+TS2068 AI in-browser development emulator setup and downloads](https://jon0x0.github.io/ts2068/accelerator/picocart/simulator.html). Optional for development, not required to run on PicoCart. Its local server needs Python, Node, Rust and Git as documented there. |
| Build or change the program | [Source/build guide](https://jon0x0.github.io/ts2068/accelerator/picocart/build.html), [source ZIP](https://jon0x0.github.io/ts2068/accelerator/picocart/downloads/picocart-accelerator-source-v2.1.zip), [programming guide](https://jon0x0.github.io/ts2068/accelerator/picocart/programming.html) and [AI skill](https://github.com/jon0x0/AISkill_TS2068/tree/main/skills/ts2068-accelerator-development). These toolchains are optional for installing ready-built files. |
| C64 or QL on PicoCart | Follow their own [C64 quickstart](https://jon0x0.github.io/ts2068/accelerator/c64/quickstart.html) or [QL installation guide](https://jon0x0.github.io/ts2068/accelerator/ql/). Their support files, ROM preparation and firmware requirements differ from Fireplace. |

## If it does not start

- **No USB drive:** use a USB data cable, release BOOTSEL for normal storage mode, and reconnect. A bootloader drive means you are still in firmware-update mode.
- **Cartridge missing from the menu:** put the `.dck` at the drive root, safely eject and power-cycle with MENU held. Enable filename extensions on your PC to check that it is not named `.dck.zip`.
- **Missing module / startup error:** replace both matching files, confirm the `.apc` is at the root with the same basename, and check that you installed accelerator firmware rather than stock ROM-only firmware.
- **Wrong colours or unreadable picture:** confirm compatible ULA+ ECM video; this demo requires that enhanced display path.
- **No sound:** press S once for ember pops or twice for crackle plus pops. Pops are intermittent. Check the TS2068's audio output; the cartridge uses its AY chip.
- **A character remains when the menu hides:** re-download the current v0.9 package and replace both files. The existing v0.9 release was updated with a full-width menu-clearing fix; no new version number or UF2 is required for that application update.

The release has native, ARM, Z80 and cartridge-boot test coverage; software-model results do not establish physical timing or sustained hardware performance. See the [release notes](https://github.com/jon0x0/ts2068/releases/tag/fireplace-sim-v0.9) for the current update status.
