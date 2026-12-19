# H264 FPS by video mode and resolution

### Estimated uncapped FPS by mode and resolution

| Mode | Decode size | Display | PicoCart 150 MHz | PicoCart 300 MHz OC | Future local decode 150 MHz | Future local decode 300 MHz |
|---|---|---|---:|---:|---:|---:|
| ECM ULA+ window | 128x96 | 128x96 window on 256x192 | 8.2 | 11.3 | 15.2 | 30.4 |
| ECM ULA+ window | 176x144 | 176x144 window on 256x192 | 5.5 | 8.1 | 8.7 | 17.4 |
| ECM ULA+ balanced | 256x96 | 256x192; rows doubled | 5.4 | 7.5 | 9.9 | 19.8 |
| ECM ULA+ native | 256x192 | 256x192 | 4.0 | 6.1 | 6.0 | 12.1 |
| Pico Video 512x192x256 color mode | 256x96 | 512x192; columns/rows doubled | 2.2 | 2.8 | 12.1 | 24.2 |
| Pico Video 512x192x256 color mode | 256x192 | 512x192; columns doubled | 2.1 | 2.7 | 8.8 | 17.6 |
| RGB565 local framebuffer (future) | 256x96 | 256x192 proposed | — | — | 12.2 | 24.3 |
| RGB565 local framebuffer (future) | 256x192 | 256x192 proposed | — | — | 8.8 | 17.7 |

These are estimates from the earlier matched 24-frame / four-second segment,
**not physical playback measurements**. 150 MHz is the stock-clock comparison;
the published fast media UF2 currently defaults to 300 MHz. Only the ARM part
is scaled for overclocking: `fps = 1000 / (fixed_Z80_ms + ARM_ms_at150 * 150 / MHz)`.
The fixed portion includes compressed-input transfers and Z80 presentation;
the ARM portion includes decoding/fitting and compilation/publication. Initial
SD staging and deliberate frame pacing are excluded. Encoder settings differ
by resolution; this is not an isolated pixel-count comparison.

Future columns assume a separate full decoding core, a local framebuffer,
compressed input already available and independent scanout. They remove Z80
output transfer; they are an architectural estimate, not current PicoCart
functionality. RGB565 is not implemented by this player. If compressed data
still uses the current Z80 feed, those future rates will be lower.

Standard Timex ECM is also supported at the four listed decode sizes, with
native colours and ULA+ disabled, but it was not separately timed in this
comparison; the ECM numbers above are the palette-enabled ULA+ benchmark.
Existing 6 fps clips remain capped at 6 fps even when the estimate is higher.
