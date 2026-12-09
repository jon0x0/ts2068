# Emulator timing

Run `wsl bash tools/build_emulator.sh`, then `python emulator/serve.py --wsl` and open http://127.0.0.1:8068. Refresh an already-open browser page to pick up the changes. PicoCart hardware timing is selected by default; Desktop speed retains the fast preview.

Hardware mode delays presentation until estimated rendering and transfer have completed, and issues the next render only after that frame is displayed. It does not generate hidden frames during the wait. The response can arrive sooner from the desktop C renderer; it remains pending until its hardware deadline. If the host is slower than the estimate, presentation waits for the host rather than skipping work. The server returns frames promptly; pacing happens in the browser.

The hardware photo showed 1168 ms base rays, 474 ms edge refinement, and 60 ms color fitting (the displayed total of 1703 differs from their sum by rounding). `timing_profile.json` associates these with an initial 128x96 reference scene's work counts. For each subsequent scene, each stage scales independently with its work count. Tracing counts include cell setup, marching iterations, and hit shading; fitting counts include cache/search work. Thus looking toward nearby terrain and changing quality can change the modeled delay. No desktop wall-clock multiplier is used.

The frame copy is estimated at 85 ms. Two 6144-byte LDIR operations take 258038 Z80 T-states, or 73.7 ms at 3.5 MHz, before display contention, interrupts, and mailbox overhead. The 85 ms value is an estimate, not a measured transfer time. Base resolution does not change the number of transferred bytes.

Controls are sampled for each new request. Hardware mode reproduces the client's 60 Hz tick calculation, including its 16 ms tick conversion and 240 ms cap. Consequently the current hardware's slow frame rate also slows simulated flight relative to wall time. Desktop mode retains its own fast preview timestep. A future flight timestep fix must be applied to both hardware and this model.

This is a workload timing model calibrated from one hardware photo. It does not execute ARM instructions, reproduce exact SRAM/XIP/FPU timing, simulate video tearing, or emulate TS2068 contention cycle by cycle. The photographed pose is not known precisely; the initial scene is the calibration reference. More measurements can improve stage weights and the transfer estimate. `--timing-profile PATH` accepts a different calibration; `tools/calibrate_timing.py build/mbemu` regenerates reference counts and preserves the presently coded measured stage times.

The runtime protocol is MBEMU2: a 12356-byte display/render-time response followed by three little-endian uint32 work counters. The HTTP /frame payload remains 12356 bytes; timing estimates are supplied in X-Timing-* response headers. The server rejects old runtime binaries rather than blocking on missing counters. Builds without CP_TIMING_WORK preserve the old standalone runtime stream and firmware has no workload instrumentation overhead.

Validation: `python tests/test_timing_model.py`, modern Node `tests/test_frame_loop.js`, and `python tests/test_emulator.py`. These cover scene scaling, transfer arithmetic, timed presentation, actual HTTP metadata, control dt, stop/restart, stale requests, and absence of overlapping or catch-up renders.
