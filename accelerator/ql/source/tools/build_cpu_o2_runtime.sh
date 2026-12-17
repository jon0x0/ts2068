#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
source tools/environment.sh
python3 tools/generate_ajtaji_c.py --arm
"$CMAKE" -S runtime/firmware/picocart -B build/cpu-o2-runtime  -DPICO_SDK_PATH="$PICO_SDK_PATH" -DPICO_NO_PICOTOOL=1  -DPICO_BOARD_HEADER_DIRS="$PWD/runtime/boards"  -DEXPERIMENTAL_AJTAJI_CORE=ON -DEXPERIMENTAL_PUSH_ATTRIBUTES=ON  -DEXPERIMENTAL_GENERAL_PRESENTER=ON -DEXPERIMENTAL_IO_PUSH=ON -DEXPERIMENTAL_68008_BUS=ON -DAJTAJI_OPTIMIZATION=-O2  -DPICOCART_VERSION=accelerator-runtime-2.11-cpu-o2-experimental  -DROM_IMAGE="$PWD/runtime/bootstrap/COPROC.DCK"
"$CMAKE" --build build/cpu-o2-runtime -j4
arm-none-eabi-size build/cpu-o2-runtime/romemu.elf
python3 runtime/tools/uf2.py --source build/cpu-o2-runtime/romemu.bin --output build/PicoCart_CPU_O2_2.11_Experimental.uf2 --limit 0x80000
