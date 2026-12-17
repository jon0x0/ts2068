#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
source tools/environment.sh
mkdir -p build/ajtaji/dirty build/ajtaji/dirty7
common="-std=gnu11 -Ibuild -Iinclude -Iql/experimental -fwrapv -fno-strict-aliasing -Os -flto -mcpu=cortex-m33 -mthumb -mfloat-abi=softfp -mword-relocations -ffreestanding -fno-builtin -ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables"
objects=""
for source in ql/ql_emulator.c ql/experimental/ajtaji_client.c src/runtime_support.c; do
 object="build/ajtaji/dirty/$(basename "${source%.c}").o"
 arm-none-eabi-gcc $common -DQL_AJTAJI -DQL_AJTAJI_BATCH -DQL_AJTAJI_RESIDENT -DQL_DIRTY_BUILD -c "$source" -o "$object"
 objects="$objects $object"
done
arm-none-eabi-gcc -flto -mcpu=cortex-m33 -mthumb -mfloat-abi=softfp -nostdlib -Wl,--gc-sections,--emit-relocs,-Map=build/ajtaji/dirty/ql.map -T tools/module_v2.ld $objects -lgcc -lc -lgcc -o build/ajtaji/dirty/ql.elf
arm-none-eabi-size build/ajtaji/dirty/ql.elf
python3 runtime/tools/package.py build/ajtaji/dirty/ql.elf build/ajtaji/dirty/QLAD.APC --extended
cp build/ajtaji/dirty/QLAD.APC build/ajtaji/dirty7/QLAD7.APC
python3 - <<'PY'
from pathlib import Path
s=Path('build/ajtaji/resident/client.asm').read_text()
s=s.replace('    ld a,10\n','    ld a,15\n').replace('    ld a,13\nendif','    ld a,14\nendif')
full='    ld hl,08000h\n    ld de,04000h\n    ld bc,6144\n    ldir\n    ld hl,09800h\n    ld de,06000h\n    ld bc,6144\n    ldir'
assert full in s
s=s.replace(full,'    call copy_dirty')
s=s.replace('if VIDEO_MODE = 7\n    ld a,11','if VIDEO_MODE = 7\n    or a\n    jp z,main_loop\n    ld a,11')
full='    ld hl,08040h\n    ld de,05800h\n    ld bc,768\n    ldir\n    ld hl,08340h\n    ld de,07800h\n    ld bc,768\n    ldir'
assert full in s;s=s.replace(full,'    call copy_dirty_attributes')
s+='\n'+Path('ql/dirty_copy.inc').read_text()
for directory,mode in [('dirty',2),('dirty7',7)]:
 p=Path('build/ajtaji')/directory
 (p/'client.asm').write_text(s.replace('VIDEO_MODE equ 2','VIDEO_MODE equ '+str(mode)))
 (p/'cart.asm').write_text(Path('ql/cart.asm').read_text().replace('build/ql-client.bin',str(p/'client.bin')))
PY
for variant in dirty dirty7; do
 "$PASMO" build/ajtaji/$variant/client.asm build/ajtaji/$variant/client.bin build/ajtaji/$variant/client.sym
 "$PASMO" build/ajtaji/$variant/cart.asm build/ajtaji/$variant/cart.bin build/ajtaji/$variant/cart.sym
done
python3 - <<'PY'
from pathlib import Path
rom=Path('build/js.rom').read_bytes()
for directory,stem in [('dirty','QLAD'),('dirty7','QLAD7')]:
 p=Path('build/ajtaji')/directory;body=(p/'cart.bin').read_bytes();assert len(body)==16384
 (p/(stem+'.DCK')).write_bytes(bytes([0,2,2,2,2,2,3,2,2])+rom[:32768]+body+rom[32768:])
PY
