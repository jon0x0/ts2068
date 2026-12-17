#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
source tools/environment.sh
python3 tools/build_diagnostics.py font
"$PASMO" runtime/host/diagnostic.asm build/diagnostic-client.bin build/diagnostic-client.sym
"$PASMO" runtime/host/diagnostic_cart.asm build/diagnostic-cart.bin build/diagnostic-cart.sym
python3 tools/build_diagnostics.py pair
