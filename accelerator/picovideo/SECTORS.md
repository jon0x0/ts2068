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
| 320x200 INDEX8 | 8.6 | 13.7 |
| 256x192 INDEX8 | 0.0 | 3.4 |
| 240x150 INDEX8 | 2.8 | 9.8 |
| 160x100 INDEX8 | 30+ | 30+ |
| 320x200 INDEX4 | 5.4 | 9.9 |
| 256x192 INDEX4 | 0.0 | 2.4 |
| 160x100 INDEX4 | 30+ | 30+ |
| Hybrid 160x100 / sharp 320x200 | 13.8 | 22.0 |
| 128x96 INDEX8 | 30+ | 30+ |
| 128x96 INDEX4 | 30+ | 30+ |
| Hybrid 128x96 / sharp 320x200 | 14.8 | 23.6 |
| Hybrid 240x150 / sharp 320x200 | 10.3 | 16.4 |
| ECM fast ordered 256x192 | 7.3 | 10.0 |
| ECM fast ordered 128x192 | 12.1 | 16.5 |
| ECM_ULA+ 256x192 | 9.8 | 13.3 |
| ECM_ULA+ 128x192 · two-pixel blocks | 16.1 | 21.9 |
| ECM_ULA+ 64x192 · four-pixel blocks | 17.2 | 23.5 |
| ECM Sierra vivid 256x192 | 5.0 | 6.9 |
| ECM Sierra vivid 128x192 | 8.7 | 11.9 |

Native ECM 128x192 uses two-pixel blocks. ECM_ULA+ 64x192 uses four-pixel blocks, an implicit F0 bitmap and only 6144 attribute bytes per output page. All five ECM profiles render real Timex DF bytes in both backends. Fitting routines are reused from the original MIT-licensed DOOM display adapter; Crown render/packing/scanout cycles are measured anew.

