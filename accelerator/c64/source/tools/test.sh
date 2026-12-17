#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
python3 tools/prepare_frodo.py
common="-O1 -g -no-pie -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude -Isrc -Ivideo -Isrc/frodo -Ibuild/frodo -Ithird_party/chips/chips"
gcc $common -std=gnu11 -c tests/native.c -o build/native-test.o
gcc $common -std=gnu11 -c video/push_presenter.c -o build/native-push.o
gcc $common -std=gnu11 -fno-builtin -Dmemcpy=c64_memcpy -Dmemset=c64_memset -c src/runtime_support.c -o build/native-memory.o
objects="build/native-test.o build/native-push.o build/native-memory.o"
for f in build/frodo/CPUC64.cpp build/frodo/VIC.cpp build/frodo/CIA.cpp build/frodo/SID.cpp src/frodo/bridge.cpp; do
 obj="build/frodo/native-$(basename "${f%.cpp}").o"
 g++ $common -std=gnu++17 -DFRODO_RP2350 -fno-exceptions -fno-rtti -c "$f" -o "$obj"
 objects="$objects $obj"
done
g++ $common $objects -lm -o build/test-native
ASAN_OPTIONS=handle_segv=0:detect_leaks=0 build/test-native "$@"
