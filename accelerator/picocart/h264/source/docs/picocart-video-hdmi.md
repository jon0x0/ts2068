# PicoCart video: optional HDMI 256-colour output (v0.4)

Select **HDMI mode 9 · 256 colours** in the browser, or use `--mode hdmi256`
on the desktop. Install the **v0.4 shared DCK/APC pair once**. Keep the working
v0.2.2 UF2. Existing ECM TAPs still use that same shared service and API.
Additional sample folders: **SWHDMI** and **BTHDMI**, using native 256×192
intra-only input and the same source durations as the ECM samples.

HDMI mode 9 provides **512×192 GRB332 pixels**, with an independent colour byte
per pixel. There are no ECM ink/paper restrictions. Mode-9 pixels are half as
wide as normal Timex pixels; decoded columns are duplicated to preserve aspect
ratio. Native 256×192 fills the screen; balanced 256×96 also doubles rows.
Letterboxing/cropping, SRAM looping, loading estimates and SPACE remain available.
The border is black.

This requires the **HDMI memory write window**, registers 50h–53h. Missing/invalid
registers cause preflight error 01/0006 before loading. No pixel-port fallback is
used. The Z80 is still the data mover; there is no direct Pico-to-Pico DMA.

The module decodes into the existing bounded YUV pool, then generates 18 PUSH
bands per frame: 11, 11 and 10 rows per 16 KiB HDMI segment. Each fits the current
12 KiB raw publication buffer. Code executes from DOCK and writes only into the
HOME ROM window at 0000h. The real stack is restored before returning to HOME.
It completes the hidden page, requests a flip, then waits for the HDMI frame
boundary before reusing the previous page. The existing firmware ABI and opcodes
are unchanged. Private configuration PVC2 selects HDMI; ECM retains PVC1.
Display registers and BASIC are restored on SPACE and error exits.

Conversion matches **gamma 1.3** by default. Match the card's register 54h / 10
using the browser gamma field or `--hdmi-gamma`. The player never changes gamma
or writes the card's EEPROM. Each frame draws 98,304 pixel bytes; this extra bus
traffic can reduce playback speed. The source fps is a cap, not a measured rate.
The new HDMI mode needs a physical trial.

Tests cover actual ARM-generated bands, real Z80 PUSH execution, complete pages
before flipping, timeout/restoration, looping/subdirectories, sanitizers,
ECM/HDMI switching, legacy ECM output and Python/browser TAP parity.

```text
python tools/build_picocart_video.py "C:/video/my-video.mp4" --mode hdmi256 --size 256x192 --directory HDMI --output build/my-hdmi-video
```

The desktop and browser converters support both 256×96 inter-frame and native
256×192 intra-only input. Both use the same restricted H.264 encoding settings
and 4 MiB prestaging as the ECM path. See [the ECM guide](picocart-video.md).
