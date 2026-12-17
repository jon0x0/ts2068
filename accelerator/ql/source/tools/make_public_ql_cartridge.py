"""Combine the ROM-free release template with a locally supplied 48 KiB QL ROM."""
from pathlib import Path
import argparse
import hashlib

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('rom', type=Path)
    parser.add_argument('--template', type=Path, default=Path(__file__).resolve().parent/'QL2068.DCK.template')
    parser.add_argument('--output', type=Path, default=Path('QL2068.DCK'))
    args = parser.parse_args()
    rom = args.rom.read_bytes()
    if len(rom) != 49152:
        parser.error('Expected a 49152-byte (48 KiB) QL ROM; the JS ROM is the tested version.')
    data = bytearray(args.template.read_bytes())
    if len(data) != 65545 or data[:9] != bytes([0,2,2,2,2,2,3,2,2]):
        parser.error('Invalid QL cartridge template')
    if any(data[9:32777]) or any(data[49161:65545]):
        parser.error('Template ROM regions must be empty')
    data[9:32777] = rom[:32768]
    data[49161:65545] = rom[32768:]
    with args.output.open('xb') as output:
        output.write(data)
    print(f'{args.output}: {len(data)} bytes; SHA-256 {hashlib.sha256(data).hexdigest()}')

if __name__ == '__main__':
    main()
