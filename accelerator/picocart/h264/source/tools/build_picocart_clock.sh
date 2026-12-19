#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
exec bash tools/build_picocart_profile.sh "${1:-300}"
