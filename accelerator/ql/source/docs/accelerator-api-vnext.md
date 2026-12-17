# Accelerator Extensions 1.0 — design draft 0.1

Date: 13 December 2026. Status: discovery/SYSTEM v1, the arena-tail MEMORY v1
subset and 32 KiB loader are implemented experimentally in `runtime/`; the rest remains a
proposal. Video registers and optional interfaces are not frozen.

## Decision

Keep native **ABI 2** and add discoverable, versioned generic service tables.
Call the extension family **ACX 1.0**. Keep old module execution and transport
commands unchanged. Runtime **v2.2** is the first implementation milestone,
not the version of every optional service. New incompatible table layouts
receive a new interface major; a future incompatible entry contract would
require a new native ABI.

Provide a software-rendered packed-framebuffer path for emulators and a
resident graphics/command path for native ports. The latter may execute on
the accelerator or, when actually supported, on the video device. Neither
path puts QL, NES, SID, Williams blitter or R-Type-specific callbacks into
the generic runtime. CPU and machine models belong to modules/libraries.

Priority workloads: QL, C64/C128, NES, selected arcade machine emulation,
complete native Sinistar and R-Type ports, and eventually early Macintosh.
Complete ports mean the complete game's content and behaviour are the goal;
they do not imply binary emulation, perfect arcade timing or unsupported
display/audio fidelity. Runtime design must support both approaches.

## What the TS2068 and boards do

The Z80 owns local keyboard/joystick polling, host-side banking and bridge
transfers, exit and machine restoration. PicoCart runs native module work
cooperatively while retaining its bus-serving firmware. PicoVideo generates
the picture and, only where advertised, retains surfaces/assets and executes
graphics commands. A new resolution does not imply a new blitter.

PicoCart cannot originate TS2068 bus cycles. Native service calls may queue
work for the Z80 bridge; a returned ticket does not mean PicoVideo has
received or displayed it. A future direct board-to-board link is a separately
advertised route, not an assumption of this design. Video-board RAM is not
part of PicoCart's address space.

## Required Williams display targets

User-specified intended modes, not verified firmware capabilities:

| Semantic mode | Storage canvas | Visible image | Format | Minimum stride | One full page | Two pages |
|---|---|---|---|---:|---:|---:|
| Williams landscape | 304×256 | 292×240 | INDEX4, 16 colours | 152 bytes | 38,912 bytes | 77,824 bytes |
| Williams portrait / Sinistar | 256×304 | 240×292 | INDEX4, 16 colours | 128 bytes | 38,912 bytes | 77,824 bytes |

The visible rectangle is independent of the storage canvas. Its origin is
negotiated/configured, not inferred by centering or hardcoded from another
board. The portrait format stores the already oriented logical image; modules
may alternatively request a 270-degree presentation transform when the
endpoint actually supports it. A module must not apply both rotations.

Pixels are row-major, two per byte, left/even pixel in bits 7–4, right/odd
pixel in bits 3–0. Stride may exceed the minimum and must be returned by the
backend. Partial pixel uploads use byte-aligned x/width; odd-edge updates
require the optional mask/blit operation or producer-side byte reconstruction.
Visible-only tightly packed data is 35,040 bytes in either orientation;
it is not automatically the storage layout of the full canvas.

Palettes are submitted as 16 RGB888 entries. The endpoint reports actual
channel precision and conversion behaviour; RGB888 is the API representation,
not a promise of 24-bit analogue or HDMI source colour precision. Hardware
mode numbers and register addresses stay inside the board adapter.

Existing VGA/HDMI mode 9 remains a separate RGB332 capability. Old VGA firmware
without the new arcade modes must be able to return no exact match. Modules
choose an explicitly allowed conversion/crop/scale fallback or fail clearly.

## Compatibility and discovery

