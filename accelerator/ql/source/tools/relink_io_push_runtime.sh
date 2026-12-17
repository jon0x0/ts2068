#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
source tools/environment.sh
"$CMAKE" --build build/io-push-runtime -j4
python3 runtime/tools/uf2.py --source build/io-push-runtime/romemu.bin --output build/PicoCart_IO_PUSH_2.7_Experimental.uf2 --limit 0x80000
