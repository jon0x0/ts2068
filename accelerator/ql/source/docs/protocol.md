# QL feasibility packet v1

Application protocol inside unchanged ABI-2. All multibyte packet/header
fields are little endian; guest memory remains big endian.

Input byte 0 is reserved for transport keys. Byte 1 is the operation.
Send through PicoCart command 12, then 13 for unpublished uploads or 3 for
published responses. Keep compiled output disabled. One request outstanding.

| Operation | Value | Arguments |
|---|---:|---|
| Status | 0 | None |
| Begin ROM upload | 1 | Clears ready state and upload cursor |
| ROM data | 2 | u16 offset at 2, count at 4, 1–56 bytes at 8; contiguous only |
| Reset | 3 | Requires exactly 49,152 uploaded bytes; clears guest RAM |
| Run | 4 | u16 step limit at 2, 1–4,096 |
| Monochrome viewport | 5 | top row at 2 (0–64), flash phase at 4 (bit 0) |
| Colour chunk | 6 | viewport top at 2 (0–64), first viewport row at 3 (0–176), flash phase at 4 |
| Peek | 7 | u24 guest address at 2, count at 6 (1–64) |

Every response clears the 12,288-byte output buffer and starts with a
64-byte header. Status 0 = success, 1 = bad packet/opcode, 2 = not ready,
3 = invalid range/order. CPU stop/halt state is reported separately.

| Offset | Contents |
|---:|---|
| 0 | Four bytes `QLP1` |
| 4 | Status byte |
| 5 | Operation byte |
| 6 | Ready byte |
| 7 | Display control register |
| 8 | u32 PC |
| 12 | u32 D0 |
| 16 | u32 total CPU steps, modulo 2^32 |
| 20 | u32 steps in this request |
| 24 | u32 elapsed microseconds for RUN, zero without clock service |
| 28 | u32 uploaded ROM bytes |
| 32 | u32 payload bytes |
| 36 | u32 CPU context bytes on this build target |
| 40 | STOP latch byte |
| 41 | Halt latch byte |
| 44 | u32 A7 |
| 64 | Payload |

Monochrome payload: 6,144 bitmap bytes, Spectrum bitmap address order,
256x192. The client supplies ECM attribute bytes of 7, and the INIT palette
uses white ink and black paper. This is a binary output packet, not an
ECM frame suitable for the standard graphics client's generated PUSH path.

Colour payload: 8,192 bytes, 512x16, linear GGGRRRBB. To refresh a viewport,
request first rows 0,16,...,176. These chunks are not latched to an immutable
guest frame; keep guest execution paused across a complete snapshot if needed.
PicoVideo page flipping does not repair inconsistent guest snapshots or keep
the two local display pages synchronized automatically.