The existing 64-byte `ac_services` is the exact prefix of `acx_services`.
Append one query function at byte 64 on the 32-bit target. Access it only
when `services->abi == 2` and `services->size >= 68`; otherwise extensions
are unavailable. Do not inspect the old reserved call fields. Keep the
48-byte `ac_call` prefix and its meanings unchanged.

`query(interface_id, major, &bytes)` returns an immutable service table or
NULL. Every table starts with version, byte size and runtime context pointer.
Check table size before every optional tail field. Functions take that
context explicitly. Tables remain valid through module activation; all
resource handles and mapping leases end on deactivation.

Proposed interface IDs: SYSTEM 1, MEMORY 2, ASSETS 3, STORAGE 4, VIDEO 5,
DRAW 6, AUDIO 7, INPUT 8, STATE 9. These are draft allocations. SYSTEM is
required for ACX modules. The others are independently optional.

Propose envelope requirement bit `0x100` for extended-service modules after
coordinating its allocation in the shared runtime. Existing firmware rejects
that bit before calling the module. Keep APC1/AMB1 and MBN2 layout unchanged
for the initial RAM-loaded implementation. Target wrappers remain distinct.
Do not distribute a new module as an ordinary old-compatible APC merely
because its entry function still uses native ABI 2.

Legacy Flight, Pattern, VU-3D and binary raw-output applications continue to
receive their original frame, palette, input and commands. Legacy and ACX
output ownership cannot be active simultaneously on one session. INIT may
query services and assets; endpoint resources are created after the bridge
opens its session and the module sees its available route.

## SYSTEM: limits, invocation and tickets

Report limits, not product-name assumptions: maximum module-file bytes,
arena bytes, transaction/fragment sizes, input events, jobs, graphics commands,
surfaces, resource pools, asset/I/O operation sizes and audio capacity.
32 KiB is the first proposed module-file capacity, subject to the firmware
link-map budget. Larger future capacities are discoverable, not a new ABI.
The current 208 KiB arena is not enlarged by declaration.

Each invocation exposes host monotonic microseconds, invocation/session ID,
an advisory deadline, simulation start/end nanoseconds and discontinuity
flags. Host monotonic time never follows guest RTC changes. Guest time is
module-owned: emulator CPUs, video and sound advance from one emulated clock.
Native games may use fixed simulation ticks. Skipping presentation must not
skip guest interrupts, audio generation or game logic by accident.

RUN remains cooperative. A service never blocks waiting for storage, the Z80
or a displayed frame. Limit local CPU work, retain continuation state, then
return. Deadline checks are advisory, not preemption or a fault watchdog.
The host can request pause/exit, but must regain control before processing it.
Modules do not take GPIO, DMA, PIO, USB, interrupts or the second core.

An operation returns OK (finished), PENDING (accepted, ticket valid), AGAIN
(not accepted; retry later), or a negative error. Output tickets are zero on
synchronous completion/error. Work is processed by firmware/bridge between
module invocations. The next RUN polls SYSTEM; repeated RUN is not re-INIT.
INIT must not wait for a pending operation.

Ticket states: QUEUED → RUNNING → COMPLETE/FAILED/CANCELLED. Polling terminal
state is repeatable until explicit release. Cancel is a request: already
committed output or storage writes need not be reversible. Release before
terminal state is BUSY. Admission includes space for its completion record;
never drop a completion because its queue filled. The minimum implementation
can support one job outstanding. Ticket IDs are independent of frame IDs and
mailbox request bytes. Failed/retried operations must not duplicate effects.

## MEMORY: distinct pools and ownership

The loaded image/BSS arena remains the ABI-2 allocation. Optional additional
pools describe FAST, EXTERNAL, READONLY, MAPPABLE and EXECUTABLE properties,
capacity/free/largest allocation/alignment and optional measured access cost.
Never advertise the same bytes as free arena and a free dynamic pool. Reserve
runtime, staging, stacks, queues and scanout before reporting free capacity.
Any shared or conditional budgets must be queried again after reservations.

