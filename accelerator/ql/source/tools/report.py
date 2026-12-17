"""Measure the full linked image; use the unchanged ABI-2 validator to gate APC output."""
import hashlib
import json
import struct
import sys
from pathlib import Path
from module_v2 import from_elf, fnv

ROOT = Path(__file__).resolve().parents[1]
b = (ROOT / 'build/ql-probe.elf').read_bytes()
h = struct.unpack_from('<16sHHIIIIIHHHHHH', b)
sections = [struct.unpack_from('<10I', b, h[6]+i*h[11]) for i in range(h[12])]
allocated = [s for s in sections if s[2]&2 and s[5]]
image = (max(s[3]+s[5] for s in allocated if s[1]!=8)+3)&~3
memory = (max(s[3]+s[5] for s in allocated)+15)&~15
fixups = set()
unsupported = set()
for s in sections:
    if s[1]!=9 or not sections[s[7]][2]&2:
        continue
    for at in range(s[4],s[4]+s[5],8):
        offset,info=struct.unpack_from('<II',b,at)
        kind=info&255
        if kind==2:
            fixups.add(offset)
        elif kind not in (0,3,10,30):
            unsupported.add(kind)

file_bytes = 32+40+image+len(fixups)*4
profile=sys.argv[1] if len(sys.argv)>1 else 'full'
result = dict(core='rocket68', core_revision='1e724981eec3665420ab792f3cf7d04d5d039d39',
              profile=profile, optimization='-Os -flto' if profile=='68000' else '-Os', initialized_bytes=image, module_ram_bytes=memory,
              guest_ram_bytes=128*1024, guest_rom_bytes=48*1024,
              remaining_module_ram_bytes=208*1024-memory,
              abs32_relocations=len(fixups), unsupported_relocations=sorted(unsupported),
              candidate_apc_bytes=file_bytes, apc_limit_bytes=16384,
              module_ram_limit_bytes=208*1024,
              elf_sha256=hashlib.sha256(b).hexdigest())
# Never leave an old accepted module beside a newly rejected build.
for suffix in ('.apc','.mbp'):
    (ROOT / ('build/ql-probe'+suffix)).unlink(missing_ok=True)
try:
    payload=from_elf(ROOT / 'build/ql-probe.elf')
    envelope=b'APC1'+struct.pack('<HHIII',1,32,129,len(payload),fnv(payload))+bytes(12)+payload
    if len(envelope)>16384:
        raise ValueError('Accelerator including headers exceeds 16 KiB')
    (ROOT / 'build/ql-probe.mbp').write_bytes(payload)
    (ROOT / 'build/ql-probe.apc').write_bytes(envelope)
    result['abi2_accepted']=True
except ValueError as error:
    result['abi2_accepted']=False
    result['rejection']=str(error)
(ROOT / 'build/feasibility.json').write_text(json.dumps(result,indent=2)+'\n')
print(json.dumps(result,indent=2))
