#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
python3 tools/generate_ajtaji_c.py
gcc -std=gnu11 -Ibuild -Iinclude -Iql/experimental \
 -DQL_AJTAJI -DQL_AJTAJI_BATCH -DQL_PUSH_BUILD -DQL_TEST_HOOKS -DQL_VIEW_TEST \
 -O1 -g -fwrapv -fno-strict-aliasing -fsanitize=address,undefined \
 -fno-omit-frame-pointer -no-pie ql/ql_emulator.c build/ajtaji-core-native.c \
 ql/test_boot.c -o build/ajtaji/views/test-sanitize-nopie
# Non-PIE avoids this WSL environment's ASan startup/shadow mapping conflict.
ASAN_OPTIONS=handle_segv=0 ./build/ajtaji/views/test-sanitize-nopie build/js.rom \
 >build/ajtaji/views/sanitize.log 2>build/ajtaji/views/sanitize-errors.log
python3 - <<'PY'
import hashlib,json
from pathlib import Path
names=['ql/ql_emulator.c','ql/protocol.h','ql/test_boot.c','build/ajtaji-core-native.c',
 'build/ajtaji/views/test-sanitize-nopie','build/ajtaji/views/sanitize.log','build/ajtaji/views/sanitize-errors.log']
assert not Path(names[-1]).read_bytes()
assert 'PASS: RGB9 colours/strips/viewports' in Path(names[-2]).read_text()
Path('build/ajtaji/views/native-results.json').write_text(json.dumps({'passed':True,
 'sanitizers':['address','undefined'],'tested_artifacts':{n:hashlib.sha256(Path(n).read_bytes()).hexdigest() for n in names}},indent=2)+'\n')
PY
