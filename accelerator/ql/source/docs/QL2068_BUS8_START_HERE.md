# QL2068 / PicoCart v2.8: QuELite stability fix

This update fixes the reproduced QuELite failure where execution stops after several scenes and patterned graphics replace the program. It requires BOTH the v2.8 UF2 and the supplied QL2068.DCK/APC pair. The normal PicoCart menu and legacy accelerator transport remain available.

## Install

1. Exit the emulator normally to flush writes. Keep a backup of your working MDV images.
2. Put PicoCart into its usual BOOTSEL update mode and copy firmware/PicoCart_68008_Bus_2.8_Experimental.uf2 onto the boot drive. Allow it to restart.
3. Copy cartridges/QL2068.DCK and cartridges/QL2068.APC together to PICOCART. Keep your existing /QL folder and quelite.mdv. The included demo/blank MDVs are optional; do not overwrite an image containing your saved work with BLANK.MDV.
4. Safely eject PICOCART in the PC operating system, launch QL2068, then press Caps Shift + Symbol Shift + D. Select MDV1 with1, select quelite.mdv with6/7, Enter to mount, Q to resume. At the QL startup prompt, Caps Shift +2 sends F2. At BASIC, use LRUN "mdv1_boot".

## What changed

The resident core previously used 68000 timing while presenting a 68008 QL. The failing scene completed too many animation updates before its vertical-blank timer expired. It read beyond its animation table and wrote patterned graphics over executable RAM. The scene decompressor itself produced the correct bytes when tested against the independent QLRun core.

The v2.8 core accounts for two byte transfers per word and the ZX8301's shared RAM/display bus slots. Register-only accesses do not incur memory waits. This is a functional timing model, not a claim of full cycle-exact68008 emulation. Artificial blanket CPU slowdown was tested and rejected; it did not reliably solve the failure.

The tape adapter also no longer advances a logical record both on elapsed time and on each transmitted byte. That double advancement caused FORMAT records to drift under the slower guest bus timing. The updated APC retains correct formatting and writes.

The optional CPU-service layout, ABI2 transport, generic storage API and module-owned PUSH protocol remain unchanged. Terrain, VU-3D and Fireplace do not need new cartridges. Existing Mode 7 conversion optimizations and the 2 KB PUSH buffer remain. This update prioritizes correctness; no hardware FPS improvement is claimed from the timing change.

## Controls

Detected V4 PicoVideo and later default to 512x192 Mode 7 with 8x8 color attributes. No PicoVideo defaults to ECM. Caps Shift + Symbol Shift + M cycles modes, A returns to Auto, V changes Fit/Viewport, 7/6 scroll, 5/8 jump top/bottom, D opens storage, and Space exits. Mode 9 remains selectable manually. Caps Shift +0 deletes the previous character, Symbol Shift +0 gives underscore, and Caps Shift +9 sends Escape.

In the media browser:6/7 next/previous,1/2 target drive, Enter mount/open, E flush/eject, B parent, Q resume.

## Validation and limits

The package contains checksum-bound evidence for the native long-run QuELite test and the actual ARM firmware/module test, along with directory/manual-load, SAVE, eject/remount, FORMAT/MDV2, display, memory/runtime services and original legacy PUSH checks. Physical PicoCart/PicoVideo testing is still required.

The storage tests time key presses in guest milliseconds; instruction-count-based holds had caused artificial key repeat after the timing change. Their DIR timing includes simulated typing and is not a standalone disk benchmark.

Only QLAY .MDV cartridges are supported. No WIN/IMG/ZIP mounting is added. The user's QuELite image and the standalone QL system ROM are not included as media files. Previous release archives remain separate. The rollback folder contains the v2.7 UF2; use the previous QL2068 package as a complete rollback pair if needed.

Build the firmware with bash tools/build_bus8_runtime.sh and the cartridge with bash tools/build_ql_storage.sh using BUILD.md's dependencies. See docs/ql-68008-bus.md for test commands and implementation limits.
