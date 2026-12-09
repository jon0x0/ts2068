from PIL import Image,ImageDraw
from pathlib import Path
canvas=Image.new('RGB',(1024,3*420),(18,24,32));draw=ImageDraw.Draw(canvas)
for row,pose in enumerate([0,1,6]):
 for col,kind in enumerate(['mesh','mesh-fast']):
  b=Path(f'build/{kind}-pose-{pose}.ecm').read_bytes();image=Image.new('RGB',(256,192));pixels=image.load()
  for y in range(192):
   for x in range(256):
    o=((y&192)<<5)|((y&7)<<8)|((y&56)<<2)|(x>>3);attr=b[64+6144+o];bit=(b[64+o]>>(7-(x&7)))&1
    v=b[(attr>>6)*16+((attr&7) if bit else 8+((attr>>3)&7))]
    pixels[x,y]=(((v>>2)&7)*255//7,(v>>5)*255//7,[0,3,5,7][v&3]*255//7)
  canvas.paste(image.resize((512,384),Image.Resampling.NEAREST),(col*512,row*420+28));draw.text((col*512+8,row*420+6),f'{kind} pose {pose}',fill='white')
canvas.save('build/mesh-fast-comparison.png')
