# Giving the TS2068 a helping hand: loadable PicoCart acceleration

The Timex Sinclair 2068 can draw surprisingly rich pictures, but its Z80 has to do a great deal of work to produce them. A rotating solid needs its vertices transformed, its faces checked for visibility, its surfaces shaded and its pixels written into the display. Even after a faster processor has calculated the picture, moving that picture onto the Timex screen can become the next bottleneck.

This project tackles both parts. It uses the ARM processor on PicoCart for demanding calculations, then gives the Z80 a specially prepared sequence of instructions that draws the result efficiently. The aim is to keep the character of the original computer and its programs while making more ambitious graphics practical.

VU-3D illustrates the motivation. Its editor and modelling workflow are worth keeping. Waiting for a shaded picture after every change is less appealing. Acceleration lets the same kind of application offer live shaded rotation, smoother lighting and optional high-resolution views. Terrain Flight explores the other direction: a new application whose flight model, landscape and renderer live in a loadable accelerator module.

## One firmware, different applications

The accelerator firmware is a general-purpose host for small native programs. Install it on PicoCart once; afterwards, load the application-specific ARM code as a separate file. Changing the terrain renderer does not require putting a terrain engine into a new firmware image, and selecting VU-3D does not turn the firmware into a dedicated VU-3D device.

Four pieces cooperate. The Z80 application handles its interface and sends requests. An ARM module does the expensive application work. A shared runtime loads and calls that module. A board adapter connects the runtime to the peripheral's storage and the Timex bus.

On PicoCart, requests travel through a mailbox in cartridge memory: a small shared area containing commands, input data and completion status. The Z80 posts a request; the peripheral processor invokes the module and publishes the result. The host displays that result and continues handling the application. VU-3D also sends geometry in packets and caches the model so ordinary camera movement need not upload the entire object again.

PicoCart's second processor core continues serving the cartridge bus while the main core handles requests and runs the ARM module. There is one active module and one outstanding request. The firmware keeps ownership of the peripheral; the module is called to do a job, rather than replacing its bus and USB machinery.

The current native interface, ABI 2, supplies initialization and run calls, memory and single-precision math services, a clock, input data, an output image and a palette. The loader checks the module's target, format, size and checksums, copies its code and initialized data into RAM, adjusts its internal address references, clears its uninitialized data and calls its initialization entry. Persistent module data survives subsequent run calls. A malformed replacement is rejected without replacing the working module.

These modules are trusted ARM programs, rather than sandboxed scripts. They must finish a request and return control to the firmware so peripheral housekeeping can continue. Current limits are a 16 KiB packaged module and 208 KiB of module RAM, with separate output buffers. The execution ABI, file-container version and transport version are separate contracts; their version numbers need not match.

## What the filenames mean

| Extension | Purpose |
|---|---|
| `.uf2` | A USB Flashing Format board firmware image, installed through the Pico's BOOTSEL drive. Contains the general runtime and board adapter. |
| `.dck` | A Timex DOCK cartridge image containing the Z80 application or reusable client. This is the entry selected from the PicoCart menu. |
| `.apc` | This project's accelerator package family targeted at PicoCart: an application-specific ARM module inside a checked container. |
| `.amb` | The corresponding accelerator package family for Megabank. |
| `.apv` | A reserved package family for a possible future PicoVideo accelerator; no such runtime is supplied here. |
| `.tap` | A tape-image container. An accelerator upload tape includes a Z80 uploader and the module bytes, and can include the display/input client. |
| `.elf` / `.mbp` | Developer build artifacts: the linked ARM executable and the internal module package used before target wrapping. Users normally need the finished APC, DCK or TAP instead. |

APC, AMB and APV identify hardware targets. The header checks the target independently of the extension; renaming an AMB file to APC does not convert it. The loadable ARM package is an application add-on, distinct from the UF2 that installs the runtime.

## Two ways to load the ARM add-on

