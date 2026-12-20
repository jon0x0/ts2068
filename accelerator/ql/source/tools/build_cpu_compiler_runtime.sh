#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
source tools/environment.sh
optimization=${1:-Os}
case "$optimization" in Os|O2|O3) ;; *) exit 2;; esac
budget=${2:-local}
case "$budget" in global|local) ;; *) exit 2;; esac
if [ "$budget" = local ]; then
 python3 tools/generate_ajtaji_c.py --arm
 cp build/ajtaji-core-arm.c build/ajtaji_state.h build/cpu-next/clock-source/build/
else
 cp ../../megabank/build/video-runtime/build/ajtaji-core-arm.c ../../megabank/build/video-runtime/build/ajtaji_state.h build/cpu-next/clock-source/build/
fi
work=build/cpu-next/compiler-runtime
"$CMAKE" -S build/cpu-next/clock-source/firmware/romemu -B "$work" \
 -DPICO_SDK_PATH="$PICO_SDK_PATH" -DPICO_NO_PICOTOOL=1 \
 -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DPICOCART_CLOCK_MHZ=300 \
 -DEXPERIMENTAL_VIDEO_STREAM=ON -DEXPERIMENTAL_IO_PUSH=ON \
 -DEXPERIMENTAL_GENERAL_PRESENTER=ON -DEXPERIMENTAL_PUSH_ATTRIBUTES=ON \
 -DEXPERIMENTAL_AJTAJI_CORE=ON -DEXPERIMENTAL_68008_BUS=OFF \
 -DAJTAJI_OPTIMIZATION="-$optimization" \
 -DPICOCART_VERSION=video-clock300-qlcpu-candidate -DROM_IMAGE=
"$CMAKE" --build "$work" -j4
out="build/cpu-next/$optimization"
if [ "$budget" = local ]; then out="$out-local"; fi
mkdir -p "$out"
cp "$work/romemu.elf" "$work/romemu.bin" "$work/compile_commands.json" "$work/CMakeCache.txt" "$out/"
arm-none-eabi-size "$out/romemu.elf"
python3 runtime/tools/uf2.py --source "$out/romemu.bin" \
 --output "$out/PicoCart_300MHz_QL_CPU_${optimization}_${budget}.uf2" --limit 0x80000
