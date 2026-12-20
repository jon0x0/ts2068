# Further display and rendering optimization

Use the matched `QL2068.DCK` and `QL2068.APC` in
`build/ql-tiles/QL2068_Tile_Display.zip`. This is a cartridge-only update and works
with the existing 300 MHz PicoCart firmware. The separate CPU-countdown UF2 is
optional and is not required for this update.

## Implementation

Mode 9 now tracks four 128-pixel blocks per output row, separately for both display
pages. A narrow edit no longer uploads all 512 pixels of each affected row.
Adjacent changed blocks coalesce into one packet, including a dedicated Z80 output
path for complete rows. The earlier raw RGB9 and cached-row commands remain
supported; switching cache formats invalidates their histories.

The cache retains two independent 32-bit fingerprints per block. It reuses the
existing 12288-byte module-history buffer, and refreshes one complete background
row per page presentation to retain the previous collision-recovery bound of
192 presentations. View changes, QL display-control changes, resets, backend
switches and explicit redraws continue to invalidate the relevant caches. Dirty
history is only updated after a block fits in the output packet.

Mode 4 decoding expands source nibbles into four colour bytes at a time using a
small lookup table and safe four-byte copies. Non-flashing Mode 8 decoding reads
each source pair once and computes each duplicated pixel once. The original
flashing path is retained. These optimizations accelerate rendering on the ARM;
they do not change guest instruction semantics or guest timing.

The display compiler buffer is 1152 bytes, sharing storage with raster scratch.
The final application fits in **212848 / 212992 arena bytes**. No additional
firmware SRAM is allocated. Mode 9's tile history and the compiled bitmap history
have disjoint lifetimes; switching back to the latter forces a full initial copy.

## Measured results

The before/after tests use the same existing 300 MHz PicoCart firmware profile and
fixed guest instruction counts. All reconstructed output pixels must match.
These are instruction-model results, not measured game FPS or physical bus timing.

| Test | Previous cached rows | New coalesced tiles |
|---|---:|---:|
| Sixteen narrow changed rows, including background refresh | 8704 pixel bytes | 2560 pixel bytes |
| Unchanged page | 512 pixel bytes | 512 pixel bytes |
| Full page | 98304 pixel bytes / 9 replies | 98304 pixel bytes / 9 replies |
| Mode 4 raw rendering/publication | 13464539 ARM cycles | 12444911 ARM cycles |
| Mode 8 raw rendering/publication | 14829923 ARM cycles | 12839159 ARM cycles |

The narrow-animation test sends **70.59% fewer pixel bytes**. Raw rendering and
publication costs fall **7.57% in Mode 4** and **13.42% in Mode 8**. The finer cache
checks more fingerprints, so its unchanged-page ARM cost rises from approximately
1.10 million to 1.26 million cycles (about 0.55 ms more at 300 MHz). Its benefit is
primarily reduced TS2068 pixel output for small moving regions.

The final Z80 client uses 1770687 T states for the full-page packet test, about
0.62% more than the previous row client, and 116847 T states for four sparse tiles.
The latter includes the unchanged page-flip delay. Full-scene changes therefore
retain the large pixel-port cost; small moving sprites and cursors benefit most.

## Validation

- Exhaustive independent pixel oracle: all 65536 source-byte pairs in each QL
  colour mode (131072 cases).
- ASan/UBSan: cached rows and tiles, both pages, source edits, alternate screen,
  viewport, Fit/Smart Fit and backend invalidation; complete pixel comparisons
  against the raw renderer.
- Assembled Z80: variable-width coalesced packets, partial packet boundaries,
  all display addresses, page flips, sparse changes, empty replies and exact pixels.
- Full ARM/Z80 cartridge regression: 100 rounds, 9387 mailbox exchanges, backend
  switches, and verified `PRINT 2+2` output in normal bitmap and Mode 9 captures.
- Local display controls, media browser, 512 BEEP cases, QSound forwarding/envelope
  behavior, 2048 joystick cases, and sound-register restoration pass.

## Reproduce

```
wsl --exec bash tools/build_ql_storage.sh
node ql/test_rgb9_delta.js
wsl --exec python3 runtime/tests/benchmark_ql_tiles.py
```

The benchmark uses the saved earlier pair in `build/ql-tiles/baseline`. For native
sanitizer checks, set `QL_MEDIA_TEST_SOURCE=ql/experimental/test_rgb9_delta.c`,
`QL_MEDIA_CFLAGS="-O1 -DQL_TEST_HOOKS -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie"`,
and run `tools/test_ql_media_native.sh`. For the full cartridge test, use
`QL_TEST_FIRMWARE=../../megabank/build/picocart-clock-profiles/300/romemu`,
`QL_TEST_OUTPUT=build/ql-tiles/full-cartridge`, `QL_PROFILE=1`, and
`python tools/test_ql.py --storage9`.
