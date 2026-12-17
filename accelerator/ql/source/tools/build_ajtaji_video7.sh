#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
source tools/environment.sh
mkdir -p build/ajtaji/resident7
python3 - <<'PY'
from pathlib import Path
s=Path('build/ajtaji/resident/client.asm').read_text().replace('VIDEO_MODE equ 2','VIDEO_MODE equ 7')
Path('build/ajtaji/resident7/client.asm').write_text(s)
Path('build/ajtaji/resident7/cart.asm').write_text(Path('ql/cart.asm').read_text().replace('build/ql-client.bin','build/ajtaji/resident7/client.bin'))
PY
"$PASMO" build/ajtaji/resident7/client.asm build/ajtaji/resident7/client.bin build/ajtaji/resident7/client.sym
"$PASMO" build/ajtaji/resident7/cart.asm build/ajtaji/resident7/cart.bin build/ajtaji/resident7/cart.sym
python3 - <<'PY'
from pathlib import Path
import shutil
rom=Path('build/js.rom').read_bytes();body=Path('build/ajtaji/resident7/cart.bin').read_bytes()
assert len(rom)==49152 and len(body)==16384
Path('build/ajtaji/resident7/QLAJ7.DCK').write_bytes(bytes([0,2,2,2,2,2,3,2,2])+rom[:32768]+body+rom[32768:])
shutil.copyfile('build/ajtaji/resident/QLAJ.APC','build/ajtaji/resident7/QLAJ7.APC')
PY
