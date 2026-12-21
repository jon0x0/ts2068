#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
cc -std=c11 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined -fno-pie -no-pie \
 -I"${1:-firmware/doom}" tests/test_doom_power.c -o build/doom/test-power
build/doom/test-power
