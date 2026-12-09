from pathlib import Path
from PIL import Image,ImageDraw
def decode(path):
 b=Path(path).read_bytes();im=Image.new('RGB',(256,192))
 for y in range(192):
  for x in range(256):
   o=((y&192)<<5)|((y&7)<<8)|((y&56)<<2)|(x>>3);a=b[6208+o];bit=b[64+o]>>(7-(x&7))&1
   c=b[(a>>6)*16+((a&7) if bit else 8+((a>>3)&7))]
   im.putpixel((x,y),(((c>>2)&7)*255//7,(c>>5)*255//7,[0,3,5,7][c&3]*255//7))
 return im
before=decode('build/close-ridge-noaa.ecm');after=decode('build/close-ridge-aa.ecm')
changed=sum(a!=b for a,b in zip(before.getdata(),after.getdata()));assert changed>0
out=Image.new('RGB',(1024,212),'#111c29');d=ImageDraw.Draw(out)
d.text((8,8),'Point sampling',fill='white');d.text((520,8),'4-sample edge anti-aliasing',fill='white')
out.paste(before.crop((0,72,256,120)).resize((512,192),Image.Resampling.NEAREST),(0,20));out.paste(after.crop((0,72,256,120)).resize((512,192),Image.Resampling.NEAREST),(512,20));out.save('build/aa-comparison.png')
print('Displayed close-ridge pixels changed by anti-aliasing:',changed)
