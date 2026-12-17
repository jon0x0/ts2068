#!/usr/bin/env bash
# Run from an extracted release with the documented external tools configured.
set -eu
cd "$(dirname "$0")/.."
test -f release-manifest.json || { echo 'Run this check from an extracted release package.' >&2; exit 1; }
bash tools/build.sh 68000
bash tools/build_resource_probe.sh
bash tools/build_diagnostics.sh
bash tools/rebuild_bootstrap.sh
bash tools/build_runtime.sh
python3 tools/check_reproduction.py
