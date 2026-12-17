#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
source tools/environment.sh
mkdir -p build/ajtaji/general build/ajtaji/general7
python3 tools/generate_ajtaji_c.py --arm
common="-std=gnu11 -Ibuild -Iinclude -Iql/experimental -fwrapv -fno-strict-aliasing -Os -flto -mcpu=cortex-m33 -mthumb -mfloat-abi=softfp -mword-relocations -ffreestanding -fno-builtin -ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables"
objects=""
for source in ql/ql_emulator.c ql/experimental/ajtaji_client.c src/runtime_support.c; do
 object="build/ajtaji/general/$(basename "${source%.c}").o"
 arm-none-eabi-gcc $common -DQL_AJTAJI -DQL_AJTAJI_BATCH -DQL_AJTAJI_RESIDENT -DQL_PUSH_BUILD -c "$source" -o "$object"
 objects="$objects $object"
done
arm-none-eabi-gcc -flto -mcpu=cortex-m33 -mthumb -mfloat-abi=softfp -nostdlib -Wl,--gc-sections,--emit-relocs,-Map=build/ajtaji/general/ql.map -T tools/module_v2.ld $objects -lgcc -lc -lgcc -o build/ajtaji/general/ql.elf
arm-none-eabi-size build/ajtaji/general/ql.elf
python3 runtime/tools/package.py build/ajtaji/general/ql.elf build/ajtaji/general/QLGP.APC --extended
cp build/ajtaji/general/QLGP.APC build/ajtaji/general7/QLGP7.APC
"$CMAKE" -S runtime/firmware/picocart -B build/ajtaji/general-runtime \
 -DPICO_SDK_PATH="$PICO_SDK_PATH" -DPICO_NO_PICOTOOL=1 \
 -DPICO_BOARD_HEADER_DIRS="$PWD/runtime/boards" \
 -DEXPERIMENTAL_AJTAJI_CORE=ON -DEXPERIMENTAL_PUSH_ATTRIBUTES=ON -DEXPERIMENTAL_GENERAL_PRESENTER=ON \
 -DPICOCART_VERSION=accelerator-runtime-2.6-presenter-experimental \
 -DROM_IMAGE="$PWD/runtime/bootstrap/COPROC.DCK"
"$CMAKE" --build build/ajtaji/general-runtime -j4
arm-none-eabi-size build/ajtaji/general-runtime/romemu.elf
python3 runtime/tools/uf2.py --source build/ajtaji/general-runtime/romemu.bin --output build/ajtaji/general/PicoCart_GeneralPresenter_Experimental.uf2 --limit 0x80000
python3 - <<'PY'
from pathlib import Path
s=Path('ql/client.asm').read_text()
s=s.replace('    ld a,1\n    call packet','    ld a,1\n    call packet\n    ld a,3\n    call command\n    ld a,(08004h)\n    or a\n    jp nz,failed',1)
s=s.replace('    ld a,10\n','    ld a,17\n')
full='    ld hl,08000h\n    ld de,04000h\n    ld bc,6144\n    ldir\n    ld hl,09800h\n    ld de,06000h\n    ld bc,6144\n    ldir'
assert full in s;s=s.replace(full,'    call draw_push')
s=s.replace('    ld a,11\n    ld (0b181h),a','    ld a,2\n    call configure_push\n    ld a,16\n    ld (0b181h),a')
s=s.replace('if VIDEO_MODE = 7\n    ld a,2','if VIDEO_MODE = 7\n    ld a,(0b15ch)\n    ld hl,0b15dh\n    or (hl)\n    inc hl\n    or (hl)\n    jp z,main_loop\n    ld a,2')
full='    ld hl,08040h\n    ld de,05800h\n    ld bc,768\n    ldir\n    ld hl,08340h\n    ld de,07800h\n    ld bc,768\n    ldir'
assert full in s;s=s.replace(full,'    call draw_push')
needle='    ld a,12\n    call command\n    ld a,3\n    call command\n    call draw_push'
assert needle in s;s=s.replace(needle,'    push af\n    xor a\n    call configure_push\n    pop af\n'+needle,1)
# Probe the new attribute compiler before entering the emulation loop.
s=s.replace('    ld a,1\n    ld (state),a','    ld a,2\n    call configure_push\n    ld a,1\n    ld (state),a',1)
assert 'ldir' not in s[s.index('main_loop:'):s.index('packet:')]
s+='\n'+Path('ql/general_display.inc').read_text()
s=s.replace('    ld a,3\n    call command\n    call draw_push','    ld a,9\n    call command\n    call draw_push')
for directory,stem,mode in [('general','QLGP',2),('general7','QLGP7',7)]:
 p=Path('build/ajtaji')/directory
 (p/'client.asm').write_text(s.replace('VIDEO_MODE equ 2','VIDEO_MODE equ '+str(mode)))
 (p/'cart.asm').write_text(Path('ql/cart.asm').read_text().replace('build/ql-client.bin',str(p/'client.bin')))
PY
for variant in general general7; do
 "$PASMO" build/ajtaji/$variant/client.asm build/ajtaji/$variant/client.bin build/ajtaji/$variant/client.sym
 "$PASMO" build/ajtaji/$variant/cart.asm build/ajtaji/$variant/cart.bin build/ajtaji/$variant/cart.sym
done
python3 - <<'PY'
from pathlib import Path
rom=Path('build/js.rom').read_bytes()
for directory,stem in [('general','QLGP'),('general7','QLGP7')]:
 p=Path('build/ajtaji')/directory;body=(p/'cart.bin').read_bytes();assert len(body)==16384
 (p/(stem+'.DCK')).write_bytes(bytes([0,2,2,2,2,2,3,2,2])+rom[:32768]+body+rom[32768:])
PY