The simplest PicoCart route is a matching pair such as `Terrain Flight Demo.dck` and `Terrain Flight Demo.apc`. Copy both into the root of the PICOCART drive, safely eject it, and select the DCK from the menu. The firmware finds the companion APC with the same basename, validates it and prepares the module. The APC is a support file, not another menu entry. Supplied pairs also bind the module to the associated cartridge image so accidentally mixing builds can be detected.

For a compatible module-only update, replace the APC; a changed host bridge or protocol can also require a matching DCK. Firmware changes are needed when the general runtime or hardware interface changes. VU-3D v0.12 needs both of its matching files, but uses the same general-purpose PicoCart runtime v2.1 as the other ABI-2 examples.

The other route packages the module inside a TAP. A tape device such as TSPico loads the Z80 uploader, which sends the embedded ARM package to the accelerator in acknowledged chunks. An upload-and-run tape then starts the supplied client. The tape carries the program to the accelerator; the ARM code still runs on the accelerator's processor. TSPico is the delivery device in this arrangement.

An existing TAP does not search for a separate APC beside it. To change its embedded algorithm, repack the TAP. The supplied Terrain Flight upload-and-run tape demonstrates this path; VU-3D is distributed as its custom DCK/APC pair, not as a generic upload-and-run tape. PicoCart must already be running compatible accelerator firmware and expose the mailbox to the uploader.

## Different boards, different strengths

**PicoCart** is particularly well suited to graphics because its processor serves the cartridge image directly from local SRAM. The Z80 exchanges data through mapped DOCK memory and executes code prepared there by the ARM processor. Storage-based companion loading and generated PUSH drawing both benefit from this arrangement.

**Megabank** puts the same native execution ABI behind its existing register interface: FDh selects a register and FCh transfers data. Its strength is adding computation through that established interface while retaining normal bank service. It uses AMB packages and has a Terrain Flight tape example. This adapter streams data through registers; it does not provide PicoCart's mapped compiled-PUSH output. The present VU-3D bridge therefore needs more work than merely repackaging its module to run on Megabank.

**A processor-equipped PicoVideo** could eventually offer a third adapter, possibly placing rendering closer to display generation. That is a design possibility, not an implemented accelerator. Existing ULA+ or PicoVideo display support is a separate capability: it can display enhanced output without running the ARM module itself.

Earlier ABI-1 experiments depended on application services built into firmware. ABI 2 moves the application engine into the loadable module. The current downloads use this more general arrangement. The adapters share an execution model, not identical bus access or performance. Multi-board discovery, automatic load balancing and simultaneous-board operation have not been implemented or verified.

## Turning a picture into a drawing program

An ordinary screen copy treats a finished picture as a long list of bytes. The Z80 repeatedly reads a byte from the source and writes it to the display. An ECM frame has two 6,144-byte planes: bitmap bits and fine-grained colour attributes. Moving all 12,288 bytes is a substantial job for a 3.528 MHz processor.

The PUSH method treats the picture as something that can be described by a small program. PicoCart examines the completed frame and generates Z80 instructions that place pairs of bytes into registers, position the stack pointer at the end of a display strip and push those pairs into screen memory. The stack grows backwards, so successive PUSH instructions paint the strip from right to left. Each strip starts with a new stack position to match the display layout.

When the same pair of bytes occurs again, the compiler can reuse a register's value and issue another PUSH without loading it again. Empty backgrounds, repeated shading patterns and other regular areas are especially favourable. The compiler also skips unchanged rows and trims unchanged ends from changed rows. It does not yet omit every unchanged gap inside a remaining strip.

The Z80 executes this drawing program directly from PicoCart's mapped memory. There is no preliminary copy of the instruction stream into Timex RAM. Interrupts are disabled while the stack pointer is being used for drawing, and the real stack is restored before returning to the application.

PicoCart does not DMA the picture into the display. It prepares the work, but the Z80 still makes every write to Timex display RAM. The saving comes from making those writes with fewer instructions and reusing values already in registers. LDIR costs approximately 21 clocks per byte; loading a register pair and pushing it costs 21 clocks for two bytes. A repeated PUSH needs only 11 clocks for two bytes.

