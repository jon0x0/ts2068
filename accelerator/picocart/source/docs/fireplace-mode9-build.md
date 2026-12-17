# Fireplace Sim 256 source

This is the additional mode-9 application for OpenSpand HDMI (the next
PicoVideo prototype) and compatible VGA PicoVideo. See docs/fireplace-mode9.md
for firmware, installation, keyboard commands and parameters.

Build on Linux/WSL with Python 3 + Pillow (`python3 -m pip install Pillow`),
GNU Arm Embedded GCC/binutils (`arm-none-eabi-gcc`, `arm-none-eabi-ld`) and
Pasmo. From this source directory, set PASMO to your assembler's absolute path:

    PASMO=/absolute/path/to/pasmo bash tools/build_fire_mode9.sh

The build creates build/Fireplace Sim 256.dck and the matching APC. No old
application build is needed. The original photo and both digitized layers are
included; artwork expansion happens on scene selection, not each animation frame.

Native tests: `gcc -O2 -Ifirmware tests/test_fire_mode9.c -o build/test-fire9`
then `./build/test-fire9` (run from this directory). Z80 tests additionally
use an adjacent TSRun checkout (https://github.com/josef-jelinek/TSRun).
The ARM timing test needs the QLEmu2068 v2.10 runner/firmware
at the paths documented in tests/test_fire_mode9_arm.py. Those external
test environments are not required to build or install the cartridge.

The browser ECM viewer does not decode mode-9 drawing packets yet.
