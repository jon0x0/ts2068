#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/runtime-tests
flags=(-O2 -g)
name=test-runtime
if [ "${SANITIZE:-0}" = 1 ]; then flags=(-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer); name=test-runtime-sanitized; fi
gcc -std=c11 "${flags[@]}" -DCP_DESKTOP -DCP_DEVICE_TARGET=1 \
 -Iruntime/tests/mock -Iruntime/firmware -Iruntime/firmware/picocart -Iinclude \
 runtime/firmware/coprocessor.c runtime/firmware/picocart/coprocessor_cart.c \
 runtime/firmware/picocart/algorithm_store.c runtime/tests/test_runtime.c \
 -lm -o "build/runtime-tests/$name"
"./build/runtime-tests/$name" build/ql-probe-v2.2.apc
python3 runtime/tests/test_package.py
NATIVE_BINARY="$name" python3 runtime/tests/record_native.py
