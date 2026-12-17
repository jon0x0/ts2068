#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
source tools/environment.sh
python3 tools/generate_ajtaji_c.py --arm
"$CMAKE" -S runtime/firmware/picocart -B build/bus8-runtime  -DPICO_SDK_PATH="$PICO_SDK_PATH" -DPICO_NO_PICOTOOL=1  -DPICO_BOARD_HEADER_DIRS="$PWD/runtime/boards"  -DEXPERIMENTAL_AJTAJI_CORE=ON -DEXPERIMENTAL_PUSH_ATTRIBUTES=ON  -DEXPERIMENTAL_GENERAL_PRESENTER=ON -DEXPERIMENTAL_IO_PUSH=ON -DEXPERIMENTAL_68008_BUS=ON  -DPICOCART_VERSION=accelerator-runtime-2.8-68008-bus-experimental  -DROM_IMAGE="$PWD/runtime/bootstrap/COPROC.DCK"
"$CMAKE" --build build/bus8-runtime -j4
arm-none-eabi-size build/bus8-runtime/romemu.elf
python3 runtime/tools/uf2.py --source build/bus8-runtime/romemu.bin --output build/PicoCart_68008_Bus_2.8_Experimental.uf2 --limit 0x80000
