# Crown sector renderer and FPS comparison

The purpose of this comparison is to identify feasible hardware configurations using emulation. All FPS projections below are computed from executed Cortex-M33 code and an explicit CPU budget. Browser wall-clock FPS is a separate live measurement. No connected board is required for this feasibility comparison.

The game was already 2.5D: a 2D tile map, raycast walls, textured horizontal planes and billboard creatures. These original MIT-licensed changes use ideas from spatial partitioning and visibility rendering; no Doom code or assets were copied. [Doom’s original BSP traversal](https://github.com/id-Software/DOOM/blob/master/linuxdoom-1.10/r_bsp.c) is a useful architectural reference.

## Three comparable algorithms

- **Grid raycaster:** the original integer DDA traversal and full plane drawing.
- **BSP sectors only:** binary axis-aligned subdivision compiles empty leaves into a 2 KiB cell-to-sector lookup. Each ray jumps over guaranteed empty DDA events, then keeps the original wall hit, texture coordinate, tie order and 64-event limit.
- **Sector 2.5D fast:** adds visible floor/ceiling spans, skips world rendering under opaque overlays, and reuses stationary wall geometry. Creature and bow rows decode once per output row; sword and hand sampling reads lossless dense INDEX4 copies directly. These copies cost 55,296 extra ROM bytes and no persistent RAM. Animation still updates every frame.

This is not a full Doom wall-segment/portal engine. The Crown’s small grid rooms do not automatically benefit from a large BSP pipeline. Traversal-only can be slightly slower because bookkeeping exceeds the saved cell checks. The combined mode gains primarily from avoiding invisible work and caching stationary geometry.

Map changes rebuild the partition, including doors and stairs. Camera position/fine heading, geometry revision and sampling profile invalidate wall reuse. No game rules, treasure, attack timing, resolution or palette are changed by the algorithm selector.

## Moving-camera hardware estimates — primary comparison

Moving samples change position and fine heading on every frame after excluded initialization. Each of three scenes (entry, dock/water, close dragon) has eight frames on a short walking-and-turning loop within a safe open tile. All moving geometry-cache checks must be misses. Native C, WASM and M33 pixels match for all 1464 measured frames, including additional natural-cave movement for the standard native ECM profiles.

The table uses the slowest moving frame across those 24 samples per configuration, the fast renderer, optimized 60 Hz scanout and a 20% CPU reserve. It is a representative workload, not a full-game bound. Native output stays on PicoVideo; no 12 KiB framebuffer transfer over the TS2068 bus is included.

| Renderable profile | Estimated moving FPS @252 MHz | Estimated moving FPS @300 MHz |
|---|---:|---:|
| 320x200 INDEX8 | 8.8 | 13.9 |
| 256x192 INDEX8 | 0.0 | 4.6 |
| 240x150 INDEX8 | 4.0 | 11.1 |
| 160x100 INDEX8 | 30+ | 30+ |
| 320x200 INDEX4 | 6.0 | 10.5 |
| 256x192 INDEX4 | 0.0 | 3.5 |
| 160x100 INDEX4 | 30+ | 30+ |
| Hybrid 160x100 / sharp 320x200 | 14.0 | 22.2 |
| 128x96 INDEX8 | 30+ | 30+ |
| 128x96 INDEX4 | 30+ | 30+ |
| Hybrid 128x96 / sharp 320x200 | 15.0 | 23.8 |
| Hybrid 240x150 / sharp 320x200 | 10.5 | 16.6 |
| ECM fast vivid 256x192 | 10.9 | 14.8 |
| ECM fast vivid 128x192 | 18.7 | 25.4 |
| ECM_ULA+ 256x192 | 10.0 | 13.6 |
| ECM_ULA+ 128x192 · two-pixel blocks | 16.4 | 22.3 |
| ECM_ULA+ 64x192 · four-pixel blocks | 17.3 | 23.6 |
| ECM Sierra vivid 256x192 | 5.3 | 7.3 |
| ECM Sierra vivid 128x192 | 9.0 | 12.3 |

Native ECM 128x192 uses two-pixel blocks. ECM_ULA+ 64x192 uses four-pixel blocks, an implicit F0 bitmap and only 6144 attribute bytes per output page. All five ECM profiles render real Timex DF bytes in both backends. Fitting routines are reused from the original MIT-licensed DOOM display adapter; Crown render/packing/scanout cycles are measured anew.

[All configurations and downloads](https://jon0x0.github.io/ts2068/accelerator/picovideo/crown/hardware-configurations.html) · [Moving cycle evidence](https://jon0x0.github.io/ts2068/accelerator/picovideo/evidence/moving-report.json)

## Controlled results

Every resolution/algorithm combination uses the same frozen entry-room, dock/water and close-dragon/sword scenes. Cold draw includes graphics initialization and room preprocessing. Stationary draw repeats the same camera/scene after setup; animated rendering is still executed. These three scenes are representative, not a proof of the worst possible gameplay workload.

| Profile | Algorithm | Cold draw ms @300 MHz | Stationary draw ms @300 MHz |
|---|---|---:|---:|
| 320x200 INDEX8 | Grid raycaster | 39.25 | 36.90 |
| 320x200 INDEX8 | BSP sectors only | 39.66 | 36.99 |
| 320x200 INDEX8 | Sector 2.5D fast | 27.17 | 23.56 |
| 256x192 INDEX8 | Grid raycaster | 37.50 | 35.20 |
| 256x192 INDEX8 | BSP sectors only | 37.89 | 35.28 |
| 256x192 INDEX8 | Sector 2.5D fast | 26.04 | 22.66 |
| 240x150 INDEX8 | Grid raycaster | 28.99 | 26.74 |
| 240x150 INDEX8 | BSP sectors only | 29.37 | 26.81 |
| 240x150 INDEX8 | Sector 2.5D fast | 20.42 | 17.14 |
| 160x100 INDEX8 | Grid raycaster | 17.25 | 15.07 |
| 160x100 INDEX8 | BSP sectors only | 17.61 | 15.12 |
| 160x100 INDEX8 | Sector 2.5D fast | 12.25 | 9.27 |
| 320x200 INDEX4 | Grid raycaster | 42.70 | 40.11 |
| 320x200 INDEX4 | BSP sectors only | 43.11 | 40.20 |
| 320x200 INDEX4 | Sector 2.5D fast | 30.61 | 26.77 |
| 256x192 INDEX4 | Grid raycaster | 37.60 | 35.04 |
| 256x192 INDEX4 | BSP sectors only | 37.99 | 35.12 |
| 256x192 INDEX4 | Sector 2.5D fast | 26.14 | 22.50 |
| 160x100 INDEX4 | Grid raycaster | 17.52 | 15.02 |
| 160x100 INDEX4 | BSP sectors only | 17.88 | 15.07 |
| 160x100 INDEX4 | Sector 2.5D fast | 12.52 | 9.22 |
| Hybrid 160x100 / sharp 320x200 | Grid raycaster | 27.85 | 25.50 |
| Hybrid 160x100 / sharp 320x200 | BSP sectors only | 28.21 | 25.55 |
| Hybrid 160x100 / sharp 320x200 | Sector 2.5D fast | 18.16 | 15.00 |
| 128x96 INDEX8 | Grid raycaster | 15.48 | 13.33 |
| 128x96 INDEX8 | BSP sectors only | 15.83 | 13.36 |
| 128x96 INDEX8 | Sector 2.5D fast | 10.89 | 8.02 |
| 128x96 INDEX4 | Grid raycaster | 15.77 | 13.29 |
| 128x96 INDEX4 | BSP sectors only | 16.12 | 13.32 |
| 128x96 INDEX4 | Sector 2.5D fast | 11.18 | 7.98 |
| Hybrid 128x96 / sharp 320x200 | Grid raycaster | 26.60 | 24.25 |
| Hybrid 128x96 / sharp 320x200 | BSP sectors only | 26.95 | 24.29 |
| Hybrid 128x96 / sharp 320x200 | Sector 2.5D fast | 17.13 | 14.07 |
| Hybrid 240x150 / sharp 320x200 | Grid raycaster | 34.77 | 32.41 |
| Hybrid 240x150 / sharp 320x200 | BSP sectors only | 35.15 | 32.48 |
| Hybrid 240x150 / sharp 320x200 | Sector 2.5D fast | 23.30 | 19.91 |
| ECM fast vivid 256x192 | Grid raycaster | 43.15 | 39.02 |
| ECM fast vivid 256x192 | BSP sectors only | 43.54 | 39.10 |
| ECM fast vivid 256x192 | Sector 2.5D fast | 35.52 | 30.32 |
| ECM fast vivid 128x192 | Grid raycaster | 30.07 | 26.28 |
| ECM fast vivid 128x192 | BSP sectors only | 30.42 | 26.31 |
| ECM fast vivid 128x192 | Sector 2.5D fast | 22.53 | 18.02 |
| ECM_ULA+ 256x192 | Grid raycaster | 56.55 | 45.38 |
| ECM_ULA+ 256x192 | BSP sectors only | 56.94 | 45.46 |
| ECM_ULA+ 256x192 | Sector 2.5D fast | 45.09 | 32.84 |
| ECM_ULA+ 128x192 · two-pixel blocks | Grid raycaster | 40.99 | 30.93 |
| ECM_ULA+ 128x192 · two-pixel blocks | BSP sectors only | 41.34 | 30.96 |
| ECM_ULA+ 128x192 · two-pixel blocks | Sector 2.5D fast | 31.49 | 20.72 |
| ECM_ULA+ 64x192 · four-pixel blocks | Grid raycaster | 41.59 | 29.11 |
| ECM_ULA+ 64x192 · four-pixel blocks | BSP sectors only | 41.92 | 29.13 |
| ECM_ULA+ 64x192 · four-pixel blocks | Sector 2.5D fast | 33.05 | 20.04 |
| ECM Sierra vivid 256x192 | Grid raycaster | 90.30 | 72.91 |
| ECM Sierra vivid 256x192 | BSP sectors only | 90.68 | 72.99 |
| ECM Sierra vivid 256x192 | Sector 2.5D fast | 82.67 | 64.20 |
| ECM Sierra vivid 128x192 | Grid raycaster | 63.80 | 46.35 |
| ECM Sierra vivid 128x192 | BSP sectors only | 64.15 | 46.39 |
| ECM Sierra vivid 128x192 | Sector 2.5D fast | 56.26 | 38.10 |

## Projected hardware FPS

The in-game comparison selects 150/252/300 MHz, generic/optimized RGB888 scanout and a 10/20/30% reserve. This table uses **20%**, matching the candidate presets. Scanout is charged **60 times per second** and the remaining cycles pay for drawing, capped at the present 30 Hz game-update target:

`projected fps = min(30, max(0, (0.80 × CPU_Hz − 60 × scanout_cycles) / draw_cycles))`

A zero budget means the assumed refresh/reserve cost exhausts the model. Optimized scanout executes the shared pv_render_line_rgb888_lut routine used by the firmware adapter with PV_SCANOUT_FAST=ON. It packs palette colours, repeats integer-scaled pixels and avoids redundant border fills, preserving every output pixel. The model conservatively rebuilds the palette each refresh; firmware caches it for the active frame.

| Candidate (fast renderer) | CPU MHz | Generic scanout cold / stationary fps | Optimized scanout cold / stationary fps |
|---|---:|---:|---:|
| 320x200 INDEX8 | 252 | 0.0 / 0.0 | 8.1 / 9.3 |
| 320x200 INDEX8 | 300 | 0.0 / 0.0 | 12.8 / 14.7 |
| 240x150 INDEX8 | 252 | 0.0 / 0.0 | 3.6 / 4.3 |
| 240x150 INDEX8 | 300 | 0.0 / 0.0 | 9.8 / 11.7 |
| Hybrid 240x150 / sharp 320x200 | 252 | 0.0 / 0.0 | 9.4 / 11.0 |
| Hybrid 240x150 / sharp 320x200 | 300 | 0.0 / 0.0 | 14.9 / 17.4 |
| Hybrid 160x100 / sharp 320x200 | 252 | 0.0 / 0.0 | 12.1 / 14.6 |
| Hybrid 160x100 / sharp 320x200 | 300 | 0.0 / 0.0 | 19.1 / 23.1 |
| Hybrid 128x96 / sharp 320x200 | 252 | 0.0 / 0.0 | 12.8 / 15.6 |
| Hybrid 128x96 / sharp 320x200 | 300 | 0.0 / 0.0 | 20.3 / 24.7 |
| 128x96 INDEX8 | 252 | 1.9 / 2.6 | 30.0 / 30.0 |
| 128x96 INDEX8 | 300 | 13.6 / 18.5 | 30.0 / 30.0 |

## Choosing a useful option

Prefer full 320x200 or the new **240x150 world with sharp 320x200 overlays** for normal play. Keep 128x96 as an optional low-end/reference choice. Select Sector 2.5D fast, then compare 252 and 300 MHz with the optimized RGB888 scanout budget. The table shows whether each complete candidate has projected headroom above 10 fps; it is not an FPS limiter or a guarantee.

Further candidates are a cached stationary background, DMA reuse of repeated scanlines, and a pre-expanded custom scanout cache. These remain separate from the measured changes. GPIO/DMA contention, XIP stalls, interrupts/audio and a valid HDMI clock at the selected CPU frequency remain model limits. The fixture uses -O2/newlib; firmware uses -O3 and SDK/ROM memory operations.

## Sharing the work

PicoCart should own game rules, AI, inventory and room preparation; PicoVideo should own texture/sprite drawing and final scanout. Keep the existing compact scene deltas instead of sending framebuffers. BSP tables can be prepared with room data and transferred only when geometry changes; this transfer is a next port step, not a measured saving here. Per-frame column packets must justify their link cost against the approximately 92-byte motion exchange.

PicoVideo core 1 already services the computer bus, so it is not a free second rendering core. Offload bounded room preparation or background jobs only after preserving bus response deadlines. HSTX/DMA handles video transmission; it does not raycast or perform arbitrary palette lookups. The paired game package still needs resident art/receiver packaging and the PicoCart rules port.

## Correctness and reproduction

Native tests compare all reference scenes across every algorithm/profile and 30,720 room/door/camera geometry views. The controlled benchmark compares exact native, WASM and M33 pixels for both cold and stationary frames, checks geometry-cache hits, and exercises the PVA1 split receiver. Renderer selection is currently a fixture configuration call; scene packets stay 127 words.

Run `python3 tools/make_crown_web_fixtures.py`, `python3 tools/make_crown_mode_fixtures.py`, `python3 tools/test_crown_sectors.py`, `python3 tools/make_crown_moving_fixtures.py`, `python3 tools/build_crown_web.py --compile-only`, then `node tests/test_crown_modes.js`, `node tests/test_crown_sectors.js` and `node tests/test_crown_moving.js` with modern Node. For Cart-native presets, also run build_crown_push_bench.py, make_crown_push_fixtures.py and test_crown_push.js before the full static build. Generate this document with `python tools/report_crown_sectors.py` and rebuild/stage the static files.

[Raw cycle evidence](https://jon0x0.github.io/ts2068/accelerator/picovideo/evidence/sector-report.json) · [Native geometry/pixel parity](https://jon0x0.github.io/ts2068/accelerator/picovideo/evidence/sector-native-parity.json)
