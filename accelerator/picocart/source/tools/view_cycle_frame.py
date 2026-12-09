from PIL import Image
from pathlib import Path
b=Path('build/cycle-render-only.ecm').read_bytes();im=Image.new('RGB',(256,192));p=im.load()
for y in range(192):
 for x in range(256):
  o=((y&192)<<5)|((y&7)<<8)|((y&56)<<2)|(x>>3);a=b[6208+o];bit=(b[64+o]>>(7-(x&7)))&1;v=b[(a>>6)*16+((a&7) if bit else 8+((a>>3)&7))];p[x,y]=(((v>>2)&7)*255//7,(v>>5)*255//7,[0,3,5,7][v&3]*255//7)
im.resize((768,576),Image.Resampling.NEAREST).save('build/cycle-render-only.png')
