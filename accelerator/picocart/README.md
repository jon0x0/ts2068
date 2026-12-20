[Fireplace Sim 256](FIREPLACE-256.md) — additional version for OpenSpand HDMI (next PicoVideo prototype) and mode-9 VGA PicoVideo; runtime v2.10 required.

[PicoCart installation quickstart](QUICKSTART.md) — firmware, support bundle and exact file locations.

PicoCart accelerator runtime v2.1 — experimental hardware evaluation

Install downloads/picocart-runtime-v2.1.uf2 through the PicoCart BOOTSEL drive.
This updates the firmware region; it is not a replacement FAT disk image.
Then copy both matching DCK/APC files to the PICOCART drive root, safely eject,
and select the DCK from MENU. Install firmware only once for these ABI-2 demos.
VU-3D v0.14 requires both matching files. Existing v2.1 supports ECM/highres; Mode 9 uses CPU Fast v2.10. See [the VU-3D guide](vu3d.html).

The Terrain TAP embeds its native module and uploads it to an already running
compatible accelerator before starting the client. A separate APC beside a TAP
is not read. Repack the TAP when changing its embedded module.

Physical hardware validation remains pending. Emulator cycle estimates exclude
physical bus contention and are not sustained board frame-rate measurements.
See article.md, build.html, source/ and evidence/. Preserve all license notices.


## Fireplace Sim keyboard commands


| Key | Command |
| --- | --- |
| Q | Select the previous parameter (wraps) |
| A | Select the next parameter (wraps) |
| O | Decrease the selected value, or choose the previous scene |
| P | Increase the selected value, or choose the next scene |
| Space | Stoke the fire and throw embers without revealing the controls |
| S | Cycle Sound off → Ember pops → Crackle + pops → Off |
| H | Exit the cartridge client and return to BASIC standby |

Tap Q/A to choose a parameter. Hold O/P for numeric changes; tap and release
O/P for each scene change. The six bars are Draft, Fuel, Air, Turbulence,
Speed and Scene. The selected label, value and bars hide after three seconds.
Native joystick directions/fire provide the same operations. H applies to
the cartridge client, not the ARM/Z80 browser simulator.

### Parameters

| Parameter | Range / options |
| --- | --- |
| Draft | −2.00 to +2.00 |
| Fuel | 0.00 to 2.00 |
| Air / burn rate | 0.00 to 2.00 |
| Turbulence | 0.00 to 8.00 |
| Dynamics speed | 0.50× to 4.00× |
| Scene | Standard → Original castle → Generated castle → Stone with snow → Festive |
The bars follow this order. Q/A selects a parameter and O/P adjusts it;
select Scene and tap O/P to cycle surrounds. Dynamics speed changes fire
behavior rather than display fps; snow keeps its own timebase.

SCENE cycles Standard -> Original-image castle -> Generated castle -> Stone fireplace with snow -> Festive -> Standard. Standard (decorations off) is the startup default. Tap P/O to cycle forward/backward; holding does not repeat.
Stone has a textured gray surround and a wider snowy window. Festive has a
fine-pixel garland, rounded mirrored stockings, a tree, gifts and a snow window.

Defaults: draft +0.50, fuel 1.00, air 1.00, turbulence 4.00 and SPEED 2.00. SPEED ranges from 0.50 to 4.00. It changes the physical timestep and source timing,
not display fps or the number of simulation steps. Snow keeps its own timebase.
S cycles Sound off -> Ember pops -> Crackle + pops -> Off. Sound starts off.
AY channel C supplies self-terminating noise-envelope pops; crackle adds a soft,
irregular noise bed on B. AY registers and joystick I/O direction restore on exit.
The border is black.

The six bars are ordered Draft, Fuel, Air, Turbulence, Speed and Scene; the
selected bar is marked. Draft starts selected. Values range from −2 to +2 for
draft, 0–2 for fuel/air, 0–8 for turbulence and 0.5–4× for speed. Q/A selection
and O/P adjustments reveal the label, current value and bars for three seconds.
S shows the sound-mode message for about 2.5 seconds. Space does not reveal it.
H is a cartridge-client exit, not a browser simulator command.

