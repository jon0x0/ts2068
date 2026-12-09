from PIL import Image,ImageDraw
from pathlib import Path
raw=Path('build/ridge-raw.grb').read_bytes();b=Path('build/ridge.ecm').read_bytes();out=Image.new('RGB',(512,192))
def rgb(c):return (((c>>2)&7)*255//7,(c>>5)*255//7,[0,3,5,7][c&3]*255//7)
for y in range(192):
 for x in range(256):
  o=((y&192)<<5)|((y&7)<<8)|((y&56)<<2)|(x>>3);a=b[64+6144+o];bit=b[64+o]>>(7-(x&7))&1;c=b[(a>>6)*16+((a&7) if bit else 8+((a>>3)&7))]
  out.putpixel((x,y),rgb(raw[y*256+x]));out.putpixel((256+x,y),rgb(c))
out.resize((1536,576),Image.Resampling.NEAREST).save('build/ridge-comparison.png')
