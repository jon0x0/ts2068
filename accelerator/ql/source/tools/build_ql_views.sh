#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
source tools/environment.sh
mkdir -p build/ajtaji/views build/ajtaji/views7
python3 tools/generate_ajtaji_c.py --arm
common="-std=gnu11 -Ibuild -Iinclude -Iql/experimental -fwrapv -fno-strict-aliasing -Os -flto -mcpu=cortex-m33 -mthumb -mfloat-abi=softfp -mword-relocations -ffreestanding -fno-builtin -ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables"
objects=""
for source in ql/ql_emulator.c ql/experimental/ajtaji_client.c src/runtime_support.c; do
 object="build/ajtaji/views/$(basename "${source%.c}").o"
 arm-none-eabi-gcc $common -DQL_AJTAJI -DQL_AJTAJI_BATCH -DQL_AJTAJI_RESIDENT -DQL_PUSH_BUILD -c "$source" -o "$object"
 objects="$objects $object"
done
arm-none-eabi-gcc -flto -mcpu=cortex-m33 -mthumb -mfloat-abi=softfp -nostdlib -Wl,--gc-sections,--emit-relocs,-Map=build/ajtaji/views/ql.map -T tools/module_v2.ld $objects -lgcc -lc -lgcc -o build/ajtaji/views/ql.elf
arm-none-eabi-size build/ajtaji/views/ql.elf
python3 runtime/tools/package.py build/ajtaji/views/ql.elf build/ajtaji/views/QLVW.APC --extended
cp build/ajtaji/views/QLVW.APC build/ajtaji/views7/QLVW7.APC
# Uses the already tested v2.6 generic-presenter runtime, unchanged.
test -f build/ajtaji/general/PicoCart_GeneralPresenter_Experimental.uf2
python3 - <<'PY'
from pathlib import Path
s=Path('ql/client.asm').read_text()
s=s.replace('    ld sp,0dff0h','    ld sp,0dff0h\n    call view_save',1)
s=s.replace('    ld a,1\n    call packet','    ld a,1\n    call packet\n    ld a,3\n    call command\n    ld a,(08004h)\n    or a\n    jp nz,failed',1)
a=s.index('    xor a\n    ld (0b182h),a',s.index('run_loop:'))
b=s.index('packet:',a)
s=s[:a]+'    call view_render\n    jp main_loop\n'+s[b:]
s=s.replace('    jp z,exit\nscan_start:', '    jp z,exit\n    call view_keyboard\n    ret\nscan_start:\n    xor a\n    ld (view_latch),a')
s=s.replace('exit:\n    ld a,8','exit:\n    call view_restore\n    ld a,8')
s=s.replace('    ld a,1\n    ld (state),a','    call view_apply\n    ld a,1\n    ld (state),a',1)
s+='\n'+Path('ql/general_display.inc').read_text()+'\n'+Path('ql/view_display.inc').read_text()
for directory,stem,mode in [('views','QLVW',2),('views7','QLVW7',7)]:
 p=Path('build/ajtaji')/directory
 (p/'client.asm').write_text(s.replace('VIDEO_MODE equ 2','VIDEO_MODE equ '+str(mode)))
 (p/'cart.asm').write_text(Path('ql/cart.asm').read_text().replace('build/ql-client.bin',str(p/'client.bin')))
PY
for variant in views views7; do
 "$PASMO" build/ajtaji/$variant/client.asm build/ajtaji/$variant/client.bin build/ajtaji/$variant/client.sym
 "$PASMO" build/ajtaji/$variant/cart.asm build/ajtaji/$variant/cart.bin build/ajtaji/$variant/cart.sym
done
python3 - <<'PY'
from pathlib import Path
rom=Path('build/js.rom').read_bytes()
for directory,stem in [('views','QLVW'),('views7','QLVW7')]:
 p=Path('build/ajtaji')/directory;body=(p/'cart.bin').read_bytes();assert len(body)==16384
 (p/(stem+'.DCK')).write_bytes(bytes([0,2,2,2,2,2,3,2,2])+rom[:32768]+body+rom[32768:])
PY
