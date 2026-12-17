#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
profile="${1:-68000}"
if [ "$profile" = 68000 ]; then
  python3 tools/specialize_core.py
  core=build/rocket68-68000/src/m68k
  headers=build/rocket68-68000/include
  lto=-flto
elif [ "$profile" = full ]; then
  core=third_party/rocket68/src/m68k
  headers=third_party/rocket68/include
  lto=
else
  echo 'usage: build.sh [68000|full]' >&2
  exit 1
fi
common="-std=c11 -Iinclude -I$headers -Wall -Wextra"
object_dir="build/obj-$profile"
mkdir -p "$object_dir"
# Native integration tests exercise the same entry and complete CPU sources.
gcc $common -O2 -g src/ql_probe.c "$core"/*.c tests/test_probe.c -o build/test-probe
./build/test-probe
flags="$common $lto -mcpu=cortex-m33 -mthumb -mfpu=fpv5-sp-d16 -mfloat-abi=softfp -mword-relocations -Os -ffreestanding -fno-builtin -ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables -fstack-usage"
objects=""
for source in src/*.c "$core"/*.c; do
  object="$object_dir/$(basename "${source%.c}").o"
  arm-none-eabi-gcc $flags -c "$source" -o "$object"
  objects="$objects $object"
done
arm-none-eabi-gcc $lto -mcpu=cortex-m33 -mthumb -mfloat-abi=softfp -nostdlib -Wl,--gc-sections,--emit-relocs,-Map=build/ql-probe.map -T tools/module_v2.ld $objects -lgcc -lc -lgcc -o build/ql-probe.elf
arm-none-eabi-size build/ql-probe.elf
python3 tools/report.py "$profile"
cp build/feasibility.json "build/feasibility-$profile.json"
cp build/ql-probe.elf "build/ql-probe-$profile.elf"
