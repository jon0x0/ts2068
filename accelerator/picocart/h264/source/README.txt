PicoCart Video v0.5 source snapshot

TinyH264 and its integration/browser decoder: GPL-3.0. Other files retain
their source notices. Browser converter source is GPL-3.0.

Runtime source: jon0x0/2068PicoCart branch feature/jpeg-h264-fast-default (9f6a420); base 122fbbe33945e908c384d0214b5ac9a94622875a
TinyH264: f106c67d468063b45ee168662ec3480a2a315ff3, two local UB fixes plus opt-in intra-only mode
Pico SDK: a1438dff1d38bd9c65dbd693f0e5db4b9ae91779
Emscripten: 3.1.74 (browser decoder)
ARM GNU GCC and Pasmo required for native service/player templates.

See docs/picocart-video.md. Fetch browser engines using
python tools/fetch_browser_video_dependencies.py.
Build shared service, package it, build browser decoder, then build templates:
 bash tools/build_video_service.sh
 python tools/package_video_service.py
 bash tools/build_browser_video_wasm.sh
 python tools/build_browser_video_templates.py
Serve web/picocart-video/dist over HTTP(S), without COOP/COEP requirements.

The browser encoder is the unmodified @ffmpeg/core 0.12.10 package. The site
licenses page links the upstream build recipe and all dependency sources.
No media, ROMs, serial logs or installed build tools are included.
