Current native execution ABI: [accelerator-v2.md](accelerator-v2.md). Firmware now loads the complete flight application from APC/AMB. Resident flight callbacks described below belong to the older ABI-1 implementation.

# Terrain Flight Demo and accelerator loading

The framework now has a general uploader and a PicoCart storage backend. The native loader is general, but the current flight/mesh implementation remains dependent on resident firmware services; see the modularity boundary at the end of accelerator-format.md. This is a source-built experimental release: both firmware images and the Z80 loaders compile, and software tests exercise the protocols. Physical installation, Timex ROM video initialization, native ARM execution and sustained hardware bus timing remain to be verified. No hardware was flashed during development.

## Controls

Plug a native TS2068 joystick into either port. Both ports are enabled by default.

- Left/right: bank and turn; release to level the wings.
- Forward/up: pitch down and descend.
- Pull back/down: pitch up and climb.
- Fire: increase throttle.
- H on the keyboard: quit. A menu-launched PicoCart demo returns to BASIC in accelerator standby. The uploader can reconnect there; the menu application autostarts again after the next power cycle.

O/P, Q/A and Space remain keyboard alternatives. In the browser, a USB gamepad's stick or d-pad and action buttons provide the same controls. The AY mixer direction bit is changed to input while running and its previous value is restored on exit; the tone/noise bits are preserved. `joy_select` in the symbol files can be set to 1 (left port), 2 (right port), or 3 (both). The original Timex interface is described in the [TS2068 Technical Manual](https://www.retromaniek.pl/wp-content/uploads/2019/09/Timex-Sinclair-2068-Technical-Manual-best.pdf).

## File families

| Extension | Target | Status |
|---|---|---|
| `.apc` | PicoCart accelerator | Implemented with paired menu cartridges and mapped-memory transport |
| `.amb` | Megabank accelerator | Implemented with TSPico upload and FCh/FDh transport |
| `.apv` | Future PicoVideo accelerator | Magic/header family reserved; no PicoVideo runtime or firmware is supplied |

The extension describes the intended hardware. The binary header independently enforces the target and required capabilities. Renaming an `.amb` to `.apc` does not bypass those checks.

These are ABI-1 coprocessor routines, not arbitrary UF2 firmware. The initial native format is code-only, position-independent ARM Thumb; it receives frame/scratch/input pointers and resident service callbacks. A renderer can generate frames itself: `modules/pattern.c` demonstrates this without calling the terrain renderer. The current ABI has a fixed 12,288-byte ECM result and the resident 64-entry palette. It does not yet supply arbitrary message types, module-defined palettes, SDK access, relocation, BSS initialization or memory protection. The complete targeted file is limited to 16 KB.

## TSPico → Megabank

1. Install `megabank-accelerator.uf2` on the Megabank controller once, using its normal USB BOOTSEL procedure. Keep the existing firmware as your rollback image.
2. Put `terrain-flight-demo-megabank.tap` on TSPico storage.
3. Mount the tape using your normal TSPico workflow, then `LOAD ""`. The BASIC loader loads the generic uploader, uploads the complete `.amb`, activates it, and loads the generic display/input client. Later algorithms do not need another controller reflash.

To package another algorithm already compiled as an `.amb`:

```
python tools/algorithm.py pack build/my-algorithm.amb --target megabank --run --output build/my-algorithm.tap
```

Omit `--run` for an upload-only TAP. `megabank-client.tap` runs the current installed algorithm without replacing it. The old bundled `flight.tap` remains a compatibility demo and replaces the active module with its bundled flight routine; use the generic client for algorithms you uploaded separately.

## PicoCart drag-and-drop and menu launch

One-time firmware setup:

1. With the TS2068 off, install **`picocart-accelerator.uf2` on PicoCart** using its normal USB update procedure. This is a different image from the Megabank firmware. It occupies only the firmware partition below 0x80000; it does not contain a replacement FAT drive image.
2. Open PicoCart's `PICOCART` USB drive and copy both files into its root directory:
   - `Terrain Flight Demo.dck`
   - `Terrain Flight Demo.apc`
