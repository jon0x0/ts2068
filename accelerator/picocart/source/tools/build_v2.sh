#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
CMAKE=${CMAKE:-$PWD/build/python-tools/cmake/data/bin/cmake}
PICO_SDK_PATH=${PICO_SDK_PATH:-$PWD/pico-sdk}
bash tools/build_loaders.sh
for spec in '4 terrain-v2' '3 terrain-detail-v2'; do
 set -- $spec
 bash tools/build_flight_v2.sh "$1" "build/$2"
 python3 tools/module_v2.py "build/$2.elf" "build/$2.mbp"
 python3 tools/algorithm.py wrap "build/$2.mbp" --target picocart --requires 129 --output "build/$2.apc"
 python3 tools/algorithm.py wrap "build/$2.mbp" --target megabank --requires 129 --output "build/$2.amb"
done
bash tools/build_module_v2.sh modules/pattern_v2.c build/pattern-v2
python3 tools/algorithm.py bundle build/terrain-v2.apc --output 'build/Terrain Flight Demo'
python3 tools/algorithm.py bundle build/terrain-detail-v2.apc --output 'build/Terrain Flight Detail'
python3 tools/algorithm.py bundle build/pattern-v2.apc --output 'build/Pattern Demo'
for target in picocart megabank; do
 if [ "$target" = picocart ]; then ext=apc; else ext=amb; fi
 python3 tools/algorithm.py pack "build/terrain-v2.$ext" --target "$target" --run --output "build/terrain-flight-v2-$target.tap"
done
"$CMAKE" -S firmware -B build/rp2350 -DPICO_SDK_PATH="$PICO_SDK_PATH" -DPICO_NO_PICOTOOL=1
"$CMAKE" --build build/rp2350 -j4
"$CMAKE" -S firmware/picocart -B build/picocart -DPICO_SDK_PATH="$PICO_SDK_PATH" -DPICO_NO_PICOTOOL=1 -DROM_IMAGE="$PWD/build/COPROC.DCK"
"$CMAKE" --build build/picocart -j4
python3 tools/uf2.py --source build/picocart/romemu.bin --output build/picocart-runtime-v2.uf2 --limit 0x80000
python3 tools/uf2.py --source build/rp2350/megabank.bin --output build/megabank-runtime-v2.uf2
python3 tools/package_v2.py
