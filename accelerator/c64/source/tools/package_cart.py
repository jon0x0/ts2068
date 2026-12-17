from pathlib import Path
import hashlib,json,struct
body=Path('build/cart.bin').read_bytes()
assert len(body)==16384
# Chunks 0..3 blank ROM, chunks 4..5 cartridge, 6..7 blank. Chunk 5 writable.
data=bytes([0,2,2,2,2,2,3,2,2])+bytes(32768)+body+bytes(16384)
Path('build/C64.DCK').write_bytes(data)
info=json.loads(Path('build/sizes.json').read_text())
info['module_memory']=struct.unpack_from('<I',Path('build/C64.APC').read_bytes(),44)[0]
info['arena_free']=212992-info['module_memory']
for name in ['C64.DCK','C64.APC','C64CORE.DAT']:
    b=Path('build',name).read_bytes();info[name]={'bytes':len(b),'sha256':hashlib.sha256(b).hexdigest()}
Path('build/sizes.json').write_text(json.dumps(info,indent=2)+'\n')
print('build/C64.DCK:',len(data),'bytes; no C64 ROM included')
