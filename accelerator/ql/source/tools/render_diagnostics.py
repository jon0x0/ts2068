"""Optional PNGs from the actual Z80 diagnostic framebuffer test captures."""
from pathlib import Path
from PIL import Image
root=Path(__file__).resolve().parents[1]
colours=[(0,0,0),(0,0,205),(205,0,0),(205,0,205),(0,205,0),(0,205,205),(205,205,0),(205,205,205)]
for name in ('MEMTEST','RSCHECK'):
    data=(root/f'build/runtime-tests/{name}.scr').read_bytes();assert len(data)==6912
    im=Image.new('RGB',(320,240),(0,150,0));pixels=im.load()
    for y in range(192):
        for x in range(256):
            at=((y&192)<<5)|((y&7)<<8)|((y&56)<<2)|(x>>3)
            attribute=data[6144+(y>>3)*32+(x>>3)]
            value=bool(data[at]&(128>>(x&7)))
            index=(attribute&7) if value else ((attribute>>3)&7)
            pixels[x+32,y+24]=colours[index]
    im.resize((960,720),Image.Resampling.NEAREST).save(root/f'build/runtime-tests/{name}.png')
print('Rendered actual diagnostic framebuffer captures')
