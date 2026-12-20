#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
PASMO=${PASMO:-../PasmoAssembler/pasmo-0.5.5/pasmo}
if [ "${1:-}" = --bank-repro ]; then
 mkdir -p build/vu3d-v01
 "$PASMO" tests/fixtures/vu3d_bridge_v01.asm build/vu3d-v01/bridge.bin build/vu3d-v01/bridge.sym
 exit
fi
"$PASMO" host/vu3d_controls.asm build/vu3d-controls.bin build/vu3d-controls.sym
python3 -c "from pathlib import Path;import sys;sys.path.insert(0,'tools');from tapio import symbols;p=Path('build/vu3d-controls.bin');assert p.stat().st_size<0xf0;s=symbols('build/vu3d-controls.sym');Path('build/vu3d-controls.inc').write_text('controls_length EQU '+str(p.stat().st_size)+'\n'+''.join(k+' EQU '+str(s[k])+'\n' for k in ['quality','quality_keys','style_hint','print_handler','rotation_fix','view_mode_ptr','camera_release']))"
"$PASMO" host/vu3d_gray.asm build/vu3d-gray.bin build/vu3d-gray.sym
python3 -c "from pathlib import Path;import sys;sys.path.insert(0,'tools');from tapio import symbols;p=Path('build/vu3d-gray.bin');assert p.stat().st_size<0x1200;s=symbols('build/vu3d-gray.sym');Path('build/vu3d-gray.inc').write_text('gray_length EQU '+str(p.stat().st_size)+'\ngray_capability EQU '+str(s['gray_capable'])+'\n')"
"$PASMO" host/vu3d_accel.asm build/vu3d-bridge.bin build/vu3d-bridge.sym
bash tools/build_module_v2.sh modules/vu3d_accel.c build/vu3d-native
python3 tools/build_vu3d_accel.py
gcc -std=c11 -O2 -Ifirmware tests/vu3d_desktop_worker.c -lm -o build/vu3d-desktop-worker
if [ -f build/vu3d-current-compiled.inc ]; then
 gcc -std=c11 -O2 -DVU3D_CPU_FAST -Ifirmware tests/vu3d_desktop_worker.c -lm -o build/vu3d-desktop-worker-current
fi
if [ "${1:-}" = --firmware ]; then
 CMAKE=${CMAKE:-$PWD/build/python-tools/cmake/data/bin/cmake}
 "$CMAKE" -S firmware/picocart -B build/picocart -DPICOCART_VERSION=accelerator-runtime-2.1
 "$CMAKE" --build build/picocart -j4
 python3 tools/uf2.py --source build/picocart/romemu.bin --output build/picocart-runtime-v2.1.uf2 --limit 0x80000
fi
if [ "${1:-}" = --test ]; then
 gcc -std=c11 -O1 -g -no-pie -fsanitize=address,undefined -Ifirmware tests/test_vu3d_renderer.c -lm -o build/test_vu3d_renderer
 ASAN_OPTIONS=detect_leaks=0:handle_segv=0:abort_on_error=1 timeout 10s build/test_vu3d_renderer
 gcc -std=c11 -O1 -g -no-pie -fsanitize=address,undefined -Ifirmware -Ifirmware/picocart tests/test_mailbox_packets.c firmware/picocart/coprocessor_cart.c -o build/test_mailbox_packets
 ASAN_OPTIONS=detect_leaks=0:handle_segv=0:abort_on_error=1 timeout 10s build/test_mailbox_packets
 gcc -std=c11 -O2 tests/test_compiled_frame.c -o build/test_compiled_frame
 build/test_compiled_frame
 gcc -std=c11 -O1 -g -no-pie -fsanitize=address,undefined -DCP_DESKTOP -DCP_DEVICE_TARGET=1 -Ifirmware firmware/coprocessor.c tests/test_module_v2.c -lm -o build/test_vu3d_module
 ASAN_OPTIONS=detect_leaks=0:handle_segv=0:abort_on_error=1 timeout 10s build/test_vu3d_module 'build/VU-3D-PicoCartAccel.apc'
fi
