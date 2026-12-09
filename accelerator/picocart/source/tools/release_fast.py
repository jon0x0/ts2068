from pathlib import Path
p=Path('README.md');s=p.read_text().replace('v0.6','v0.7');a=s.index('The v0.7 close-ridge correction');b=s.index('\n\n## Build',a);s=s[:a]+'''The v0.7 fast renderer keeps conservative close-ridge intersection, full-resolution silhouette refinement and coverage-aware ECM fitting. Anti-aliasing is OFF by default. The main speed changes are:

- Terrain-cell coefficients and derivative bounds are calculated once per ray segment and reused until the next cell boundary, rather than repeating noise lookup/bounds work on every tiny step.
- An exact 1024-entry ECM fit cache keys on all eight source colors and their coverage. It is invalidated when the palette is initialized. Cache hits return the same bitmap and attribute bytes as the uncached search.
- The emulator sends each completed frame with one buffered payload write instead of thousands of character-output calls.

An identical level-flight/bank/dive sequence at both sampling resolutions measured:

| Desktop rendering | v0.6 AA | Old renderer, AA off | v0.7 fast |
|---|---:|---:|---:|
| 128×96 median | 61.70 ms | 44.02 ms | 28.05 ms |
| 128×96 p95 | 75.11 ms | 54.52 ms | 34.73 ms |
| 64×48 median | 46.44 ms | 28.02 ms | 19.98 ms |
| 64×48 p95 | 60.37 ms | 37.10 ms | 27.87 ms |

See `build/optimization-benchmark.json`. These are render CPU times on this desktop, not total browser latency or RP2350 performance. The browser's 30 fps setting is a pacing ceiling. Complex views and other clients can still reduce frame rate. The TS2068 transport still transfers 12,288 bytes per frame.

Conservative-intersection regressions remain: 200 narrow/grazing crest tests, 500 terrain-cell bound checks, 32 close-ground dense-reference rays, both-resolution ECM silhouette tests and 101 runtime frames under memory sanitizers. The exact color-fit cache produced bit-identical frame payloads for a 30-frame comparison with the uncached segment renderer. The optional AA path also passes its partial-coverage tests.

Optional AA: configure firmware with `-DMB_ENABLE_AA=ON`, or compile the desktop C runtime with `-DCP_ENABLE_AA`. Default builds omit it because the visual benefit did not justify its cost in ECM.''' +s[b:];p.write_text(s)
p=Path('tools/release.py');s=p.read_text().replace('v0.6.zip','v0.7.zip').replace("'aa-comparison.png'","'aa-comparison.png','optimization-benchmark.json'");p.write_text(s)
p=Path('build/VALIDATION.txt');s=p.read_text().replace('through 2026-12-08, v0.6','through 2026-12-08, v0.7').replace('text 66772 bytes; bss 270064 bytes','text 66556 bytes; bss 237296 bytes');s+='\nv0.7 (2026-12-08): default AA off. Reuse noise coefficients/cell bounds for\neach ray segment; exact 1024-entry ECM color/coverage cache; single-write\ndesktop frame delivery. Conservative intersection remains enabled.\nPASS ASan/UBSan: 200 narrow/grazing fixtures, 500 cell-bound checks, 32\ndense-reference rays, 660 default silhouette cells, 101 runtime frames.\nPASS optional AA: 789 partial pixels / 650 boundary cells.\nPASS: cache output bit-identical to uncached segment renderer for 30 frames.\nPASS: single-write output payloads identical, HTTP frame size/input checks,\nframe-loop restart/stale-response/aircraft-control tests.\nMatched flight/bank/dive benchmark: high median 61.70 to 28.05 ms;\nlow median 46.44 to 19.98 ms versus v0.6 AA. Old non-AA high median 44.02 ms.\nTiming is desktop-only; no physical hardware verification.\n';p.write_text(s)
