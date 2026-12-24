# A custom Crown hybrid mode and general optimization plan

The preferred playing target is **240×150 or full 320×200 world detail with sharp 320×200 weapons/UI**. Keep 128×96 as an optional low-end/reference mode; it is not the preferred playing experience. First pursue background/sprite caching and the colour-preserving scanout optimization. A **custom layered renderer with a DMA-ready output cache** is the maximum-throughput candidate. The dungeon, creatures, weapon and HUD do not need to share one rendering resolution. HDMI only needs a valid final pixel stream. The fastest practical candidate below keeps the current artwork and animation geometry, but trades the arbitrary palette for fixed RGB332 colour precision. The existing RGB888 hybrid remains the colour-preserving option.

This is a concrete, tested **packing/DMA-layout prototype**, not an installed hardware mode or a measured board frame rate. The 12 playable resolution/colour options are separate and already work in both browser backends. The proposed mode is defined in `firmware/graphics/pv_crown_dma_mode.h`; `tests/test_crown_dma_mode.c` checks it against the existing HDMI command-list builder.

## What scanout optimization means

Currently the CPU repeatedly reads indexed pixels, looks up RGB colours, expands to 640-pixel RGB888 lines, and copies duplicate rows into a ring. It does this at every 60 Hz HDMI refresh, even if no game pixel changed. The renderer is competing with that recurring work.

The proposed mode pays conversion/scaling **once when a new game frame is composed**. DMA then reads the completed cache, and HSTX performs TMDS encoding. Repeated vertical lines point to the same immutable memory. The foreground CPU no longer repaints/copies the picture at 60 Hz. It still handles frame ownership, HDMI/audio command work, input and the link; this does not make the entire video system CPU-free.

## Preferred colour-preserving hybrid

Use the existing two 320×200 INDEX8 pages (128,000 bytes), add a cached 240×150 world background (36,000 bytes), and keep weapons, text, map and treasure at 320×200. Those main buffers total 164,000 bytes inside the existing 196,608-byte arena, leaving 32,608 bytes for depth/masks/scratch and required allocation overhead. This is a proposed allocation, not an implemented background cache. Invalidate it on camera/geometry changes; update animated water/creatures separately. Combine it with the checked RGB888 lookup/repeat scanout optimization. It preserves the current palette and detailed artwork. The measured full-320×200 budget already reaches about 12.5 fps at projected 300 MHz with optimized scanout, before stationary-background and sprite-decoding improvements. Test this quality-preserving path before reducing the view to 128×96.

The DMA-cache design below is independent of the world's rendering resolution: the final cache always contains the composed 320×200 image, doubled horizontally. Its storage proof therefore applies to a sharper world too; rendering that sharper world costs more CPU. Do not combine the optional background allocation above with the DMA pool budget without accounting for both.

## Proposed mode

| Component | Specification |
|---|---|
| Physical HDMI timing | Existing 640×480p60 timing/blanking |
| Dungeon view | Prefer 240×150 or 320×200; retain 128×96/160×100 low-end options |
| Creatures | Low-resolution world initially; independently adjustable later |
| Sword, arrows, map, messages, treasure | Sharp 320×200 composition coordinates |
| Output cache | 640×200 RGB332; each composition pixel stored twice horizontally |
| Displayed image | Each cached row read twice, filling the existing 640×400 image rectangle |
| Borders | 40 black rows above and below |
| One cache page | 128,000 bytes |
| Front and back cache pages | 256,000 bytes |
| HSTX input | Four RGB332 pixels per FIFO word; encoded shift 8, refill after 4 pixels |
| Presentation | Build the back page, then switch a complete DMA list at vertical blank |

The current HDMI generator already accepts a per-row DMA address callback and a configurable row-word count. The test feeds it **160 words per active line** and checks all 480 active lines in both front/back lists, including the repeated-row pointers, borders, bounds and HSTX component rotations. Both lists have 1,006 blocks. This establishes layout compatibility with that generator; it does not exercise the electrical output or IRQ deadlines.

Raspberry Pi's [official HSTX DVI example](https://github.com/raspberrypi/pico-examples/blob/master/hstx/dvi_out_hstx_encoder/dvi_out_hstx_encoder.c) demonstrates RGB332 input and TMDS encoding. Keep the existing OpenSpand pin/lane routing; do not copy the example board's pin map.

## SRAM feasibility

The current generic graphics arena alone is 196,608 bytes, so two cache pages **do not fit there unchanged**. However, the current RGB888 scanout also reserves 40 full-width 32-bit line buffers: 102,400 bytes. A fast mode that never uses that ring can borrow both regions under exclusive ownership:

| Shared mode-owned pool | Bytes |
|---|---:|
| Existing graphics arena | 196,608 |
| Existing RGB888 line ring | 102,400 |
| Available as a reorganized union | **299,008** |
| Two RGB332 cache pages | 256,000 |
| Two complete DMA lists | 32,192 |
| Black row, palette LUT and two scratch rows | 1,536 |
| Prototype requirement | **289,728** |
| Remaining within this pool | **9,280** |

This requires a real allocator/static-layout change; those buffers are currently separate globals. The old generic layout and the new cache layout must be mutually exclusive. At mode entry/exit, drain/retire all DMA references, then change ownership and recreate the other layout. Do not overwrite active scanout buffers or assume the free memory is available to both layouts at once. Keep separate stack/IRQ headroom and check the complete final link map. The module slots do not need to be reclaimed for this base layout, though resident Crown asset packaging still needs implementation.

