#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
: "${PASMO:=../PasmoAssembler/pasmo-0.5.5/pasmo}"
python3 tools/generate_fire_client.py
"$PASMO" build/fire-client.asm build/fire-client.bin build/fire-client.sym
python3 tools/generate_fire_client.py cart
"$PASMO" build/fire-cart.asm build/fire-cart.bin build/fire-cart.sym
python3 - <<'PY'
from pathlib import Path
body=Path('build/fire-cart.bin').read_bytes()
assert len(body)==16384
Path('build/fire-cart.dck').write_bytes(bytes([0,0,0,0,0,2,3,0,0])+body)
PY
MODULE_OPT=-Os bash tools/build_module_v2.sh modules/fire_v2.c build/fire-v2
python3 tools/algorithm.py bundle build/fire-v2.apc --dck build/fire-cart.dck --output 'build/Fireplace Sim'
python3 - <<'PY'
from pathlib import Path
import sys
sys.path.insert(0,'tools')
from algorithm import upload_tap
Path('build/fireplace-sim-picocart.tap').write_bytes(upload_tap(Path('build/fire-v2.apc').read_bytes(),'picocart',True,'fire-client',Path('modules/castle_photo.ecm').read_bytes()))
PY
gcc -O2 -Wall -Wextra -Ifirmware tools/fire_preview.c -o build/fire-preview
python3 - <<'PY'
from zipfile import ZipFile,ZIP_DEFLATED
from pathlib import Path
with ZipFile('build/fireplace-sim-v0.9.zip','w',ZIP_DEFLATED) as z:
 for f in ['build/Fireplace Sim.dck','build/Fireplace Sim.apc','build/fireplace-sim-picocart.tap','docs/fireplace-sim.md','modules/fire_v2.c','modules/castle_photo.inc','modules/castle_photo.ecm','host/fire_photo.inc','tools/digitize_castle.py','host/fire_audio.inc','tools/generate_fire_client.py']:
  z.write(f,Path(f).name)
PY
