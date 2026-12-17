#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
source tools/environment.sh
export CMAKE PASMO
python3 tools/record_toolchain.py
