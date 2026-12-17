# Proposed compatible runtime expansion

Status: design proposal, not an implemented firmware change.

The broader [ACX 1.0 API draft](accelerator-api-vnext.md) develops this proposal
for emulators, native arcade ports, audio/assets/storage and the now specified
Williams video modes. Its negotiated mode definitions supersede the speculative
video suggestions below; the initial compatible loader step remains applicable.

The optimized QL CPU experiment uses the existing native ABI-2 entry,
persistent state, input packets and raw output successfully. It fails the
16 KiB file limit: its complete candidate APC is 21,124 bytes. This is a
loader/resource limit, not a demonstrated failure of the calling convention.

## First increment: runtime v2.2, keep native ABI 2

Raise the supported APC capacity to **32 KiB**, subject to the PicoCart
firmware's full SRAM/link-map budget. Keep the 208 KiB module RAM budget
initially. Preserve 16 KiB module behaviour, MBN2, INIT/RUN, existing mailbox
commands and compiled ECM output.

Update all affected paths together: the container validator, native validator,
upload staging capacity, SD/USB companion loader, chunked upload bounds,
packaging tools, reported limits and tests. Increasing one numeric check is
insufficient. A larger static staging buffer also consumes board SRAM even
when the loaded module is small. Retain validated-update behaviour and check
old Flight, Pattern and VU-3D modules as compatibility fixtures.

Add queryable maximum file bytes, module RAM bytes, input/output bytes and
supported result formats to the transport. Keep transport version 1 if this
can be expressed as additive capabilities/registers without changing existing
command meanings. Old clients must continue to see their original interface.
New clients must not assume every ABI-2 board has the same capacities.

32 KiB is an immediate useful target rather than a promise of arbitrary code
capacity: module code and data are copied into the same bounded RAM arena.
The current optimized QL prototype has 11,680 bytes of remaining arena space
for additional hardware state/code. Its stack comes from runtime space and
needs separate analysis. Re-measure after adding actual QL peripherals.

## Later generic services

Consider these independently, backed by working use cases:

| Capability | Benefit | Contract needed |
|---|---|---|
| Read-only assets | ROMs, fonts and large lookup data need not live in writable module RAM | Opaque handles, read bounds, lifetime, caching cost; no private firmware pointers |
| Bounded block storage | Emulator disk images and other data-heavy applications | Offsets, short I/O, errors, write persistence and cooperative latency |
| Typed output chunks | Bitmap, RGB332, dirty spans and binary responses | Format, length, region, generation and buffer ownership |
| Cooperative work budget | Long-running interpreters and simulations remain responsive | Deadline/step advice and explicit continuation; no implied preemption |

The existing size fields support additive service-table extension in principle,
but each new field must be size-checked before access. Keep optional services
discoverable; do not require old modules to initialize or understand new call
fields. Prefer a new ABI only for an actual incompatible execution contract.

Avoid making QL, 68000, keyboard-IPC or PicoVideo-specific callbacks part of
the shared runtime. A Z80 video client remains board-specific. A generic
output description cannot make PicoCart originate bus writes or eliminate
PicoVideo's transfer bandwidth limit.

## Separate video development

Existing mode 9 suffices for the initial colour backend on both updated
PicoVideo variants. A later packed 512x256 four-colour / 256x256 eight-colour
mode could reduce transfer volume and preserve the QL's full raster, but
requires renderer, timing, memory and transport work on each video board.
Neither a new accelerator ABI nor a larger APC automatically provides it.

## Acceptance for v2.2

Build firmware and inspect total SRAM, staging, module arena and stack budgets.
Test both the companion-file and chunked-upload routes above 16 KiB, exact
limits, rejection beyond limits, malformed relocation handling and retaining
the active module after invalid updates. Run existing modules unchanged.
Execute the QL probe through the real firmware loader and mailbox, then test
USB responsiveness and physical board behaviour before calling it supported.
