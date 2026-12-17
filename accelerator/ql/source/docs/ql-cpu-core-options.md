# Faster 68000 core candidates

The ajtaji prototype is now implemented with a GNU C backend and optional
flash-resident firmware service. It boots the QL ROM and passes BASIC/keyboard
checks in ECM and mode 7 in the combined firmware model. See
[the experiment](../ql/experimental/README.md) for build/install details,
memory accounting and the limits of the approximately 8x CPU-loop and
4.3x ECM / 3.8x mode 7 model speedups. The upstream assembly fast paths are
not included yet. The original rocket68 packages remain unchanged.

## Updated first candidate: AmigaEmulatorPicoSeries

The custom generated core in
https://github.com/ajtaji/AmigaEmulatorPicoSeries is now the preferred first
candidate to evaluate, ahead of tuned Musashi for this constrained module.
This is an engineering recommendation, not a measured QL speed comparison.

Its generator (`tools/gen_m68k.py`) uses a 1024-entry first-level dispatch
table, smaller effective-address tables, host-pointer instruction fetching,
and word-swapped ROM/RAM for direct host word loads. The RP2350 paths in
`tools/m68k_fast.py` use genuine Thumb-2 assembly for common instructions.
Unlike Cyclone's ARM-state code, these target the Cortex-M33 instruction set.
A 1024-entry 32-bit table is 4 KiB, versus Musashi's 256 KiB full table;
additional tables, code and state still have to be measured.

The author reports a full-speed A500 demo at 150 MHz on PSRAM-equipped
RP2350 boards. That configuration is headless, with two cores doing machine
and audio work. It does not include our Z80/PicoVideo display-transfer path.
The author also publishes extensive CPU-test results, including known suite
errata and one remaining failing test. These claims have not been independently
reproduced here.

It is not a drop-in C library: the generated Pico source is PureMetal, with
reserved host registers and compiler-specific assembly labels. A port needs
an ABI-safe wrapper or a C/Thumb-2 generator target, QL hardware hooks, cycle/
interrupt scheduling, and memory layout changes. Its full 24-bit page maps
use about 36 KiB before dispatch/state; specializing the QL's existing
20-bit map could reduce that to about 2.25 KiB. The generator and assembly
fast paths must both be adapted, including wrap and boundary cases.
Word-swapped storage also requires adapting ROM uploads, video decoding and
debug peeks; it cannot simply replace the CPU entry point.

Next evaluation: compile and measure CPU-only size/RAM first, then run the
same QL ROM/keyboard/BASIC tests and matched CPU-only benchmarks against
rocket68. Keep the current ECM and mode 7 packages as baselines. The Amiga's
PSRAM requirement is for the whole Amiga machine; it does not itself imply
that a QL port of its CPU core needs PSRAM. MIT licensing is documented in
the upstream repository.

## Other candidate: tuned Musashi

Another candidate is the **RP2040-tuned Musashi fork used by
Matt Evans's pico-mac/umac**, at umac's pinned submodule revision rather than
assuming the Musashi fork's default branch has the embedded changes.

Primary sources:

- https://github.com/evansm7/pico-mac
- https://github.com/evansm7/umac
- https://github.com/evansm7/Musashi

The projects document static opcode tables in flash, selected hot instruction
handlers in RAM, and compile-time specialization/inlining. Pico-mac reports
a fivefold improvement over its own initial implementation; that is **not**
a measurement against our rocket68 core and is not a promised QL speedup.
Its hot-handler profile was collected from Macintosh software and must be
replaced with a QL profile. Pico-mac's reported setup also uses a 250 MHz
RP2040, not our firmware model's 150 MHz configuration.

The principal obstacle is packaging: a 65536-entry, 32-bit handler table is
256 KiB alone, before handlers and cycle tables. The standard all-RAM ABI-2
module has a 208 KiB arena already shared with 128 KiB guest RAM and 48 KiB
ROM, and its APC limit is 32 KiB. The tuned Musashi design relies on flash
storage for large immutable tables/code. It cannot be treated as a drop-in
replacement under these limits.

Two paths are worth testing:

1. Optimize rocket68 inside the current loader: batch execution instead of
   repeated single-step housekeeping, inline QL ROM/RAM word/long accesses,
   and reserve byte-wise callbacks for hardware/edge cases. Preserve IRQ,
   STOP, address-error and self-modifying RAM semantics. Profile first.
2. Prototype tuned Musashi as an optional flash-resident firmware service,
   retaining the normal PicoCart menu and ABI-2 application interface. Bound
   each service invocation, pass explicit machine state/memory callbacks,
   and account for flash partitions, code lifetime and optional RAM handlers.
   This needs firmware/service work, not necessarily an ABI-3 replacement.

Cyclone is another well-known fast core, but its generated ARM assembly is
not a drop-in for the Thumb-only Cortex-M33 target. A Thumb-2 port would be
a substantial separate project. Its source and documentation are at
https://github.com/notaz/cyclone68000 .

No alternative has yet been benchmarked against rocket68 on this PicoCart.
Compare CPU-only QL ROM/BASIC workloads with display disabled first, then
repeat with ECM and mode 7. Measure code/table size, writable RAM, interrupt
correctness, ROM boot and the same PRINT regression. A whole-system speedup
also requires reducing full-screen conversion and Z80 transfer work.
