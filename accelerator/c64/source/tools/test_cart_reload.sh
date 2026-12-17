#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
sdk="$(realpath ../../megabank/pico-sdk)"
ql="$(realpath ../QLEmu2068)"
fat="$sdk/lib/tinyusb/lib/fatfs/source"
gcc -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie \
 -Ifirmware/usb-reload -I"$ql/runtime/firmware/picocart" -I"$fat" \
 tests/test_cart_reload.c "${1:-firmware/usb-reload/loader.c}" "$fat/ff.c" "$fat/ffunicode.c" -o build/test-cart-reload
ASAN_OPTIONS=detect_leaks=0 build/test-cart-reload build/test-fat12.img
