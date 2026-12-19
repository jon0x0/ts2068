#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/video-service
flags='-mcpu=cortex-m33 -mthumb -mfpu=fpv5-sp-d16 -mfloat-abi=softfp -mword-relocations -ffreestanding -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti -fno-unwind-tables -fno-asynchronous-unwind-tables -fno-threadsafe-statics -fstack-usage -Os -std=c++17'
arm-none-eabi-g++ $flags -DVIDEO_GENERIC -Ifirmware -Ithird_party/TinyH264/src -c modules/video_h264.cpp -o build/video-service/entry.o
arm-none-eabi-g++ $flags -fno-builtin -c modules/video_support.cpp -o build/video-service/support.o
arm-none-eabi-ld --gc-sections --emit-relocs -T tools/modules/module_v2.ld build/video-service/entry.o build/video-service/support.o -o build/video-service/service.elf
arm-none-eabi-size build/video-service/service.elf
