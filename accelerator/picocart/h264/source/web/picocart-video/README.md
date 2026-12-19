# PicoCart Video browser converter

Regular ECM is also available, using native Timex colours with ULA+ disabled.
It shares the existing service and firmware. The original `ecm` option retains
its ECM/ULA+ meaning; the new mode identifier is `ecm-standard`.

v0.4 adds HDMI mode 9 alongside ECM/ULA+. The output selector offers 256-colour
512×192 graphics using the HDMI memory write window, hidden-page PUSH drawing,
and matching gamma (default 1.3). The updated shared service runs both output
modes without a new UF2. See `docs/picocart-video-hdmi.md` for requirements.

Static entry point: `dist/index.html`. No backend, CDN imports, telemetry or media
upload. Vendored single-thread FFmpeg works without SharedArrayBuffer/COOP/COEP.
It mounts a File with WORKERFS, preserving source memory for long inputs.

The output is TAP-controlled v0.3: `TSPICO/TAP/FOLDER/START.TAP` and numbered
`PVnn.TAP` files, README and hash manifest. One shared non-autostart DCK/APC
pair works for every clip. v0.3 adds full-width balanced/native pictures,
looping, real-clock loading estimates and four-bank palette training. Use the bus-yield video UF2 v0.2.2 or later; older experimental video UF2 builds must be updated once.

Build the shared service and package it, then run:

```text
python tools/fetch_browser_video_dependencies.py
bash tools/build_browser_video_wasm.sh
python tools/build_browser_video_templates.py
python tools/package_browser_video_source.py
python -m http.server 8765 --directory web/picocart-video/dist
```

Emscripten 3.1.74 is installed under `build/emsdk`; ARM GCC and Pasmo are
required for the service and template builds. See `docs/picocart-video.md`.

Tests: `tests/test_browser_video_format.mjs` checks every output TAP byte against
the Python/Pasmo BTTF3 and Star Wars packages. `tests/test_browser_video.mjs`
encodes a synthetic local MP4 in headless Edge, checks every frame through the
same TinyH264/ECM WebAssembly decoder, renders the first frame and downloads the
ZIP. VIDEO_INPUT, VIDEO_SIZE and VIDEO_DURATION override test input/settings.
The browser test needs Playwright; adjust its runtime dependency path locally.

The converter intentionally stages the complete compressed video in 511 SRAM
pages before playback. It does not yet refill SRAM while playing. Source fps
is a playback cap. Software validation does not certify physical bus coexistence
or sustained hardware frame rate. Original v0.2.2 playback is hardware-confirmed;
the new quality modes await a physical comparison.

Publish only `dist`, excluding obsolete `assets/module-*.apc` templates. The
current service config is supplied by the TAP, not a per-clip accelerator.
Do not publish local user videos or sample clip bundles. The converter and
TinyH264 integration are GPL-3.0; dependencies retain their individual licenses.