Allocate fixed-size handles from a named pool; no implicit moving heap and no
promise that external RAM is directly addressable or executable. Handle zero
is invalid. Stale generations fail after free, close or session replacement;
the backend must avoid reusing IDs while stale requests can still arrive.
The current implementation uses 16 allocation slots in the active module's
unused arena tail, with zeroed allocation, checked copies and direct mapping
leases. See [implemented memory contract](module-memory.md) for exact limits.
Read/write uses checked offset and length with overflow-safe bounds. Optional
mapping, when added, is a bounded lease with explicit release, cache rules and
lifetime; v1 MEMORY does not expose a permanent raw pointer.

Native buffers passed to asynchronous services remain owned by the module
and pinned until the ticket terminates. They must be persistent, not stack
locals or legacy frame/input buffers. The module cannot change write sources
or read destinations while queued. Runtime must not retain native pointers
after terminal completion. These pointers never cross a peripheral wire.
Synchronous VIDEO staging explicitly copies its input before returning.

Internal/external memory is a hardware capability. Mac 512K requires additional
usable RAM beyond this prototype; fitting a larger file is not sufficient.
Sparse guest address maps, streamed immutable ROMs and guest framebuffer reuse
avoid needless allocations but do not conjure writable guest RAM.

## ASSETS, STORAGE and STATE

ASSETS opens immutable package IDs, reports 64-bit length and preferred read
size, and reads bounded ranges. A package index maps IDs to ROM, graphics,
speech, music and data blobs with length and SHA-256 metadata. Verify assets
at activation or first use according to the selected loading policy, not in
every frame. Modules never hardcode host paths or depend on firmware addresses.
Chunk-decompressed assets advertise block boundaries and decoded lengths;
arbitrary random access is only offered if the packer/backend supports it.

ROM/graphics must not be copied wholesale to module RAM unless needed.
Use runtime-managed bounded caches, prefetch and resident video uploads.
Optional zero-copy/XIP assets need a separate mapping lease and latency
contract. Executable XIP modules need a separately validated loader profile;
the initial MBN2 RAM-loaded contract does not silently acquire XIP support.

STORAGE exposes mounted block-image handles, size, sector/alignment and flags.
Operations: open by package mount ID; read/write(offset, length, persistent
buffer, ticket); flush(ticket); close. Short completion is explicit, not
success for the original requested length. Default image access is read-only;
write support and overlay/snapshot policy must be declared. Flush completion
states backend durability guarantees. Writes serialize per image unless a
stronger ordering capability exists. Closing with pending operations is BUSY.

STATE exposes named, size-bounded user slots for settings, high scores and
save states. Records carry module ID, schema version, length and checksum.
Replace atomically or report lack of atomic replacement. Save-state payloads
contain guest/game state, not native pointers, runtime handles or queued work.
Restore drains/cancels jobs, recreates resources and forces display/audio
resynchronization. Cross-version state conversion belongs to the application.

ASSETS and STORAGE first ship as bounded reads; writable persistence and
STATE are later optional milestones. No new native function is an excuse for
blocking SD/USB I/O inside a RUN on a bus-sensitive core.

## VIDEO: endpoints, surfaces and presentation

An endpoint identifies an output route, such as Z80-to-VGA PicoVideo,
Z80-to-HDMI PicoVideo, software preview or a future direct-link device.
Enumerate modes per endpoint: canvas/visible rectangle, format/stride rules,
palette capacity/precision, orientation mask, pixel aspect, rational refresh,
pages, atomic palette/present behaviour and supported graphics operations.
Mode IDs are endpoint-local and session-scoped. Store semantic preferences,
not numeric hardware mode IDs, in saved settings.

Formats: INDEX1/2/4 (MSB-first packed), INDEX8, INDEX16_LE, RGB332 in
GGGRRRBB order, RGB565_LE and the separate legacy ECM encoding. Indexed
formats state palette bounds. INDEX16 is useful for larger source palettes
but is not promised by either board. RGB888 is a palette interchange format,
not a mandatory full-frame format. Never silently truncate palette indices.

