# QL storage emulator experimental package

Copy cartridges/QL2068.DCK and cartridges/QL2068.APC together to PICOCART. Copy the QL folder into the root of PICOCART. Select QL2068 in the normal cartridge menu.

This uses the same PicoCart v2.7 UF2 as the generic storage/module-PUSH package. If v2.7 is already installed, replace only the DCK/APC pair and add the media files. Otherwise flash the included firmware/PicoCart_IO_PUSH_2.7_Experimental.uf2. No PicoVideo firmware update is included.

Eject PICOCART in the PC operating system before opening storage in the emulator. The generic storage service refuses access while USB owns the filesystem. It holds an exclusive lease while images are mounted. Eject both images and leave the browser, or exit the emulator normally, before returning the volume to the PC.

## Mounting and using media

Press Caps Shift + Symbol Shift + D to pause the QL and open the media browser. It starts in /QL.

- 6: next entry; 7: previous entry.
- The bright yellow row is the selected entry; Enter opens/mounts that entry.
- Mounted paths above it are numbered 1 and 2; browsing does not change a mount.
- Enter: open a folder or mount the selected .MDV in the target drive.
- 1 / 2: choose MDV1 / MDV2 as target.
- E: flush and eject the target drive.
- B: parent folder; Q: resume the QL.

DEMO.MDV contains an original BASIC boot program. Mount it in MDV1 before pressing Caps Shift + 2 (QL F2) at the QL startup prompt. Alternatively, mount it after startup and type `LRUN "mdv1_boot"`. It prints QL STORAGE OK.

Guest commands include `DIR mdv1_`, `SAVE "mdv1_saved"`, and `LRUN "mdv1_saved"`. BLANK.MDV is a zero-filled cartridge image: mount it in MDV2, then type `FORMAT mdv2_work` before saving files on it. Formatting destroys that image's contents. Copy BLANK.MDV on the PC to create more cartridges. The QL reports approximately 252/253 sectors after formatting, matching the emulated tape splice.

This release supports read/write QLAY .MDV images (686-byte records), two drives, boot, directory access, LOAD/LRUN, SAVE and FORMAT through the stock QL ROM. It does not implement .WIN, floppy .IMG, ZIP mounting, or a host-directory QDOS driver. Extract software into compatible MDV images on the PC first. Existing images must be writable; the browser does not create or resize image files.

The emulator flushes changed records and flushes/closes on eject and normal exit. If a storage operation fails, it stops guest execution and retains the dirty cache for a retry; return to the browser and retry flush/eject. Do not unplug power during writes. Updates are not transactional and there is no journal or automatic backup.

## Display and keyboard

The same client supports ECM without PicoVideo, 512x192 monochrome, PicoVideo 512x192x16 with 8x8 color blocks, and the forthcoming 512x192x256 interface. Detected PicoVideo now defaults to Mode 7 (512x192 with 8x8 color attributes), including mode9-capable boards. Without PicoVideo it defaults to ECM. Mode 9 remains selectable manually. Caps Shift + Symbol Shift + M cycles available modes, A returns to Auto, V switches Fit/Viewport, 7/6 scroll the viewport, and 5/8 jump top/bottom. Space exits. The centre-sampled Fit scaler is retained. High-resolution mono now uses solid black/white pixels instead of dotted shading for improved text contrast.

Caps Shift + 0 deletes the character before the cursor. Symbol Shift + 0 types underscore (`_`). Caps Shift + 9 sends Escape.

## Validation

The package includes evidence for stock-ROM boot from MDV on the actual ARM firmware/module model; native CPU + real FatFs tests for SAVE, flush/eject/remount, LRUN, FORMAT and MDV2; a Z80 browser interaction test; and integrated cartridge display checks for ECM and both PicoVideo capability profiles. Physical PicoCart/PicoVideo operation remains to be tested. Timing is functional emulation, not cycle-accurate 68008 timing. No speed claim is made from these tests.

All QL-specific tape and drive code is in the loadable APC. The firmware storage service remains generic, with no QL special cases. Legacy PUSH demo compatibility is unchanged because the firmware is byte-identical to v2.7.

See docs/ql-storage.md for the developer protocol and build instructions.

## Performance update

The Mode 7 converter uses per-cell color masks and packs complete bitmap bytes. QL mode-4 rows decode each source byte once per eight pixels. Output is checked against the earlier converter. The QL APC now uses a 2048-byte PUSH page buffer, reducing page submissions on changing screens. The CPU execution budget per display frame is unchanged: increased display FPS is not obtained by running fewer guest instructions. No hardware FPS guarantee is inferred from the ARM model.

Explicit DIR mdv1_ and manual LRUN mdv1_boot pass in the native CPU/FatFs test. The recorded DIR clock count includes simulated typing and is not a disk-only latency measurement. A separate QuELite diagnostic reached RAM execution but did not remain stable in the native model; this is not recorded as a compatibility pass. The user's physical-board observation establishes that it runs there; long-run compatibility still needs hardware testing.

The final ARM-model benchmark uses 8,929,295 cycles versus10,523,634 before (about59.5 ms versus70.2 ms at150MHz), with identical bitmap and attribute hashes. This is a15.15% reduction in the measured render-call cost, not an overall emulator FPS figure.

## Q-emulator Mdump images

A .MDV extension does not identify the internal format. Images beginning with
`Mdv*Dump` require conversion to QLAY before this emulator can mount them:

```
python tools/convert_mdump.py input.mdv output.mdv
```

The converter supports simple Mdump 1/2 layouts, preserves sector order, payloads
and stored Mdump2 data checksums, and rejects extensions/remapping. It creates a
new file and refuses to overwrite an existing destination. Format reference:
https://sinclairql.net/djw/docs/formats/MDV%20image%20file%20formats.pdf

For the user's QLChess image, mount the converted CHESS.MDV in MDV2 and use
`LRUN "mdv2_chess"`. Its boot program rejects a master cartridge in MDV1. At its prompts, choose N
to skip making another backup, then Space to confirm the cartridge. A native
ROM/filesystem test reached the chessboard and YOUR MOVE prompt.
The original QLChess.mdv is preserved. Image contents are not bundled with source.

## Audio, joystick and fast display update

See [current controls and limitations](QL_AUDIO_JOYSTICK_SPEED.md). Left joystick
is CTL1 by default, AY basic BEEP sound is enabled, and Caps+Symbol+T toggles
frameskip. These cartridge changes work with the installed v2.10 firmware.
