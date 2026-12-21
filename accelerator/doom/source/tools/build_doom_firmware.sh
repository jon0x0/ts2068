#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
root=$PWD
clock=${1:-150}
cmake=${CMAKE:-$root/build/python-tools/cmake/data/bin/cmake}
pasmo=${PASMO:-../PasmoAssembler/pasmo-0.5.5/pasmo}
if [ ! -x "$cmake" ]; then cmake=cmake; fi
if [ ! -x "$pasmo" ]; then pasmo=pasmo; fi
mkdir -p build/doom/generated
if [ ! -f build/doom/generated/ay_assets.h ]; then
 echo "First run: python tools/prepare_doom_audio.py (requires speech2ay and numpy)" >&2
 exit 1
fi
"$pasmo" host/doom_client.asm build/doom/doom-client.bin build/doom/doom-client.sym
python3 tools/prepare_doom_bootstrap.py
"$pasmo" host/doom_loader.asm build/doom/doom-loader.bin build/doom/doom-loader.sym
python3 tools/prepare_doom_bootstrap.py --loader
"$pasmo" host/doom_cart.asm build/doom/doom-cart.bin build/doom/doom-cart.sym
python3 tools/prepare_doom_firmware.py
"$cmake" -S third_party/rp2040-doom -B build/doom/picocart \
 -DPICO_SDK_PATH="$root/pico-sdk" -DPICO_EXTRAS_PATH="$root/third_party/pico-extras" \
 -DPICO_PLATFORM=rp2350-arm-s -DPICO_BOARD=picocart \
 -DPICO_BOARD_HEADER_DIRS="$root/picocart-reference/firmware/boards" \
 -DPICO_NO_PICOTOOL=1 -DCMAKE_PROJECT_INCLUDE="$root/tools/doom_picocart_config.cmake" \
 -DDOOM_CLOCK_MHZ="$clock" \
 -DCMAKE_BUILD_TYPE=MinSizeRel
"$cmake" --build build/doom/picocart --target doom_tiny -j4
arm-none-eabi-size build/doom/picocart/src/doom_tiny.elf
python3 tools/package_doom_firmware.py "$clock"
