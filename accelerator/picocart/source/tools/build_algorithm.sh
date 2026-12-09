#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
source_file=$1
output_prefix=$2
capabilities=${3:-1}
arm-none-eabi-gcc -c -mcpu=cortex-m33 -mthumb -mfpu=fpv5-sp-d16 -mfloat-abi=softfp -ffreestanding -fPIC -ffunction-sections -fno-unwind-tables -fno-asynchronous-unwind-tables -Os -Ifirmware "$source_file" -o "$output_prefix.o"
arm-none-eabi-ld --emit-relocs --no-undefined -T tools/modules/module.ld "$output_prefix.o" -o "$output_prefix.elf"
python3 tools/algorithm.py native "$output_prefix.elf" --output "$output_prefix.mbp"
python3 tools/algorithm.py wrap "$output_prefix.mbp" --target megabank --requires "$capabilities" --output "$output_prefix.amb"
python3 tools/algorithm.py wrap "$output_prefix.mbp" --target picocart --requires "$capabilities" --output "$output_prefix.apc"
python3 tools/algorithm.py pack "$output_prefix.amb" --target megabank --run --output "$output_prefix-megabank.tap"
python3 tools/algorithm.py pack "$output_prefix.apc" --target picocart --run --output "$output_prefix-picocart.tap"
