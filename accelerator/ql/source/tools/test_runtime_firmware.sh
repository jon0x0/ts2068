#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/runtime-tests
python3 runtime/tests/test_firmware.py
