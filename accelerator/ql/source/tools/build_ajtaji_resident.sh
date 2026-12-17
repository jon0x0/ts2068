#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
source tools/environment.sh
mkdir -p build/ajtaji/resident
python3 tools/generate_ajtaji_c.py --arm
common="-std=gnu11 -Ibuild -Iinclude -Iql/experimental -fwrapv -fno-strict-aliasing -Os -flto -mcpu=cortex-m33 -mthumb -mfloat-abi=softfp -mword-relocations -ffreestanding -fno-builtin -ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables"
objects=""
for source in ql/ql_emulator.c ql/experimental/ajtaji_client.c src/runtime_support.c; do
 object="build/ajtaji/resident/$(basename "${source%.c}").o"
 arm-none-eabi-gcc $common -DQL_AJTAJI -DQL_AJTAJI_BATCH -DQL_AJTAJI_RESIDENT -c "$source" -o "$object"
 objects="$objects $object"
done
arm-none-eabi-gcc -flto -mcpu=cortex-m33 -mthumb -mfloat-abi=softfp -nostdlib -Wl,--gc-sections,--emit-relocs,-Map=build/ajtaji/resident/ql.map -T tools/module_v2.ld $objects -lgcc -lc -lgcc -o build/ajtaji/resident/ql.elf
arm-none-eabi-size build/ajtaji/resident/ql.elf
python3 runtime/tools/package.py build/ajtaji/resident/ql.elf build/ajtaji/resident/QLAJ.APC --extended
"$CMAKE" -S runtime/firmware/picocart -B build/ajtaji/runtime \
 -DPICO_SDK_PATH="$PICO_SDK_PATH" -DPICO_NO_PICOTOOL=1 \
 -DPICO_BOARD_HEADER_DIRS="$PWD/runtime/boards" \
 -DEXPERIMENTAL_AJTAJI_CORE=ON -DPICOCART_VERSION=accelerator-runtime-2.4-ajcpu-experimental \
 -DROM_IMAGE="$PWD/runtime/bootstrap/COPROC.DCK"
"$CMAKE" --build build/ajtaji/runtime -j4
arm-none-eabi-size build/ajtaji/runtime/romemu.elf
python3 runtime/tools/uf2.py --source build/ajtaji/runtime/romemu.bin --output build/ajtaji/resident/PicoCart_AJCPU_Experimental.uf2 --limit 0x80000
python3 - <<'PY'
from pathlib import Path
s=Path('ql/client.asm').read_text()
s=s.replace('    ld a,1\n    call packet','    ld a,1\n    call packet\n    ld a,3\n    call command\n    ld a,(08004h)\n    or a\n    jp nz,failed',1)
Path('build/ajtaji/resident/client.asm').write_text(s)
PY
"$PASMO" build/ajtaji/resident/client.asm build/ajtaji/resident/client.bin build/ajtaji/resident/client.sym
python3 - <<'PY'
from pathlib import Path
s=Path('ql/cart.asm').read_text().replace('build/ql-client.bin','build/ajtaji/resident/client.bin')
Path('build/ajtaji/resident/cart.asm').write_text(s)
PY
"$PASMO" build/ajtaji/resident/cart.asm build/ajtaji/resident/cart.bin build/ajtaji/resident/cart.sym
python3 - <<'PY'
from pathlib import Path
rom=Path('build/js.rom').read_bytes();body=Path('build/ajtaji/resident/cart.bin').read_bytes()
assert len(rom)==49152 and len(body)==16384
Path('build/ajtaji/resident/QLAJ.DCK').write_bytes(bytes([0,2,2,2,2,2,3,2,2])+rom[:32768]+body+rom[32768:])
PY
