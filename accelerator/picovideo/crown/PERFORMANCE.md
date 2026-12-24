# Crown video modes and the route past 10 fps

See the [custom hybrid mode plan](https://github.com/jon0x0/ts2068/blob/main/accelerator/picovideo/FAST-MODE.md) for the concrete DMA-cache design, SRAM layout and ranked general optimizations. Its packing/layout test passes against the existing HDMI generator; it is not integrated into physical firmware.

For moving-camera comparisons and renderable native ECM/ECM_ULA+ profiles, use [the configuration table](https://jon0x0.github.io/ts2068/accelerator/picovideo/crown/hardware-configurations.html) and [moving results](SECTORS.md). The drawing table below retains first-frame setup costs for reference. Native modes use actual Timex bitmap/8x1 attributes and local scanout; the reduced 128x192 and 64x192 fitting routines come from the DOOM port. These are **Cortex-M33 instruction-model estimates, not measured board frame rates**. Native C, browser WASM and M33 pixels are checked for every profile. Each profile covers 15 scenes, including water, treasure, stairs, three sword attacks and two close-dragon combat stress scenes. The browser uses the real target surface size and packed format; reduced modes cast fewer rays and render fewer world rows.

## Storage and drawing

| Profile | Two colour pages | Entry draw, ms at 300 MHz | Worst tested draw, ms at 300 MHz |
|---|---:|---:|---:|
| 320x200 INDEX8 | 128,000 B | 22.10 | 40.80 |
| 256x192 INDEX8 | 98,304 B | 21.16 | 38.04 |
| 240x150 INDEX8 | 72,000 B | 16.35 | 29.22 |
| 160x100 INDEX8 | 32,000 B | 9.12 | 16.80 |
| 320x200 INDEX4 | 64,000 B | 25.56 | 44.42 |
| 256x192 INDEX4 | 49,152 B | 21.27 | 38.29 |
| 160x100 INDEX4 | 16,000 B | 9.40 | 17.16 |
| Hybrid 160x100 world / 320x200 overlays | 128,000 B | 12.34 | 27.01 |
| 128x96 INDEX8 | 24,576 B | 7.80 | 14.85 |
| 128x96 INDEX4 | 12,288 B | 8.10 | 15.22 |
| Hybrid 128x96 world / 320x200 overlays | 128,000 B | 11.23 | 25.54 |
| Hybrid 240x150 world / 320x200 overlays | 128,000 B | 18.56 | 34.89 |
| ECM 256x192 | 24,576 B | 31.77 | 47.67 |
| ECM 128x192 | 24,576 B | 21.18 | 35.64 |
| ECM ULA+ 256x192 | 24,576 B | 38.58 | 55.50 |
| ECM ULA+ 128x192 | 24,576 B | 24.85 | 39.68 |
| ECM ULA+ 64x192 | 12,288 B | 26.45 | 40.38 |
| ECM clear colour 256x192 | 24,576 B | 30.77 | 46.67 |
| ECM clear colour 128x192 | 24,576 B | 21.15 | 35.66 |

INDEX4 means **16 colours on the complete bitmap**, not 256 colours selected independently per pixel. This test uses a shared 16-colour palette and packs high nibble first. The source sprites were already INDEX4, expanded into palette banks in the INDEX8 framebuffer. Changing the target to INDEX4 saves RAM but adds remapping/packing and can lose detail. It does not halve raycasting or lighting work.

Hybrid modes render a reduced dungeon/creature view, then draw the sword, arrows, map, messages and treasure close-ups at 320×200. They preserve text and weapon detail, but still allocate two 64,000-byte INDEX8 pages and scan out 200 unique rows. Pure low-resolution modes also reduce framebuffer and scanout work. All modes retain the same field of view and displayed rectangle; pixels in 256×192 and 128×96 are rescaled to that rectangle.

Changing profile rebuilds video resources and resets the scene-link baseline while retaining the game coordinator and quest. Profile selection currently uses the fixture configuration entry point on the video CPU; it is not a new PVA1 command. The physical PicoCart port will need an explicit profile-control message or negotiated setup. Existing scene packets remain 127 words.

## Exactly where the RGB888 reduction comes from

This particular gain is a software scanline-preparation optimization at the same resolution and colours. It is not itself a new display mode. The measured crown_refresh_fast wrapper calls the shared pv_render_line_rgb888_lut routine. The firmware adapter now uses it with PV_SCANOUT_FAST=ON.

For the same 320×200 INDEX8 scene displayed inside 640×480, the M33 model reports **5,332,897 → 2,265,174 cycles per complete HDMI refresh**, a **57.5% reduction** (about 2.35× faster). This is separate from the cost of drawing the game frame.

The generic path first fills all 640 output pixels with the border colour. For a picture row, it then overwrites all 640, using the X-map to fetch an indexed pixel, reading three RGB palette components, and combining them into a 32-bit output word. At 2× scaling, neighbouring pixels repeat the same source index and colour work.

The model builds a 256-entry packed 32-bit RGB lookup once per refresh; firmware caches it until the active frame changes. On 320-wide rows it processes 320 source pixels, looks each colour up once, and writes two adjacent copies. The 160/128-wide cases use four/five copies. Picture rows skip the redundant border fill; true border rows are cleared normally. Noninteger scale factors retain their X-map but still benefit from the packed palette and removed clear.

```c
// Conceptual old inner loop, 640 iterations:
rgb = palette[source[xmap[x]]];
out[x] = (rgb.r << 16) | (rgb.g << 8) | rgb.b;

// New 320-wide specialization, 320 iterations:
packed = packed_palette[source[x]];
out[2*x] = out[2*x+1] = packed;
```

Both measurements keep the same repeated-vertical-row copies. Eliminating those copies by reusing DMA row pointers is a further optimization, not part of this measured result. Likewise, the proposed RGB332 frame cache is a separate custom-mode design.

A separate verification build compares **all 87,552,000 output pixels** across 285 native scene/profile cases with the generic RGB888 routine; every pixel matches. The exhaustive comparison is compiled out of the timed M33 build. See [scanout verification](https://jon0x0.github.io/ts2068/accelerator/picovideo/evidence/scanout-verification.json). Compiler/library and physical-timing limits below still apply.

## HDMI refresh is a separate recurring cost

The existing board adapter expands a logical row to a 640-pixel HDMI line, then copies repeated lines into a ring. This work recurs at **60 display refreshes/s**, even if the game updates at 10 fps. Core 1 currently services the TS2068 bus; the foreground renderer and video servicing compete on core 0. HSTX/DMA transmits video but does not perform arbitrary palette lookups or raycasting.

Three paths were executed on the M33 model:

- **Current RGB888:** existing pv_render_line_rgb888 and the board repeated-row copy policy.
- **Existing RGB565 alternative:** pv_render_line, with half-sized line copies; corresponds to PV_SCANOUT_RGB888=OFF. The game can still have 256 palette colours, quantized to 5/6/5 RGB output. This is distinct from a 4-bit/16-colour framebuffer.
- **Optimized RGB888:** packed palette lookup plus explicit integer pixel repeats for 320, 160 and 128 widths. The output is checked against the current path. The shared pv_render_line_rgb888_lut routine is also enabled in the firmware adapter by PV_SCANOUT_FAST=ON.

| Profile | Current RGB888 cycles / display refresh | RGB565 cycles | Optimized RGB888 cycles |
|---|---:|---:|---:|
| 320x200 INDEX8 | 5,332,897 | 2,903,558 | 2,265,174 |
| 256x192 INDEX8 | 5,173,209 | 2,815,110 | 3,457,310 |
| 240x150 INDEX8 | 4,334,847 | 2,350,758 | 2,994,974 |
| 160x100 INDEX8 | 3,336,797 | 1,797,958 | 1,548,774 |
| 320x200 INDEX4 | 5,588,693 | 3,672,554 | 2,522,170 |
| 256x192 INDEX4 | 5,418,773 | 3,553,346 | 3,581,146 |
| 160x100 INDEX4 | 3,464,693 | 2,182,454 | 1,613,270 |
| Hybrid 160x100 world / 320x200 overlays | 5,332,897 | 2,903,558 | 2,265,174 |
| 128x96 INDEX8 | 3,256,953 | 1,753,734 | 1,466,846 |
| 128x96 INDEX4 | 3,379,733 | 2,122,850 | 1,516,474 |
| Hybrid 128x96 world / 320x200 overlays | 5,332,897 | 2,903,558 | 2,265,174 |
| Hybrid 240x150 world / 320x200 overlays | 5,332,897 | 2,903,558 | 2,265,174 |
| ECM 256x192 | 3,617,196 | 1,343,291 | 1,580,748 |
| ECM 128x192 | 3,617,196 | 1,343,291 | 1,580,748 |
| ECM ULA+ 256x192 | 3,617,196 | 1,343,291 | 1,580,748 |
| ECM ULA+ 128x192 | 3,617,196 | 1,343,291 | 1,580,748 |
| ECM ULA+ 64x192 | 3,911,340 | 1,300,283 | 1,598,604 |
| ECM clear colour 256x192 | 3,617,196 | 1,343,291 | 1,580,748 |
| ECM clear colour 128x192 | 3,617,196 | 1,343,291 | 1,580,748 |

The browser RGBA readback is measured separately and is **not** charged as if it were hardware HDMI. The refresh probes include all 480 active output lines, including the 80-line letterbox and repeated-row copies. They exclude HDMI islands/audio generation, interrupt latency, bus contention, XIP cache stalls and electrical behaviour. The fixture uses -O2/newlib; the board uses -O3 and SDK/ROM memory routines. Their timings must not be treated as identical. A tiny rolling sample checksum is included. Model totals that exceed the CPU budget flag a performance risk; they do not establish how an unmeasured board behaves.

## Combined CPU budgets at 252 and 300 MHz

A deliberately explicit estimate reserves 10% of the CPU for other work, charges the refresh path 60 times per second, then divides the remaining cycles by the **worst tested draw**:

`render ceiling = max(0, (0.90 × CPU_Hz − 60 × refresh_cycles) / worst_draw_cycles)`

The reserve is an assumption, not a measurement. Values below are capped at the present 30 scene-updates/s target. They are headroom comparisons, not predicted physical FPS. Zero means the assumed refresh/reserve budget is already exhausted.

| Profile | Current RGB888 252 / 300 MHz | RGB565 252 / 300 MHz | Optimized RGB888 252 / 300 MHz |
|---|---:|---:|---:|
| 320x200 INDEX8 | 0.0 / 0.0 | 4.3 / 7.8 | 7.4 / 11.0 |
| 256x192 INDEX8 | 0.0 / 0.0 | 5.1 / 8.9 | 1.7 / 5.5 |
| 240x150 INDEX8 | 0.0 / 1.1 | 9.8 / 14.7 | 5.4 / 10.3 |
| 160x100 INDEX8 | 5.3 / 13.8 | 23.6 / 30+ | 26.6 / 30+ |
| 320x200 INDEX4 | 0.0 / 0.0 | 0.5 / 3.7 | 5.7 / 8.9 |
| 256x192 INDEX4 | 0.0 / 0.0 | 1.2 / 4.9 | 1.0 / 4.8 |
| 160x100 INDEX4 | 3.7 / 12.1 | 18.6 / 27.0 | 25.2 / 30+ |
| Hybrid 160x100 world / 320x200 overlays | 0.0 / 0.0 | 6.5 / 11.8 | 11.2 / 16.5 |
| 128x96 INDEX8 | 7.0 / 16.7 | 27.3 / 30+ | 30+ / 30+ |
| 128x96 INDEX4 | 5.3 / 14.7 | 21.8 / 30+ | 29.7 / 30+ |
| Hybrid 128x96 world / 320x200 overlays | 0.0 / 0.0 | 6.9 / 12.5 | 11.9 / 17.5 |
| Hybrid 240x150 world / 320x200 overlays | 0.0 / 0.0 | 5.0 / 9.2 | 8.7 / 12.8 |
| ECM 256x192 | 0.7 / 3.7 | 10.2 / 13.2 | 9.2 / 12.2 |
| ECM 128x192 | 0.9 / 5.0 | 13.7 / 17.7 | 12.3 / 16.4 |
| ECM ULA+ 256x192 | 0.6 / 3.2 | 8.8 / 11.4 | 7.9 / 10.5 |
| ECM ULA+ 128x192 | 0.8 / 4.4 | 12.3 / 15.9 | 11.1 / 14.7 |
| ECM ULA+ 64x192 | 0.0 / 2.9 | 12.3 / 15.8 | 10.8 / 14.4 |
| ECM clear colour 256x192 | 0.7 / 3.8 | 10.4 / 13.5 | 9.4 / 12.5 |
| ECM clear colour 128x192 | 0.9 / 5.0 | 13.7 / 17.7 | 12.3 / 16.4 |

The machine-readable report also contains 150 MHz budgets, individual scene costs, hashes and browser readback cycles.

## Practical route to more than 10 fps

1. Prefer **240×150 or 320×200 detail with sharp 320×200 overlays** for normal play. Keep 128×96 as an optional low-end/reference mode. First combine colour-preserving scanout optimization with background/sprite caching; keep 256 colours unless RAM is the binding constraint.
2. Test the existing **RGB565 scanout build**, and/or validate the integrated packed-palette RGB888 fast path against physical row deadlines. Scanout optimization provides more benefit here than nibble packing.
3. Consider DMA pointer reuse for identical lines, instead of copying all repeated rows. This needs correct line-buffer lifetime, render-ahead and frame-retirement ownership; its additional benefit has not been measured here.
4. For a custom hardware-friendly mode, evaluate fixed **RGB332** output or pre-expanded RGB565 rows feeding HSTX/DMA. RGB332 gives 256 fixed colours without arbitrary palette lookup; pre-expansion trades RAM for fewer refresh-time computations. Neither path is implemented or benchmarked here. A banked 4-bit scheme needs explicit bank metadata/overlays and will not automatically be faster than INDEX8.
5. Keep hot rendering loops and lookup tables in SRAM where practical, avoid division per pixel, and cache static background/room work. The slowest tested close combat scene, not an empty room, must fit the admission budget.
6. Preserve the work-slice scheduler: 25 target rows per callback means 8 callbacks at 200/192 rows, 6 at 150, and 4 at 100/96. The existing demo profile schedules 240 work slices/s, not 240 finished frames/s. A mistaken 30 callbacks/s caps a 200-row frame at 3.75 fps. Decouple elapsed-time game simulation from rendering and coalesce stale scene updates on the real port.

## Clock and physical acceptance

The imported video clocks_start currently configures **252 MHz CPU** and HSTX at CPU/2. The requested **300 MHz overclock** is included as a linear cycle-budget projection. Keep the validated video clock configuration when using that profile: merely changing 252 to 300 while keeping CPU/2 changes the HSTX source clock from 126 to 150 MHz, so a 60 Hz HDMI budget cannot be assumed unchanged. This workspace has not established the required 300 MHz video-clock configuration. The 150 MHz comparison is the rated-clock baseline; RP2350 provides two cores and 520 KB SRAM ([Raspberry Pi specification](https://www.raspberrypi.com/products/rp2350/), [datasheet](https://pip-assets.raspberrypi.com/categories/1214-rp2350/documents/RP-008373-DS-4-rp2350-datasheet.pdf)).

To accept >10 fps on boards: package resident Crown art/receiver (the large linked fixture does not fit the current 32 KiB module slot), port the host Python game rules to PicoCart, then measure DWT/time_us render durations, completed/displayed frame IDs and module deadlines under gameplay. Run dock water, maximum-size dragon/fire, sword contact, red hit flash, treasure, room/door changes and bus/audio traffic for sustained runs. Read the existing METRICS counters: render-late, HDMI-slot-late and audio-underruns must stay clear. The PVA1 link is already a small modeled cost: representative motion is 92 bytes including reply, 0.92 ms at the assumed 100 kB/s. Verify physical turnaround rather than transporting complete frames.

More than 10 fps means **under 100 ms between completed visible game frames**, not a 60 Hz display repeatedly showing the same image. The final acceptance is a physical measurement with a safety margin, not this model.

## Reproduce

Run under WSL/Linux: `python3 tools/make_crown_web_fixtures.py`, `python3 tools/make_crown_mode_fixtures.py`, `python3 tools/test_crown_sectors.py`, `python3 tools/make_crown_moving_fixtures.py`, and `python3 tools/build_crown_web.py --compile-only`. Then run `node tests/test_crown_modes.js`, `node tests/test_crown_sectors.js` and `node tests/test_crown_moving.js` with a modern Node, and `python tools/report_crown_performance.py`. The mode test checks native/WASM/M33 image parity, packed page allocation, upload fallback and split-link mode changes.

[Raw mode evidence](https://jon0x0.github.io/ts2068/accelerator/picovideo/evidence/mode-report.json) · [Visual mode comparison](https://jon0x0.github.io/ts2068/accelerator/picovideo/evidence/video-mode-review.png)
