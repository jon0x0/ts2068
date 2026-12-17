"""Compare old resampled BASIC pixels with the native-test mode-7 capture."""
from pathlib import Path
import struct,zlib
source=Path('build/basic.ppm').read_bytes().split(b'\n',3)[3]
video=Path('build/basic-fit-video.bin').read_bytes();pal=Path('build/basic-fit-palette.bin').read_bytes()
font=Path('build/media_font.bin').read_bytes()
def rgb(v):return bytes((((v>>2)&7)*255//7,((v>>5)&7)*255//7,(v&3)*85))
def pixel(x,y,after):
    if after:
        plane=(x//8)&1;col=x//16
        b=video[plane*8192+(y&192)*32+(y&7)*256+(y&56)*4+col]
        a=video[plane*8192+6144+(y//8)*32+col]
        return rgb(pal[(a>>6)*16+((a&7) if b&(128>>(x&7)) else 8+((a>>3)&7))])
    sx=(x*320+160)//512;sy=(y*200+100)//192
    r,g,b=source[(sy*320+sx)*3:(sy*320+sx)*3+3]
    return rgb((g&224)|((r>>3)&28)|(b>>6))
width,height=1032,160;rows=[]
for y in range(height):
    row=bytearray([0])
    for x in range(width):
        side=x>=520;xx=x-520 if side else x
        colour=b'\0\0\0'
        if xx<512:
            if y<16:
                text='SMART FIT: FULL GLYPH ROWS' if side else 'OLD FIT: SCANLINES DROPPED'
                n=xx//8;bit=xx&7;fy=y-4
                if n<len(text) and 0<=fy<8 and font[(ord(text[n])-32)*8+fy]&(128>>bit):colour=b'\xff\xff\xff'
            else:colour=pixel(xx,(y-16)//2,side)
        row.extend(colour)
    rows.append(bytes(row))
def chunk(k,b):return struct.pack('>I',len(b))+k+b+struct.pack('>I',zlib.crc32(k+b)&0xffffffff)
Path('build/basic-fit-comparison.png').write_bytes(bytes.fromhex('89504e470d0a1a0a')+chunk(b'IHDR',struct.pack('>IIBBBBB',width,height,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(b''.join(rows)))+chunk(b'IEND',b''))
print('build/basic-fit-comparison.png')
