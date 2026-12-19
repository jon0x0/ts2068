### Current Pearl Earring conversion times (seconds)

All rows use the same `1665_Girl_with_a_Pearl_Earring.jpg`: **324x384, 29,619 bytes**.
These refreshed results execute the current v0.6 JPEG module on the published
shared firmware in the ARM instruction model. Conversion includes palette/
cell fitting where applicable and Sierra Lite. The 300 MHz column scales
CPU cycles from the 150 MHz model; it is a projection, not a new hardware run.

| Conversion type | Full display size | Convert at 150 MHz (s) | Convert at 300 MHz (s, projected) | Decode + convert at 150 MHz (s) | Decode + convert at 300 MHz (s, projected) |
|---|---|---:|---:|---:|---:|
| Standard ECM / native colours | 256x192 | 1.127 | 0.563 | 1.359 | 0.680 |
| ECM ULA+ / custom palette | 256x192 | 4.536 | 2.268 | 4.769 | 2.385 |
| Pico Video 512x192x256 color mode | 512x192 | 0.315 | 0.157 | 0.532 | 0.266 |

Decode, SD/native preparation, paced transfer, Z80 drawing and page flips are
separate costs. Even the decode+convert columns are CPU-only, not image-load
times. ULA+ palette search/cell fitting is substantially more expensive than
the optimized fixed-cube Pico Video conversion. A new end-to-end physical timing
for the native-streaming workaround remains outstanding.
