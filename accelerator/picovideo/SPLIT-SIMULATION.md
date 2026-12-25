# Crown split simulation: PicoCart and PicoVideo HDMI

The browser offers **PicoCart model → PicoVideo HDMI**, with either the fast
resident-C backend or actual video Cortex-M33 instruction execution. Both pass
serialized packets through the existing PVA1 register capture, queue, sequence,
checksum, replay and reply implementation. The finite PicoCart PUSH compiler
also generates the Z80 port-write stream for every request.

The PicoCart side is a **host Python game-logic model**, not a port of the rules
to PicoCart ARM. The model serializes requests and assumes 100,000 bytes/second
for request/reply transmission. It does not execute the generated Z80 stream,
boot paired UF2s, or model bus contention, GPIO, HSTX/DMA or electrical timing.
The linked scene receiver is a Crown fixture extension for MODULE_MESSAGE; the
generic physical firmware still needs a packaged Crown receiver/module.

## Division of work

| Side | Work |
|---|---|
| TS2068 / relay | Input and bounded existing PicoCart PUSH/ack route |
| PicoCart producer model | Rules, AI, inventory, quest/save ownership; immutable room and scene updates |
| PicoVideo HDMI | Resident art, textures, palette; raycasting, floor/water, creatures, weapons, treasure/stairs; private frame rendering and atomic presentation |

PicoVideo HDMI is a second processor running graphics code, rather than a GPU
with a hardware 3D rasterizer. The resident firmware supplies memory/resources,
safe drawing services, presentation and video scanout. Keeping the renderer and
assets there avoids transporting complete images through the TS2068 bus.

## Current measured model

`tests/test_crown_split.js` writes `build/crown-game/split-report.json`.
Twenty-two scenes (including all three sword attacks, water, fire, treasures and both stair directions) match
the direct path pixel-for-pixel through both receiver backends. Exact retries,
bad delta bases, invalid checksums and full-state recovery are checked.

| Transfer | Bytes including reply | At 30 scene updates/s |
|---|---:|---:|
| First discovery + room + full state | 1,792 | On first entry only |
| Full state, room already resident | 572 | 17,160 B/s |
| Stationary scene delta | 80 | 2,400 B/s |
| Representative movement delta | 92 | 2,760 B/s |
| Full 320×200 INDEX8 image, before packet overhead | 64,000 | 1,920,000 B/s |

At the assumed 100 kB/s, representative movement serialization costs 0.92 ms;
this excludes unmodeled physical turnaround/credit delays. The generated PUSH
sequence costs 247 + 19×request_bytes Z80 T-states, before reply handling and
host scheduling. 3.5 MHz / 19 is a PUSH-only theoretical ceiling, not measured
board throughput. The application queues one frame at a time.

The optional native mapped-surface path draws into the private back buffer with
write leases and releases it before presentation. Existing service-prefix
clients keep the row-upload fallback. Both are pixel-identical on video ARM.
For the entry scene at modeled 150 MHz:

| Path | Draw cycles | Draw time |
|---|---:|---:|
| Row uploads | 6,563,285 | 43.76 ms |
| Mapped back buffer | 6,430,989 | 42.87 ms |

That is about 2.0% less draw work. The separate fixture RGB scanout/readback is
5,696,466 cycles (37.98 ms); it is not a physical HDMI/DMA frame-rate result.
This confirms that per-pixel rendering remains the main modeled draw cost.

## Wire scene schema

An ordinary PVA1 MODULE_MESSAGE contains `CRS1`, kind:u16, reserved:u16=0,
room_revision:u32, frame:u32, base_frame:u32, then:

- Kind 1: 1,024 room bytes; frame/base zero. Resets the scene baseline.
- Kind 2: 127 signed little-endian int32 values; base zero.
- Kind 3: 16-byte changed-field bitmap plus int32 values in field order.

Room revisions must match; frame numbers must advance; delta bases must match
the accepted scene. Validation completes before replacing the live state.
Room bytes travel only when geometry changes, including doors and secrets.
The 127-field schema is versioned by CRS1 and has no remote pointers.

## Next work toward physical hardware

1. Profile and optimize the floor/raycaster inner loops, then compare identical
   scenes and input traces. The link already has ample headroom in this model.
   Decouple the simulation clock from renderer completion on physical boards;
   coalesce obsolete unsent scenes while retaining reliable game/control events.
2. Port the Python rules coordinator into a PicoCart ABI-2 module. Preserve the
   current scene boundary and run captured quest traces against both versions.
3. Move the large art/texture tables into video-side ROM resources and package
   a small receiver/renderer. The linked Crown fixture is much larger than the
   existing 32 KiB native module slots; it is not presently loadable as-is.
4. Measure physical PUSH/ack throughput, render timing and frame retirement on
   paired boards using resident metrics. Use those measurements to replace the
   browser's link assumption and set the real frame budget.
