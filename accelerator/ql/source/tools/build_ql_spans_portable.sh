#!/usr/bin/env bash
# Build the published candidate from its bundled clock-profile source.
set -eu
cd "$(dirname "$0")/.."
source tools/environment.sh
test -f runtime/clock300/firmware/romemu/CMakeLists.txt
bash tools/build_ql_spans.sh
stage=build/ql-spans/clock-source
mkdir -p "$stage"
cp -R runtime/clock300/. "$stage/"
mkdir -p "$stage/build"
cp build/ajtaji-core-arm.c build/ajtaji_state.h "$stage/build/"
cp ql/experimental/ajtaji_compat.h ql/experimental/ajtaji_service.h ql/experimental/ajtaji_bridge.inc ql/experimental/ajtaji_video.inc "$stage/ql/experimental/"
"$CMAKE" -S "$stage/firmware/romemu" -B build/ql-spans/clock-build \
 -DPICO_SDK_PATH="$PICO_SDK_PATH" -DPICO_NO_PICOTOOL=1 \
 -DPICOCART_CLOCK_MHZ=300 -DEXPERIMENTAL_VIDEO_STREAM=ON \
 -DEXPERIMENTAL_IO_PUSH=ON -DEXPERIMENTAL_GENERAL_PRESENTER=ON \
 -DEXPERIMENTAL_PUSH_ATTRIBUTES=ON -DEXPERIMENTAL_AJTAJI_CORE=ON \
 -DEXPERIMENTAL_68008_BUS=OFF -DAJTAJI_OPTIMIZATION=-Os \
 -DPICOCART_VERSION=video-clock300-qlcpu-candidate -DROM_IMAGE=
"$CMAKE" --build build/ql-spans/clock-build -j4
mkdir -p build/ql-spans/firmware
cp build/ql-spans/clock-build/romemu.elf build/ql-spans/clock-build/romemu.bin build/ql-spans/firmware/
python3 runtime/tools/uf2.py --source build/ql-spans/firmware/romemu.bin \
 --output build/ql-spans/firmware/PicoCart_300MHz_QL_WriteSpans.uf2 --limit 0x80000
