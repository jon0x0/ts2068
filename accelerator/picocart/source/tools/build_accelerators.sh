#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
exec bash tools/build_v2.sh
