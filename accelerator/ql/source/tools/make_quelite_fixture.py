"""Private test fixture from the user's QuELite image; no commercial media bundled."""
from pathlib import Path
import argparse,struct
p=argparse.ArgumentParser();p.add_argument('--image',default='qlsoftware/quelite.mdv');p.add_argument('--output',default='build/ql-storage/quelite-fat12.img');args=p.parse_args()
b=bytearray(Path('build/ql-storage/ql-media-fat12.img').read_bytes());im=Path(args.image).read_bytes()
assert im and len(im)%686==0
fat=bytearray(b[512:5120]);first=689;count=(len(im)+511)//512
assert first+count<2849
for c in range(first,first+count):
 v=c+1 if c<first+count-1 else 4095
 at=c+c//2;w=fat[at]|fat[at+1]<<8;w=(w&15)|(v<<4) if c&1 else(w&61440)|v;struct.pack_into('<H',fat,at,w)
for i in range(2):b[(1+i*9)*512:(1+(i+1)*9)*512]=fat
at=35*512+160;b[at:at+11]=b'QUELITE MDV';b[at+11]=32;struct.pack_into('<H',b,at+26,first);struct.pack_into('<I',b,at+28,len(im));at=(35+first-2)*512;b[at:at+len(im)]=im
Path(args.output).write_bytes(b)
# Known image's second file is the standalone demo code, for isolated CPU tests.
blocks={}
for i in range(len(im)//686):
 record=im[i*686:(i+1)*686]
 if record[40]==2:blocks[record[41]]=record[52:564]
if blocks:
 data=b''.join(blocks[n] for n in sorted(blocks));length=int.from_bytes(data[:4],'big');Path('build/ql-storage/quelite-code.bin').write_bytes(data[64:length])
print('Created private fixture',args.output)
