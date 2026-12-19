#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
root=$PWD
: "${PICO_SDK_PATH:=$root/pico-sdk}"
: "${CMAKE:=$root/build/python-tools/cmake/data/bin/cmake}"
test -x "$CMAKE" || CMAKE=cmake
python3 tools/prepare_video_runtime.py build/video-runtime
cd build/video-runtime
python3 tools/generate_ajtaji_c.py --arm
"$CMAKE" -S firmware/romemu -B build/picocart \
 -DPICO_SDK_PATH="$PICO_SDK_PATH" -DPICO_NO_PICOTOOL=1 \
 -DEXPERIMENTAL_VIDEO_STREAM=ON -DEXPERIMENTAL_IO_PUSH=ON \
 -DEXPERIMENTAL_GENERAL_PRESENTER=ON -DEXPERIMENTAL_PUSH_ATTRIBUTES=ON \
 -DEXPERIMENTAL_AJTAJI_CORE=ON \
 -DPICOCART_VERSION=accelerator-runtime-video-experimental -DROM_IMAGE=
"$CMAKE" --build build/picocart -j4
python3 tools/uf2.py --source build/picocart/romemu.bin \
 --output "$root/build/picocart-video-runtime-experimental.uf2" --limit 0x80000
