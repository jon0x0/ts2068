# Crown ARM instruction compiler

The `ARM instructions · compiled blocks` execution option runs the actual
Thumb/Thumb-2 instructions in `picovideo-arm.elf`. This is separate from the
existing `Compiled renderer · fast` option, which compiles the renderer's C
source directly to WebAssembly.

`tools/compile_crown_arm.py` disassembles the ARM ELF, identifies basic blocks,
and emits Rust with constant ARM opcodes. LLVM inlines and specializes the
established picoem instruction handlers into native WebAssembly blocks. The
compiled blocks retain the guest registers, flags, IT state, RAM accesses and
the existing core's modeled instruction costs. Guest branches select the next
compiled block. Instructions outside translated block entries use the original
interpreter until execution reaches another translated entry.

This is ahead-of-time binary translation, rather than a runtime JIT. There are
no replacements of guest drawing routines with host drawing routines. Changing
the ARM ELF requires rebuilding the translated module. Enabling compilation
checks every loaded flash byte against the compiled image; replacing flash
disables translation automatically. The normal interpreter remains selectable
in the same module for differential checks.

The generated dispatcher is divided into small address pages to keep browser
WebAssembly optimisation memory bounded. Guarded SRAM and flash accesses skip
unneeded peripheral address decoding. Bounds checks, modeled access costs,
SRAM alias fallback, reservation invalidation and instruction-cache invalidation
remain. Other addresses and tracing use the existing bus path. Host readback
copies bounded contiguous SRAM instead of performing one bus call per byte.

The supported application remains the resident Crown graphics fixture: core 0
executes the loaded image with interrupts masked, core 1 sleeps, and graphics
entry points are called explicitly. Block execution batches instruction
boundaries. It is not a general cycle-exact firmware JIT: asynchronous interrupt,
per-instruction peripheral/DWT observations and running two firmware CPUs are
outside this fixture's contract. The split option still runs the real PVA1
receiver and finite PUSH compiler; PicoCart game logic remains a host model.

Browser execution speed and estimated hardware speed are separate. Translation
reduces host emulation overhead; it does not reduce the ARM instruction cycles
needed by physical hardware. The live browser FPS remains visible alongside
the moving hardware estimate.

Build under WSL after building the current ARM ELF:

```sh
python3 tools/build_crown_web.py --compile-only
bash tools/build_crown_arm_wasm.sh
```

The script copies the existing upstream crates to `build/crown-picoem`, patches
only those build copies and generates the specialized instruction blocks. It
does not modify the upstream checkout. Rust builds the resulting module into
`build/crown-web/rp2350.wasm`; `arm-aot.json` records the matching ELF SHA-256,
instruction count and block count.

Validate with Node:

```sh
node tests/test_crown_arm_aot.js
```

The test compares final pixels to native C references, and compares all exposed
registers/flags/IT/MSP, the complete 520 KiB SRAM and exact modeled cycle totals
against an uncompiled interpreter instance. It includes scenery, creatures,
treasures, stairs, sword and bow poses, all 19 video modes, all three renderer
algorithms, actual split room/state/delta transfers, and deliberately moving
views. A modified flash image must fail the compilation guard. The measured
throughput and artifact hashes are saved in `build/crown-game/arm-aot-report.json`.

Local opt-in links can use `?preset=dual&engine=split-aot&pace=0` or
`?engine=arm-aot&pace=0`. These preserve the existing preset choices and only
override execution. Turn pacing back on to compare play at the hardware estimate.
