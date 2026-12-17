# Shared emulator presentation layer

Status: the reusable compiler is integrated into experimental PicoCart v2.6 via
[mailbox presentation v1](presenter-mailbox.md). QL ECM and Mode 7 clients use the
shared paged runner. The broader device-independent ACX VIDEO contract remains a
proposal; the firmware does not advertise an ACX VIDEO service table. New video
mode/port adapters are separate work. The earlier QL v2.5 package is preserved.

## One interface, several hardware adapters

Emulators expose a source image, source format/stride, palette where applicable,
guest frame number and changed regions. Conversion code produces a selected
endpoint's native bytes. Presentation then uploads bounded batches and optionally
commits a page. Guest CPU cores never contain TS2068 banking or display-copy loops.
Native arcade ports may use the same path or advertised resident drawing commands.

Keep these three decisions separate:

1. Guest image: storage dimensions, visible rectangle, INDEX1/2/4/8 or direct
   colour, stride, palette and orientation. Pixel packing is explicit.
2. Output selection: enumerate actual endpoint modes and choose exact match or
   an explicitly permitted scale, crop, letterbox or attribute conversion.
3. Transport: HOME PUSH for TS2068-compatible bytes; banked/staged PUSH only where
   a verified adapter exposes such windows; video-port uploads, or a future
   direct connection only when implemented and discovered.

An output resolution is not a transport capability. PUSH writes TS2068 memory;
it cannot by itself address all PicoVideo RAM or select an undocumented bank.
Palette writes and mode registers belong to the adapter. The colour ordering and
precision returned by that adapter govern conversion, including mode 9 packing.

## Negotiated presentation contract

Use ACX VIDEO's mode/surface/upload/commit model rather than assigning another
uncoordinated public service ID. A future implementation must report:

- Logical/storage/visible dimensions, visible origin, format, minimum/actual
  stride, orientation, palette size/channel precision and refresh rate.
- Maximum upload bytes, staging-window bounds, supported destination layouts,
  command capacity, per-batch write/time limits and available buffer memory.
- Dirty-rectangle granularity and optional device-resident fill/copy/blit.
- Number of writable/display pages and whether commit can synchronize palettes.
- Whether completion means queued, uploaded or actually displayed. Never claim
  tear-free presentation when a backend can only update a visible single page.

The module can prefer a mode and list allowed fallbacks; the selected result
includes the actual conversion. A 512-pixel guest must not silently become a
256-pixel exact output, and a portrait image must not be rotated twice.

Begin a frame generation, supply a stable source (whole image or converted
strips), palette and dirty rectangles, submit bounded uploads, then commit.
Clip rectangles before native conversion; merge nearby spans when that costs
less than command overhead. Align packed-pixel updates to complete bytes or
reconstruct edge bytes. Attributes require their own dirty regions: changed
colour with unchanged bitmap is still a display change.

Only one generation owns a session's staging/code window. Keep its data stable
until upload acknowledgement, or copy a bounded strip into owned staging storage.
A newer guest frame may replace an unsubmitted generation; never overwrite an
in-flight strip. Retained buffers are optional, not two mandatory full frames.
On an ambiguous failure force a refresh from acknowledged history. After partial
single-page updates, aborting also invalidates history; a fresh frame must repair
the display. Palette changes count even when every pixel index is unchanged.

The following scheduling policy is a target for later endpoint versions. In the
current mailbox implementation the source frame remains locked until all batches
are acknowledged; host input may be polled between batches, but guest RUN calls
are rejected until that generation completes or is aborted.

Keep host transfer time independent of guest simulation time. Limit a batch by
code bytes and bytes written now; use measured Z80 cycle/time estimates in a
future scheduler. Run guest CPU, interrupt and audio work between batches. Drop
presentation frames under load without dropping guest timing or keyboard polling.

## Emulator mappings

These are input requirements and output policies, not claims of current support.

| Workload | Typical source | Presentation policy |
|---|---|---|
| QL | 512x256 mono/4 colour or 256x256 8 colour | Existing ECM or 512x192 attribute conversion; future byte-colour adapter |
| C64 | 320x200 active area, 16-colour palette | Attribute approximation or a verified indexed/byte-colour output; borders separately configurable |
| C128 | VIC-II plus 640x200-class VDC text modes | Enumerate both requirements; explicit reduction/crop if endpoint cannot show 80-column width |
| NES | 256x240, palette-derived pixels | Indexed source and explicit vertical fit/crop; raster effects rendered into pixels when needed |
| Mac 512K | 512x342 mono | 1-bit source; explicit vertical viewport/scale, strip uploads |
| Williams landscape | 304x256 INDEX4 canvas, 292x240 visible | Requested future mode, negotiated visible origin |
| Williams portrait | 256x304 INDEX4 canvas, 240x292 visible | Requested native portrait or one declared rotation |

