#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
python3 tools/generate_ajtaji_c.py
mkdir -p build/ql-spans
gcc -std=gnu11 -Ibuild -Iql/experimental -DQL_TEST_HOOKS -O1 -g -fwrapv -fno-strict-aliasing -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie build/ajtaji-core-native.c ql/experimental/test_write_spans.c -o build/ql-spans/test-write-spans
ASAN_OPTIONS=handle_segv=0 build/ql-spans/test-write-spans
