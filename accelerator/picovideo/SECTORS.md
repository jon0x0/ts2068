# Crown sector renderer and FPS comparison

The purpose of this comparison is to identify feasible hardware configurations using emulation. All FPS projections below are computed from executed Cortex-M33 code and an explicit CPU budget. Browser wall-clock FPS is a separate live measurement. No connected board is required for this feasibility comparison.

The game was already 2.5D: a 2D tile map, raycast walls, textured horizontal planes and billboard creatures. These original MIT-licensed changes use ideas from spatial partitioning and visibility rendering; no Doom code or assets were copied. [Doom’s original BSP traversal](https://github.com/id-Software/DOOM/blob/master/linuxdoom-1.10/r_bsp.c) is a useful architectural reference.

## Three comparable algorithms

- **Grid raycaster:** the original integer DDA traversal and full plane drawing.
- **BSP sectors only:** binary axis-aligned subdivision compiles empty leaves into a 2 KiB cell-to-sector lookup. Each ray jumps over guaranteed empty DDA events, then keeps the original wall hit, texture coordinate, tie order and 64-event limit.
- **Sector 2.5D fast:** adds visible floor/ceiling spans, skips world rendering under opaque overlays, and reuses stationary wall geometry. Creature and bow rows decode once per output row; sword and hand sampling reads lossless dense INDEX4 copies directly. These copies cost 30,720 extra ROM bytes and no persistent RAM. Animation still updates every frame.

This is not a full Doom wall-segment/portal engine. The Crown’s small grid rooms do not automatically benefit from a large BSP pipeline. Traversal-only can be slightly slower because bookkeeping exceeds the saved cell checks. The combined mode gains primarily from avoiding invisible work and caching stationary geometry.

Map changes rebuild the partition, including doors and stairs. Camera position/fine heading, geometry revision and sampling profile invalidate wall reuse. No game rules, treasure, attack timing, resolution or palette are changed by the algorithm selector.

## Moving-camera hardware estimates — primary comparison

Moving samples change position and fine heading on every frame after excluded initialization. Each of three scenes (entry, dock/water, close dragon) has eight frames on a short walking-and-turning loop within a safe open tile. All moving geometry-cache checks must be misses. Native C, WASM and M33 pixels match for all 1224 measured frames.

The table uses the slowest moving frame across those 24 samples per configuration, the fast renderer, optimized 60 Hz scanout and a 20% CPU reserve. It is a representative workload, not a full-game bound. Native output stays on PicoVideo; no 12 KiB framebuffer transfer over the TS2068 bus is included.

| Renderable profile | Estimated moving FPS @252 MHz | Estimated moving FPS @300 MHz |
|---|---:|---:|
| 320x200 INDEX8 | 7.5 | 12.5 |
| 256x192 INDEX8 | 0.0 | 4.4 |
| 240x150 INDEX8 | 3.9 | 10.8 |
| 160x100 INDEX8 | 30+ | 30+ |
| 320x200 INDEX4 | 5.3 | 9.8 |
| 256x192 INDEX4 | 0.0 | 3.5 |
| 160x100 INDEX4 | 30+ | 30+ |
| Hybrid 160x100 / sharp 320x200 | 12.0 | 20.0 |
| 128x96 INDEX8 | 30+ | 30+ |
| 128x96 INDEX4 | 30+ | 30+ |
| Hybrid 128x96 / sharp 320x200 | 12.9 | 21.4 |
| Hybrid 240x150 / sharp 320x200 | 9.0 | 14.9 |
| ECM 256x192 | 10.8 | 14.7 |
| ECM 128x192 · two-pixel blocks | 16.0 | 21.9 |
| ECM_ULA+ 256x192 | 9.5 | 13.0 |
| ECM_ULA+ 128x192 · two-pixel blocks | 15.8 | 21.6 |
| ECM_ULA+ 64x192 · four-pixel blocks | 16.7 | 22.9 |

Native ECM 128x192 uses two-pixel blocks. ECM_ULA+ 64x192 uses four-pixel blocks, an implicit F0 bitmap and only 6144 attribute bytes per output page. All five ECM profiles render real Timex DF bytes in both backends. Fitting routines are reused from the original MIT-licensed DOOM display adapter; Crown render/packing/scanout cycles are measured anew.

[All configurations and downloads](https://jon0x0.github.io/ts2068/accelerator/picovideo/crown/hardware-configurations.html) · [Moving cycle evidence](https://jon0x0.github.io/ts2068/accelerator/picovideo/evidence/moving-report.json)

## Controlled results

Every resolution/algorithm combination uses the same frozen entry-room, dock/water and close-dragon/sword scenes. Cold draw includes graphics initialization and room preprocessing. Stationary draw repeats the same camera/scene after setup; animated rendering is still executed. These three scenes are representative, not a proof of the worst possible gameplay workload.

| Profile | Algorithm | Cold draw ms @300 MHz | Stationary draw ms @300 MHz |
|---|---|---:|---:|
| 320x200 INDEX8 | Grid raycaster | 40.17 | 37.79 |
| 320x200 INDEX8 | BSP sectors only | 40.59 | 37.89 |
| 320x200 INDEX8 | Sector 2.5D fast | 28.03 | 24.38 |
| 256x192 INDEX8 | Grid raycaster | 38.09 | 35.77 |
| 256x192 INDEX8 | BSP sectors only | 38.49 | 35.84 |
| 256x192 INDEX8 | Sector 2.5D fast | 26.75 | 23.33 |
| 240x150 INDEX8 | Grid raycaster | 29.43 | 27.16 |
| 240x150 INDEX8 | BSP sectors only | 29.82 | 27.23 |
| 240x150 INDEX8 | Sector 2.5D fast | 20.97 | 17.65 |
| 160x100 INDEX8 | Grid raycaster | 17.49 | 15.30 |
| 160x100 INDEX8 | BSP sectors only | 17.86 | 15.34 |
| 160x100 INDEX8 | Sector 2.5D fast | 12.56 | 9.55 |
| 320x200 INDEX4 | Grid raycaster | 43.61 | 41.00 |
| 320x200 INDEX4 | BSP sectors only | 44.03 | 41.10 |
| 320x200 INDEX4 | Sector 2.5D fast | 31.47 | 27.59 |
| 256x192 INDEX4 | Grid raycaster | 38.02 | 35.44 |
| 256x192 INDEX4 | BSP sectors only | 38.42 | 35.52 |
| 256x192 INDEX4 | Sector 2.5D fast | 26.68 | 23.01 |
| 160x100 INDEX4 | Grid raycaster | 17.70 | 15.19 |
| 160x100 INDEX4 | BSP sectors only | 18.08 | 15.24 |
| 160x100 INDEX4 | Sector 2.5D fast | 12.77 | 9.44 |
| Hybrid 160x100 / sharp 320x200 | Grid raycaster | 28.26 | 25.89 |
| Hybrid 160x100 / sharp 320x200 | BSP sectors only | 28.64 | 25.94 |
| Hybrid 160x100 / sharp 320x200 | Sector 2.5D fast | 18.65 | 15.46 |
| 128x96 INDEX8 | Grid raycaster | 15.69 | 13.52 |
| 128x96 INDEX8 | BSP sectors only | 16.06 | 13.55 |
| 128x96 INDEX8 | Sector 2.5D fast | 11.16 | 8.26 |
| 128x96 INDEX4 | Grid raycaster | 15.94 | 13.43 |
| 128x96 INDEX4 | BSP sectors only | 16.31 | 13.47 |
| 128x96 INDEX4 | Sector 2.5D fast | 11.41 | 8.18 |
| Hybrid 128x96 / sharp 320x200 | Grid raycaster | 26.99 | 24.62 |
| Hybrid 128x96 / sharp 320x200 | BSP sectors only | 27.36 | 24.66 |
| Hybrid 128x96 / sharp 320x200 | Sector 2.5D fast | 17.60 | 14.51 |
| Hybrid 240x150 / sharp 320x200 | Grid raycaster | 35.31 | 32.93 |
| Hybrid 240x150 / sharp 320x200 | BSP sectors only | 35.71 | 33.01 |
| Hybrid 240x150 / sharp 320x200 | Sector 2.5D fast | 23.92 | 20.49 |
| ECM 256x192 | Grid raycaster | 49.21 | 42.76 |
| ECM 256x192 | BSP sectors only | 49.61 | 42.83 |
| ECM 256x192 | Sector 2.5D fast | 37.87 | 30.32 |
| ECM 128x192 · two-pixel blocks | Grid raycaster | 37.01 | 30.93 |
| ECM 128x192 · two-pixel blocks | BSP sectors only | 37.37 | 30.97 |
| ECM 128x192 · two-pixel blocks | Sector 2.5D fast | 27.62 | 20.82 |
| ECM_ULA+ 256x192 | Grid raycaster | 56.97 | 46.27 |
| ECM_ULA+ 256x192 | BSP sectors only | 57.37 | 46.34 |
| ECM_ULA+ 256x192 | Sector 2.5D fast | 45.64 | 33.83 |
| ECM_ULA+ 128x192 · two-pixel blocks | Grid raycaster | 40.97 | 31.19 |
| ECM_ULA+ 128x192 · two-pixel blocks | BSP sectors only | 41.33 | 31.23 |
| ECM_ULA+ 128x192 · two-pixel blocks | Sector 2.5D fast | 31.59 | 21.08 |
| ECM_ULA+ 64x192 · four-pixel blocks | Grid raycaster | 41.35 | 29.12 |
| ECM_ULA+ 64x192 · four-pixel blocks | BSP sectors only | 41.69 | 29.14 |
| ECM_ULA+ 64x192 · four-pixel blocks | Sector 2.5D fast | 32.92 | 20.15 |

## Projected hardware FPS

The in-game comparison selects 150/252/300 MHz, generic/optimized RGB888 scanout and a 10/20/30% reserve. This table uses **20%**, matching the candidate presets. Scanout is charged **60 times per second** and the remaining cycles pay for drawing, capped at the present 30 Hz game-update target:

`projected fps = min(30, max(0, (0.80 × CPU_Hz − 60 × scanout_cycles) / draw_cycles))`

A zero budget means the assumed refresh/reserve cost exhausts the model. Optimized scanout executes the shared pv_render_line_rgb888_lut routine used by the firmware adapter with PV_SCANOUT_FAST=ON. It packs palette colours, repeats integer-scaled pixels and avoids redundant border fills, preserving every output pixel. The model conservatively rebuilds the palette each refresh; firmware caches it for the active frame.

| Candidate (fast renderer) | CPU MHz | Generic scanout cold / stationary fps | Optimized scanout cold / stationary fps |
|---|---:|---:|---:|
| 320x200 INDEX8 | 252 | 0.0 / 0.0 | 6.9 / 7.9 |
| 320x200 INDEX8 | 300 | 0.0 / 0.0 | 11.5 / 13.2 |
| 240x150 INDEX8 | 252 | 0.0 / 0.0 | 3.5 / 4.1 |
| 240x150 INDEX8 | 300 | 0.0 / 0.0 | 9.6 / 11.4 |
| Hybrid 240x150 / sharp 320x200 | 252 | 0.0 / 0.0 | 8.1 / 9.4 |
| Hybrid 240x150 / sharp 320x200 | 300 | 0.0 / 0.0 | 13.4 / 15.7 |
| Hybrid 160x100 / sharp 320x200 | 252 | 0.0 / 0.0 | 10.4 / 12.5 |
| Hybrid 160x100 / sharp 320x200 | 300 | 0.0 / 0.0 | 17.2 / 20.8 |
| Hybrid 128x96 / sharp 320x200 | 252 | 0.0 / 0.0 | 11.0 / 13.3 |
| Hybrid 128x96 / sharp 320x200 | 300 | 0.0 / 0.0 | 18.3 / 22.2 |
| 128x96 INDEX8 | 252 | 3.0 / 4.0 | 30.0 / 30.0 |
| 128x96 INDEX8 | 300 | 14.4 / 19.5 | 30.0 / 30.0 |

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
