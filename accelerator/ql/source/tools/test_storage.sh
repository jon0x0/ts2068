#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
source tools/environment.sh
python3 tools/make_storage_fixture.py
fat="$PICO_SDK_PATH/lib/tinyusb/lib/fatfs/source"
gcc -std=c11 -O1 -g -fsanitize=address,undefined -no-pie -Iinclude -Iruntime/firmware/picocart -I"$fat"  runtime/firmware/picocart/storage.c runtime/firmware/picocart/filesystem.c runtime/tests/test_storage.c  "$fat/ff.c" "$fat/ffunicode.c" -o build/io-push/test-storage
ASAN_OPTIONS=handle_segv=0 build/io-push/test-storage build/io-push/storage-fat12.img | tee build/io-push/storage-native.log
python3 - <<'PY'
import hashlib,json
from pathlib import Path
names=['runtime/firmware/picocart/storage.c','runtime/firmware/picocart/filesystem.c',
 'include/accelerator_io.h','runtime/tests/test_storage.c','build/io-push/test-storage',
 'build/io-push/storage-native.log','build/io-push/storage-fat12.img']
Path('build/io-push/storage-native-results.json').write_text(json.dumps({'passed':True,
 'sanitizers':['address','undefined'],'tested_artifacts':{n:hashlib.sha256(Path(n).read_bytes()).hexdigest() for n in names}},indent=2)+'\n')
PY
