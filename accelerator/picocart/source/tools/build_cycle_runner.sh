#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
if [ -x "$PWD/build/cargo/bin/cargo" ]; then
  export RUSTUP_HOME="$PWD/build/rustup" CARGO_HOME="$PWD/build/cargo"
  export PATH="$CARGO_HOME/bin:$PATH"
fi
if ! command -v cargo >/dev/null; then
  echo 'Rust 1.88+ is required (workspace-local toolchain or cargo on PATH).' >&2
  exit 1
fi
expected=$(tr -d '\r\n' < emulator/picoem-revision.txt)
actual=$(git -C third_party/picoem rev-parse HEAD)
if [ "$actual" != "$expected" ]; then
  echo "picoem revision mismatch: expected $expected, got $actual" >&2
  exit 1
fi
cargo build --locked --release --manifest-path emulator/rp2350_runner/Cargo.toml
