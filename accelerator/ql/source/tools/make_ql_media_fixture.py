from pathlib import Path
import struct,runpy
runpy.run_path('tools/make_storage_fixture.py')
out=Path('build/ql-storage');out.mkdir(parents=True,exist_ok=True)
N=255;image=bytearray(N*686)
def check(s,at,n):struct.pack_into('<H',s,at+n,(0x0f0f+sum(s[at:at+n]))&65535)
def file_header(name,length):
 b=bytearray(64);struct.pack_into('>I',b,0,length);struct.pack_into('>H',b,14,len(name));b[16:16+len(name)]=name;return b
program=b'10 POKE 250000,123\n20 PRINT "QL STORAGE OK"\n'
header=file_header(b'boot',64+len(program))
directory=bytearray(512);directory[:64]=file_header(b'',128);directory[64:128]=header
mapping=bytearray(512)
for i in range(255):mapping[i*2]=0xfd
mapping[:6]=bytes([0xf8,0,0,0,1,0])
for i in range(N):
 s=memoryview(image)[i*686:(i+1)*686];s[12]=255;s[13]=i;s[14:24]=b'PICOTEST  ';s[24:26]=b'\x12\x34';check(s,12,14)
 s[40]=128 if i==0 else 0 if i==1 else 1 if i==2 else 0xfd;s[41]=0;check(s,40,2)
 if i==0:s[52:564]=mapping
 if i==1:s[52:564]=directory
 if i==2:s[52:116]=header;s[116:116+len(program)]=program
 check(s,52,512)
(out/'DEMO.MDV').write_bytes(image)
b=bytearray(Path('build/io-push/storage-fat12.img').read_bytes());fat=bytearray(b[512:5120])
count=(len(image)+511)//512
for c in range(5,5+count):
 v=c+1 if c<4+count else 0xfff;p=c+c//2;w=fat[p]|fat[p+1]<<8;w=(w&15)|(v<<4) if c&1 else (w&0xf000)|v;struct.pack_into('<H',fat,p,w)
for i in range(2):b[(1+i*9)*512:(1+(i+1)*9)*512]=fat
struct.pack_into('<I',b,35*512+96+28,len(image));start=(35+3)*512;b[start:start+len(image)]=image
# A separate empty cartridge for stock-ROM FORMAT and MDV2 tests.
first=5+count
for c in range(first,first+count):
 v=c+1 if c<first+count-1 else 0xfff;p=c+c//2;w=fat[p]|fat[p+1]<<8;w=(w&15)|(v<<4) if c&1 else (w&0xf000)|v;struct.pack_into('<H',fat,p,w)
for i in range(2):b[(1+i*9)*512:(1+(i+1)*9)*512]=fat
at=35*512+128;b[at:at+11]=b'BLANK   MDV';b[at+11]=32;struct.pack_into('<H',b,at+26,first);struct.pack_into('<I',b,at+28,len(image))
(out/'BLANK.MDV').write_bytes(bytes(len(image)))
(out/'ql-media-fat12.img').write_bytes(b)
print('Created original BASIC boot cartridge:',len(image),'bytes')
