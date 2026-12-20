#pragma once
#include "ql_probe.h"
/* Application commands; the accelerator transport remains ABI 2.
 * HIRES: byte 2 viewport top (0..64); byte 3 nonzero fits 256 lines to 192.
 * Output is exactly two 6144-byte TS2068 bitmap planes, with no status header.
 * KEYS: bytes 2..9 QL matrix rows 0..7, byte 10 ALT/CTRL/SHIFT bits 0/1/2.
 * Query QL_STATUS separately when a status header is required. */
enum { QL_HIRES=8, QL_KEYS=9 };
enum { QL_COLOUR7=10, QL_ATTRIBUTES7=11, QL_TIMING=12 };
enum { QL_ECM=13 };
enum { QL_DIRTY_ECM=14, QL_DIRTY7=15 };
enum { QL_PUSH_ATTRIBUTES=16, QL_PUSH7=17 };
/* ECM: viewport/fit arguments as HIRES, raw 6144-byte DF1 bitmap followed
 * by 6144-byte DF2 8x1 attributes, both in TS2068 bitmap address order. */
/* COLOUR7: same viewport/fit bytes as HIRES; raw 12288-byte bitmaps.
 * ATTRIBUTES7: 64-byte status header + DF1's 768 then DF2's 768 attributes.
 * Do not run the CPU between those two requests.
 * TIMING: header + u32 cycles modulo 2^32, u32 guest seconds, u32 residual
 * clocks at 7.5MHz. Seconds/residual provide an unwrapped duration. */

/* RGB9: raw GGGRRRBB strips; bytes 2/3 top/fit, 4 first output row,
 * 5 row count (1..24); first+count <=192. No header. Policies: 0 viewport, 1 floor Fit,
 * 2 centre Fit, 3 Smart Fit (blank-edge crop, otherwise centre Fit). */
enum { QL_RGB9=18 };

/* Optional module-owned compiler: BEGIN uses byte4 renderer, bytes6..7 SP. */
enum {QL_MODULE_BEGIN=19,QL_MODULE_NEXT=20,QL_MODULE_COMMIT=21};
/* RGB9_DELTA: top/fit, first row, destination page, force. Q9D1 header:
 * byte4 count, byte5 next row, byte6 done; from byte64, count packets of
 * destination-row byte + 512 GGGRRRBB pixels. At most 23 packets per reply. */
enum {QL_RGB9_DELTA=29};
/* RGB9_TILES: top/fit, LE16 tile cursor, page, force. Q9T1 header:
 * byte4 count, LE16 next cursor5, done7. From byte64, count packets:
 * output row, column/run byte, 128*run RGB bytes. Column is bits0..1;
 * run-1 is bits2..3. Adjacent tiles share a packet. Up to 94 packets. */
enum {QL_RGB9_TILES=30};
enum {QL_RGB9_SPANS=31,QL_RGB9_SPAN_ACK=32};
