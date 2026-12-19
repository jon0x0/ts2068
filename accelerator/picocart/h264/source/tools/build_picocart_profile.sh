#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
mhz=${1:-300}
case "$mhz" in 150|200|252|300) ;; *) echo 'Choose clock profile 150, 200, 252 or 300' >&2; exit 2;; esac
root=$PWD
if [ "${PICOCART_SKIP_PREPARE:-0}" != 1 ]; then python3 tools/prepare_picocart_clock_profiles.py; fi
cmake="$root/build/python-tools/cmake/data/bin/cmake"
work="${PICOCART_CLOCK_BUILD_DIR:-$root/build/video-runtime/build/clock-$mhz}"
out="$root/build/picocart-clock-profiles/$mhz"
mkdir -p "$out"
"$cmake" -S build/video-runtime/firmware/romemu -B "$work" \
 -DPICO_SDK_PATH="$root/pico-sdk" -DPICO_NO_PICOTOOL=1 \
 -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DPICOCART_CLOCK_MHZ="$mhz" \
 -DEXPERIMENTAL_VIDEO_STREAM=ON -DEXPERIMENTAL_IO_PUSH=ON \
 -DEXPERIMENTAL_GENERAL_PRESENTER=ON -DEXPERIMENTAL_PUSH_ATTRIBUTES=ON \
 -DEXPERIMENTAL_AJTAJI_CORE=ON -DPICOCART_VERSION=video-clock-profiles-v0.2 -DROM_IMAGE=
"$cmake" --build "$work" -j"${PICOCART_BUILD_JOBS:-4}"
cp "$work/romemu.elf" "$work/romemu.bin" "$work/compile_commands.json" "$work/CMakeCache.txt" "$out/"
python3 build/video-runtime/tools/uf2.py --source "$out/romemu.bin" \
 --output "$out/picocart-video-${mhz}MHz-v0.2.uf2" --limit 0x80000
