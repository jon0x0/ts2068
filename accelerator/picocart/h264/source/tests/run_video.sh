#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
dir=${1:-build/video-v03-bench/fullpel}
node=${NODE:-node}
python3 tests/test_video_package.py "$dir"
g++ -std=c++17 -O1 -g -w -no-pie -fno-omit-frame-pointer \
 -fsanitize=address,undefined \
 -Ibuild/picocart-video -Ifirmware -Ithird_party/TinyH264/src \
 tests/test_video_service.cpp -o build/picocart-video/test-sanitized
ASAN_OPTIONS=handle_segv=0:abort_on_error=1 UBSAN_OPTIONS=halt_on_error=1 \
 build/picocart-video/test-sanitized "$dir/movie.pcv" "$dir/palette.bin" "$dir/sanitized.ecm" "$dir/player.sym" "$dir/pushes.bin"
cmp "$dir/preview.ecm" "$dir/sanitized.ecm"
gcc -std=c11 -O1 -g -no-pie -fsanitize=address,undefined -DCP_VIDEO_STREAM \
 -Ibuild/video-runtime/include -Ibuild/video-runtime/firmware -Ibuild/video-runtime/firmware/romemu \
 tests/test_video_mailbox.c build/video-runtime/firmware/romemu/coprocessor_cart.c \
 -o build/picocart-video/test-mailbox
ASAN_OPTIONS=handle_segv=0:abort_on_error=1 UBSAN_OPTIONS=halt_on_error=1 build/picocart-video/test-mailbox
for scenario in normal loop cancel-loading cancel bad-crc wrong-order no-extension no-yield sram-corrupt decode-error stuck-sync space-stop boundary-byte busy-owner; do
 "$node" tests/test_picocart_video.cjs "$dir" "$scenario"
done
