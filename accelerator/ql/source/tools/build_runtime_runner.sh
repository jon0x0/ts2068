#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
source tools/environment.sh
# Cargo.lock copied from the existing local runner; only this package name changed.
offline=(--offline)
if [ "${ALLOW_CARGO_NETWORK:-0}" = 1 ]; then offline=(); fi
cargo build "${offline[@]}" --locked --release --manifest-path runtime/arm_runner/Cargo.toml
