"""Validate every generated TAP, its placement, native envelope and DCK bootstrap."""
import json,struct,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
import module_v2
from tapio import symbols

def blocks(data):
 out=[];at=0
 while at<len(data):
  assert len(data)-at>=2
  n=struct.unpack_from('<H',data,at)[0];at+=2;b=data[at:at+n];at+=n
  assert len(b)==n and n>=2
  crc=0
  for v in b:crc^=v
  assert crc==0
  out.append(b)
 assert at==len(data);return out

def main():
 d=Path(sys.argv[1]);m=json.loads((d/'manifest.json').read_text());data=(d/'movie.pcv').read_bytes()
 assert len(data)<=511*8192
 assert data[:8]==b'PCV1\x01\x00\x20\x00'
 width,height,fps,frames,size,reserved=struct.unpack_from('<6I',data,8)
 assert (width,height,fps,frames)==(m['width'],m['height'],m['target_fps'],m['frames'])
 assert size==len(data)-32 and reserved==0
 pos=32
 for _ in range(frames):
  n=struct.unpack_from('<H',data,pos)[0];pos+=2;assert 0<n<=16384;pos+=n
 assert pos==len(data)
 folder=d/'sdcard/TAP'/m['directory'];parts=sorted(folder.glob('PV[0-9][0-9].TAP'));assert len(parts)==m['tap_parts']
 joined=bytearray();page=0
 for i,file in enumerate(parts):
  assert file.name==f'PV{i:02d}.TAP';assert file.stat().st_size<=65536;b=blocks(file.read_bytes());assert len(b)<=2*m['pages_per_part'] and len(b)%2==0
  for h,payload in zip(b[::2],b[1::2]):
   assert h[0:2]==b'\x00\x03' and h[2:12].decode().strip()==f'PV{page:04d}'
   assert struct.unpack_from('<HH',h,12)==(8192,32768)
   assert payload[0]==255 and len(payload)==8194
   joined+=payload[1:-1];page+=1
 assert page==m['sram_pages'];assert joined==data.ljust(page*8192,b'\0')
 assert len(blocks((folder/'START.TAP').read_bytes()))==4
 code=(d/'player.bin').read_bytes();sy=symbols(d/'player.sym')
 generic=m.get('services')=='PicoCart Video Services'
 service=ROOT/'build/video-service' if generic else d
 basename='PicoCart Video Services' if generic else 'PicoCart Video'
 cart=(service/(basename+'.dck')).read_bytes()
 assert cart[:9]==bytes((0,0,0,0,0,2,3,0,0));image=cart[9:]
 assert image[0x31f0:0x31f4]==b'MBPC';assert sy['run']==0xc000
 # Bootstrap's LD HL source points to the embedded HOME player.
 if generic:
  assert image[:2]==b'\0\0'
  assert code[sy['clip_palette']-0xc000:sy['clip_palette']-0xc000+64]==(d/'palette.bin').read_bytes()
 else:
  boot=image[8:];assert boot[11]==0x21
  source=struct.unpack_from('<H',boot,12)[0]-0x8000
  assert image[source:source+len(code)]==code
 apc=(service/(basename+'.apc')).read_bytes();assert apc[:4]==b'APC1' and len(apc)<=69632
 caps,length,checksum=struct.unpack_from('<3I',apc,8);assert caps==129 and length==len(apc)-32
 assert module_v2.fnv(apc[32:])==checksum
 module_v2.FILE_MAX=69632;module_v2.validate(apc[32:])
 result={'frames':frames,'tspico_parts':len(parts),'sram_pages':page,'stream_bytes':len(data),'checks':'All TAP block checksums, header/address/order, exact SRAM reconstruction, launcher, DCK bootstrap and APC relocation envelope'}
 (d/'package-validation.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result))

if __name__=='__main__':main()
