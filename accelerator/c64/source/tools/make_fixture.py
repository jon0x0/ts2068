"""Build a private emulator FAT12 volume; guest ROMs never enter the DCK/APC."""
from pathlib import Path
import argparse,re,struct
p=argparse.ArgumentParser();p.add_argument('--reference-roms',action='store_true');p.add_argument('--rom-directory',type=Path);p.add_argument('--media-directory',type=Path);p.add_argument('--core-mode',choices=['valid','missing','corrupt'],default='valid');a=p.parse_args()
out=Path('build/test-roms');out.mkdir(parents=True,exist_ok=True)
if a.reference_roms:
    for source,dest,size in [('Basic_ROM.h','BASIC.ROM',8192),('Kernal_ROM.h','KERNAL.ROM',8192),('Char_ROM.h','CHAR.ROM',4096)]:
        s=Path('third_party/frank-c64/src',source).read_text();s=s[s.index('{')+1:s.index('}')]
        b=bytes(int(v,16) for v in re.findall(r'0x([0-9a-fA-F]{2})',s));assert len(b)==size
        (out/dest).write_bytes(b)
elif a.rom_directory:
    out=a.rom_directory
else:
    raise SystemExit('Provide --rom-directory, or --reference-roms for local upstream-reference testing only')
files={name:(out/name).read_bytes() for name in ['BASIC.ROM','KERNAL.ROM','CHAR.ROM']}
files['HELLO.PRG']=bytes([1,8,0,0])
tone=Path('build/ay/C64/AYTEST.PRG')
if tone.exists():files['AYTEST.PRG']=tone.read_bytes()
disk=bytearray(174848)
directory=(17*21)*256+256
disk[directory+2]=0x82;disk[directory+3]=1;disk[directory+4]=0
disk[directory+5:directory+21]=b'HELLO'+bytes([160])*11
disk[directory+30]=1
payload=bytes([1,8,0,0]);disk[1]=len(payload)+1;disk[2:2+len(payload)]=payload
files['TEST.D64']=bytes(disk);files['ALT.D64']=bytes(disk)
if a.media_directory:
    files={n:b for n,b in files.items() if n.endswith('.ROM')}
    files.update({f.name.upper():f.read_bytes() for f in a.media_directory.iterdir() if f.is_file() and f.suffix.upper() in ('.PRG','.D64','.CRT','.BIN')})
core=Path('build/C64CORE.DAT')
if core.exists() and a.core_mode!='missing':
    payload=bytearray(core.read_bytes())
    if a.core_mode=='corrupt':
        literal=1
        if payload[0]>>4==15:
            while payload[literal]==255:literal+=1
            literal+=1
        payload[literal]^=1
    files['C64CORE.DAT']=bytes(payload)
sectors=0x170000//512;fat_sectors=9;root=1+2*fat_sectors;data=root+16
b=bytearray(sectors*512);b[:11]=b'\xeb\x3c\x90MSWIN4.1'
struct.pack_into('<HBHBHHBHHH',b,11,512,1,1,2,256,sectors,0xf8,fat_sectors,32,2)
b[36]=128;b[38]=41;struct.pack_into('<I',b,39,0x20686464);b[43:62]=b'PICOCART   FAT12   ';b[510:512]=b'\x55\xaa'
fat=bytearray(fat_sectors*512);fat[:3]=b'\xf8\xff\xff'
def link(c,v):
    pos=c+c//2;word=fat[pos]|fat[pos+1]<<8
    word=(word&15)|(v<<4) if c&1 else (word&0xf000)|v
    fat[pos:pos+2]=struct.pack('<H',word)
def ent(at,name,attr,cluster,size):
    b[at:at+11]=name;b[at+11]=attr;struct.pack_into('<H',b,at+26,cluster);struct.pack_into('<I',b,at+28,size)
link(2,0xfff);ent(root*512,b'C64        ',16,2,0)
directory=data*512;ent(directory,b'.          ',16,2,0);ent(directory+32,b'..         ',16,0,0)
cluster=3
for i,(name,contents) in enumerate(files.items()):
    stem,ext=name.split('.');assert len(stem)<=8 and len(ext)<=3,'Use 8.3 aliases in the private FAT12 fixture'
    ent(directory+64+i*32,(stem.ljust(8)+ext.ljust(3)).encode(),32,cluster,len(contents))
    for offset in range(0,len(contents),512):
        n=min(512,len(contents)-offset);at=(data+cluster-2)*512;b[at:at+n]=contents[offset:offset+n]
        link(cluster,0xfff if offset+n==len(contents) else cluster+1);cluster+=1
for i in range(2):b[(1+i*fat_sectors)*512:(1+(i+1)*fat_sectors)*512]=fat
Path('build/test-fat12.img').write_bytes(b)
print('Private fixture: build/test-fat12.img; ROMs at',out)
