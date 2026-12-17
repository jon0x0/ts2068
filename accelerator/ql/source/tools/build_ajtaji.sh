#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/ajtaji
python3 tools/generate_ajtaji_c.py
python3 tools/generate_ajtaji_c.py --arm
common="-std=gnu11 -Ibuild -Iinclude -Iql/experimental -fwrapv -fno-strict-aliasing -Wno-unused-function -Wno-unused-variable ${AJ_BATCH:+-DQL_AJTAJI_BATCH}"
gcc $common -DQL_AJTAJI -O2 -g ql/ql_emulator.c build/ajtaji-core-native.c ql/test_boot.c -o build/ajtaji/test-boot
./build/ajtaji/test-boot "${QL_ROM:-build/js.rom}"
flags="$common -DQL_AJTAJI -Os -flto -mcpu=cortex-m33 -mthumb -mfloat-abi=softfp -mword-relocations -ffreestanding -fno-builtin -ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables"
objects=""
for source in ql/ql_emulator.c src/runtime_support.c build/ajtaji-core-arm.c; do
 object="build/ajtaji/$(basename "${source%.c}").o"
 arm-none-eabi-gcc $flags -c "$source" -o "$object"
 objects="$objects $object"
done
arm-none-eabi-gcc -flto -mcpu=cortex-m33 -mthumb -mfloat-abi=softfp -nostdlib -Wl,--gc-sections,--emit-relocs,--undefined=memcpy,--undefined=memset,-Map=build/ajtaji/ql.map -T tools/module_v2.ld $objects -lgcc -lc -lgcc -o build/ajtaji/ql.elf
arm-none-eabi-size build/ajtaji/ql.elf
python3 tools/report_ajtaji.py
