#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
source tools/environment.sh
cargo build --release --offline --manifest-path runtime/arm_runner/Cargo.toml
