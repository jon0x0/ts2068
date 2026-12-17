#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
source tools/environment.sh
python3 tools/generate_ajtaji_c.py
test_exe="${QL_MEDIA_EXEC:-build/ql-storage/test-media}"
fat="$PICO_SDK_PATH/lib/tinyusb/lib/fatfs/source"
gcc -std=gnu11 ${QL_MEDIA_CFLAGS:--O2} -g -fwrapv -fno-strict-aliasing -DSTORAGE_HARNESS  -DQL_AJTAJI -DQL_AJTAJI_BATCH -DQL_PUSH_BUILD -DQL_MODULE_PUSH -DQL_STORAGE  -Ibuild -Iinclude -Iql/experimental -Iruntime/firmware/picocart -I"$fat"  ql/ql_emulator.c build/ajtaji-core-native.c video/push_presenter.c ${QL_MEDIA_TEST_SOURCE:-ql/test_media.c}  runtime/tests/test_storage.c ${QL_MEDIA_STORAGE_DIR:-runtime/firmware/picocart}/storage.c ${QL_MEDIA_STORAGE_DIR:-runtime/firmware/picocart}/filesystem.c  "$fat/ff.c" "$fat/ffunicode.c" -o "$test_exe"
"$test_exe" build/js.rom ${QL_MEDIA_IMAGE:-build/ql-storage/ql-media-fat12.img} build/ql-storage/saved-fat12.img | tee "${QL_MEDIA_LOG:-build/ql-storage/native-media.log}"
