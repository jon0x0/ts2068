# Crown sector renderer and FPS comparison

The purpose of this comparison is to identify feasible hardware configurations using emulation. All FPS projections below are computed from executed Cortex-M33 code and an explicit CPU budget. Browser wall-clock FPS is a separate live measurement. No connected board is required for this feasibility comparison.

The game was already 2.5D: a 2D tile map, raycast walls, textured horizontal planes and billboard creatures. These original MIT-licensed changes use ideas from spatial partitioning and visibility rendering; no Doom code or assets were copied. [Doom’s original BSP traversal](https://github.com/id-Software/DOOM/blob/master/linuxdoom-1.10/r_bsp.c) is a useful architectural reference.

## Three comparable algorithms

- **Grid raycaster:** the original integer DDA traversal and full plane drawing.
- **BSP sectors only:** binary axis-aligned subdivision compiles empty leaves into a 2 KiB cell-to-sector lookup. Each ray jumps over guaranteed empty DDA events, then keeps the original wall hit, texture coordinate, tie order and 64-event limit.
- **Sector 2.5D fast:** adds visible floor/ceiling spans, skips world rendering under opaque overlays, and reuses stationary wall geometry. Creature and bow rows decode once per output row; sword and hand sampling reads lossless dense INDEX4 copies directly. These copies cost 30,720 extra ROM bytes and no persistent RAM. Animation still updates every frame.

This is not a full Doom wall-segment/portal engine. The Crown’s small grid rooms do not automatically benefit from a large BSP pipeline. Traversal-only can be slightly slower because bookkeeping exceeds the saved cell checks. The combined mode gains primarily from avoiding invisible work and caching stationary geometry.

Map changes rebuild the partition, including doors and stairs. Camera position/fine heading, geometry revision and sampling profile invalidate wall reuse. No game rules, treasure, attack timing, resolution or palette are changed by the algorithm selector.

## Controlled results

Every resolution/algorithm combination uses the same frozen entry-room, dock/water and close-dragon/sword scenes. Cold draw includes graphics initialization and room preprocessing. Stationary draw repeats the same camera/scene after setup; animated rendering is still executed. These three scenes are representative, not a proof of the worst possible gameplay workload.

| Profile | Algorithm | Cold draw ms @300 MHz | Stationary draw ms @300 MHz |
|---|---|---:|---:|
| 320x200 INDEX8 | Grid raycaster | 39.49 | 37.10 |
| 320x200 INDEX8 | BSP sectors only | 39.90 | 37.20 |
| 320x200 INDEX8 | Sector 2.5D fast | 28.42 | 24.75 |
| 256x192 INDEX8 | Grid raycaster | 37.29 | 34.96 |
| 256x192 INDEX8 | BSP sectors only | 37.68 | 35.04 |
| 256x192 INDEX8 | Sector 2.5D fast | 27.06 | 23.63 |
| 240x150 INDEX8 | Grid raycaster | 28.82 | 26.54 |
| 240x150 INDEX8 | BSP sectors only | 29.20 | 26.62 |
| 240x150 INDEX8 | Sector 2.5D fast | 21.20 | 17.88 |
| 160x100 INDEX8 | Grid raycaster | 17.11 | 14.92 |
| 160x100 INDEX8 | BSP sectors only | 17.47 | 14.97 |
| 160x100 INDEX8 | Sector 2.5D fast | 12.70 | 9.69 |
| 320x200 INDEX4 | Grid raycaster | 42.93 | 40.30 |
| 320x200 INDEX4 | BSP sectors only | 43.34 | 40.40 |
| 320x200 INDEX4 | Sector 2.5D fast | 31.86 | 27.96 |
| 256x192 INDEX4 | Grid raycaster | 37.23 | 34.63 |
| 256x192 INDEX4 | BSP sectors only | 37.61 | 34.71 |
| 256x192 INDEX4 | Sector 2.5D fast | 27.00 | 23.31 |
| 160x100 INDEX4 | Grid raycaster | 17.34 | 14.82 |
| 160x100 INDEX4 | BSP sectors only | 17.70 | 14.87 |
| 160x100 INDEX4 | Sector 2.5D fast | 12.92 | 9.59 |
| Hybrid 160x100 / sharp 320x200 | Grid raycaster | 27.62 | 25.23 |
| Hybrid 160x100 / sharp 320x200 | BSP sectors only | 27.98 | 25.28 |
| Hybrid 160x100 / sharp 320x200 | Sector 2.5D fast | 18.95 | 15.75 |
| 128x96 INDEX8 | Grid raycaster | 15.35 | 13.17 |
| 128x96 INDEX8 | BSP sectors only | 15.70 | 13.21 |
| 128x96 INDEX8 | Sector 2.5D fast | 11.29 | 8.40 |
| 128x96 INDEX4 | Grid raycaster | 15.61 | 13.09 |
| 128x96 INDEX4 | BSP sectors only | 15.96 | 13.13 |
| 128x96 INDEX4 | Sector 2.5D fast | 11.56 | 8.32 |
| Hybrid 128x96 / sharp 320x200 | Grid raycaster | 26.37 | 23.98 |
| Hybrid 128x96 / sharp 320x200 | BSP sectors only | 26.72 | 24.02 |
| Hybrid 128x96 / sharp 320x200 | Sector 2.5D fast | 17.90 | 14.80 |
| Hybrid 240x150 / sharp 320x200 | Grid raycaster | 34.46 | 32.07 |
| Hybrid 240x150 / sharp 320x200 | BSP sectors only | 34.85 | 32.15 |
| Hybrid 240x150 / sharp 320x200 | Sector 2.5D fast | 24.16 | 20.72 |

## Projected hardware FPS

The in-game comparison selects 150/252/300 MHz, generic/optimized RGB888 scanout and a 10/20/30% reserve. This table uses **20%**, matching the candidate presets. Scanout is charged **60 times per second** and the remaining cycles pay for drawing, capped at the present 30 Hz game-update target:

`projected fps = min(30, max(0, (0.80 × CPU_Hz − 60 × scanout_cycles) / draw_cycles))`

A zero budget means the assumed refresh/reserve cost exhausts the model. Optimized scanout executes the shared pv_render_line_rgb888_lut routine used by the firmware adapter with PV_SCANOUT_FAST=ON. It packs palette colours, repeats integer-scaled pixels and avoids redundant border fills, preserving every output pixel. The model conservatively rebuilds the palette each refresh; firmware caches it for the active frame.

| Candidate (fast renderer) | CPU MHz | Generic scanout cold / stationary fps | Optimized scanout cold / stationary fps |
|---|---:|---:|---:|
| 320x200 INDEX8 | 252 | 0.0 / 0.0 | 7.6 / 8.8 |
| 320x200 INDEX8 | 300 | 0.0 / 0.0 | 12.1 / 13.9 |
| 240x150 INDEX8 | 252 | 0.0 / 0.0 | 2.4 / 2.9 |
| 240x150 INDEX8 | 300 | 0.0 / 0.0 | 8.4 / 10.0 |
| Hybrid 240x150 / sharp 320x200 | 252 | 0.0 / 0.0 | 9.0 / 10.5 |
| Hybrid 240x150 / sharp 320x200 | 300 | 0.0 / 0.0 | 14.3 / 16.6 |
| Hybrid 160x100 / sharp 320x200 | 252 | 0.0 / 0.0 | 11.4 / 13.8 |
| Hybrid 160x100 / sharp 320x200 | 300 | 0.0 / 0.0 | 18.2 / 21.9 |
| Hybrid 128x96 / sharp 320x200 | 252 | 0.0 / 0.0 | 12.1 / 14.6 |
| Hybrid 128x96 / sharp 320x200 | 300 | 0.0 / 0.0 | 19.2 / 23.3 |
| 128x96 INDEX8 | 252 | 1.6 / 2.1 | 30.0 / 30.0 |
| 128x96 INDEX8 | 300 | 12.9 / 17.4 | 30.0 / 30.0 |

## Choosing a useful option

Prefer full 320x200 or the new **240x150 world with sharp 320x200 overlays** for normal play. Keep 128x96 as an optional low-end/reference choice. Select Sector 2.5D fast, then compare 252 and 300 MHz with the optimized RGB888 scanout budget. The table shows whether each complete candidate has projected headroom above 10 fps; it is not an FPS limiter or a guarantee.

Further candidates are a cached stationary background, DMA reuse of repeated scanlines, and a pre-expanded custom scanout cache. These remain separate from the measured changes. GPIO/DMA contention, XIP stalls, interrupts/audio and a valid HDMI clock at the selected CPU frequency remain model limits. The fixture uses -O2/newlib; firmware uses -O3 and SDK/ROM memory operations.

## Sharing the work

PicoCart should own game rules, AI, inventory and room preparation; PicoVideo should own texture/sprite drawing and final scanout. Keep the existing compact scene deltas instead of sending framebuffers. BSP tables can be prepared with room data and transferred only when geometry changes; this transfer is a next port step, not a measured saving here. Per-frame column packets must justify their link cost against the approximately 92-byte motion exchange.

PicoVideo core 1 already services the computer bus, so it is not a free second rendering core. Offload bounded room preparation or background jobs only after preserving bus response deadlines. HSTX/DMA handles video transmission; it does not raycast or perform arbitrary palette lookups. The paired game package still needs resident art/receiver packaging and the PicoCart rules port.

## Correctness and reproduction

Native tests compare all reference scenes across every algorithm/profile and 30,720 room/door/camera geometry views. The controlled benchmark compares exact native, WASM and M33 pixels for both cold and stationary frames, checks geometry-cache hits, and exercises the PVA1 split receiver. Renderer selection is currently a fixture configuration call; scene packets stay 127 words.

Run `python3 tools/make_crown_web_fixtures.py`, `python3 tools/make_crown_mode_fixtures.py`, `python3 tools/test_crown_sectors.py`, `python3 tools/build_crown_web.py`, then `node tests/test_crown_sectors.js` with modern Node. Generate this document with `python tools/report_crown_sectors.py` and rebuild/stage the static files.

[Raw cycle evidence](https://jon0x0.github.io/ts2068/accelerator/picovideo/evidence/sector-report.json) · [Native geometry/pixel parity](https://jon0x0.github.io/ts2068/accelerator/picovideo/evidence/sector-native-parity.json)
