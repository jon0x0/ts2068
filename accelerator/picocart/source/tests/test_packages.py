from pathlib import Path
import struct,json
B=Path('build');syms=json.loads((B/'addresses.json').read_text())
for name in ('flight','flight-low','flight-reference'):
 data=(B/(name+'.tap')).read_bytes();blocks=[];p=0
 while p<len(data):
  n=struct.unpack_from('<H',data,p)[0];p+=2;block=data[p:p+n];p+=n
  c=0
  for v in block:c^=v
  assert c==0 and len(block)==n;blocks.append(block)
 assert p==len(data) and len(blocks)==6
 assert blocks[0][1]==0 and blocks[2][1]==3 and blocks[4][1]==3
 assert struct.unpack_from('<H',blocks[4],14)[0]==syms['module']
 assert blocks[5][1:-1]==(B/(name+'.mbp')).read_bytes()
 code=blocks[3][1:-1];assert struct.unpack_from('<H',code,syms['module_size']-49152)[0]==len(blocks[5])-2
uf2=(B/'megabank-flight.uf2').read_bytes();flash=bytearray()
for i in range(len(uf2)//512):
 block=uf2[i*512:(i+1)*512];a=struct.unpack_from('<8I',block)
 assert a[:3]==(0x0a324655,0x9e5d5157,0x2000)
 assert a[3]==0x10000000+i*256 and a[4]==256 and a[5]==i and a[6]==len(uf2)//512 and a[7]==0xe48bff59
 assert struct.unpack_from('<I',block,508)[0]==0x0ab16f30
 flash.extend(block[32:288])
original=(B/'rp2350/megabank.bin').read_bytes();assert flash[:len(original)]==original
print('TAP checksums/headers/module placement and UF2 blocks/family/image roundtrip: PASS')
