#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
source tools/environment.sh
offline=(--offline)
if [ "${ALLOW_CARGO_NETWORK:-0}" = 1 ]; then offline=(); fi
cargo run "${offline[@]}" --locked --release --manifest-path tools/arm_runner/Cargo.toml -- build/ql-probe.elf > build/arm-execution.json
cat build/arm-execution.json
