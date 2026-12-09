#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
cc -DCP_DESKTOP -DCP_TIMING_WORK -Ifirmware -O3 -Wall -Wextra -Werror modules/terrain_flight/terrain.c emulator/runtime.c -lm -o build/mbemu