A surface is HOST or DEVICE resident. HOST storage consumes a reported memory
pool; DEVICE storage consumes endpoint-local capacity and is accessed through
commands. Surface creation does not necessarily allocate a second full copy
on PicoCart. Reusing guest VRAM needs an explicit source lifetime/snapshot
policy, not a hidden copy. Destroy is BUSY while referenced by a transaction.

Frame state machine:

```
FREE → BUILDING → QUEUED → TRANSFERRING → READY → PRESENTED → FREE
                         ↘ FAILED/CANCELLED
```

`begin(endpoint, generation)` reserves bounded staging. Upload rectangles,
palette updates and optional draw commands. Calls copy accepted command/pixel
bytes into that staging; AGAIN means no change and no acceptance. `present`
sets surface, source/destination rectangles, orientation and exact/crop/fit
policy. `commit` seals the transaction and returns a ticket. Abort applies
only before commit. All source resources remain retained until terminal state.

The initial transaction limit must hold at least one advertised full upload
chunk; it need not hold a full screen. An upload-only transaction changes an
offscreen surface without presenting. Assemble a larger frame across upload
transactions, wait for completion, then commit its palette/presentation as a
separate transaction. This allows 38 KiB surfaces with 12 KiB transfer windows
and small staging budgets. Reject commands that exceed reservation atomically.

Accepted/transfer-complete/presented are distinct. Atomic presentation means
the backend confirms a complete page plus its matching palette at a frame
boundary. A register-write acknowledgement alone is not a displayed-frame
fence. Where no reliable frame/readback confirmation exists, report weaker
completion and omit PRESENTED/atomic guarantees. A single-page legacy route
may tear and must advertise that fact.

Dirty updates apply to a specific surface generation. After a page flip, the
other page may contain older pixels: copy/repair it or upload missing damage
before using it. First frame, mode change, lost state or reset requires a full
refresh. If a transfer fails partway, mark destination contents unknown and
require rebuild; do not blindly replay a non-idempotent partial blit.
Low-latency mode may discard only wholly unstarted presentation transactions;
never drop earlier resource uploads on which later commands depend.

## DRAW: optional resident graphics

This is the key path for complete native arcade ports. Upload reusable art
once and send compact changes thereafter. Publish exact dimensions, formats,
command counts and supported operations, not a single ambiguous "GPU" bit.

| Operation group | Required semantics if advertised |
|---|---|
| Fill/rectangle upload | Pixel coordinates, clipped bounds, palette generation |
| Copy/blit | Source/destination, clipping, overlap-safe direction or explicit rejection |
| Masked/index-key blit | Transparent index or explicit 1-bit mask; flips if separately supported |
| Scroll rectangle | dx/dy, wrap or fill policy; exposed strips remain producer responsibility |
| Resident bitmap assets | Upload handle, dimensions/stride/format, lifetime and capacity |
| Tile layers | Tileset/map handles, tile dimensions, map dimensions, scroll, clip and palette bank |
| Sprite lists | Asset/index, signed x/y, palette bank, flips, priority and stable ordering |
| Raster state | Optional line-indexed palette/scroll events with bounded count and timing |

Tile and sprite operations are separately versioned optional command records.
All fields and maximum list lengths must be frozen before that interface is
advertised. `command_mask` alone is not enough: query a DRAW-limits descriptor
for tile sizes, layers, sprites, priority and palette-bank support. Do not
assume NES, VIC-II or Irem priority rules are identical to a generic compositor.
Modules emulate those rules or choose a documented approximation.

Backend implementations may be video hardware, video firmware or accelerator
software. Discovery reports the implementation location and measured limits.
Rendering commands on PicoCart then uploading a full frame has different
bandwidth from executing those commands in PicoVideo; show the distinction.
No per-command response synchronously round-trips through the Z80 during RUN.

