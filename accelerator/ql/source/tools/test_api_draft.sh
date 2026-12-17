#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/api-draft
gcc -std=c11 -Wall -Wextra -Werror -Iinclude tests/test_api_draft.c -o build/api-draft/test-layout
./build/api-draft/test-layout
arm-none-eabi-gcc -std=c11 -Wall -Wextra -Werror -mcpu=cortex-m33 -mthumb -Iinclude -c tests/test_api_draft.c -o build/api-draft/test-layout.o
python3 tools/check_api_draft.py
echo 'PASS: native compatibility/discovery checks and Cortex-M33 ABI layout compilation'
