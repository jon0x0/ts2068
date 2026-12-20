#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
source tools/environment.sh
stage=build/cpu-next/clock-source
work=build/cpu-next/compiler-runtime
python3 tools/generate_ajtaji_c.py --arm
cp build/ajtaji-core-arm.c build/ajtaji_state.h "$stage/build/"
cp ql/experimental/ajtaji_compat.h ql/experimental/ajtaji_service.h ql/experimental/ajtaji_bridge.inc ql/experimental/ajtaji_video.inc "$stage/ql/experimental/"
"$CMAKE" --build "$work" -j4
mkdir -p build/ql-spans/firmware
cp "$work/romemu.elf" "$work/romemu.bin" "$work/CMakeCache.txt" build/ql-spans/firmware/
arm-none-eabi-size build/ql-spans/firmware/romemu.elf
python3 runtime/tools/uf2.py --source build/ql-spans/firmware/romemu.bin --output build/ql-spans/firmware/PicoCart_300MHz_QL_WriteSpans.uf2 --limit 0x80000
