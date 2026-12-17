"""Original, ROM-free SID audition program: triangle, saw, pulse, noise, release."""
from pathlib import Path
import struct
origin=0x080d;code=bytearray();labels={};fixups=[]
def emit(*b):code.extend(b)
def label(name):labels[name]=origin+len(code)
def address(op,name):
    emit(op,0,0);fixups.append((len(code)-2,name,False))
def branch(op,name):
    emit(op,0);fixups.append((len(code)-1,name,True))
def write(reg,value):emit(0xa9,value,0x8d,reg,0xd4)
emit(0xa9,0,0xa2,24)
label('clear');emit(0x9d,0,0xd4,0xca);branch(0x10,'clear')
for reg,value in [(24,15),(2,0),(3,8),(5,0),(6,0xa5)]:write(reg,value)
emit(0xa2,0)
label('note')
for table,reg in [('lo',0),('hi',1),('wave',4)]:address(0xbd,table);emit(0x8d,reg,0xd4)
emit(0xa0,8);label('hold');address(0x20,'frame');emit(0x88);branch(0xd0,'hold')
address(0xbd,'wave');emit(0x29,0xfe,0x8d,4,0xd4,0xa0,4)
label('release');address(0x20,'frame');emit(0x88);branch(0xd0,'release')
emit(0xe8,0x8a,0x29,7,0xaa);address(0x4c,'note')
label('frame');label('high');emit(0x2c,0x11,0xd0);branch(0x10,'high')
label('low');emit(0x2c,0x11,0xd0);branch(0x30,'low');emit(0x60)
notes=[261.63,329.63,392,523.25,440,349.23,220,110]
freq=[round(f*16777216/985248) for f in notes]
label('lo');emit(*(f&255 for f in freq))
label('hi');emit(*(f>>8 for f in freq))
label('wave');emit(0x11,0x21,0x41,0x11,0x21,0x41,0x81,0x81)
for at,name,relative in fixups:
    value=labels[name]
    if relative:
        delta=value-(origin+at+1);assert -128<=delta<=127;code[at]=delta&255
    else:struct.pack_into('<H',code,at,value)
basic=bytes([0x0b,8,10,0,0x9e])+b'2061'+bytes(3)
assert 0x0801+len(basic)==origin
out=Path('build/ay/C64');out.mkdir(parents=True,exist_ok=True)
(out/'AYTEST.PRG').write_bytes(bytes([1,8])+basic+code)
print(out/'AYTEST.PRG')
