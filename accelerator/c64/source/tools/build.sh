#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
if [ -z "${PASMO:-}" ]; then
  if command -v pasmo >/dev/null; then PASMO=pasmo
  elif [ -x ../../PasmoAssembler/pasmo-0.5.5/pasmo ]; then PASMO="$(realpath ../../PasmoAssembler/pasmo-0.5.5/pasmo)"
  else echo "Set PASMO to the Pasmo executable" >&2; exit 1
  fi
fi
mkdir -p build
python3 tools/prepare_frodo.py
common="-Iinclude -Isrc -Ivideo -Isrc/frodo -Ibuild/frodo -Ithird_party/chips/chips -Os -flto -mcpu=cortex-m33 -mthumb -mfloat-abi=softfp -mword-relocations -ffreestanding -fno-builtin -ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables"
common="$common ${C64_CFLAGS:-}"
for f in src/emulator.c src/runtime_support.c video/push_presenter.c; do
  arm-none-eabi-gcc $common -std=gnu11 -DNDEBUG -c "$f" -o "build/$(basename "${f%.c}").o"
done
cppobjects=""
for f in build/frodo/CPUC64.cpp build/frodo/VIC.cpp build/frodo/CIA.cpp build/frodo/SID.cpp src/frodo/bridge.cpp; do
  obj="build/frodo/$(basename "${f%.cpp}").o"
  arm-none-eabi-g++ $common -std=gnu++17 -Os -DFRODO_RP2350 -DNDEBUG -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -c "$f" -o "$obj"
  cppobjects="$cppobjects $obj"
done
arm-none-eabi-g++ -flto -mcpu=cortex-m33 -mthumb -mfloat-abi=softfp -nostdlib -Wl,--gc-sections,--emit-relocs,-Map=build/c64.map -T tools/module_v2.ld build/emulator.o build/runtime_support.o build/push_presenter.o $cppobjects -lgcc -lc -lm -lgcc -o build/c64.elf
arm-none-eabi-size build/c64.elf
python3 tools/pack_core.py
arm-none-eabi-gcc $common -Ibuild -c src/bootstrap.c -o build/bootstrap.o
arm-none-eabi-gcc -mcpu=cortex-m33 -mthumb -c build/core_payload.S -o build/core_payload.o
arm-none-eabi-gcc -flto -mcpu=cortex-m33 -mthumb -nostdlib -Wl,--no-check-sections,--gc-sections,--emit-relocs,-Map=build/bootstrap.map -T build/bootstrap.ld build/bootstrap.o build/core_payload.o -lgcc -o build/bootstrap.elf
python3 tools/package.py build/bootstrap.elf build/C64.APC --extended
python3 tools/build_client.py
"$PASMO" client/client.asm build/client.bin build/client.sym
"$PASMO" client/cart.asm build/cart.bin build/cart.sym
python3 tools/package_cart.py
