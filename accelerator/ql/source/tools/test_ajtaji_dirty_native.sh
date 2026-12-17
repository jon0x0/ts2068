#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
python3 tools/generate_ajtaji_c.py
gcc -std=gnu11 -Ibuild -Iinclude -Iql/experimental \
 -DQL_AJTAJI -DQL_AJTAJI_BATCH -DQL_DIRTY_BUILD -DQL_TEST_HOOKS \
 -O1 -g -fwrapv -fno-strict-aliasing -fsanitize=address,undefined \
 -fno-omit-frame-pointer -no-pie ql/ql_emulator.c build/ajtaji-core-native.c \
 ql/test_boot.c -o build/ajtaji/dirty/test-sanitize-nopie
# Non-PIE avoids this WSL environment's ASan startup/shadow mapping conflict.
ASAN_OPTIONS=handle_segv=0 ./build/ajtaji/dirty/test-sanitize-nopie build/js.rom \
 >build/ajtaji/dirty/sanitize.log 2>build/ajtaji/dirty/sanitize-errors.log
