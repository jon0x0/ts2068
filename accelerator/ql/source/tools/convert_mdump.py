"""Convert simple Q-emulator Mdump images to QLAY without changing payloads.

Format reference: https://sinclairql.net/djw/docs/formats/MDV%20image%20file%20formats.pdf
Extended/remapped dumps are rejected rather than silently losing information.
"""
import argparse
from pathlib import Path
import struct


def convert(data):
    if len(data) < 46 or data[:8] != b'Mdv*Dump':
        raise ValueError('Not an Mdv*Dump image')
    header, start = struct.unpack_from('>II', data, 8)
    stride = int.from_bytes(data[16:18], 'big')
    count = data[18]
    flags, payload, sector_header, block_header = struct.unpack_from('>IHHH', data, 36)
    if (header != 34 or start != 46 or stride not in (528, 530)
            or not count or count != data[19] or any(data[20:36])
            or (payload, sector_header, block_header) != (16, 0, 14)
            or flags != (1 if stride == 528 else 2)):
        raise ValueError('Unsupported extended/remapped Mdump layout')
    if len(data) != start + count * stride:
        raise ValueError('Truncated image or unexpected trailing data')
    result = bytearray()
    for i in range(count):
        source = data[start+i*stride:start+(i+1)*stride]
        record = bytearray(686)
        record[10:12] = record[38:40] = record[50:52] = b'\xff\xff'
        record[12:26] = source[:14]
        record[40:42] = source[14:16]
        record[52:564] = source[16:528]
        for offset, length in ((12, 14), (40, 2), (52, 512)):
            struct.pack_into('<H', record, offset+length,
                             (0x0f0f + sum(record[offset:offset+length])) & 65535)
        # Preserve even intentionally incorrect data checksums (copy protection).
        if stride == 530:
            record[564:566] = source[528:530][::-1]
        record[566:] = b'\x5a' * 120
        result.extend(record)
    return bytes(result)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('destination', type=Path)
    args = parser.parse_args()
    output = convert(args.source.read_bytes())
    with args.destination.open('xb') as stream:
        stream.write(output)
    print(f'Converted {len(output)//686} records to {args.destination}; original unchanged')
