# QL storage implementation

`ql/media.inc` implements the QL/ZX8302 microdrive adapter using ACX_STORAGE v1. The runtime handles files, FAT ownership and bounded I/O; it does not decode QL media. Two drive paths share one generic file handle and one 686-byte dirty record cache. Switching records flushes the old record; I/O requests are split into 512 + 174 bytes. The adapter detects read gaps, synchronizes two track reads, implements the microdrive control shift register, formats sector records and preserves the tape splice. Status polling adds wait time required by the stock ROM's 68008 polling loops when running the 68000 instruction core.

App commands (packet byte 1):

| Command | Arguments from byte 2 | Result |
|---|---|---|
|22 list|LE16 cursor|signed result at frame64, next cursor68, flags72, bytes76, name80 (96 bytes)|
|23 mount|drive 0/1|mount last listed entry, signed result64|
|24 eject|0/1 or 2 for both|flush/close, signed result64|
|25 status|none|result64, I/O error68, mounted72/73, lease74, selected75, offset76, paths80/176|
|26 flush|none|retry dirty write and clear I/O error on success|
|27 folder|NUL-terminated path, at most59 characters|set listing folder; default /QL|

Drive paths are limited by generic storage's 95-character full path limit. Images must be nonzero, divisible by686, and no larger than2MiB. Mounting an unsupported image fails without replacing the previous slot. Mounting the same listed path in both writable drives is refused. Eject/mount during an active write is refused. A browser visit invalidates display history, so resuming produces a complete redraw. It clears the guest keyboard matrix before resuming.

Build using BUILD.md's dependencies and your own JS ROM at build/js.rom:

```sh
python3 tools/make_ql_media_fixture.py
bash tools/build_ql_storage.sh
bash tools/test_ql_media_native.sh
python3 runtime/tests/test_ql_media_boot.py
```

Windows browser and full cartridge tests:

```powershell
python tools/test_ql_media_client.py
python tools/test_ql.py --storage
python tools/test_ql.py --storage7
python tools/test_ql.py --storage9
python tools/package_ql_storage.py
```

The ARM mailbox Python test runs under WSL. The three full cartridge tests can run on Windows using WSL for their ARM runner. Sanitizer variant: set QL_MEDIA_CFLAGS to `-O1 -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie` and QL_MEDIA_LOG to a separate log before running the native test. CPU core arithmetic uses -fwrapv, matching existing core assumptions.

No SRAM expansion or firmware update beyond v2.7 is required. This build uses 212511 of the 212992-byte module memory budget (481 bytes remaining); its module-owned PUSH output buffer is2048 bytes. Earlier QLMP and legacy demo pairs remain separate and usable.

Monochrome text fix: QL_HIRES now maps every nonblack QL pixel to a solid monochrome pixel, removing the 4x4 luminance dither. The native regression compares all 512x192 output bits against RGB source pixels in both Fit and Viewport. Color distinctions among nonblack colors are intentionally lost in this backend.

Automatic video selection now uses Mode 7 on detected V4 PicoVideo (and later), ECM when absent. Mode 9 stays available through M. The previous 4.6 minimum detector rejected older V4 boards; selected-register readback and a valid BCD firmware version are still required.

Version 2.9 adds guarded fast skips of unwanted read-only tape payloads. CPU bus timing and inter-record gaps are retained. Generic storage now retains the physical FatFs file during its exclusive lease; see storage-and-module-push.md and QL2068_FAST_STORAGE_START_HERE.md.
