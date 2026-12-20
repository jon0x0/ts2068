#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
source tools/environment.sh
mkdir -p build/ql-spans/app build/ql-spans/app7
python3 tools/generate_ajtaji_c.py --arm
common="-std=gnu11 -Ibuild -Iinclude -Iql/experimental -fwrapv -fno-strict-aliasing -Os -flto -mcpu=cortex-m33 -mthumb -mfloat-abi=softfp -mword-relocations -ffreestanding -fno-builtin -ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables"
objects=""
for source in ql/ql_emulator.c ql/experimental/ajtaji_client.c src/runtime_support.c; do
 object="build/ql-spans/app/$(basename "${source%.c}").o"
 arm-none-eabi-gcc $common -DQL_AJTAJI -DQL_AJTAJI_BATCH -DQL_AJTAJI_RESIDENT -DQL_PUSH_BUILD -DQL_MODULE_PUSH -DQL_STORAGE -DQL_TRACKED_SPANS -c "$source" -o "$object"
 objects="$objects $object"
done
arm-none-eabi-gcc $common -c video/push_presenter.c -o build/ql-spans/app/push_presenter.o
objects="$objects build/ql-spans/app/push_presenter.o"
arm-none-eabi-gcc -flto -mcpu=cortex-m33 -mthumb -mfloat-abi=softfp -nostdlib -Wl,--gc-sections,--emit-relocs,-Map=build/ql-spans/app/ql.map -T tools/module_v2.ld $objects -lgcc -lc -lgcc -o build/ql-spans/app/ql.elf
arm-none-eabi-size build/ql-spans/app/ql.elf
python3 runtime/tools/package.py build/ql-spans/app/ql.elf build/ql-spans/app/QL2068.APC --extended

# Cartridge assembly does not require a pre-existing firmware output file.
# Use the matched v2.10 CPU/storage firmware for this published package.
python3 - <<'PY'
from pathlib import Path
s=Path('ql/client.asm').read_text().replace('WRITE_SPANS equ 0','WRITE_SPANS equ 1')
s=s.replace('    ld sp,0dff0h','    ld sp,0dff0h\n    call view_save',1)
s=s.replace('    ld a,1\n    call packet','    ld a,1\n    call packet\n    ld a,3\n    call command\n    ld a,(08004h)\n    or a\n    jp nz,failed',1)
a=s.index('    xor a\n    ld (0b182h),a',s.index('run_loop:'))
b=s.index('packet:',a)
s=s[:a]+'    call view_render\n    jp main_loop\n'+s[b:]
s=s.replace('    jp z,exit\nscan_start:', '    jp z,exit\n    call view_keyboard\n    ret\nscan_start:\n    xor a\n    ld (view_latch),a')
s=s.replace('exit:\n    ld a,8','exit:\n    call view_restore\n    ld a,8')
s=s.replace('    ld a,1\n    ld (state),a','    call view_auto\n    ld a,1\n    ld (state),a',1)
v=Path('ql/view_display.inc').read_text()
v=v.replace('    call configure_push','    nop')
v=v.replace('    ld a,25\n    call command','    ld a,28\n    call command')
sequence='    ld (0b181h),a\n    ld a,12\n    call command\n    ld a,9\n    call command\n    call draw_push'
assert v.count(sequence)==2
v=v.replace(sequence,'    call mp_render')
s+='\n'+Path('ql/general_display.inc').read_text()+'\n'+v+'\n'+Path('video/module_presenter_client.inc').read_text()
s=s.replace('    call view_keyboard\n    ret','    call media_hotkey\n    or a\n    ret nz\n    call view_keyboard\n    ret',1)
s=s.replace('exit:\n    call view_restore','exit:\n    call media_exit\n    or a\n    ret nz\n    call view_restore',1)
s+='\n'+Path('ql/media_client.inc').read_text()
for directory,stem,mode in [('storage','QL2068',2)]:
 p=Path('build/ql-spans/app')
 (p/'client.asm').write_text(s.replace('VIDEO_MODE equ 2','VIDEO_MODE equ '+str(mode)))
 (p/'cart.asm').write_text(Path('ql/cart.asm').read_text().replace('build/ql-client.bin',str(p/'client.bin')))
PY
for variant in app; do
 "$PASMO" build/ql-spans/$variant/client.asm build/ql-spans/$variant/client.bin build/ql-spans/$variant/client.sym
 "$PASMO" build/ql-spans/$variant/cart.asm build/ql-spans/$variant/cart.bin build/ql-spans/$variant/cart.sym
done
python3 - <<'PY'
from pathlib import Path
rom=Path('build/js.rom').read_bytes()
for directory,stem in [('storage','QL2068')]:
 p=Path('build/ql-spans/app');body=(p/'cart.bin').read_bytes();assert len(body)==16384
 (p/(stem+'.DCK')).write_bytes(bytes([0,2,2,2,2,2,3,2,2])+rom[:32768]+body+rom[32768:])
PY
