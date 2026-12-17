#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
source tools/environment.sh
: "${PICO_SDK_PATH:?Set PICO_SDK_PATH to the Pico SDK checkout; see BUILD.md}"
mkdir -p build/runtime
export SOURCE_DATE_EPOCH=1797202800
cmake_tool="$CMAKE"
if [ "${1:-}" != --build-only ]; then
"$cmake_tool" -S runtime/firmware/picocart -B build/runtime \
 -DPICO_SDK_PATH="$PICO_SDK_PATH" -DPICO_NO_PICOTOOL=1 \
 -DPICO_BOARD_HEADER_DIRS="$PWD/runtime/boards" \
 -DPICOCART_VERSION=accelerator-runtime-2.3-experimental \
 -DROM_IMAGE="$PWD/runtime/bootstrap/COPROC.DCK"
fi
"$cmake_tool" --build build/runtime -j4
arm-none-eabi-size build/runtime/romemu.elf
python3 runtime/tools/uf2.py --source build/runtime/romemu.bin \
 --output build/picocart-runtime-v2.3-experimental.uf2 --limit 0x80000
python3 runtime/tools/package.py build/ql-probe.elf build/ql-probe-v2.2.apc
python3 runtime/tools/audit_build.py
