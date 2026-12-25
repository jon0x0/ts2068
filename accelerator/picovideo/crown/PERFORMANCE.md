# Crown video modes and the route past 10 fps

See the [custom hybrid mode plan](https://github.com/jon0x0/ts2068/blob/main/accelerator/picovideo/FAST-MODE.md) for the concrete DMA-cache design, SRAM layout and ranked general optimizations. Its packing/layout test passes against the existing HDMI generator; it is not integrated into physical firmware.

For moving-camera comparisons and renderable native ECM/ECM_ULA+ profiles, use [the configuration table](https://jon0x0.github.io/ts2068/accelerator/picovideo/crown/hardware-configurations.html) and [moving results](SECTORS.md). The drawing table below retains first-frame setup costs for reference. Native modes use actual Timex bitmap/8x1 attributes and local scanout; the reduced 128x192 and 64x192 fitting routines come from the DOOM port. These are **Cortex-M33 instruction-model estimates, not measured board frame rates**. Native C, browser WASM and M33 pixels are checked for every profile. Each profile covers [{'name': '1-1', 'drawCycles': 6430989, 'browserReadbackCycles': 5696466, 'sha256': '9a0fe13a99a679ee81aaaaef2d28a52f2aa6df17d000e90ba26e47f79749d9d7'}, {'name': '1-16', 'drawCycles': 6505128, 'browserReadbackCycles': 5696466, 'sha256': '8059dd5d305b2802e8dd87f2d84cff340c25b7ba95d3dc25b216b2c54dc41286'}, {'name': '2-3', 'drawCycles': 6215927, 'browserReadbackCycles': 5696466, 'sha256': 'd8cd35a078b380da69571a91720c0bcb543cc6ee251aa3e4a179fd5f86cc3512'}, {'name': '3-20', 'drawCycles': 10286457, 'browserReadbackCycles': 5696466, 'sha256': '2551c33e3c9df9afb6e729bd96f937aaa62e074f17001db17548aac4c337eb4e'}, {'name': '3-40', 'drawCycles': 6490438, 'browserReadbackCycles': 5696466, 'sha256': '5d8fcaede586e16ab59021ec82de114c42bd216e2cb5fe1b91eca9f445b60871'}, {'name': 'treasure-4-10', 'drawCycles': 5494993, 'browserReadbackCycles': 5696466, 'sha256': '34a61e9791864f1930b079218d3416f48c975eb794413b155249cbee7e395f07'}, {'name': 'treasure-4-100', 'drawCycles': 5530194, 'browserReadbackCycles': 5696466, 'sha256': 'a9b4f1e75db53c75444d40a4d6e6c6e98170f3afe5d56295ac8354a191415aea'}, {'name': 'treasure-15-100', 'drawCycles': 5788142, 'browserReadbackCycles': 5696466, 'sha256': '6992128dba438cca60a0fcb772128ddfdcde3609ffc59907ad57d58424023448'}, {'name': 'stairs-down', 'drawCycles': 8863390, 'browserReadbackCycles': 5696466, 'sha256': '95bc84cc8f9819fae98f0a172c39124a36d6f03684f7af8816355fdc04288946'}, {'name': 'stairs-up', 'drawCycles': 5381116, 'browserReadbackCycles': 5696466, 'sha256': 'c51d4b8ccb57b402ce2fbb602b0731f85673b756c2f62ed6a886ad228359dfcb'}, {'name': 'sword-contact-0', 'drawCycles': 10455948, 'browserReadbackCycles': 5696466, 'sha256': 'a2eb4f4e4b5e5aa6b7a0cca6b89f07583bac155eb9d5951542464845f2823761'}, {'name': 'sword-contact-1', 'drawCycles': 9696825, 'browserReadbackCycles': 5696466, 'sha256': '17a75b93ab7bb5d4c64581de34a2188079a651b8350a14bbd0a0884730ea3970'}, {'name': 'sword-contact-2', 'drawCycles': 7944365, 'browserReadbackCycles': 5696466, 'sha256': '88c9cf0672fecc8ef9cddfcbbea971732ce08952afee7110bd639849dcd0148d'}, {'name': 'bow-forward-8', 'drawCycles': 12690891, 'browserReadbackCycles': 5696466, 'sha256': 'cf411b18445a3d0a4acd585d980b2f0453d278a09db17c870891579853d5cf1a'}, {'name': 'bow-forward-12', 'drawCycles': 12761932, 'browserReadbackCycles': 5696466, 'sha256': '5fdffa93d76320bd7726a35ba2208eb8ff8d46bd309b214d9feaf6f100ed04c7'}, {'name': 'bow-forward-19', 'drawCycles': 12609764, 'browserReadbackCycles': 5696466, 'sha256': '205e41121b04c2a6e62871869019595bcca06d52ab87c1969199840c27e6447c'}, {'name': 'gloves-0-0', 'drawCycles': 8912196, 'browserReadbackCycles': 5696466, 'sha256': '5924c9cd5886c9e83dc88f148cb0e51489500ff406df33e3942482f8b4f77994'}, {'name': 'gloves-0-1', 'drawCycles': 12799207, 'browserReadbackCycles': 5696466, 'sha256': '5fdffa93d76320bd7726a35ba2208eb8ff8d46bd309b214d9feaf6f100ed04c7'}, {'name': 'gloves-1-0', 'drawCycles': 9015269, 'browserReadbackCycles': 5696466, 'sha256': 'e149100fa8621466437b2a0b6dd8a20d2a986f96dede778bc98c5681572cfb9f'}, {'name': 'gloves-1-1', 'drawCycles': 12960361, 'browserReadbackCycles': 5696466, 'sha256': '314070c9b49329bf198cd0b1bacfa26f64ff8287173739c4ec47527d43feeb38'}, {'name': 'gloves-2-0', 'drawCycles': 9015492, 'browserReadbackCycles': 5696466, 'sha256': '8dfc81dfa683b31df175c3925b82f1065639f60b2679a877e8eb8c9daa6d9764'}, {'name': 'gloves-2-1', 'drawCycles': 12960584, 'browserReadbackCycles': 5696466, 'sha256': '6b2dea53d2b15a1de0f9e11029191ff6b4dadc5c0e076fecdbfb7800d8ece951'}, {'name': 'stress-close-dragon-0', 'drawCycles': 11148190, 'browserReadbackCycles': 5696466, 'sha256': '2629c9db954c318530c003ddbc5d8d694d5749f6fff5e7b922f647d480b9e75c'}, {'name': 'stress-close-dragon-1', 'drawCycles': 12331830, 'browserReadbackCycles': 5696466, 'sha256': 'a9b1abaf19d492e740b298bbb84b628ab0455ca8e16d1c962c1ff439af2ca029'}] scenes, including water, treasure, stairs, three sword attacks and two close-dragon combat stress scenes. The browser uses the real target surface size and packed format; reduced modes cast fewer rays and render fewer world rows.

## Storage and drawing

| Profile | Two colour pages | Entry draw, ms at 300 MHz | Worst tested draw, ms at 300 MHz |
|---|---:|---:|---:|
| 320x200 INDEX8 | 128,000 B | 21.44 | 43.20 |
| 256x192 INDEX8 | 98,304 B | 20.98 | 41.77 |
| 240x150 INDEX8 | 72,000 B | 16.22 | 32.11 |
| 160x100 INDEX8 | 32,000 B | 9.05 | 19.02 |
| 320x200 INDEX4 | 64,000 B | 24.89 | 46.81 |
| 256x192 INDEX4 | 49,152 B | 21.08 | 42.01 |
| 160x100 INDEX4 | 16,000 B | 9.32 | 19.36 |
| Hybrid 160x100 world / 320x200 overlays | 128,000 B | 12.16 | 33.92 |
| 128x96 INDEX8 | 24,576 B | 7.74 | 17.14 |
| 128x96 INDEX4 | 12,288 B | 8.03 | 17.50 |
| Hybrid 128x96 world / 320x200 overlays | 128,000 B | 11.06 | 32.83 |
| Hybrid 240x150 world / 320x200 overlays | 128,000 B | 18.26 | 40.02 |
| ECM fast vivid 256x192 | 24,576 B | 28.02 | 48.22 |
| ECM fast vivid 128x192 | 24,576 B | 15.56 | 35.72 |
| ECM ULA+ 256x192 | 24,576 B | 38.37 | 61.86 |
| ECM ULA+ 128x192 | 24,576 B | 24.82 | 47.61 |
| ECM ULA+ 64x192 | 12,288 B | 26.26 | 48.52 |
| ECM Sierra vivid 256x192 | 24,576 B | 74.84 | 95.27 |
| ECM Sierra vivid 128x192 | 24,576 B | 49.31 | 69.32 |

INDEX4 means **16 colours on the complete bitmap**, not 256 colours selected independently per pixel. This test uses a shared 16-colour palette and packs high nibble first. The source sprites were already INDEX4, expanded into palette banks in the INDEX8 framebuffer. Changing the target to INDEX4 saves RAM but adds remapping/packing and can lose detail. It does not halve raycasting or lighting work.

Hybrid modes render a reduced dungeon/creature view, then draw the sword, arrows, map, messages and treasure close-ups at 320×200. They preserve text and weapon detail, but still allocate two 64,000-byte INDEX8 pages and scan out 200 unique rows. Pure low-resolution modes also reduce framebuffer and scanout work. All modes retain the same field of view and displayed rectangle; pixels in 256×192 and 128×96 are rescaled to that rectangle.

Changing profile rebuilds video resources and resets the scene-link baseline while retaining the game coordinator and quest. Profile selection currently uses the fixture configuration entry point on the video CPU; it is not a new PVA1 command. The physical PicoCart port will need an explicit profile-control message or negotiated setup. Existing scene packets remain 127 words.

## Exactly where the RGB888 reduction comes from

This particular gain is a software scanline-preparation optimization at the same resolution and colours. It is not itself a new display mode. The measured crown_refresh_fast wrapper calls the shared pv_render_line_rgb888_lut routine. The firmware adapter now uses it with PV_SCANOUT_FAST=ON.

For the same 320×200 INDEX8 scene displayed inside 640×480, the M33 model reports **5,332,896 → 2,265,173 cycles per complete HDMI refresh**, a **57.5% reduction** (about 2.35× faster). This is separate from the cost of drawing the game frame.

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

A separate verification build compares **all 140,083,200 output pixels** across 456 native scene/profile cases with the generic RGB888 routine; every pixel matches. The exhaustive comparison is compiled out of the timed M33 build. See [scanout verification](https://jon0x0.github.io/ts2068/accelerator/picovideo/evidence/scanout-verification.json). Compiler/library and physical-timing limits below still apply.

## HDMI refresh is a separate recurring cost

The existing board adapter expands a logical row to a 640-pixel HDMI line, then copies repeated lines into a ring. This work recurs at **60 display refreshes/s**, even if the game updates at 10 fps. Core 1 currently services the TS2068 bus; the foreground renderer and video servicing compete on core 0. HSTX/DMA transmits video but does not perform arbitrary palette lookups or raycasting.

Three paths were executed on the M33 model:

- **Current RGB888:** existing pv_render_line_rgb888 and the board repeated-row copy policy.
- **Existing RGB565 alternative:** pv_render_line, with half-sized line copies; corresponds to PV_SCANOUT_RGB888=OFF. The game can still have 256 palette colours, quantized to 5/6/5 RGB output. This is distinct from a 4-bit/16-colour framebuffer.
- **Optimized RGB888:** packed palette lookup plus explicit integer pixel repeats for 320, 160 and 128 widths. The output is checked against the current path. The shared pv_render_line_rgb888_lut routine is also enabled in the firmware adapter by PV_SCANOUT_FAST=ON.

| Profile | Current RGB888 cycles / display refresh | RGB565 cycles | Optimized RGB888 cycles |
|---|---:|---:|---:|
| 320x200 INDEX8 | 5,332,896 | 2,903,557 | 2,265,173 |
| 256x192 INDEX8 | 5,173,208 | 2,815,109 | 3,457,309 |
| 240x150 INDEX8 | 4,334,846 | 2,350,757 | 2,994,973 |
| 160x100 INDEX8 | 3,336,796 | 1,797,957 | 1,548,773 |
| 320x200 INDEX4 | 5,588,692 | 3,672,553 | 2,522,169 |
| 256x192 INDEX4 | 5,418,772 | 3,553,345 | 3,581,145 |
| 160x100 INDEX4 | 3,464,692 | 2,182,453 | 1,613,269 |
| Hybrid 160x100 world / 320x200 overlays | 5,332,896 | 2,903,557 | 2,265,173 |
| 128x96 INDEX8 | 3,256,952 | 1,753,733 | 1,466,845 |
| 128x96 INDEX4 | 3,379,732 | 2,122,849 | 1,516,473 |
| Hybrid 128x96 world / 320x200 overlays | 5,332,896 | 2,903,557 | 2,265,173 |
| Hybrid 240x150 world / 320x200 overlays | 5,332,896 | 2,903,557 | 2,265,173 |
| ECM fast vivid 256x192 | 3,616,475 | 1,342,570 | 1,580,027 |
| ECM fast vivid 128x192 | 3,616,475 | 1,342,570 | 1,580,027 |
| ECM ULA+ 256x192 | 3,616,475 | 1,342,570 | 1,580,027 |
| ECM ULA+ 128x192 | 3,616,475 | 1,342,570 | 1,580,027 |
| ECM ULA+ 64x192 | 3,910,619 | 1,299,562 | 1,597,883 |
| ECM Sierra vivid 256x192 | 3,616,475 | 1,342,570 | 1,580,027 |
| ECM Sierra vivid 128x192 | 3,616,475 | 1,342,570 | 1,580,027 |

The browser RGBA readback is measured separately and is **not** charged as if it were hardware HDMI. The refresh probes include all 480 active output lines, including the 80-line letterbox and repeated-row copies. They exclude HDMI islands/audio generation, interrupt latency, bus contention, XIP cache stalls and electrical behaviour. The fixture uses -O2/newlib; the board uses -O3 and SDK/ROM memory routines. Their timings must not be treated as identical. A tiny rolling sample checksum is included. Model totals that exceed the CPU budget flag a performance risk; they do not establish how an unmeasured board behaves.

## Combined CPU budgets at 252 and 300 MHz

A deliberately explicit estimate reserves 10% of the CPU for other work, charges the refresh path 60 times per second, then divides the remaining cycles by the **worst tested draw**:

`render ceiling = max(0, (0.90 × CPU_Hz − 60 × refresh_cycles) / worst_draw_cycles)`

The reserve is an assumption, not a measurement. Values below are capped at the present 30 scene-updates/s target. They are headroom comparisons, not predicted physical FPS. Zero means the assumed refresh/reserve budget is already exhausted.

| Profile | Current RGB888 252 / 300 MHz | RGB565 252 / 300 MHz | Optimized RGB888 252 / 300 MHz |
|---|---:|---:|---:|
| 320x200 INDEX8 | 0.0 / 0.0 | 4.1 / 7.4 | 7.0 / 10.3 |
| 256x192 INDEX8 | 0.0 / 0.0 | 4.6 / 8.1 | 1.5 / 5.0 |
| 240x150 INDEX8 | 0.0 / 1.0 | 8.9 / 13.4 | 4.9 / 9.4 |
| 160x100 INDEX8 | 4.7 / 12.2 | 20.8 / 28.4 | 23.5 / 30+ |
| 320x200 INDEX4 | 0.0 / 0.0 | 0.5 / 3.5 | 5.4 / 8.5 |
| 256x192 INDEX4 | 0.0 / 0.0 | 1.1 / 4.5 | 0.9 / 4.4 |
| 160x100 INDEX4 | 3.3 / 10.7 | 16.5 / 23.9 | 22.4 / 29.8 |
| Hybrid 160x100 world / 320x200 overlays | 0.0 / 0.0 | 5.2 / 9.4 | 8.9 / 13.2 |
| 128x96 INDEX8 | 6.1 / 14.5 | 23.6 / 30+ | 27.0 / 30+ |
| 128x96 INDEX4 | 4.6 / 12.8 | 18.9 / 27.2 | 25.9 / 30+ |
| Hybrid 128x96 world / 320x200 overlays | 0.0 / 0.0 | 5.3 / 9.7 | 9.2 / 13.6 |
| Hybrid 240x150 world / 320x200 overlays | 0.0 / 0.0 | 4.4 / 8.0 | 7.6 / 11.2 |
| ECM fast vivid 256x192 | 0.7 / 3.7 | 10.1 / 13.1 | 9.1 / 12.1 |
| ECM fast vivid 128x192 | 0.9 / 4.9 | 13.6 / 17.7 | 12.3 / 16.3 |
| ECM ULA+ 256x192 | 0.5 / 2.9 | 7.9 / 10.2 | 7.1 / 9.4 |
| ECM ULA+ 128x192 | 0.7 / 3.7 | 10.2 / 13.3 | 9.2 / 12.3 |
| ECM ULA+ 64x192 | 0.0 / 2.4 | 10.2 / 13.2 | 9.0 / 12.0 |
| ECM Sierra vivid 256x192 | 0.3 / 1.9 | 5.1 / 6.6 | 4.6 / 6.1 |
| ECM Sierra vivid 128x192 | 0.5 / 2.5 | 7.0 / 9.1 | 6.3 / 8.4 |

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
