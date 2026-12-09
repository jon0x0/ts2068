# WU-3D references for VU-3D-PicoCartAccel

v0.8 rechecked the same source SHA below: WebGL is requested with antialiasing
enabled, keyboard longitude changes by 0.12 radians and latitude by 0.10,
and Shift multiplies both by 0.25. The cartridge now uses ~7.06 degrees normal
and ~1.76 degrees fine on both axes. Its software line-coverage AA and Gouraud
normal interpolation are project implementations, with Timex palette/dithering
limits described in the application documentation.

Upstream: https://github.com/josef-jelinek/WU-3D

Source inspected through the GitHub connector on 2026-12-08:
`index.html`, Git blob SHA `1e15be83cd857b4c9078aaf8e41e43c1ffe74b82`.
README blob: `d65729d9f979fe605d5d7862599e5dc28b1ad8e3`.

The source offers Grey, Pattern and Bayer. Grey is continuous WebGL diffuse
shading; Pattern quantizes to nine fixed 8x8 tiles; Bayer compares against an
8x8 threshold matrix with 65 possible pixel-coverage levels.

The native module adapts the BAYER and PAT tables, with the same threshold and
tile selection definitions. Lighting/projection remain the PicoCart renderer's
implementation. Output is one-bit, so Grey is not claimed. The tables retain
their public-domain/Unlicense status; LICENSE.txt contains the upstream notice.

Tests count all 65 Bayer coverages and all nine pattern-tile pixel populations.
The ARM/Z80 integration test explicitly selects Shade, finishes its prompts,
then rotates without leaving Picture or selecting another style.