## AUDIO: clocked PCM first, optional device events later

Baseline optional AUDIO opens negotiated signed little-endian PCM16, mono or
stereo, sample rate and ring capacity in sample frames. Producer supplies a
monotonic first-frame index and a frame count. Exactly once accepted; full
rings return AGAIN without consumption. A ticket signals source-buffer release
after copying, not audible completion. `queued` also reports played-frame
count and underruns. A future timestamp/event profile can schedule native
AY writes or device sound commands; PCM support never implies SID/FM/SP0250
hardware emulation in the shared runtime.

Sound chips and speech synthesis normally execute in the application and
produce PCM. Optional predecoded resident samples can help native ports.
No PCM-over-HDMI path is currently promised across PicoCart and PicoVideo:
the device's local sample ring is not an existing TS2068 transport protocol.
Real-time mono 22,050 Hz PCM16 alone is 44,100 bytes/s before framing, so audio
must be admitted against the shared transfer budget, not treated as free.

Use audio sample position as an available presentation clock; keep guest
simulation rate separate from a 50/60 Hz monitor. Underrun inserts silence and
increments a counter. Overrun returns AGAIN. Pause/seek/restore flushes under
an explicit stream epoch, preventing old samples from playing after restart.
Optional resampling belongs to a declared backend capability with known cost.

## INPUT

Expose device descriptors plus timestamped key/button/absolute-axis/relative
axis events and an authoritative snapshot. Fixed event records contain size,
device ID, type/code, signed value, flags and host microsecond timestamp.
Keyboard matrix fidelity remains possible; action mapping is a client/module
preference. Reserve standard action names for directional controls, multiple
fire buttons, coin/start, pause/exit, service/test, mouse and dual-stick input.
Sinistar's analog control should retain axis magnitude when available.

Input queue overflow sets a discontinuity flag and causes a fresh snapshot;
never leave a stuck key by silently dropping its release. Relative axes report
lost motion explicitly. Apply events on the simulation timeline using a
defined host-to-simulation time anchor. Disconnect synthesizes releases and
centres absolute axes. Exit is also handled by the bridge between RUN calls.

## Transport extension: pointer-free, bounded and retryable

Keep existing PicoCart commands 1–13 and transport signature/version intact.
Propose feature bit 5 for ACX packet sessions. Proposed additional commands:
14 OPEN, 15 SEND, 16 RECEIVE, 17 CLOSE, 18 CANCEL. These numbers are draft
allocations, checked against the inspected current implementation only.

OPEN uses the existing small input staging area for protocol major and
requested limits; its raw-window reply gives actual session ID and limits.
SEND/RECEIVE use the existing 12,288-byte DOCK transfer window, leaving the
mailbox and handshake addresses untouched. Maximum fragment payload is
12,240 bytes with a 48-byte header, or less if negotiated. SEND stages a
complete fragment before issuing the mailbox sequence commit. Its ACK means
runtime accepted the fragment, not that a draw/I/O job completed. RECEIVE
publishes one immutable result/event fragment and needs a matching consume
ACK before reusing that window. No prepared legacy frame may coexist.

The wire header is `ACX1`, u16 major/header length, u32 session/sequence/
transaction, u16 type/flags, u32 offset/total/payload length/CRC32, and two
reserved zero words: 48 bytes, little endian. CRC-32/ISO-HDLC uses reflected
polynomial 0xEDB88320, initial/final XOR 0xFFFFFFFF; covers header with CRC zero
and exact payload. It detects accidental corruption, not authentication.
Reject unsupported major, nonzero reserved fields, arithmetic overflow,
oversized transactions and inconsistent lengths before consuming content.

Begin with contiguous fragments and one reassembly transaction, with credits
and total size reserved up front. Packet types: request 1, reply 2, event 3,
data 4. Message payloads start with u16 service/u16 operation, u32 request ID,
followed by explicit fixed-width descriptors; replies add i32 result and u32
ticket. Freeze each operation layout alongside its implemented service.
Native C descriptors are not wire records and must not be memcpy-serialized.

