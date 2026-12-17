# QL Smart Fit

Smart Fit is the default at boot for the shared selectable-view client. Like
C64 Smart Fit, it first removes uniform background rows from the top and bottom
instead of deleting scanlines from text. The QL needs 64 rows removed to fit its
256-row screen into the host's 192 rows. It prefers 32 per edge, shifting the
crop as needed without removing content. If fewer than 64 safe edge rows exist,
it uses the previous centre-sampled full-screen Fit. There is no row blending.

The JS ROM boot screen crops 60 blank rows above and four below. Every pixel row
of F1 Monitor / F2 TV and the copyright line survives. This applies to native
ECM, native high resolution, PicoVideo mode 7 and mode 9. Existing horizontal
resolution and colour limitations remain. No firmware update is needed.

Caps Shift + Symbol Shift + V toggles Smart Fit / Viewport. Scroll and jump
shortcuts still select the explicit viewport; the remembered offset is retained.
The existing automatic backend selection remains unchanged.

## Install

Rebuilt pairs are in build/smartfit:

- QL2068.DCK + QL2068.APC: current storage-enabled cartridge.
- QLMP.DCK + QLMP.APC: module PUSH cartridge.
- QLALL.DCK + QLALL.APC: unified v2.6 presenter cartridge.

Replace both files of the pair you use on PICOCART. Keep your current matching
PicoCart firmware. DCKs include the locally supplied ROM.

## Verification

The native AddressSanitizer/UndefinedBehaviorSanitizer suite compares the real
ROM boot output pixel-for-pixel with an unscaled crop, and checks full-screen
fallback, RGB9 strips, legacy Fit policies and cursor geometry. Assembled Z80
checks cover the default/toggle, scroll bounds, mode changes and restoration.
The combined ARM/Z80 storage-cartridge test also passed 100 frames and 9,330
mailbox exchanges, booted with F2 and verified the printed result of PRINT 2+2.
Physical display testing remains pending.

Build with tools/build_ql_unified.sh, tools/build_ql_module_push.sh and
tools/build_ql_storage.sh. Run tools/test_ql_views_native.sh and
python tools/test_ql_unified_controls.py. Policy 3 selects Smart Fit; policies
0 (viewport), 1 (floor) and 2 (centre) retain their previous behavior.
