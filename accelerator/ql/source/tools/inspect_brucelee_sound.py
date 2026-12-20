"""Extract the supplied Bruce Lee executable for the private native sound test.

Usage: python tools/inspect_brucelee_sound.py [qlsoftware/brucelee.mdv]
No game data is included in this tool or distributed with the emulator.
"""
from pathlib import Path
import collections
import hashlib
import sys


def unpack_qlz(data):
    at = data.index(b'QLZ1', 400)
    size = int.from_bytes(data[at+4:at+8], 'big')
    packed = int.from_bytes(data[at+8:at+12], 'big')
    source = data[at+12:at+12+packed]
    output = bytearray()
    pos = offset = 0
    while pos < len(source):
        tag = source[pos]
        pos += 1
        kind = tag >> 6
        count = (tag & 63) + (3 if kind else 1)
        if not kind:
            output += source[pos:pos+count]
            pos += count
            offset = 0
        else:
            if kind == 1:
                offset = source[pos] + 1
                pos += 1
            elif kind == 2:
                offset = int.from_bytes(source[pos:pos+2], 'big')
                pos += 2
            if not 0 < offset <= len(output):
                raise ValueError('Invalid QLZ back reference')
            for _ in range(count):
                output.append(output[-offset])
        if len(output) > size:
            raise ValueError('QLZ output exceeds declared size')
    if len(output) != size:
        raise ValueError('QLZ size mismatch')
    return output


def main():
    image = Path(sys.argv[1] if len(sys.argv) > 1 else 'qlsoftware/brucelee.mdv')
    data = image.read_bytes()
    if len(data) % 686:
        raise ValueError('Expected QLAY microdrive records')
    files = collections.defaultdict(dict)
    for at in range(0, len(data), 686):
        if data[at+12] == 255:
            files[data[at+40]][data[at+41]] = data[at+52:at+564]
    for parts in files.values():
        if 0 not in parts or parts[0][16:24] != b'brucelee':
            continue
        length = int.from_bytes(parts[0][:4], 'big')
        executable = b''.join(parts[k] for k in sorted(parts))[:length]
        code = unpack_qlz(executable)
        # The private routine test uses offsets from this exact supplied build.
        if len(code) != 56252 or code[0x5662:0x5668] != bytes.fromhex('207c000c0000'):
            raise ValueError('Different Bruce Lee build: inspect routine offsets before testing')
        output = Path('build/brucelee-unpacked.bin')
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_bytes(code)
        print('Image SHA256:', hashlib.sha256(data).hexdigest())
        print('Unpacked SHA256:', hashlib.sha256(code).hexdigest())
        print('QSound signature check at $5662; PIA writer at $58B4; private output:', output)
        return
    raise ValueError('brucelee executable not found')


if __name__ == '__main__':
    main()
