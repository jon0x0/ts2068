"""Render the mode-7 integration capture using only Python's standard library."""
from pathlib import Path
import struct,zlib,sys
bitmap=Path(sys.argv[1] if len(sys.argv)>1 else 'build/crt-video.bin').read_bytes()
palette=Path(sys.argv[2] if len(sys.argv)>2 else 'build/crt-palette.bin').read_bytes()
rows=[]
for y in range(192):
    row=bytearray([0])
    for x in range(512):
        plane=(x//8)&1;column=x//16
        pixels=bitmap[plane*8192+(y&192)*32+(y&7)*256+(y&56)*4+column]
        attr=bitmap[plane*8192+6144+(y//8)*32+column]
        ink=(attr&7) if pixels&(128>>(x&7)) else 8+((attr>>3)&7)
        colour=palette[(attr>>6)*16+ink]
        row.extend((((colour>>2)&7)*255//7,((colour>>5)&7)*255//7,(colour&3)*85))
    rows.extend([bytes(row)]*2)
def chunk(kind,data):
    return struct.pack('>I',len(data))+kind+data+struct.pack('>I',zlib.crc32(kind+data)&0xffffffff)
png=b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',512,384,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(b''.join(rows)))+chunk(b'IEND',b'')
target=Path(sys.argv[3] if len(sys.argv)>3 else 'build/crt-picovideo.png')
target.write_bytes(png)
print(target)
