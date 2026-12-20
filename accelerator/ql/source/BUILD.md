# Build the current QL2068 package

This source snapshot is the 19 December 2026 storage/SmartFit/QSound/cached-display build.
Start with the [published guide](../README.md). Other documents retain historical
experiments; their older firmware, memory and feature descriptions are not the
current release specification.

The standard build retains existing firmware compatibility. The optional
tracked-span cartridge requires the accompanying 300 MHz candidate firmware.
Its exact clock-profile source is included under `runtime/clock300/`; see
[the candidate notes](docs/QL_WRITE_SPANS.md) and `tools/build_ql_spans_portable.sh`.
The candidate was tested in models and has not been flashed.

## Tools and external inputs

Use Linux/WSL, Python 3.8+, host GCC, ARM GCC/newlib, CMake, Make and Pasmo.
The tested firmware toolchain used ARM GCC 9.2.1 and CMake 3.31.6. Node.js is
needed for Z80 tests, Rust 1.88+ for the complete ARM/Z80 runner.
The Pico SDK revision is pinned in DEPENDENCIES.json:

```sh
git clone https://github.com/raspberrypi/pico-sdk.git pico-sdk
git -C pico-sdk checkout a1438dff1d38bd9c65dbd693f0e5db4b9ae91779
git -C pico-sdk submodule update --init --recursive
export PICO_SDK_PATH="$(realpath pico-sdk)"
export CMAKE=cmake
export PASMO=pasmo
mkdir -p build
cp /path/to/your/48KiB-js.rom build/js.rom
```

The QL ROM is external. SDK submodules retain their own notices. The source
contains the firmware, bootstrap, CPU sources, module, Z80 client and included
ARM emulator dependencies; no neighbouring development checkout is required.

## Build

```sh
bash tools/build_ql_storage.sh
bash tools/build_cpu_fast_runtime.sh
python3 tools/make_ql_media_fixture.py
```

The pair is `build/ajtaji/storage/QL2068.DCK` and `QL2068.APC`.
The UF2 is `build/PicoCart_CPU_Fast_2.10_Experimental.uf2`.
The original test images are `build/ql-storage/DEMO.MDV` and `BLANK.MDV`.
The firmware is a separate one-time installation; keep a matching installed
v2.10 firmware when only updating the cartridge. Do not use the unrelated older
diagnostic package's build/release commands for this release.

## Verification

```sh
QL_MEDIA_CFLAGS="-O2 -DQL_68008_BUS" bash tools/test_ql_media_native.sh
QL_MEDIA_TEST_SOURCE=ql/experimental/test_sound.c \
  QL_MEDIA_EXEC=build/ql-storage/test-sound \
  QL_MEDIA_CFLAGS="-O2 -DQL_68008_BUS" bash tools/test_ql_media_native.sh
```

The Z80 test engine is an external TSRun dependency. Download its pinned file
listed in DEPENDENCIES.json to `third_party/z80/z80.js`, retaining its upstream
licence separately. Check SHA-256 against the recorded value before use.

```sh
QL_KEYBOARD_PREFIX=build/ajtaji/storage/client node ql/test_keyboard.js
node ql/test_joystick.js
node ql/test_audio.js
python3 tools/test_ql_media_client.py
ALLOW_CARGO_NETWORK=1 bash tools/build_runtime_runner.sh
QL_TEST_FIRMWARE=build/cpu-fast-runtime/romemu python3 tools/test_ql.py --storage7
QL_TEST_FIRMWARE=build/cpu-fast-runtime/romemu QL_TEST_FAST=1 \
  python3 tools/test_ql.py --storage7
```

The complete cartridge test verifies PRINT 2+2 and binds reports to artifact
hashes. It models instructions and interfaces, not physical scanout, analogue
sound, USB concurrency or measured cartridge-bus waits. Private game tests require
their own compatible media fixtures and do not distribute those games.

## Public packaging and site maintenance

The hub's `accelerator/ql/` directory is generated with:

```sh
python3 -m pip install Markdown==3.9
python3 tools/publish_ql.py --hub /path/to/ts2068
```

The publisher requires the verified final binaries and reports. It deliberately
omits commercial media, local attachments and build caches from the source snapshot.
The starter package and individual downloads contain the tested ready-to-use DCK/APC
pair, including the embedded JS ROM; see NOTICES.md for its provenance.
The publisher verifies both cartridge files against the recorded ARM/Z80 test hashes.
The hub's root accelerator card is maintained in `scripts/build_site.py`; rerun
that generator and check its diff before committing. Source history remains in
the development workspace, with an explicit manifest for each published snapshot.
