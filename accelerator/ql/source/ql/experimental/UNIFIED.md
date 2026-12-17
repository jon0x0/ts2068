# One QL cartridge: automatic display selection and manual switching

**Update:** [Smart Fit](../../docs/SMART_FIT.md) is now the default; the
centre-sampling description below documents its fallback policy.

**Cursor/Fit correction:** Fit now samples source-row centres instead of merging
neighbouring rows. A 10-row block scales to 7 or 8 rows without colour bleeding
into adjacent text. Replace the QLALL cartridge pair; no UF2 change is needed.

Use **QLALL.DCK + QLALL.APC** for every display configuration. There is one
emulator binary, not separate ECM and PicoVideo editions. Copy the matching pair
from cartridges/ to the PICOCART drive and select QLALL through the normal menu.
The previous packages are preserved separately.

## Startup and controls

The startup preference is picture capability:

1. PicoVideo 512x192 byte-colour mode 9, if page-selector readback indicates support.
2. PicoVideo 512x192 attribute mode 7, if the board's identification/version
   readback identifies a supported PicoVideo feature profile.
3. Native TS2068 ECM colour otherwise, including absent/unknown boards.

Native 512x192 monochrome is also selectable. A higher-ranked mode is not
necessarily faster: mode 9 uploads 98304 bytes for a complete image, whereas the
bitmap modes use the bounded PUSH presenter and dirty history. Choose a faster
mode manually when responsiveness is more useful than individual pixel colours.

Hold **Caps Shift + Symbol Shift**, then tap:

| Key | Action |
|---|---|
| M | Cycle ECM -> highres mono -> PicoVideo mode 7 -> mode 9 -> ECM |
| A | Return to the startup automatic choice |
| V | Toggle Fit / Viewport |
| 7 / 6 | Scroll viewport up / down 8 lines |
| 5 / 8 | Jump to top / bottom |
| Space | Exit to TS2068 BASIC |

Mode 9 is skipped if its startup probe fails. Mode 7 remains manually selectable
for older/custom boards whose identity cannot be recognized; automatic selection
uses the safe ECM fallback on those boards. No guest CPU reset or ROM reload is
needed for any view/backend change. Fit/viewport state survives mode switches
within the run. There is no power-cycle preference saving.

Fit centre-samples 256 QL rows into 192 without combining their colours; Viewport shows
192 unscaled rows with offset 0..64. ECM still reduces the 512-pixel guest width
to 256. Mode 7 has two colours per 8x8 cell; mode 9 can represent every base QL
colour per pixel. See source/ql/experimental/VIEWS.md for conversion, page upload,
port behaviour and other details shared with the previous selectable-view build.

## Firmware and detection

**No new PicoCart UF2 is needed if v2.6 General Presenter is installed.** The
identical tested v2.6 UF2 is included for earlier installations. The normal
PicoCart menu remains available; this is not a PicoVideo firmware update.
Mode 9 requires the documented compatible VGA/HDMI interface. No new display
hardware capability is created by the cartridge.

For mode 7, the official PicoVideo demonstration reads back the selected 0x7F
register at BF3B, then reads a BCD version at FF3B. This build recognizes BCD
versions 4.6..7.9 (minor nibble decimal); older/unknown readback falls back to ECM.
Mode 9 selection independently checks that both page registers 0x50/0x51 return
0 or 1. These are startup capability/profile checks, not a guarantee about all
custom boards or future firmware. A returns to that startup choice; it does not
perform hotplug discovery or overwrite the saved host video registers.
Source URLs and downloaded-document hashes are in
source/references/picovideo-autodetect-source.json and picovideo-mode9-source.json.
Official documentation: https://github.com/timex-sinclair-projects/PicoVideo.

The common E0-E3 mode 9 path avoids requiring an HDMI-only memory window. It is
slower than bitmap PUSH, and can cause TS2068 speaker/MIC activity while uploading;
FE is restored after each strip. Hardware testing remains pending.

## Verification and build

Assembled Z80 control tests cover automatic selection for absent, recognized old,
modern and unknown boards, return-to-Auto, manual cycling, unavailable-mode-9
skipping, Fit/Viewport, clamps, debouncing, complete page upload and restoration.
Combined Z80/ARM tests use the exact same DCK/APC/client hashes under absent,
legacy-mode-7 and modern-mode-9 profiles, boot the JS ROM, type F2 and PRINT 2+2,
and check its printed 4. The modern profile starts in mode 9, manually changes
modes, scrolls/jumps and returns to Fit/mode 7; its actual guest mode 9 page is
also checked. This models hardware interfaces, not physical VGA/HDMI scanout.

PicoCart firmware is unchanged. The corrected module uses 190704 / 212992 bytes;
APC: 4940 bytes. Sampling can omit fine one-row details, but does not expand edges
by merging them. A sanitizer regression checks all 247 alignments of a 10-row
cursor over coloured paper: each result has exactly 7 or 8 cursor rows. No media/software
loader or disk support is added by this consolidation.

With BUILD.md's tools, the v2.6 firmware artifacts and a locally supplied
48 KiB JS ROM at build/js.rom:

```sh
bash tools/build_ql_unified.sh
python tools/test_ql_unified_controls.py
python tools/test_ql.py --unified
python tools/test_ql.py --unified7
python tools/test_ql.py --unified9
```

The three test flags select simulated hardware profiles, not different cartridges.
DCKs contain the locally supplied guest ROM; code licences do not grant ROM rights.