## How much faster is it?

These figures come from executing the transfer instructions in the Z80 emulator at a nominal 3.528 MHz. They describe a complete 12,288-byte ECM frame and exclude ARM rendering, instruction generation, application logic and physical bus/contention effects.

| Full-frame method | Transfer time | Transfer-only capacity |
|---|---|---|
| Ordinary LDIR copy | 73.2 ms | 13.7 frames/s |
| Unrolled LDI copy | 56.8 ms | 17.6 frames/s |
| Compiled PUSH, representative image | 28.3 ms | 35.3 frames/s |
| Compiled PUSH, random bytes | 37.7 ms | 26.5 frames/s |
| Compiled PUSH, highly repetitive screen, approximate best case | 20.3 ms | 49 frames/s |

For the representative frame, PUSH is about **2.6 times faster than LDIR**, and about twice as fast as unrolled LDI. Even random data is about 1.9 times faster than LDIR. Very repetitive full screens approach a 3.6-fold gain. Small changed regions can cost much less, but skipping an unchanged image is not equivalent to drawing a new full frame at an enormous frame rate.

VU-3D draws a clipped viewport and keeps the surrounding controls intact. In the captured workflow, the two-plane PUSH stage takes roughly **19 ms**, a transfer-only capacity of about 52 updates per second. Current complete Gouraud-frame estimates are approximately **16 frames/s for four-gray ECM**, **13.5 for eight-shade colour ECM**, and **11 for 512-pixel highres**. Those include rendering, compilation and Z80 work for the tested views; model complexity and the amount of changed screen data affect the result.

The 52-updates figure is neither a complete application frame rate nor a video-synchronized presentation rate. Screen updates can tear, and long interrupt-disabled transfers affect interrupt-driven activity. These are experimental software timings, not measured sustained frame rates from a physical PicoCart.

## Two demonstrations

**Terrain Flight** loads its flight physics, terrain generation, mesh rendering, shading, dithering and palette into the ARM module. The Timex client reads keyboard or native joystick input and presents the returned picture. The default Fast mesh and optional Detail mesh use the same display resolution; Detail spends more processing time on geometry. A small optional Pattern module produces an unrelated animation and palette on the same firmware, demonstrating that the runtime is not a terrain engine.

**VU-3D-PicoCartAccel** keeps the original Z80 modelling application and adds a native renderer. It supports wireframe, hidden lines and live shaded rotation, including Gouraud lighting. Compatible enhanced-video hardware adds dithered four-gray or eight-shade colour ramps. Its highres viewer renders genuine 512-pixel graphics and shading with native 64-column text. Without compatible ULA+, Gouraud still works through Bayer dithering in the normal display and selected ink/paper colours.

The interesting result is the combination: the ARM processor makes the picture affordable to calculate, while the generated drawing program makes it cheaper for the Z80 to put that picture on screen. Neither change alone removes every bottleneck. Together they let familiar Timex software do more while remaining recognizably Timex software.

## Downloads, source and credits

The accompanying project page provides the general-purpose runtime v2.1 UF2, matching demo pairs, the Terrain upload tape, source/build instructions, checksums and validation records. These are experimental builds for hardware evaluation. Actual board installation, sustained bus/USB behaviour and frame timing still need physical confirmation.

The PicoCart adapter is based on David Anderson's MIT-licensed [2068PicoCart firmware](https://github.com/timex-sinclair-projects/2068PicoCart), with the Megabank work retaining its upstream attribution. VU-3D is original Psion/Timex software; this project does not relicense it. The cartridge conversion is by Jon Becker. Josef Jelinek's [WU-3D](https://github.com/josef-jelinek/WU-3D) provided inspiration and public-domain dither/pattern tables, and [TSRun](https://github.com/josef-jelinek/TSRun) supplies the Z80 emulation used by the validation tools. Source and third-party notices accompany the downloads.
