#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/io-push
arm-none-eabi-gcc -std=gnu11 -Os -flto -mcpu=cortex-m33 -mthumb -mfloat-abi=softfp -mword-relocations  -ffreestanding -fno-builtin -ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables  -Iinclude -c runtime/tests/io_probe.c -o build/io-push/io-probe.o
arm-none-eabi-gcc -flto -mcpu=cortex-m33 -mthumb -mfloat-abi=softfp -nostdlib  -Wl,--gc-sections,--emit-relocs -T tools/module_v2.ld build/io-push/io-probe.o -lc -lgcc -o build/io-push/io-probe.elf
python3 runtime/tools/package.py build/io-push/io-probe.elf build/io-push/IOPROBE.APC --extended