Session IDs change across OPEN/reset. A monotonic u32 packet sequence is
independent of the mailbox's u8 request counter. Retrying the same sequence
and same bytes returns the cached ACK/result without executing again;
different bytes with that sequence are CONFLICT. Keep one SEND outstanding
initially and retain its response until acknowledged. Reopen before sequence
wrap; stale-session packets fail. After an ambiguous timeout, query/retry the
same request or reopen and rebuild resources, never issue a new destructive
request merely because the old one might not have completed.

The backend owns queued commands/resources after acceptance and releases
them only through completion. Separate queue credit, resource lifetime and
presentation generation. CLOSE drains or cancels according to negotiated
policy and restores host state; it cannot run while native entry is stuck.
Cross-board PicoVideo commands need their own implemented receiver and
acknowledgement path; ACX transport to PicoCart alone does not provide them.

## Packaging and admission

Keep the native executable separate from large immutable asset packs and
writable images. A proposed package manifest contains module ID/version,
native ABI/architecture, required/optional interface majors, code/arena/stack
requirements, asset IDs/hashes, mounts, input profile and acceptable video/
audio alternatives. Capability admission fails before starting if required
memory, exact format, output route or audio route is unavailable.

The first 32 KiB loader change needs synchronized updates to firmware
validators, upload staging, companion loader, host packer and discovery.
Existing active-module retention on malformed updates must continue. Build
metadata must distinguish module RAM, total firmware SRAM, temporary staging,
stack and video-board allocations. A manifest is a declaration, not evidence
that a module can achieve a requested frame rate.

## Budgets that drive the design

Full-canvas INDEX4 at 60 Hz is 2,334,720 bytes/s before packets or sound;
visible-only is 2,102,400 bytes/s. At 3.528 MHz, an idealized 21-T-state/byte
OTIR stream is only 168,000 bytes/s before setup/contention/source collection.
A 38,912-byte page alone is about 232 ms through that idealized port path.
These are calculations, not board measurements. New graphics modes reduce
bytes per pixel but do not remove the need for resident work or dirty updates.

Two endpoint pages consume 77,824 bytes there. Two additional PicoCart copies
would consume another 77,824 bytes in an already tight memory budget: avoid
requiring them. Resource reservations must also include resident art, tile
maps, sprite lists, palettes and scanout/audio firmware space.

## Workload fit

| Workload | Primary path | Important capabilities / remaining gap |
|---|---|---|
| QL | Guest framebuffer + dirty uploads | 68008 timing, ROM assets, storage, wide/tall video alternatives |
| C64/C128 | Software guest video, optional supported composition | CPU/video/audio accuracy, banking, VDC memory, 320-wide/80-column display alternatives |
| NES | Software PPU first; optional tile/sprite backend | Mapper assets, raster changes, PCM; 256×240 fits the new landscape visible area with side margins |
| Williams emulation | Packed framebuffer, optional compatible blit | 6809/PIA/blitter/sound fidelity; portrait input/display for Sinistar |
| Native Sinistar | Resident sprites/bitmaps, scroll and PCM/speech | Full portrait canvas, analog input, damage and palette control |
| Native R-Type | Resident tiles/sprites, scrolling layers | Art banking, priorities, palette banks, audio; preferred 384×256 is a separate future mode |
| Irem M72 emulation | Software V30 + machine video/audio | Much larger CPU/timing workload; API support does not establish real-time feasibility |
| Macintosh 128K/512K | Monochrome dirty rectangles | 512×342 alternative, disk/mouse; 512K requires additional memory |

The Williams modes do not cover every target at its original resolution.
QL and Macintosh remain wider; C64 needs 320-wide treatment; R-Type's M72
visible area is 384×256. Crop/scale/pan must be explicit, or a module requires
another mode. R-Type can use more palette entries than one global INDEX4
palette; preserve through negotiated tile palette banks or document reduction.