## Why this can be substantially faster

At 60 Hz, a 640×480 one-word-per-pixel RGB888 stream reads about **73.7 MB/s** of pixel data. RGB332 consumes **18.4 MB/s** for the same active lines. Those are pixel-payload calculations, excluding command/audio traffic. More significantly, it removes the recurring CPU palette expansion and repeated-line copies. At 10 new game frames/s, constructing a 128,000-byte back page writes only **1.28 MB/s**; at 20 fps, 2.56 MB/s. DMA still reads SRAM continuously, so bank/contention measurements remain necessary.

The current hybrid's worst tested draw is about 24.8 ms at projected 300 MHz, before this new cache-composition implementation. That suggests useful room inside a 100 ms target, but **the custom mode has no measured combined FPS yet**. Do not transfer the generic-mode budget table to this DMA design as if its IRQ, composition and bus costs had been measured.

RGB332 uses a fixed 256-colour cube instead of our arbitrary 256-entry palette. Metal gradients, jewels, fire and water will lose precision, especially blue. HSTX leaves unused low component bits zero in this configuration: maximum output is E0/E0/C0, not full white. A source palette/gamma pass and optional spatial dithering need visual review; they cannot recover missing precision. This behaviour is discussed in the [RP2350 documentation feedback](https://github.com/raspberrypi/pico-feedback/issues/454). The integrated RGB888 lookup/repeat fast path is a less intrusive path that keeps the current colours and already gives about 20 fps hybrid CPU headroom in the instruction model at 300 MHz.

## General optimization priorities

1. **Cache stationary geometry.** When position, heading, pitch, room geometry and doors are unchanged, reuse the low-resolution background/depth columns. Restore background under changed creature/weapon regions, then draw those overlays. Animate water using its own visible mask/phase. A 128×96 indexed background is 12,288 bytes; budget it separately, since it exceeds the base pool’s 9,280-byte spare space. Doors, stairs, room changes and camera movement must invalidate the relevant cache. This is particularly valuable for stationary sword battles.

2. **Remove repeated sprite decoding.** `crown_sample` restarts an RLE-row walk for each sampled pixel. Decode a needed creature row once, or cache the current pose as dense INDEX4. For the rotated sword/gauntlet, consider dense INDEX4 source art in flash for constant-time affine sampling. Flash space is cheaper than repeatedly scanning runs. Preserve transparency, row bounds, depth tests and the rigid weapon design, then compare pixel hashes.

3. **Precompute sampling and lighting.** Cache output-to-source X/Y maps rather than dividing for each output pixel. Use incremental texture coordinates, reciprocal/height tables and pre-shaded palette banks. Skip floor/ceiling pixels already hidden by walls or sprites, and store compact visible spans. Keep hot loops, the active palette and frequently used pose rows in SRAM; measure flash/XIP behaviour on the board. The fixture uses `-O2`/newlib while the board build uses `-O3` and SDK/ROM memory routines, so their timing cannot be treated as identical.

4. **Use different resolutions per layer.** Start with 128×96 walls/world, keep weapon/UI/treasures at 320×200, and test an even coarser floor/ceiling layer. Increase creature resolution independently if it improves the art. Compose these layers into one simple DMA-friendly cache format. This is easier to bound than changing the HSTX pixel format mid-line. Adaptive quality should reduce world work under load, never change game rules or weapon hit timing.

5. **Separate clocks and queues.** Keep rules/input at their own elapsed-time rate; render the latest complete scene at 10–30 fps. Coalesce obsolete visual snapshots, preserve reliable game events, and avoid a backlog of whole frames. The PicoCart model's typical movement delta is already only 92 bytes including reply; the renderer/scanout is the first target, not bulk framebuffer transport.

6. **Integrate the smallest proven scanout change first.** Put the packed RGB888 palette lookup and repeated-row pointer reuse into the actual adapter, then compare the DMA-cache mode. Consider the existing RGB565 output path if its slight colour loss is acceptable. Packed 4 bpp is useful for memory, but does not automatically speed world rendering or palette expansion. It was slightly slower in these tests.

7. **Measure and select the fastest acceptable mode.** Record separate render, compose, frame-flip and video-service times at 252/300 MHz. Use maximum-size dragon/fire, weapon contact, red flash, animated water and door transitions with bus/audio traffic. Check completed/displayed frame IDs, render-late, HDMI-slot-late and audio underruns. Prefer a measured 15–20 fps margin to a barely passing 10 fps result. The 300 MHz profile must keep a valid independent HDMI clock; increasing the CPU while retaining the current CPU/2 HSTX clock changes the display timing.

## Implementation boundary

Next physical work is the mode-owned memory union, DMA-list/frame-fence integration, and a compatible clock profile. Then wire the layered renderer's frame composer into the cache and run board acceptance. Full Crown assets/receiver packaging and the PicoCart rules port remain separate work. The browser's existing hybrid views already show the layer-resolution tradeoff; the DMA-only mode itself is not yet a selectable browser/backend option.

Reproduce the packing/layout check with `gcc -std=c11 -O2 -Wall -Wextra -Werror tests/test_crown_dma_mode.c -o crown-dma-mode-test`, then run that binary. [Raw plan test](https://jon0x0.github.io/ts2068/accelerator/picovideo/evidence/dma-mode-plan.json) · [Mode/timing analysis](https://github.com/jon0x0/ts2068/blob/main/accelerator/picovideo/PERFORMANCE.md).