Both Williams canvases occupy 38912 bytes, beyond the current 12288-byte legacy
frame buffer. A 512x192 byte-colour image occupies 98304 bytes. Stream strips or
use endpoint-owned surfaces; do not enlarge ABI-2's frame buffer by declaration.
The 208 KiB module arena and firmware SRAM remain actual limits. Dirty history
can be absent, byte-for-byte, guest-provided or compact hashes with periodic
forced refresh; select a policy according to the emulator's memory budget.

## Unusual guest displays, including C64

The guest's display circuitry need not resemble the output board. The C64
renderer resolves character/bitmap modes, multicolour pixels, sprite priority,
borders and raster-time changes into final image rows. Presentation accepts those
rows without knowing which guest mode produced them. A single fixed palette for
the whole frame is optional: where raster changes cannot be represented by the
chosen indexed output, convert to an endpoint's direct-colour pixels or explicitly
approximate. Transport support alone does not provide accurate VIC-II emulation.

Record storage size, visible/crop rectangle, pixel-aspect ratio as a rational,
and border policy independently. Border-inclusive images can have different
sizes from the active area. A mode switch may change these properties; renegotiate
the output/conversion and invalidate dirty history rather than applying old row
addresses. Pixel-aspect correction, scaling and rotation happen once in the
conversion/output plan. Adapters report what they can preserve.

Emulators may submit complete images, rows as they are rendered, or dirty
rectangles. Raster effects can be baked into those rows. Per-scanline palette or
scroll events are an optional endpoint capability, never required by the base
presenter and never inferred from the availability of a new resolution. Distinguish
accuracy of the guest renderer from losses introduced by ECM/attribute conversion.

The test suite includes a 320x200 INDEX4 source with padded stride, bounded strips
and a partial last strip. This verifies unusual row geometry and transfer paging;
it does not implement a C64 renderer or a PicoVideo palette/bank adapter.

## Implemented reusable compiler

`video/push_presenter.h` accepts up to eight non-overlapping planes. Each plane
supplies source bounds, optional acknowledged previous bytes, row width/count,
source stride, destination base/stride and linear or TS bitmap row addressing.
It therefore handles ECM, interleaved high-resolution bitmap planes, attributes,
linear staging strips and padded or odd-width rectangles without emulator code.
Already converted bytes are the input; palette reduction/scaling are separate.

`pp_begin` validates source bounds and HOME destination windows 4000..7FFF.
`pp_compile` emits one independent page for DOCK 0000..3FEF, with a caller-selected
code capacity and write-byte budget. It uses PUSH BC/HL with register reuse,
retains SP across adjacent descending words and uses direct byte stores for odd
edges. No framebuffer-sized memory is allocated. The caller owns the code buffer,
plane descriptors, cursor and optional history. An unchanged image emits only an
8-byte return stream. Force refresh bypasses all history comparisons.

Each page disables interrupts, restores saved SP from a HOME word at C000..DFFE,
and jumps to that word's address +2, matching the existing QL return trampoline.
The host must already have HOME video/client and DOCK code mapped. BC, HL, A and
flags are clobbered; interrupts remain disabled. A caller needs its own polling
and exit loop between pages. This is native trusted C, not an untrusted wire
parser. Descriptors validated by pp_begin must stay immutable during compilation.

The cursor advances when compiling, not when hardware has drawn. Retain its old
value until acknowledgement. Recompiling from that value regenerates the exact
page and can safely repeat writes of the same values. Commit previous-image
history only after successful completion; never update history on compilation.
If an upload fails, do not jump into a partially replaced code page.

The compiler deliberately does not emit arbitrary bank/mode/port operations.
Larger surfaces are sliced into staging windows; a separately verified adapter
must transfer those bytes to the intended video page. The tests stage the complete
38912-byte Williams-sized input in strips, but do not emulate future PicoVideo
registers or prove that video hardware supports that transport.

## Validation and integration sequence

Run `wsl --exec bash tools/test_push_presenter.sh` on Windows, or the bash script
on Linux. Address/undefined-behaviour sanitizer tests execute generated instructions
for two-plane ECM, attributes, padded odd-width rectangles, static/dirty/forced
frames, tiny code/write budgets, deterministic retry, a Williams-sized staged
surface and invalid bounds/overlap. This is compiler testing, not physical timing.

The compiler now runs behind versioned experimental mailbox commands 21..25;
command 11 formats 0/1/2 remain available for existing clients. QL is its first
consumer. See presenter-mailbox.md for the descriptor, ownership and ACK contract,
and ql/experimental/GENERAL_PRESENTER.md for installation and checks. Future
port/bank adapters must use actual PicoVideo firmware interfaces. QL-specific
operations 16/17 remain in its adapter; the presenter contains no QL packet numbers
and accepts linear planes up to 256 rows within its declared source/window bounds.
