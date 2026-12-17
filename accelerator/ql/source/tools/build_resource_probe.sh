#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
arm-none-eabi-gcc -std=c11 -Os -mcpu=cortex-m33 -mthumb -mword-relocations \
 -ffreestanding -fno-builtin -ffunction-sections -fdata-sections -Iinclude \
 -c runtime/tests/resource_probe.c -o build/resource-probe.o
arm-none-eabi-ld --gc-sections --emit-relocs --no-undefined -T tools/module_v2.ld \
 build/resource-probe.o -o build/resource-probe.elf
python3 runtime/tools/package.py build/resource-probe.elf build/resource-probe-v2.2.apc --extended
arm-none-eabi-gcc -std=c11 -Os -mcpu=cortex-m33 -mthumb -mword-relocations \
 -ffreestanding -fno-builtin -ffunction-sections -fdata-sections -Iinclude \
 -c runtime/tests/memory_probe.c -o build/memory-probe.o
arm-none-eabi-ld --gc-sections --emit-relocs --no-undefined -T tools/module_v2.ld \
 build/memory-probe.o -o build/memory-probe.elf
python3 runtime/tools/package.py build/memory-probe.elf build/memory-probe-v2.3.apc --memory
