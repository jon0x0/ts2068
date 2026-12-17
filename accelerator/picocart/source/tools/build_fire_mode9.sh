#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
: "${PASMO:=../PasmoAssembler/pasmo-0.5.5/pasmo}"
python3 tools/digitize_castle_mode9.py
python3 tools/build_fire_mode9.py generate
"$PASMO" build/fire9-client.asm build/fire9-client.bin build/fire9-client.sym
python3 tools/build_fire_mode9.py cart
"$PASMO" build/fire9-cart.asm build/fire9-cart.bin build/fire9-cart.sym
arm-none-eabi-gcc -mcpu=cortex-m33 -mthumb -mfpu=fpv5-sp-d16 -mfloat-abi=softfp -ffreestanding -mword-relocations -ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables -fstack-usage -Ifirmware -Os -Wall -Wextra -c modules/fire_mode9.c -o build/fire-mode9.o
arm-none-eabi-ld --gc-sections --emit-relocs --no-undefined -T tools/modules/module_v2.ld build/fire-mode9.o -o build/fire-mode9.elf
python3 tools/build_fire_mode9.py finish
