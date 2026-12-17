#!/usr/bin/env bash
# Source from scripts after changing to the project root. No downloads.
if [ -d ../../megabank ]; then
  development_root="$(realpath ../../megabank)"
else
  development_root=
fi
if [ -z "${CMAKE:-}" ]; then
  if [ -n "$development_root" ] && [ -x "$development_root/build/python-tools/cmake/data/bin/cmake" ]; then
    CMAKE="$development_root/build/python-tools/cmake/data/bin/cmake"
  else
    CMAKE=cmake
  fi
fi
if [ -z "${PICO_SDK_PATH:-}" ] && [ -n "$development_root" ]; then
  PICO_SDK_PATH="$development_root/pico-sdk"
fi
if ! command -v cargo >/dev/null && [ -n "$development_root" ]; then
  export PATH="$development_root/build/rustup/toolchains/stable-x86_64-unknown-linux-gnu/bin:$PATH"
  export CARGO_HOME="$PWD/build/cargo"
  if [ ! -d "$CARGO_HOME/registry" ]; then
    mkdir -p "$CARGO_HOME"
    cp -R "$development_root/build/cargo/registry" "$CARGO_HOME/registry"
  fi
fi
if [ -z "${PASMO:-}" ]; then
  if command -v pasmo >/dev/null; then PASMO=pasmo
  elif [ -x ../../PasmoAssembler/pasmo-0.5.5/pasmo ]; then PASMO="$(realpath ../../PasmoAssembler/pasmo-0.5.5/pasmo)"
  else PASMO=pasmo
  fi
fi
