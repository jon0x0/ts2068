#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
out=build/image-viewer
mkdir -p "$out"
flags='-mcpu=cortex-m33 -mthumb -mfpu=fpv5-sp-d16 -mfloat-abi=softfp -mword-relocations -ffreestanding -ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables -fstack-usage -O2 -std=c99 -Ifirmware -Imodules -Ithird_party/tjpgd'
for source in modules/jpeg_service.c modules/jpeg_image.c third_party/tjpgd/tjpgd.c modules/module_v2_support.c modules/jpeg_fiber.S; do
 arm-none-eabi-gcc $flags -c "$source" -o "$out/$(basename "$source").o"
done
arm-none-eabi-ld --gc-sections --emit-relocs --no-undefined -T tools/modules/module_v2.ld "$out/jpeg_service.c.o" "$out/jpeg_image.c.o" "$out/tjpgd.c.o" "$out/module_v2_support.c.o" "$out/jpeg_fiber.S.o" -o "$out/jpeg.elf"
arm-none-eabi-size "$out/jpeg.elf"
python3 -c 'import sys;sys.path.insert(0,"tools");import module_v2,struct;from pathlib import Path;module_v2.FILE_MAX=69632;p=module_v2.from_elf("build/image-viewer/jpeg.elf");Path("build/image-viewer/PicoCart JPEG.apc").write_bytes(b"APC1"+struct.pack("<HH6I",1,32,129,len(p),module_v2.fnv(p),0,0,0)+p)'
