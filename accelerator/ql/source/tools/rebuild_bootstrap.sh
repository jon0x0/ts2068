#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
source tools/environment.sh
export PASMO
python3 tools/rebuild_bootstrap.py
