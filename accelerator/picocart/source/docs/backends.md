# Other devices, emulation, and scheduling

## PicoCart

Source examined at commit e25c4146df871aa9be79bdbd3b580916ed001b53 of https://github.com/timex-sinclair-projects/2068PicoCart . The checked-out `picocart-reference/` is read-only reference material for this experiment; its firmware was not changed or flashed.

`firmware/romemu/main.c` has a 65536-byte internal `image[]`. Core 1 runs `bus_core()` from SRAM with interrupts disabled; it polls SIO and returns `image[address]` on DOCK reads. Writes update RAM-designated chunks. Core 0 handles USB, cartridge/menu loading, LEDs and supply sensing. Thus address parsing already consumes one core; the renderer should never share it.

The implemented backend is in `firmware/picocart/`. The stock menu selects an AROS `.dck`; core 0 validates its same-basename `.apc`, including target requirements and an optional cartridge-image fingerprint. A handshake establishes a mapped-memory mailbox and stable frame window. Core 1's normal read path is unchanged; its write policy can enable chunk 4 RAM after the bootstrap moves into HOME RAM. Rendering, validation and file I/O stay on core 0.

The Z80 executes its client and stack in C000h–DFFFh and copies from the DOCK window at 8000h–AFFFh into HOME display memory. READY and request/response sequence numbers transfer ownership. H from a menu-launched program enters BASIC standby; a fresh handshake reconnects the generic TSPico uploader. The module and display ABI remain shared with Megabank.

See [accelerators.md](accelerators.md) for installation and [accelerator-format.md](accelerator-format.md) for the format/mailbox. Frame timing, the documented EXROM coexistence behavior, Timex ROM startup, and USB responsiveness under load still require physical-board verification. The Z80 tests execute the actual uploader, joystick and cartridge-copy code, but not the complete ROM.

## Three levels of emulation

1. Included: native desktop C renderer + exact mailbox routines + browser ECM/ULA+ decoding. Checks input, procedural images, color packing, module validation and frame sizes. The HTTP runner drives the protocol through `cp_read`, `cp_write`, `cp_poll`.
2. Next: embed those three C functions in a TS2068-capable emulator (e.g. the linked project's ZEsarUX fork). Decode FDh selection and FCh data, run `cp_poll` on a worker, pass READY only when complete. Load `flight-reference.tap`. Preserve the emulator's stock bank model for 00hâ€“16h. Add a configurable completion delay and dropped-cycle injection to test timeout and diagnostics. This would execute the actual Z80 client and ROM ECM allocation/cleanup.
3. Later: RP2350 ARM instruction/peripheral emulation or physical RP2350 linked to the machine emulator. Required for native module instruction behavior, SRAM placement, PIO/DMA service latency and firmware concurrency. Desktop reference execution is not proof of ARM execution or bus timing.

The current harness deliberately does not pretend to be level 2 or 3. Full-machine emulator changes have not been made in this release.

## FreeRTOS option

The Raspberry Pi SDK documents RP2350 FreeRTOS ports, including single-core and dual-core SMP operation: https://datasheets.raspberrypi.com/pico/sdk/pico_c_sdk.pdf . The Raspberry Pi ARM port is at https://github.com/raspberrypi/FreeRTOS-Kernel/tree/main/portable/ThirdParty/GCC/RP2350_ARM_NTZ . Pin a tested kernel/SDK pair before adding it.

Recommended experimental architecture is asymmetric: keep core 1's stock tight bus loop and its interrupt policy; run a single-core scheduler on core 0. Verify that the selected port's startup, multicore/FIFO use and SDK integration actually permit this partition. A high-priority bus task under a two-core SMP scheduler is not equivalent to an isolated bus core: scheduler interrupts, locks, flash stalls and shared SRAM contention still matter. SMP affinity alone is insufficient evidence.

Core-0 responsibilities would be a renderer worker awakened by a notification, USB/console service, battery/power sensing, module activation, and telemetry. Use preallocated queues and single-owner buffers. Retain the public register/call ABI so the TS2068 program does not depend on the scheduler.

Before porting PicoCart, split the renderer into a persistent context with a bounded `step(scanline_budget)` entry. Yield after a small number of ray/packing rows, then service USB and supply detection. The current v1 renderer completes a whole frame in one call and can delay core-0 housekeeping; its return boundary supports a worker task but is not yet a real-time scheduling guarantee. FreeRTOS preemption can improve responsiveness if modules never disable interrupts or monopolize locks, but cannot create additional processor bandwidth.

Measure bus read/write correctness under maximum render/USB traffic, core-0 service latency, RAM usage, dropped cycles and frame throughput against this bare-metal baseline. No FreeRTOS firmware is included in v0.8; this is the next architecture experiment, not an untested dependency added to the first image.
