from pathlib import Path
import sys,struct
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from algorithm import envelope,validate,dck_hash,upload_tap,native_from_elf
from tapio import symbols
ref=b'MBP1\x10\x20\x01\x30\xff'
for target,magic in [('picocart',b'APC1'),('megabank',b'AMB1'),('picovideo',b'APV1')]:
 data=envelope(ref,target);assert data[:4]==magic;validate(data,target)
 for wrong in ['picocart','megabank','picovideo']:
  if wrong==target:continue
  try:validate(data,wrong)
  except ValueError:pass
  else:raise AssertionError('Wrong target accepted')
 damaged=bytearray(data);damaged[-1]^=1
 try:validate(damaged,target)
 except ValueError:pass
 else:raise AssertionError('Bad checksum accepted')
try:envelope(ref,'picocart',16)
except ValueError:pass
else:raise AssertionError('Unsupported capability accepted')
for prefix in ['TERRAIN','PATTERN']:
 dck=Path('build/'+prefix+'.dck').read_bytes();acc=Path('build/'+prefix+'.apc').read_bytes();validate(acc,'picocart');assert struct.unpack_from('<I',acc,20)[0]==dck_hash(dck)
 assert dck[9:11]==b'\x02\x02' and dck[14]==1
for target in ['megabank','picocart']:
 tape=upload_tap(envelope(ref,target),target,True);cursor=0;blocks=[]
 while cursor<len(tape):
  n=struct.unpack_from('<H',tape,cursor)[0];cursor+=2;b=tape[cursor:cursor+n];cursor+=n;x=0
  for v in b:x^=v
  assert x==0;blocks.append(b)
 assert len(blocks)==8 and cursor==len(tape)
 assert b'\xfa r\xc9' in blocks[1] and b'49151' in blocks[1]
 assert struct.unpack_from('<H',blocks[4],14)[0]==0x8000
assert native_from_elf('build/pattern.elf')==Path('build/pattern.mbp').read_bytes()
print('Target formats, checksums, capabilities, menu-pair fingerprints, generic TAPs and ELF validation: PASS')

mesh=Path('build/Terrain Flight Mesh.apc').read_bytes();validate(mesh,'picocart')
assert struct.unpack_from('<I',mesh,8)[0]==35
assert struct.unpack_from('<I',mesh,20)[0]==dck_hash(Path('build/Terrain Flight Mesh.dck').read_bytes())
print('Mesh service requirement and paired cartridge fingerprint: PASS')
