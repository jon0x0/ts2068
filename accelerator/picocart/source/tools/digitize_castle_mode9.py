"""Original photograph -> direct-colour cartridge layer, independent of ECM.

Sixteen near-neutral GGGRRRBB entries, pixel-level quantisation, nibble packing
and PackBits. The Z80 expands this once on scene selection, never each frame.
"""
from pathlib import Path
from PIL import Image, ImageEnhance, ImageFilter
import re

ROOT = Path(__file__).resolve().parents[1]
PALETTE = [0x00,0x01,0x24,0x25,0x48,0x49,0x6d,0x6e,
           0x91,0x92,0xb6,0xb7,0xda,0xdb,0xfe,0xff]
BAYER = [0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5]

def rgb(v):
    return ((v>>2&7)*255//7,(v>>5)*255//7,(v&3)*255//3)

def packbits(data):
    out=bytearray();i=0
    while i<len(data):
        n=1
        while i+n<len(data) and n<128 and data[i+n]==data[i]:n+=1
        if n>=3:out.extend((127+n,data[i]));i+=n;continue
        start=i;i+=n
        while i<len(data) and i-start<128:
            n=1
            while i+n<len(data) and n<3 and data[i+n]==data[i]:n+=1
            if n>=3:break
            i+=min(n,128-(i-start))
        out.append(i-start-1);out.extend(data[start:i])
    return out

def main():
    source=Image.open(ROOT/'references/castle-fireplace-original.png').convert('L')
    photo=source.resize((256,176),Image.Resampling.LANCZOS)
    photo=ImageEnhance.Contrast(photo).enhance(1.10)
    photo=photo.filter(ImageFilter.UnsharpMask(radius=.65,percent=70,threshold=3))
    bounds=list(map(int,re.findall(r'\d+', (ROOT/'modules/castle_photo.inc').read_text().split('photo_bounds[]={')[1])))
    # Ascending perceptual luminance, with small quantisation error distributed
    # spatially; no temporal dither and no 8x1 endpoint fitting.
    indices=[];preview=Image.new('RGB',(256,192));raw=bytearray()
    for y in range(176):
        left,right=bounds[y*2:y*2+2]
        for x in range(256):
            if right and left<=x<right:v=0
            else:
                target=photo.getpixel((x,y))
                d=(BAYER[(y&3)*4+(x&3)]+.5)/16
                q=min(7,int(target*7/255+d))
                low=0 if q<3 else 1 if q<5 else 2
                # Red and green stay equal; complementary blue errors balance
                # spatially, rather than introducing pink/green palette steps.
                blue=min(low+1,max(low,int(target*3/255+d)))
                v=q*2+blue-low
            indices.append(v);colour=PALETTE[v];raw.append(colour);preview.putpixel((x,y),rgb(colour))
    packed=bytes((indices[i]<<4)|indices[i+1] for i in range(0,len(indices),2))
    encoded=bytes(PALETTE)+packbits(packed)
    assert len(encoded)<=20480, f'Cartridge artwork exceeds 20 KiB: {len(encoded)}'
    (ROOT/'modules/castle_photo_mode9.bin').write_bytes(encoded)
    (ROOT/'build/castle-photo-mode9.grb').write_bytes(raw)
    preview.resize((768,576),Image.Resampling.NEAREST).save(ROOT/'build/castle-mode9-digitized.png')
    print(f'Mode9 photo: {len(encoded)} cartridge bytes, {len(set(raw))} direct colours')

if __name__=='__main__':main()
