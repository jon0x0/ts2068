#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
root=$PWD
export EM_CONFIG="$root/build/emsdk/.emscripten"
export EM_CACHE="$root/build/emsdk/upstream/emscripten/cache"
mkdir -p build/browser-video web/picocart-video/dist/assets
cat > build/browser-video/video_palette.inc <<'EOF'
static unsigned char selected_palette[64],selected_rgb[64][3],selected_nearest[4096];
EOF
 "$root/build/emsdk/upstream/emscripten/em++" web/picocart-video/decoder.cpp \
  -Ibuild/browser-video -Ifirmware -Ithird_party/TinyH264/src \
  -std=c++17 -O3 -fno-exceptions -fno-rtti -sMODULARIZE=1 -sEXPORT_ES6=1 \
  -sEXPORT_NAME=createVideoDecoder -sENVIRONMENT=web,worker,node \
  -sINITIAL_MEMORY=16777216 -sALLOW_MEMORY_GROWTH=0 -sSTACK_SIZE=65536 \
  -sEXPORTED_RUNTIME_METHODS='["HEAPU8"]' \
  -o "web/picocart-video/dist/assets/decoder.mjs"
