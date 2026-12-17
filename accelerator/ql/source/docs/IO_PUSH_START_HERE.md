# PicoCart generic storage + module-owned PUSH experiment

Flash firmware/PicoCart_IO_PUSH_2.7_Experimental.uf2 to install the new optional
services. The normal PicoCart menu stays available. **Existing Terrain, VU-3D and
Fireplace DCK/APC files do not need replacement or rebuilding.** Legacy command 11
and its resident compiler remain supported. Compatibility tests compare the
original demo code streams and execute their generated Z80 output.

Copy cartridges/QLMP.DCK and cartridges/QLMP.APC together to PICOCART, then select
QLMP in the menu. This single client auto-selects its output and keeps the existing
Caps Shift + Symbol Shift shortcuts: M cycles modes, A returns to Auto, V toggles
Fit/Viewport, 7/6 scroll and 5/8 jump top/bottom. Space exits. Caps Shift + 2 sends
QL F2. The corrected centre-sampled Fit scaler remains in use.

QLMP requires v2.7; older QLALL and demo pairs can remain on the drive. There is
no PicoVideo firmware change in this package. Mode 9 still requires a compatible
video-board interface and remains physically untested here.

The QL APC now supplies its own optimized PUSH compiler. Future changes to that
compiler can be installed as an APC update. Storage is a reusable optional ACX
service for any emulator: directory listing/stat, bounded file reads/writes,
flush and explicit filesystem ownership. **This does not yet provide QL disk
emulation or a QL media browser.** The guest media adapter is a separate next step.

For storage-enabled modules, copy data into /QL, /C64 or other module-chosen
folders, then eject PICOCART on the PC before the module claims storage. The
service returns busy while the PC owns the filesystem. While claimed, host USB
filesystem access is excluded; release/unload flushes and ends the lease. QLMP
currently demonstrates module PUSH and does not claim storage itself.

The archive contains source, interface headers, a headless IOPROBE module,
MEMTEST/RSCHECK, checksum-bound evidence and the previous v2.6 UF2 for rollback.
Use an older QLALL pair with that rollback firmware, not QLMP. Original demo
packages and previous QL archives are preserved separately.

See docs/storage-and-module-push.md for the complete implemented contract, limits,
compatibility evidence and remaining physical-test scope. No physical device was
flashed by these tests.

## Build/check

With BUILD.md's tools and your own 48 KiB JS QL ROM at build/js.rom:

```sh
bash tools/build_io_push_runtime.sh
bash tools/build_arm_runner.sh
bash tools/build_ql_module_push.sh
bash tools/build_io_probe.sh
bash tools/test_storage.sh
python3 runtime/tests/test_io_push.py
python tools/test_legacy_push.py
python tools/test_ql.py --module
python tools/test_ql.py --module7
python tools/test_ql.py --module9
```

ARM runner and native tests run in Linux/WSL. Combined launchers run from Windows.
Legacy-demo comparison uses the original megabank/build artifacts in the sibling
project; archived stream captures can be replayed with the Z80 checker. Those
applications are unchanged. Guest ROM rights are separate from code licences.
