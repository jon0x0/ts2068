# QL2068 fast-storage update, PicoCart v2.9

This package targets slow DIR and image loading. Install BOTH firmware/PicoCart_Fast_Storage_2.9_Experimental.uf2 and the cartridges/QL2068.DCK + QL2068.APC pair. Keep your existing /QL directory and quelite.mdv. Do not overwrite an MDV containing saved work with the optional BLANK.MDV sample.

Exit the emulator normally before updating. Use PicoCart's usual BOOTSEL procedure to copy the UF2 to its boot drive, allow restart, then copy the cartridge pair onto PICOCART. Safely eject PICOCART on the PC before using emulator storage. Select QL2068 in the normal menu.

Caps Shift + Symbol Shift + D opens storage.1/2 chooses the drive,6/7 changes the entry, Enter mounts/opens, E flushes/ejects, B goes up a folder, Q resumes. Caps Shift +2 sends QL F2. Mounting an image after startup lets you use DIR mdv1_ and LRUN "mdv1_boot" without an automatic boot during initialization.

## Changes

The generic storage service now retains its mounted FAT volume and one open file while the emulator has the exclusive lease. It no longer remounts, opens, walks the FAT chain and closes for every 512-byte read. Directory operations suspend the physical file without invalidating its logical handle. A mount epoch detects loader remounts. Every write still synchronizes the file and flash cache before returning; flush/eject and USB ownership rules remain in force.

The QL APC conservatively skips the remaining payload of an unwanted tape record only when no status/track access has occurred for 18000 guest clocks, the preceding gap interrupt has been serviced, and the CPU is outside a disk interrupt handler. Header reads, actual data transfers, inter-record gaps, FORMAT and writes keep their existing timing. A motor left running by guest software is not accelerated. The v2.8 CPU bus-contention crash correction is retained unchanged.

On the same QuELite image, native DIR search work fell from 110927156 to 38299272 guest clocks (14.8 to 5.1 guest seconds), and disk-sector read requests fell from 5828 to 694. These are backend/native measurements, not promises of physical end-to-end latency. The ARM before/after reports measure ENTER through motor idle, exclude simulated typing, and exclude Z80 display transfer/conversion. The ARM backend benchmark fell from 15.3 to 5.9 seconds (about 2.6x faster), with matching directory output. Hardware measurements are still needed.

## Validation

Evidence includes the real QuELite directory benchmark, generic storage sanitizers including remount and retained-handle cases, QL boot/DIR/LOAD/SAVE/FORMAT checks, the QuELite long run through the closing screen, ARM I/O lifecycle checks, diagnostics, display/keyboard regressions and original Terrain/VU-3D/Fireplace PUSH compatibility. The original demos need no replacement cartridge files.

All display modes and shortcuts remain. Detected PicoVideo defaults to 512x192 Mode 7 with 8x8 color blocks; absent PicoVideo defaults to ECM. Caps Shift + Symbol Shift + M cycles modes, A selects Auto, V changes Fit/Viewport,7/6 scroll and5/8 jump top/bottom. Caps Shift +0 deletes, Symbol Shift +0 types underscore, Caps Shift +9 sends Escape; Caps Shift + Symbol Shift + Space exits.

Only QLAY MDV images are supported. No WIN/IMG/ZIP format support is added. No hardware was flashed by these tests. The previous v2.8 archive is preserved for rollback; use its matching UF2 and cartridge pair together.

Build: bash tools/build_fast_storage_runtime.sh and bash tools/build_ql_storage.sh. Generic API details are in docs/storage-and-module-push.md. Private QuELite fixtures require your original image and tools/make_quelite_fixture.py.
