#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
python3 tools/generate_ajtaji_c.py
common="-std=gnu11 -Ibuild -Iinclude -O2 -fwrapv -fno-strict-aliasing"
gcc $common -Ibuild/rocket68-68000/include ql/ql_emulator.c build/rocket68-68000/src/m68k/*.c tests/test_ajtaji_differential.c -o build/ajtaji/diff-rocket
gcc $common -Iql/experimental -DQL_AJTAJI -DQL_AJTAJI_BATCH ql/ql_emulator.c build/ajtaji-core-native.c tests/test_ajtaji_differential.c -o build/ajtaji/diff-aj
./build/ajtaji/diff-rocket >build/ajtaji/diff-rocket.txt
./build/ajtaji/diff-aj >build/ajtaji/diff-aj.txt
cmp build/ajtaji/diff-rocket.txt build/ajtaji/diff-aj.txt
echo 'PASS: 896 seeded arithmetic/logic/flags cases agree with rocket68'
