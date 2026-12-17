# Video firmware brief for arcade ports

Companion to [ACX 1.0](accelerator-api-vnext.md). Requested behaviour and
negotiation points; this does not assign ports or claim firmware support.

## Requested first modes

| | Landscape | Portrait |
|---|---|---|
| Canvas | 304×256 | 256×304 |
| Visible image | 292×240 | 240×292 |
| Packing | 4-bit index, even/left pixel in high nibble | Same |
| Minimum row stride | 152 bytes | 128 bytes |
| Palette | 16 entries | 16 entries |
| One page | 38,912 bytes | 38,912 bytes |

Please expose visible x/y origin, actual stride, refresh fraction, palette
channel precision and physical page count. Portrait may be native storage
or a declared rotation path; distinguish those to avoid double rotation.

## Baseline interface needed

1. Probe support and limits without destroying the current display.
2. Select mode, preserving enough state to restore the previous host display.
3. Select writable page separately from displayed page when two pages exist.
4. Write bounded byte ranges or byte-aligned rectangles with explicit address
   bounds. Report overflow rather than wrapping silently in a generic API.
5. Update palette with an explicit frame-generation policy.
6. Report accepted/upload-complete/displayed separately, to the extent the
   hardware can actually establish each event.

A backend may adapt an existing wrapping port interface by checking bounds
before writes. Reliable page-flip readback or a frame counter is especially
useful: a write to a display-page selector is not proof it has latched yet.
Atomic palette plus page flip requires a combined device mechanism or an
honestly weaker advertised guarantee.

## High-value optional additions, in order

1. **Fill rectangle and overlap-safe copy/scroll within video RAM.** This
   avoids sending an entire scrolling background across the TS2068 bus.
2. **Resident bitmap assets and transparent/masked blit.** Upload sprite art
   once; submit asset ID, coordinates, clipping and transparency thereafter.
3. **Tile layers and sprite lists.** Useful for R-Type-style native ports and
   selected emulator renderers. Specify layer count, tile sizes, map capacity,
   sprite limits, flips, priority rules and palette-bank behaviour.
4. **Bounded raster palette/scroll events.** Optional for raster-heavy guests;
   an ordinary per-frame palette is not equivalent.
5. **A measured audio ingress route.** PCM transport, queued depth and shared
   link cost are needed before promising arcade speech or emulated sound.

These operations can be video firmware rather than hardware, provided they
meet scanout deadlines and are advertised with measured limits. The new
resolutions alone must not set these capability bits. A software compositor
on PicoCart remains a fallback but still incurs resulting pixel transfers.

## Resource and bandwidth reporting

Two pages cost 77,824 bytes in video-local memory before scanout buffers,
legacy screen copies, firmware, audio and resident graphics. Report how much
space remains for each resource class and which allocations compete. A board
with room for pages may still lack room for a whole game's graphics.

An idealized 3.528 MHz OTIR route yields 168,000 bytes/s before overhead:
about 232 ms for one full canvas, versus the 16.7 ms interval of a 60 Hz game.
Measure sustained read-source-to-video throughput, not just internal render
time. Test pixels plus command traffic plus audio together.

Use one bounded command/data queue with credits, ordered completion and
generation-tagged resource handles. Prefer batched commands over a synchronous
Z80 round trip for every sprite. Define partial-failure recovery and whether
commands are idempotent before enabling automatic retries.

VGA and HDMI can implement different subsets behind the same descriptors.
No common API requires equal page counts, colour precision, memory-window
access, audio routes or acceleration. Existing mode 9 remains independent.

## Minimal board acceptance fixture

Draw labelled pixel/nibble patterns at every canvas/visible edge, show the
hidden margins, and test configurable crop origins in both orientations.
Test alternating pages/palettes, address bounds, clipping, odd edges and
restoring the host display. For each advertised accelerator operation, test
overlap, transparency, scrolling edge fill and worst-case command saturation.
Record firmware revision, board, measured throughput, late scanlines, queue
errors and what actually confirms a displayed frame.
