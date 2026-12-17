# PicoCart runtime v2.3 — experimental

This build adds reusable module memory to the v2.2 loader/discovery milestone.
It includes 32 KiB modules, native SYSTEM v1 and MEMORY v1, and Z80 resource
discovery. Native ABI 2, MBN2, existing
commands 1–13 and legacy frame/palette/input buffers remain compatible.
The sibling runtime and published firmware are not changed. No device was flashed.

The implemented contract is [accelerator_ext.h](../include/accelerator_ext.h).
Other interfaces remain draft-only: query returns NULL for ASSETS,
STORAGE, VIDEO, DRAW, AUDIO, INPUT and STATE. Ticket operations return
UNSUPPORTED. Limits report zero jobs/surfaces/packet capacity; feature bit 5
remains clear. This implementation is not the complete ACX platform yet.

SYSTEM reports limits, host monotonic time, activation/invocation IDs and an
advisory 2 ms deadline. It does not report valid simulation time. Native
descriptor getters respect caller capacity; unknown tail fields are untouched.
The module arena stays at 212,992 bytes. Complete APC files, headers included,
can be 32,768 bytes. Over-limit writes latch a failed upload until BEGIN.
Malformed updates preserve the active module allocation.

MEMORY v1 exposes the unused arena tail through 16 zeroed, aligned allocations,
checked copies and direct native mappings. Pool capacity depends on actual
code/data/BSS use; a native game does not reserve QL RAM. See [memory API](../docs/module-memory.md).

The 788-byte memory probe declares 736 arena bytes, exposing **212,256 bytes**.
It allocates **143,360 bytes** for two Williams-sized buffers and 64 KiB game
data, leaving **68,896 bytes**. The QL probe instead declares 201,312 bytes and
exposes 11,680 bytes. Valid replacement invalidates old handles; rejected
updates preserve allocations and mapping leases.

## Build and verify from the project root

```powershell
wsl --exec bash tools/build.sh 68000
wsl --exec bash tools/build_resource_probe.sh
wsl --exec bash tools/build_runtime.sh
wsl --exec bash tools/build_runtime_runner.sh
wsl --exec bash tools/test_api_draft.sh
wsl --exec bash tools/test_runtime.sh
wsl --exec bash tools/test_runtime_firmware.sh
```

The board header, original generic DCK and source, emulator crates and old
module fixtures are bundled. Set the SDK/toolchain paths as described in
[BUILD.md](../BUILD.md). A neighboring checkout is an optional development
convenience rather than a package dependency. Generated files stay here.
`runtime/SOURCE.json` records reference/local firmware hashes.
The original probe builder still reports rejection by the historical 16 KiB
validator; `runtime/tools/package.py` packages for v2.2 separately.

Built artifacts:

- `build/picocart-runtime-v2.3-experimental.uf2`
- `build/ql-probe-v2.2.apc` — 21,124 bytes, synthetic CPU/video experiment
- `build/resource-probe-v2.2.apc` — 368 bytes, requires capability 0x100
- `build/memory-probe-v2.3.apc` — 788 bytes, requires MEMORY v1 at runtime

Mandatory MEMORY modules require envelope bit 0x200 as well as extended
services 0x100; use the packer's `--memory` option. Older runtimes reject
unsupported requirements before module execution.

The package now includes custom **MEMTEST** and **RSCHECK** diagnostic DCK/APC
pairs. See [START_HERE.md](../START_HERE.md) for installation and expected output.
The built-in default DCK remains the generic graphics bootstrap. The QL
developer probe has no QL-specific UI and does not boot QDOS.
Old firmware rejects the extended capability before executing that module.

## Z80 discovery

After MBSTART, require B107 feature bit 6 before issuing command 19 with
the existing request/ACK protocol. It returns this 64-byte descriptor in
DOCK 8000h. It refuses active uploads, prepared output and compiled streams.
Discovery succeeds independently of an earlier module error, without clearing
that legacy error state. Fields are little-endian u32, except the magic.

| Offset | Field |
|---:|---|
| 0 | `ACL1` magic |
| 4 | Descriptor version = 1 |
| 8 | Descriptor bytes = 64 |
| 12 | Maximum complete module-file bytes = 32,768 |
| 16 | Module arena bytes = 212,992 |
| 20 | Legacy input bytes = 64 |
| 24 | Legacy output bytes = 12,288 |
| 28 | Legacy palette bytes = 64 |
| 32 | ACX version = 0x00010000 |
| 36 | Implemented interface mask = 3, SYSTEM and MEMORY |
| 40 | Advisory RUN slice = 2,000 microseconds |
| 44–60 | Reserved zero words |

Raw registers 34h–37h expose maximum complete file bytes; 30h–33h keep
their existing arena-size meaning. No old command becomes OPEN/SEND/RECEIVE.
Feature bit 7 and command 20 add the `MEM1` pool descriptor, documented in
[module-memory.md](../docs/module-memory.md).

## Validation and resource limits

Native tests execute the validators, upload state machine, companion loader
(with an in-memory FAT byte source), exact-limit/overflow rejection, retained
active allocation and discovery/ownership checks. Python checks malformed
wrappers, old-validator rejection and old module fixtures.

The ARM instruction runner executes the linked firmware loader and mapped
mailbox. It uploads the QL APC and synthetic 48 KiB ROM, then checks reset,
persistent CPU execution and colour output. It compares old/new runtime
output for Pattern, Terrain, Terrain Detail, Fire and a VU-3D triangle, plus
Pattern-generated PUSH streams. Its stack checks use the firmware's 2 KiB
core-0 boundary and a canary for these workloads.

These tests do not model physical bus service, USB interrupts, Z80 screen
execution or disk-backed hardware companion loading. Stack sampling is not
a worst-case interrupt-inclusive proof. Physical endurance and heap/stack
high-water measurements remain required before a stable release.

The v2.2 baseline left 4,652 main-heap bytes; the allocator adds small fixed
metadata and leaves **4,392 bytes**. The exact ledger is in `build/runtime-build.json`, with
separate 2 KiB core stacks. That is static capacity, not operating free heap.
The arena stays reserved, but its unoccupied tail is now usable application
memory. Further firmware queues/services still need an explicit memory plan.

Hashes/bounds: `build/runtime-build.json`. ARM results:
`build/runtime-tests/firmware-results.json`. Next: bounded asset reads with
explicit staging/ownership, then the Williams bridge when its device protocol
is available.
