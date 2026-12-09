from pathlib import Path
import struct
pairs=[('build/megabank-accelerator.uf2','build/rp2350/megabank.bin',16*1024*1024-4096),('build/picocart-accelerator.uf2','build/picocart/romemu.bin',0x80000)]
for uf,raw,limit in pairs:
 u=Path(uf).read_bytes();original=Path(raw).read_bytes();result=bytearray();assert len(u)%512==0
 for i in range(len(u)//512):
  block=u[i*512:(i+1)*512];h=struct.unpack_from('<8I',block)
  assert h[:3]==(0x0a324655,0x9e5d5157,0x2000) and h[3]==0x10000000+i*256 and h[4]==256 and h[5]==i and h[6]==len(u)//512 and h[7]==0xe48bff59
  assert h[3]+256<=0x10000000+limit
  assert struct.unpack_from('<I',block,508)[0]==0x0ab16f30
  result.extend(block[32:288])
 assert result[:len(original)]==original
print('Both device UF2s: correct family, firmware partition bounds and binary roundtrips: PASS')
