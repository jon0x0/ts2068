# QL animation: cached Mode 9 and larger CPU batches

The later [tile-display update](QL_TILE_DISPLAY.md) retains CPU batching and adds
finer cached updates and faster pixel decoding. Figures below describe the earlier
whole-row cache release.

Use the matched `QL2068.DCK` and `QL2068.APC` in
`build/ql-animation/QL2068_Animation.zip`. Keep the existing 300 MHz PicoCart
firmware. No UF2 or PicoVideo firmware change is required.

## What changed

The 256-colour Mode 9 path formerly regenerated and uploaded all 98,304 pixel
bytes for every presentation, even if only a cursor or sprite moved. It now
keeps independent source-row fingerprints for both PicoVideo pages, regenerates
changed rows, and sends compact row packets. This is compatible with the existing
pixel ports. The client uses unrolled OUTI instructions for faster pixel output.
The legacy raw RGB9 command is retained.

Page histories are invalidated by rendering in another backend, a view change,
a QL display-control change, a reset, or an explicit redraw. Smart Fit is resolved
once at the start of a presentation. Two 32-bit row fingerprints detect changes;
one background row per page presentation is refreshed unconditionally, bounding
any accidental fingerprint collision to at most 192 presentations of that page.
An unchanged page therefore sends 512 pixel bytes, not zero. Small pixel changes
are rounded up to complete 512-pixel output rows. The first presentation of each
page and large scene changes still require the full image.

The application's display compiler and raster scratch now share storage because
their lifetimes do not overlap. Mode 9 also reuses the inactive module history
buffer. The application uses 212528 of the fixed 212992-byte arena; it reserves no
additional firmware memory. Returning to the compiled display path forces a full
initial redraw before reusing its history.

Outside microdrive transfers, CPU batches increase from 512 to 4096 guest clocks,
remaining bounded by the next frame interrupt. Microdrive transfers retain their
128-clock batching. The existing instruction/time limits remain in effect. Sound,
keyboard and interrupt state are still checked between batches; the larger batch
can coarsen non-frame event timing by up to approximately 0.55 ms of guest time.

## Validation and measured model results

- Native cached Mode 9 output matches the raw reference pixel-for-pixel in QL
  Mode 4 and Mode 8, on both display pages, after edits, alternate-screen changes,
  viewport changes, Fit/Smart Fit and backend switches. ASan/UBSan pass.
- The assembled Z80 client passes full and sparse packet transfers, packet
  boundaries, page flips, empty packets and complete output-pixel equality.
- The complete ARM/Z80 regression passes 100 rounds, 9331 mailbox exchanges,
  display switching and the visible `PRINT 2+2` result in bitmap and Mode 9 output.
- Native boot, DIR, SAVE, flush/eject/remount, FORMAT and reload pass under
  ASan/UBSan. BEEP, QSound, joystick and media-browser regressions pass.
- Fixed 409600-instruction ROM and RAM loops finish with identical PC, D0,
  instruction counts and guest clocks before and after optimization. ARM work
  drops **8.59% for the ROM loop** and **10.27% for the RAM loop**.
- In the ARM model, full Mode 9 rendering/publication falls from about 13.28
  million cycles to 9.57 million. A repeated unchanged page needs about 1.10
  million cycles and 512 pixel bytes instead of 98,304.
- The Z80 client takes 1,759,704 T states for a full page and 133,630 for three
  sparse rows in the packet test, including its page-flip delay. At 3.528 MHz
  these are about 499 ms and 38 ms, excluding the ARM work and physical bus waits.

These are functional and timing-model results, not measured Bruce Lee FPS.
The PicoCart runs at 300 MHz, but TS2068 pixel-port output remains limited by the
TS2068 clock. A completely changing scene still has a substantial full-frame
transfer cost. Static backgrounds with small moving regions should benefit most.
Fast display mode (both Shifts + T) remains available, but can discard intermediate
animation/audio states; use normal presentation when assessing this cache.

## Reproduce

```
wsl --exec bash tools/build_ql_storage.sh
node ql/test_rgb9_delta.js
node ql/test_audio.js
node ql/test_joystick.js
node ql/test_media_client.js
wsl --exec python3 runtime/tests/benchmark_ql_animation.py
```

The before/after benchmark uses the saved previous module in
`build/ql-animation/baseline`; its report binds both modules by SHA-256.
Set `QL_MEDIA_TEST_SOURCE=ql/experimental/test_rgb9_delta.c` and
`QL_MEDIA_CFLAGS="-O1 -DQL_TEST_HOOKS -fsanitize=address,undefined -fno-omit-frame-pointer"`
when running `tools/test_ql_media_native.sh` for the native pixel regression.
Use `QL_TEST_FIRMWARE=build/cpu-fast-runtime/romemu`, `QL_PROFILE=1` and
`python tools/test_ql.py --storage9` for the full cartridge regression.
