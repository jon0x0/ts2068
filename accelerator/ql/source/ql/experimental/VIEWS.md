# QL selectable views and display backends

**Update:** [Smart Fit](../../docs/SMART_FIT.md) is now the default; the
centre-sampling description below documents its fallback policy.

## Install

If PicoCart v2.6 General Presenter is installed, **no new UF2 is needed**. The
identical tested v2.6 UF2 is included for earlier firmware installations. The
normal PicoCart menu remains available. This package does not update PicoVideo.

Copy a matching pair to the PICOCART drive and choose it in the menu:

- QLVW.DCK / QLVW.APC starts in native ECM colour, no PicoVideo required.
- QLVW7.DCK / QLVW7.APC starts in PicoVideo 512x192 attribute colour (mode 7).

Both clients can switch to every supported backend during the same QL session.
They start in Fit. Guest CPU/RAM and typed input survive view/backend changes.
Use Caps Shift + 2 for QL F2, then wait for the empty microdrive search and type
PRINT 2+2. The old QLGP/QLGP7 pairs are included as fallbacks.

## Local shortcuts

Hold **Caps Shift + Symbol Shift**, then press:

| Key | Action |
|---|---|
| M | Cycle ECM -> native high resolution -> PicoVideo mode 7 -> mode 9 -> ECM |
| V | Toggle Fit / Viewport |
| 7 (up) | Scroll viewport up 8 lines |
| 6 (down) | Scroll viewport down 8 lines |
| 5 (left) | Jump to top |
| 8 (right) | Jump to bottom |
| Space | Existing exit to TS2068 BASIC |

Shortcuts are consumed locally, including shift modifiers. Release the command
key before repeating; toggles are debounced. Scroll/jump selects Viewport
immediately. Its top row is clamped to 0..64, covering all 256 QL rows with a
192-row window. The previous viewport offset is retained when toggling Fit and
when switching backends, for the current run. There is no automatic cursor
following or saved power-cycle preference in this release.

Fit now shows all 256 lines in 192 using centre sampling. Earlier releases
combined adjacent row colours to preserve strokes, which could smear cursor
boundaries. Centre sampling preserves cursor geometry without mixing rows,
although individual fine details may be omitted. Legacy sampling remains available to older
clients as fit policy 1; the new clients use policy 2. Viewport uses policy 0
and does not reduce vertically. ECM still reduces 512 pixels to 256 horizontally.

## Backends

| Backend | Output | Main tradeoff |
|---|---|---|
| ECM (mode 2) | 256x192 colour, 8x1 attributes | Half QL high-resolution width; colour approximation |
| Native high resolution (mode 6) | 512x192 monochrome | Full width, dithered colour |
| PicoVideo mode 7 | 512x192, 8x8 colour blocks | Two colours per cell; approximate complex cells |
| PicoVideo mode 9 | 512x192 GGGRRRBB byte-colour | All eight base QL colours per pixel; much greater transfer cost |

Mode 7 remains an explicit user selection because old boards cannot always be
identified reliably. Select it only with suitable PicoVideo firmware; it is not
a native TS2068 colour mode. If no PicoVideo is connected, use ECM/high resolution.

Mode 9 is included now and skipped by M unless registers 0x50/0x51 read back as
page selectors (0 or 1). It requires the documented VGA firmware 4.7 interface
or compatible HDMI firmware. The official source is recorded in
references/picovideo-mode9-source.json; see
https://github.com/timex-sinclair-projects/PicoVideo/blob/main/docs/mode9.md.
A failed probe leaves the other modes available. This is a capability check,
not a promise about every untested board revision.

The common E0-E3 pixel-port route works without an HDMI memory window. Twelve
16-row strips form a complete 98304-byte page, with no second full framebuffer
in PicoCart RAM. Guest execution stays frozen between strips. The client selects
the write page, uploads it completely, selects the display page and allows a
50/60Hz page-latch delay before reusing the former front page. This path is much
slower than bitmap PUSH: the ideal full-page port upload alone is about 0.6 s.
No dirty-page optimization is claimed for this initial byte-colour client.
Even pixel ports also drive TS2068 speaker/MIC/border bits; FE is restored after
each strip, but uploads can produce speaker buzz. Hardware behaviour is pending
validation. Known video control/page registers are restored on exit where their
readback was available; the existing TS2068 reset path remains in use.

## Checks

Native address/undefined-behaviour sanitizer tests cover all QL base colours,
all mode 9 strip positions, top/bottom viewport bounds, both Fit policies,
invalid strip ranges and preservation of an otherwise dropped white line.
Actual assembled Z80 tests cover local key consumption/debounce, offset clamps,
all mode transitions, absent-mode-9 skipping, 98304 pixel writes, flip-after-upload,
video-register restoration and exit.

Combined actual Z80 + linked ARM firmware tests boot the real JS ROM, type F2
and PRINT 2+2, and verify the resulting 4 in both initial clients. The PicoVideo
run also cycles through all four modes, transfers a real guest image through the
mode 9 ports, scrolls/jumps the viewport and returns to Fit/mode 7 without reset.
Mode 9 register/page behaviour is modeled from the documented interface, not
physical scanout. Evidence carries artifact hashes. Physical testing is pending.

The module uses 191360 of 212992 arena bytes, leaving 21632; APC size is 5080.
PicoCart firmware/SRAM allocations are unchanged from v2.6. Sound/media remain
unfinished; C64 and other machine emulators are not included by this update.

## Build

Use BUILD.md's dependencies and your own 48 KiB JS ROM at build/js.rom. Build the
v2.6 general firmware first if not already available, then:

```sh
bash tools/build_ql_views.sh
bash tools/test_ql_views_native.sh
python tools/test_ql_view_controls.py
python tools/test_ql.py --views
python tools/test_ql.py --views7
```

The mode-switching run is a functional test, not a steady-state speed benchmark.
The native test runs under WSL/Linux; Windows combined launchers use Node and
launch the ARM firmware worker through WSL. DCKs include the locally supplied ROM;
code licences do not grant rights to guest ROMs.