[All configurations and downloads](https://jon0x0.github.io/ts2068/accelerator/picovideo/crown/hardware-configurations.html) · [Moving cycle evidence](https://jon0x0.github.io/ts2068/accelerator/picovideo/evidence/moving-report.json)

## Controlled results

Every resolution/algorithm combination uses the same frozen entry-room, dock/water and close-dragon/sword scenes. Cold draw includes graphics initialization and room preprocessing. Stationary draw repeats the same camera/scene after setup; animated rendering is still executed. These three scenes are representative, not a proof of the worst possible gameplay workload.

| Profile | Algorithm | Cold draw ms @300 MHz | Stationary draw ms @300 MHz |
|---|---|---:|---:|
| 320x200 INDEX8 | Grid raycaster | 39.54 | 37.14 |
| 320x200 INDEX8 | BSP sectors only | 39.94 | 37.24 |
| 320x200 INDEX8 | Sector 2.5D fast | 27.46 | 23.81 |
| 256x192 INDEX8 | Grid raycaster | 38.06 | 35.73 |
| 256x192 INDEX8 | BSP sectors only | 38.45 | 35.81 |
| 256x192 INDEX8 | Sector 2.5D fast | 26.34 | 22.93 |
| 240x150 INDEX8 | Grid raycaster | 29.40 | 27.12 |
| 240x150 INDEX8 | BSP sectors only | 29.79 | 27.20 |
| 240x150 INDEX8 | Sector 2.5D fast | 20.65 | 17.34 |
| 160x100 INDEX8 | Grid raycaster | 17.45 | 15.26 |
| 160x100 INDEX8 | BSP sectors only | 17.81 | 15.31 |
| 160x100 INDEX8 | Sector 2.5D fast | 12.35 | 9.35 |
| 320x200 INDEX4 | Grid raycaster | 42.97 | 40.35 |
| 320x200 INDEX4 | BSP sectors only | 43.37 | 40.45 |
| 320x200 INDEX4 | Sector 2.5D fast | 30.89 | 27.02 |
| 256x192 INDEX4 | Grid raycaster | 37.99 | 35.40 |
| 256x192 INDEX4 | BSP sectors only | 38.38 | 35.48 |
| 256x192 INDEX4 | Sector 2.5D fast | 26.27 | 22.61 |
| 160x100 INDEX4 | Grid raycaster | 17.67 | 15.15 |
| 160x100 INDEX4 | BSP sectors only | 18.03 | 15.20 |
| 160x100 INDEX4 | Sector 2.5D fast | 12.57 | 9.25 |
| Hybrid 160x100 / sharp 320x200 | Grid raycaster | 28.07 | 25.67 |
| Hybrid 160x100 / sharp 320x200 | BSP sectors only | 28.42 | 25.72 |
| Hybrid 160x100 / sharp 320x200 | Sector 2.5D fast | 18.22 | 15.03 |
| 128x96 INDEX8 | Grid raycaster | 15.65 | 13.47 |
| 128x96 INDEX8 | BSP sectors only | 16.00 | 13.51 |
| 128x96 INDEX8 | Sector 2.5D fast | 10.97 | 8.09 |
| 128x96 INDEX4 | Grid raycaster | 15.90 | 13.39 |
| 128x96 INDEX4 | BSP sectors only | 16.25 | 13.43 |
| 128x96 INDEX4 | Sector 2.5D fast | 11.22 | 8.01 |
| Hybrid 128x96 / sharp 320x200 | Grid raycaster | 26.80 | 24.40 |
| Hybrid 128x96 / sharp 320x200 | BSP sectors only | 27.14 | 24.44 |
| Hybrid 128x96 / sharp 320x200 | Sector 2.5D fast | 17.19 | 14.08 |
| Hybrid 240x150 / sharp 320x200 | Grid raycaster | 35.10 | 32.70 |
| Hybrid 240x150 / sharp 320x200 | BSP sectors only | 35.48 | 32.77 |
| Hybrid 240x150 / sharp 320x200 | Sector 2.5D fast | 23.41 | 19.98 |
| ECM fast ordered 256x192 | Grid raycaster | 71.66 | 54.15 |
| ECM fast ordered 256x192 | BSP sectors only | 72.05 | 54.23 |
| ECM fast ordered 256x192 | Sector 2.5D fast | 63.81 | 45.22 |
| ECM fast ordered 128x192 | Grid raycaster | 53.46 | 35.97 |
| ECM fast ordered 128x192 | BSP sectors only | 53.81 | 36.01 |
| ECM fast ordered 128x192 | Sector 2.5D fast | 45.75 | 27.54 |
| ECM_ULA+ 256x192 | Grid raycaster | 57.18 | 45.78 |
| ECM_ULA+ 256x192 | BSP sectors only | 57.57 | 45.85 |
| ECM_ULA+ 256x192 | Sector 2.5D fast | 45.46 | 32.98 |
| ECM_ULA+ 128x192 · two-pixel blocks | Grid raycaster | 41.54 | 31.23 |
| ECM_ULA+ 128x192 · two-pixel blocks | BSP sectors only | 41.89 | 31.27 |
| ECM_ULA+ 128x192 · two-pixel blocks | Sector 2.5D fast | 31.87 | 20.85 |
| ECM_ULA+ 64x192 · four-pixel blocks | Grid raycaster | 41.85 | 29.03 |
| ECM_ULA+ 64x192 · four-pixel blocks | BSP sectors only | 42.17 | 29.05 |
| ECM_ULA+ 64x192 · four-pixel blocks | Sector 2.5D fast | 33.18 | 19.84 |
| ECM Sierra vivid 256x192 | Grid raycaster | 93.53 | 76.03 |
| ECM Sierra vivid 256x192 | BSP sectors only | 93.92 | 76.10 |
| ECM Sierra vivid 256x192 | Sector 2.5D fast | 85.69 | 67.10 |
| ECM Sierra vivid 128x192 | Grid raycaster | 64.81 | 47.32 |
| ECM Sierra vivid 128x192 | BSP sectors only | 65.15 | 47.35 |
| ECM Sierra vivid 128x192 | Sector 2.5D fast | 57.09 | 38.89 |

## Projected hardware FPS

The in-game comparison selects 150/252/300 MHz, generic/optimized RGB888 scanout and a 10/20/30% reserve. This table uses **20%**, matching the candidate presets. Scanout is charged **60 times per second** and the remaining cycles pay for drawing, capped at the present 30 Hz game-update target:

`projected fps = min(30, max(0, (0.80 × CPU_Hz − 60 × scanout_cycles) / draw_cycles))`

A zero budget means the assumed refresh/reserve cost exhausts the model. Optimized scanout executes the shared pv_render_line_rgb888_lut routine used by the firmware adapter with PV_SCANOUT_FAST=ON. It packs palette colours, repeats integer-scaled pixels and avoids redundant border fills, preserving every output pixel. The model conservatively rebuilds the palette each refresh; firmware caches it for the active frame.

| Candidate (fast renderer) | CPU MHz | Generic scanout cold / stationary fps | Optimized scanout cold / stationary fps |
|---|---:|---:|---:|
| 320x200 INDEX8 | 252 | 0.0 / 0.0 | 7.9 / 9.1 |
| 320x200 INDEX8 | 300 | 0.0 / 0.0 | 12.5 / 14.5 |
| 240x150 INDEX8 | 252 | 0.0 / 0.0 | 2.5 / 2.9 |
| 240x150 INDEX8 | 300 | 0.0 / 0.0 | 8.7 / 10.3 |
| Hybrid 240x150 / sharp 320x200 | 252 | 0.0 / 0.0 | 9.3 / 10.8 |
| Hybrid 240x150 / sharp 320x200 | 300 | 0.0 / 0.0 | 14.7 / 17.2 |
| Hybrid 160x100 / sharp 320x200 | 252 | 0.0 / 0.0 | 11.9 / 14.4 |
| Hybrid 160x100 / sharp 320x200 | 300 | 0.0 / 0.0 | 18.9 / 22.9 |
| Hybrid 128x96 / sharp 320x200 | 252 | 0.0 / 0.0 | 12.6 / 15.4 |
| Hybrid 128x96 / sharp 320x200 | 300 | 0.0 / 0.0 | 20.1 / 24.5 |
| 128x96 INDEX8 | 252 | 1.6 / 2.2 | 30.0 / 30.0 |
| 128x96 INDEX8 | 300 | 13.3 / 18.0 | 30.0 / 30.0 |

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
