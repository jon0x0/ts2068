# Additional QL CPU execution optimization — 300 MHz firmware candidate

The selected candidate is `PicoCart_300MHz_QL_CPU_Os_countdown.uf2` in
`build/cpu-next/QL_CPU_300MHz_Candidate.zip`. **It has not been flashed.**
The installed optimized DCK/APC pair remains compatible and needs no replacement.

## Change

The generated interpreter previously loaded, compared, incremented and stored
its instruction counter in CPU-state memory at every opcode dispatch. It now
keeps a batch-local countdown and publishes the consumed count on return. The
private run bridge resets the count before each call. Guest instruction limits,
CPU registers, arithmetic, flags, interrupt handling and cycle accounting retain
their existing contracts. `--global-instruction-budget` restores the old generated
counter for comparison. Upstream instruction semantics are unchanged.

This change lives in the firmware's resident 68000 core. The actual PicoCart
project is `../../megabank`; its clock-profile source was copied into an isolated
workspace staging directory. The PicoCart project itself has not been modified.
The candidate preserves that source's **300 MHz / 1.20 V / flash divider 6**
configuration, strobe-qualified bus server, video-stream support, and cartridge
ABI. As in the installed profile, `EXPERIMENTAL_68008_BUS` is **OFF**. An initial
bus-wait-table experiment was therefore excluded from the selected change.

## Results

All figures below are ARM instruction-model costs, not hardware FPS or measured
flash-cache timing. Baseline is the existing PicoCart 300 MHz v0.2 profile.

| Workload | Baseline ARM cycles | Selected ARM cycles | Cost reduction |
|---|---:|---:|---:|
| ROM ADDQ/BRA loop, 409600 instructions | 27897953 | 25449165 | 8.78% |
| RAM ADDQ/BRA loop, 409600 instructions | 27898469 | 25449692 | 8.78% |
| Actual Bruce Lee music routines, 256000 instructions | 27737713 | 26381530 | 4.89% |

The synthetic ROM/RAM cases must produce identical PC, D0, instruction counts and
guest clocks. The private Bruce Lee test also requires identical music state and
AY metadata. It executes the supplied game's initialization, song start and music
updates; it does not measure the game's graphics or whole-game FPS.

A compiler-only `-O2` build saved about 2.27% in the simple loops, while adding
10712 flash bytes. Combining `-O2` with the countdown performed worse than the
selected `-Os` countdown in these cases. The selected build is **3712 flash bytes
smaller** than the baseline (262216 vs 265928), with identical static BSS allocation
(493752 bytes in the linker size report, including the firmware's memory regions).
No module-arena or resident-state expansion is required.

Validation passed:

- 896 arithmetic/logic/flags cases against rocket68.
- Native ABI, packet bounds, persistent CPU state, instruction limits, exceptions,
  STOP and memory-map checks under AddressSanitizer/UndefinedBehaviorSanitizer.
- Native real-ROM boot, DIR, SAVE, flush/eject/remount, FORMAT and reload under
  AddressSanitizer/UndefinedBehaviorSanitizer.
- Full real Z80 client plus relocated ARM module and selected firmware: 100 rounds,
  9367 mailbox exchanges, backend switching, and visible `PRINT 2+2` result in the
  normal bitmap and Mode 9 captures. The runner checks its core-0 stack boundary.
- UF2 address bounds stay below the 512 KiB firmware reservation; the cartridge
  filesystem and settings regions are not included in the candidate image.

Physical bus, USB and overclock stability of this rebuilt image still need the
board check after an explicitly requested firmware installation. The 300 MHz bus
and voltage sources are unchanged; the timing model does not qualify hardware.

## Reproduce

```
python tools/prepare_cpu_compiler_candidate.py
wsl --exec bash tools/build_cpu_compiler_runtime.sh Os local
wsl --exec bash tools/test_ajtaji_differential.sh
```

The source manifest records the copied PicoCart files. The direct core rebuild
helper `tools/rebuild_cpu_core_variant.py` was used to compare code-generation
variants while retaining the other firmware objects. Its selected artifact stores
the exact CPU compiler command and generated-source SHA-256.

For the fixed-loop benchmark, run `runtime/tests/benchmark_cpu_compilers.py`
under WSL with `label=firmware-prefix` arguments. For the private game workload,
first run `tools/inspect_brucelee_sound.py`, then
`runtime/tests/benchmark_brucelee_cpu.py` with the same firmware arguments. No game
bytes are distributed in the candidate package.

For the full cartridge test, set:

```
QL_TEST_FIRMWARE=build/cpu-next/Os-countdown/romemu
QL_TEST_OUTPUT=build/cpu-next/full-cartridge
QL_PROFILE=1
```

Then run `python tools/test_ql.py --storage9`. The output and hashes are retained
separately from the previous animation-release evidence.