3. Eject the drive and power on the 2068. Hold MENU if needed and select `Terrain Flight Demo.dck` in the normal PicoCart menu. The AROS cartridge bootstrap copies the display/input program into HOME RAM and starts it. The firmware selects and validates the same-basename `.apc` automatically.

`PATTERN.dck` / `PATTERN.apc` is a second menu entry that proves a different uploaded native algorithm can run through the same framework. The `.apc` is a support file and does not appear as a separate menu entry. A red border during cartridge launch indicates failure; Space returns to BASIC, and the USB serial console identifies the support-file error.

For a subsequent new program, copy its same-basename `.dck`/`.apc` pair and choose the `.dck` from MENU. For an update of the currently running program, replacing only its compatible `.apc` takes effect at the next processing request after storage rescan. A changed `.dck` must be selected/restarted before its newly bound support file will be used. Invalid, wrong-target, unsupported-capability or wrong-cartridge support files do not replace a working active module.

Pair names can contain spaces and fit within the stock menu's filename limits. The provided `.apc` is bound to a fingerprint of its associated loaded cartridge image, not just its name; accidentally mixing support files from a different client build is rejected.

To create a pair for a new algorithm using the standard graphics client:

```
python tools/algorithm.py bundle build/my-algorithm.apc --output "build/My Algorithm"
```

This writes `My Algorithm.dck` and `My Algorithm.apc`. `--dck path/to/custom.dck` accepts a custom client that declares the same v1 memory layout. This first backend reserves chunks 4/5: ROM boot/client data in chunk 4, RAM mailbox in chunk 5, with chunk 4 becoming writable after the client handshake. Other `.dck` layouts are rejected by the bundler instead of silently corrupting a cartridge.

## TSPico → PicoCart

`terrain-flight-demo-picocart.tap` uploads the `.apc` through the mapped-memory mailbox and then runs it. The compatible coprocessor cartridge must be selected on PicoCart. The uploader stages each 2 KB block in HOME RAM, maps DOCK, transfers and acknowledges it, then maps HOME back before reading the next block. It supports the complete 16 KB format limit and restores F4h/FFh and the caller stack.

`picocart-client.tap` runs a storage-installed algorithm without uploading a replacement. It is also useful for testing the backend separately from the AROS menu bootstrap. The transport is shared with the menu-launched client. H from the menu demo enters BASIC standby, where these tapes can reconnect without a power cycle.

## Build an algorithm

From this workspace, with WSL's Arm GCC installed:

```
wsl bash tools/build_algorithm.sh modules/pattern.c build/my-algorithm
```

The optional third build-script argument is a numeric required-capability mask (default 1 for the ECM interface; the Terrain Flight Demo uses 3 to require the resident flight services too). Outputs include `.elf`, an internal legacy `.mbp`, targeted `.amb` and `.apc`, and TSPico upload-and-run TAPs for both supported devices. The builder verifies the entry point, executable sections and relocation types. Modules must use `firmware/module_abi.h`; compiled position-independent code must not depend on absolute addresses, a GOT, external globals, libc or SDK initialization. Put persistent state in the provided scratch buffer. Every call must return so the device can service its normal functions. A stuck trusted native routine can stall core-0 housekeeping.

To rebuild both firmwares, cartridges and examples:

```
wsl bash tools/build_accelerators.sh
```

The build uses the Pico SDK and CMake paths documented in the root README. The original downloaded firmware and the reference repositories are unchanged. The new PicoCart implementation is in `firmware/picocart/`.

See `accelerator-format.md` for the binary envelope and PicoCart mailbox. The desktop renderer harness does not execute uploaded ARM code. The Z80 tests execute the real uploader, joystick and cartridge-copy instructions against a modeled bus; they do not emulate the complete Timex ROM startup or prove physical timing. PicoCart's documented EXROM coexistence behavior and render-time USB responsiveness still need testing on the actual boards.
