# QL video backends

Both PicoVideo colour paths are targets for QL2068. The selectable-view clients now implement modes 7 and 9; see
[installation and controls](../ql/experimental/VIEWS.md). Mode 9 uses the documented
pixel-port/page interface and remains physically untested in this project. The existing monochrome boot ZIP remains
the fallback. These backends use the existing ABI-2 transport and do not
require a new accelerator ABI.

| Backend | Output | Main compromise |
|---|---|---|
| PicoVideo mode 7 | 512x192 bitmap, ink/paper per 8x8 cell | Approximate cells containing more than two colours |
| PicoVideo mode 9 | 512x192, one GGGRRRBB byte per pixel | Much greater host-to-video transfer cost |
| Native TS2068 mode 2 (standard) | 256x192, 8x1 colour attributes | Half horizontal resolution; approximate multi-colour cells |
| Native TS2068 mode 6 (archived) | 512x192 monochrome | Dither guest colours |

Mode 9 preserves the QL's individual pixel colours: its 256-colour space
can represent all eight base QL colours. All backends must offer the same
choice of fitting 256 guest rows to 192 output rows or viewing a 192-row
viewport. This scaling choice is independent of the colour backend.

## Shared rendering and scheduling

Use one guest-pixel decoder for QL modes 4/8, screen selection and flash.
Run the guest in bounded calls, then keep its state unchanged while emitting
a complete display update. Process keyboard input between updates, but defer
guest execution until the snapshot is complete. Never allocate a second
98304-byte framebuffer in the PicoCart module: the selectable-view module has
21632 bytes left in its arena. Convert bounded regions directly from guest RAM.

Keep render format selection separate from emulator reset and ROM upload.
Changing display backend must retain guest CPU, RAM and keyboard state.

## Mode 7 path

For each output 8x8 cell, choose a deterministic ink/paper pair minimizing
pixel colour error and generate its bitmap. Prefer exact output for cells
with one or two representable colours. Use the same mapping across adjacent
frames when colours tie, to avoid flicker. The initial palette policy must
respect the shared BRIGHT bit of ordinary attributes; ULAplus is a separate
optional policy, not an assumed requirement.

Keep the current two 6144-byte bitmap planes. Supply the two 768-byte
attribute planes separately: 13824 bytes cannot fit the 12288-byte native
output buffer in one call. The Z80 client writes each bitmap and its matching
attributes to DF1/DF2, selects mode 7, and does not run the guest between
bitmap and attribute requests. Cache at most the 1536 attribute bytes plus
small conversion state; check the final linked arena size before packaging.

The live display can show partially copied updates because this legacy path
has no framebuffer page flip. Dirty cell updates reduce traffic but do not
make presentation atomic.

## Mode 9 path

Operation 18 now provides raw, header-free strips of up to 24 rows. The client
uses 16-row, 8192-byte strips and shares the Fit/Viewport policy with every backend.

Use the documented E1/E2/E3 address and E0 pixel ports as the common VGA/HDMI
route. Select the write page with register 51, upload a complete consistent
update, then select the shown page with register 50. A page selector write
requests presentation at the next frame; it is not a completion fence.

Track dirty regions separately for both physical pages. A newly selected
back page may be older than the currently displayed page. On initial use,
backend switch, viewport/scaling change or display-mode/flash change, mark
all affected regions dirty on both pages. A page is eligible for display only
after all changes required for that page's guest generation have arrived.

HDMI's memory-window route is an optional optimization. VGA mode 9 does not
provide that window, so do not require registers 52/53 for colour support.
The common even-port route also affects the TS2068 speaker/MIC outputs;
restore FE state after transfers and account for this in audio integration.

## Selection, cost and acceptance

Offer explicit Auto, Mode 7, Mode 9 and Monochrome selection. Auto may use
mode 9 only after supported register readback establishes that interface.
Older mode 7 support needs an explicit user/device profile where it cannot
be probed reliably. Preserve and restore video control/page state when
switching backends or leaving the emulator.

At the idealized 168000-byte/s OTIR data rate, a full mode 9 image needs
about 585 ms, before other overhead. Mode 7 moves 13824 bytes versus mode 9's
98304 bytes: about seven times less data. These figures are budgeting
estimates, not measured emulator frame rates; mode 7 uses memory copies
and requires its own measurement. Prefer dirty updates and choose a measured
refresh cadence independently of guest execution speed.

Acceptance tests must cover exact two-colour cells and multi-colour
approximation in mode 7; all eight guest colours, region edges, both pages
and stale back-page recovery in mode 9; keyboard/boot/PRINT on both;
viewport/fit/flash changes; and return to the host display. Record physical
results separately for VGA and HDMI. Keep the known-good monochrome boot
pair unchanged until each replacement has passed its tests.

Interface references:
[mode 7](https://github.com/timex-sinclair-projects/PicoVideo/blob/main/docs/features.md),
[mode 9](https://github.com/timex-sinclair-projects/PicoVideo/blob/main/docs/mode9.md).
