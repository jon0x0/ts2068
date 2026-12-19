#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
root=$PWD
python3 tools/prepare_picocart_clock_profiles.py
cmake="$root/build/python-tools/cmake/data/bin/cmake"
work=build/picocart-fast-default/cmake
"$cmake" -S build/video-runtime/firmware/romemu -B "$work" \
 -DPICO_SDK_PATH="$root/pico-sdk" -DPICO_NO_PICOTOOL=1 \
 -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DPICOCART_CLOCK_MHZ=300 \
 -DEXPERIMENTAL_VIDEO_STREAM=ON -DEXPERIMENTAL_IO_PUSH=ON \
 -DEXPERIMENTAL_GENERAL_PRESENTER=ON -DEXPERIMENTAL_PUSH_ATTRIBUTES=ON \
 -DEXPERIMENTAL_AJTAJI_CORE=ON \
 -DPICOCART_VERSION=video-clock-profiles-v0.3-fast-default -DROM_IMAGE=
"$cmake" --build "$work" -j4
python3 build/video-runtime/tools/uf2.py --source "$work/romemu.bin" \
 --output build/picocart-fast-default/PicoCart-300MHz-default.uf2 --limit 0x80000