For the combined ARM/Z80 simulator's browser buttons, arrow-key mappings,
gamepad support and timing readouts, see [keyboard and browser interface](simulator.html#keyboard-and-browser-interface).



# PicoCart accelerator source and build guide

This source snapshot contains the generic ABI-2 runtime, PicoCart adapter,
Megabank adapter, Z80 clients/uploaders and application modules. The public
downloads use PicoCart runtime v2.1 and VU-3D-PicoCartAccel v0.12. They are
experimental hardware-evaluation builds, not physically certified releases.

## Requirements

Use Linux or WSL with Python 3.9 or newer, Arm GNU Embedded GCC (`arm-none-eabi-gcc` and
`arm-none-eabi-ld`), CMake, a native C compiler, and Pasmo. Set `PASMO` to its
executable (for example `export PASMO=pasmo`). sjasmplus is optional: the
PicoCart source includes the fallback menu binary.

Obtain the Raspberry Pi Pico SDK and its submodules separately. The tested SDK
revision is `a1438dff1d38bd9c65dbd693f0e5db4b9ae91779`:

```sh
git clone https://github.com/raspberrypi/pico-sdk.git
git -C pico-sdk checkout a1438dff1d38bd9c65dbd693f0e5db4b9ae91779
git -C pico-sdk submodule update --init --recursive
export PICO_SDK_PATH="$PWD/pico-sdk"
export PASMO=pasmo
```

The source snapshot includes the PicoCart board definition from upstream
revision `e25c4146df871aa9be79bdbd3b580916ed001b53`, its license, and the Megabank
board/import files needed by the corresponding CMake project. It does not
bundle the full SDK or compiler.

## Build the general-purpose PicoCart firmware

Run these commands from the source root:

```sh
mkdir -p build
bash tools/build_loaders.sh
bash tools/build_picocart_runtime.sh
```

The source download also includes the known generic `build/COPROC.DCK`
bootstrap, so the runtime can be built directly with the second command if
you are not rebuilding its Z80 client. This image contains no native terrain
or VU-3D renderer. Output: `build/picocart-runtime-v2.1.uf2`.

The runtime build script fixes `SOURCE_DATE_EPOCH` to the original v2.1 build
date (8 December 2026) so the SDK's embedded date string is reproducible.
With the documented SDK/compiler, the independent source rebuild matches the
published UF2 byte-for-byte. Override that variable only if deliberately
producing a newly dated build.

## Build the native examples

```sh
bash tools/build_flight_v2.sh 4 build/terrain-v2
python3 tools/module_v2.py build/terrain-v2.elf build/terrain-v2.mbp
python3 tools/algorithm.py wrap build/terrain-v2.mbp --target picocart --requires 129 --output build/terrain-v2.apc
python3 tools/algorithm.py bundle build/terrain-v2.apc --output "build/Terrain Flight Demo"
python3 tools/algorithm.py pack build/terrain-v2.apc --target picocart --run --output build/terrain-flight-v2-picocart.tap
bash tools/build_module_v2.sh modules/pattern_v2.c build/pattern-v2
python3 tools/algorithm.py bundle build/pattern-v2.apc --output "build/Pattern Demo"
```

Use quality argument `3` and a different prefix for the optional Detail mesh.
For Megabank, wrap the same MBN2 module with `--target megabank`, use an `.amb`
output, then pack it with `--target megabank`. Its firmware builds from
`firmware/CMakeLists.txt`; the PicoCart UF2 cannot be flashed onto Megabank.

VU-3D uses `tools/build_vu3d_accel.sh --test`. Its builder expects the original
finished cartridge at `../cartridges/VU-3D.dck`, with SHA-256
`a0610cab84f05ae3dcbbc70c4134bdd5d2caf83ff0270f3c73071a7f15e6826c`.
That original media is not part of the new-source license. The Python builder
also accepts `--source` if used separately after assembling the bridge and
building its module. The matching accelerated pair is supplied in downloads.

## Source map and verification

| Location | Responsibility |
|---|---|
| `firmware/coprocessor.c` | Shared module validation, relocation and invocation |
| `firmware/accelerator_v2.h` | Native execution contract and runtime services |
| `firmware/picocart/` | PicoCart storage, bus adapter, mailbox and PUSH compiler |
| `firmware/picocart/compiled_frame.inc` | Frame-to-Z80 instruction compiler |
| `host/` | Z80 bridges, uploader and display/input clients |
| `modules/` | Application-specific ARM code |
| `tools/algorithm.py`, `tools/module_v2.py` | Package validation, wrapping, pairing and TAP generation |
| `tests/` | Loader, renderer and transport regression checks |

The published evidence includes real ARM-instruction module execution,
Z80 instruction transfer checks, native sanitizer checks, highres text and
video-restoration integration tests. The desktop preview is a convenience
implementation, not the ARM timing source. Full integration tests require
the separately obtained adjacent TSRun checkout and the ARM emulator
dependencies used by the development workspace; the compact firmware source
snapshot does not bundle that external test environment.

The full-frame PUSH fixture is generated by `tests/test_compiled_frame.c`
and executed by `tests/test_compiled_transfer.js`. That JS test expects
TSRun at `../TSRun`, the generic client's BIN/SYM, and generated fixtures.
The evidence logs record the tested cycles and explain conversion to frame
rates. Hardware bus contention, display synchronization and sustained USB
behaviour remain unmeasured.

Preserve `LICENSE`, `NOTICE.txt`, `firmware/picocart/LICENSE` and the third-party
notices when redistributing. The MIT project license does not relicense
original VU-3D, Timex ROMs or other third-party assets.

## ARM+TS2068 AI in-browser development emulator

The source and separate simulator download include the combined picoem/TSRun harness, browser UI, setup script and reproducible runtime/module fixtures. See [the simulator guide](accelerator-simulator.md). Extract the simulator archive for a ready-to-build fixture set; Rust, Node, Python and pinned external emulator dependencies are separate from the firmware toolchain. `python3 emulator/simulator.py --fire` serves Fireplace Sim locally; it is distinct from the native C preview.