## Delivery sequence and acceptance

1. **v2.2 / base discovery:** 32 KiB admission if SRAM permits; preserve ABI-2;
   report limits; execute the QL probe through the real loader/mailbox. Run old
   modules unchanged and invalid-update retention tests.
2. **Assets and binary packet session:** bounded reads, package IDs, flow
   control, retries/reset and raw output; ROM streaming without giant BSS.
3. **Williams VIDEO baseline:** enumerate both 16-colour modes, validate
   stride/visible crop, chunk uploads, palette and honest completion semantics.
   Test on VGA and HDMI independently; old hardware follows explicit fallback.
4. **Resident DRAW:** first fill/copy/masked blit/scroll, then separately
   versioned tiles and sprites when video firmware supports them. Demonstrate
   synthetic scrolling and worst-case sprite loads before committing a port.
5. **Audio/input/storage:** negotiate real routes, sustained PCM plus graphics,
   axis/matrix input, mounted images, persistence and reset/restore.
6. **Applications:** QL BASIC; native Sinistar scene and full gameplay; NES
   NROM; native R-Type scrolling/layers, then complete content. Choose further
   emulators after measured CPU, transfer and memory profiles.

Protocol tests cover credit exhaustion, exact limits, malformed fragments,
duplicate/reordered packets, stale handles/sessions, pending-buffer lifetime,
partial transfer failure, palette/page generation and cancellation. Video
fixtures cover nibble order, both orientations, configurable crop origins,
stride padding, odd-edge rejection, page repair and clipping. Audio fixtures
cover sequence, queue wrap, underrun, restore and shared-link saturation.
Final acceptance includes physical bus/USB reliability, exit restoration,
actual display acknowledgement and measured sustained workload rates.

## Evidence and pending hardware decisions

- User specified both Williams canvas orientations, 240×292 portrait visible
  area and 16 colours in this chat. Visible origin, register programming,
  palette precision, refresh, pages, acknowledgement and command acceleration
  are not yet supplied. No invented port allocation appears in this draft.
- [MAME Williams driver](https://github.com/mamedev/mame/blob/master/src/mame/williams/williams.cpp):
  hardware family, blitter/palette and Sinistar rotation reference. This does
  not assert the upcoming PicoVideo modes implement Williams hardware.
- [MAME Irem M72 driver](https://github.com/mamedev/mame/blob/master/src/mame/irem/m72.cpp):
  R-Type board/CPU, layers and active-raster reference; source inspected on
  13 December 2026. Hardware-specific emulation stays application-owned.
- Local `../../megabank/firmware/accelerator_v2.h`, `coprocessor.c`,
  `accelerator_format.h` and `picocart/coprocessor_cart.c`: current size checks,
  service layout, mailbox commands, fixed buffers and Z80-mediated route.
- [Prototype checkpoint](../README.md): 21,124-byte APC candidate, 201,312-byte
  module allocation and direct ARM execution; not an accepted loader package.

The implemented discovery/SYSTEM declarations are in `include/accelerator_ext.h`.
Other proposed C declarations are in `include/accelerator_ext_draft.h`. Only the
discovery, system, memory, assets, video, PCM and input table shapes are
sketched there. DRAW/STORAGE/STATE wire and C operation layouts remain an
explicit freeze-before-implementation item. No runtime service is implied
implemented merely because a declaration exists.

The compact [video firmware brief](video-firmware-requirements.md) extracts
the requested modes and interface/acceleration questions for video development.

## Shared emulator presentation implementation

The reusable PUSH compiler and the proposed common presentation contract are
described in [emulator-presentation.md](emulator-presentation.md). The compiler is
tested native C and has an experimental v2.6 mailbox endpoint; ACX VIDEO service
integration and new-mode hardware adapters remain pending.
