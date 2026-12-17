#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
source tools/environment.sh
python3 tools/specialize_core.py
core=build/rocket68-68000/src/m68k
headers=build/rocket68-68000/include
mkdir -p build/ql-obj
common="-std=c11 -Iinclude -I$headers -Wall -Wextra"
rom="${QL_ROM:-build/js.rom}"
gcc $common -O2 -g ql/ql_emulator.c "$core"/*.c ql/test_boot.c -o build/test-ql-boot
./build/test-ql-boot "$rom"
flags="$common -flto -mcpu=cortex-m33 -mthumb -mfpu=fpv5-sp-d16 -mfloat-abi=softfp -mword-relocations -Os -ffreestanding -fno-builtin -ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables -fstack-usage"
objects=""
for source in ql/ql_emulator.c src/runtime_support.c "$core"/*.c; do
 object="build/ql-obj/$(basename "${source%.c}").o"
 arm-none-eabi-gcc $flags -c "$source" -o "$object"
 objects="$objects $object"
done
arm-none-eabi-gcc -flto -mcpu=cortex-m33 -mthumb -mfloat-abi=softfp -nostdlib -Wl,--gc-sections,--emit-relocs,-Map=build/ql2068.map -T tools/module_v2.ld $objects -lgcc -lc -lgcc -o build/ql2068.elf
arm-none-eabi-size build/ql2068.elf
python3 runtime/tools/package.py build/ql2068.elf build/QL2068.APC
export VIDEO_MODE="${VIDEO_MODE:-2}"
python3 -c 'from pathlib import Path; import os; mode=int(os.environ["VIDEO_MODE"]); assert mode in (2,7); Path("build/ql-selected-client.asm").write_text(Path("ql/client.asm").read_text().replace("VIDEO_MODE equ 2","VIDEO_MODE equ "+str(mode)))'
"$PASMO" build/ql-selected-client.asm build/ql-client.bin build/ql-client.sym
"$PASMO" ql/cart.asm build/ql-cart.bin build/ql-cart.sym
python3 tools/build_ql_cart.py --rom "$rom"
