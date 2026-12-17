from pathlib import Path
import hashlib,json,struct,sys
r=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(r/'runtime/tools'))
from package import wrap
from module_v2 import from_elf
path=r/'build/ajtaji/ql.elf';b=path.read_bytes();h=struct.unpack_from('<16sHHIIIIIHHHHHH',b)
ss=[struct.unpack_from('<10I',b,h[6]+i*h[11]) for i in range(h[12])]
alloc=[s for s in ss if s[2]&2 and s[5]]
memory=(max(s[3]+s[5] for s in alloc)+15)&~15
image=(max(s[3]+s[5] for s in alloc if s[1]!=8)+3)&~3
report={'target':'ajtaji semantic core, GNU C backend, no assembly fast paths yet','initialized_bytes':image,'module_arena_bytes':memory,'arena_limit_bytes':212992,'elf_sha256':hashlib.sha256(b).hexdigest()}
out=r/'build/ajtaji/QLAJ.APC';out.unlink(missing_ok=True)
try:
 out.write_bytes(wrap(from_elf(path)));report['abi2_accepted']=True
except ValueError as e:
 report['abi2_accepted']=False;report['rejection']=str(e)
(r/'build/ajtaji/size-results.json').write_text(json.dumps(report,indent=2)+'\n')
print(json.dumps(report,indent=2))
