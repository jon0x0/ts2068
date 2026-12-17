"""Bundle tested resident-core firmware, both clients, source and evidence."""
from pathlib import Path
import hashlib,json,os,struct,zipfile
r=Path(__file__).resolve().parents[1]
def validate_report(path):
 report=json.loads(path.read_text());assert report.get('printed_four_verified')
 for name,sha in report['tested_artifacts'].items():assert hashlib.sha256((r/name).read_bytes()).hexdigest()==sha,('stale evidence',name)
 return report
ecm=validate_report(r/'build/ajtaji/resident/arm-results.json');video=validate_report(r/'build/ajtaji/resident7/arm-results.json')
diagnostics=json.loads((r/'build/ajtaji/diagnostics/diagnostics-results.json').read_text())
assert all(t['status']=='PASS' and t['returned_to_reset'] for t in diagnostics['tests'])
for name,sha in diagnostics['tested_artifacts'].items():assert hashlib.sha256((r/name).read_bytes()).hexdigest()==sha
cpu=json.loads((r/'build/ajtaji/resident/cpu-results.json').read_text());assert cpu['missing_service_rejected_without_ARM_fault']
assert (r/'build/ajtaji/diff-aj.txt').read_bytes()==(r/'build/ajtaji/diff-rocket.txt').read_bytes()
assert len((r/'build/ajtaji/diff-aj.txt').read_text().splitlines())==896
assert not (r/'build/ajtaji/sanitize-errors.log').read_bytes()
assert 'PASS: native 256x192 ECM' in (r/'build/ajtaji/sanitize.log').read_text()
uf2=(r/'build/ajtaji/resident/PicoCart_AJCPU_Experimental.uf2').read_bytes();binary=(r/'build/ajtaji/runtime/romemu.bin').read_bytes()
assert len(uf2)%512==0
payload=bytearray()
for i in range(len(uf2)//512):
 block=uf2[i*512:(i+1)*512];h=struct.unpack_from('<8I',block)
 assert h[:3]==(0x0a324655,0x9e5d5157,0x2000) and h[3]==0x10000000+i*256 and h[4]==256 and h[5]==i and h[6]==len(uf2)//512 and h[7]==0xe48bff59
 assert h[3]+h[4]<=0x10080000 and struct.unpack_from('<I',block,508)[0]==0x0ab16f30
 payload.extend(block[32:288])
assert payload[:len(binary)]==binary
files={
 'README.md':r/'ql/experimental/README.md',
 'NOTICES.md':r/'NOTICES.md',
 'firmware/PicoCart_AJCPU_Experimental.uf2':r/'build/ajtaji/resident/PicoCart_AJCPU_Experimental.uf2',
 'rollback/PicoCart_Runtime_2.3_Experimental.uf2':r/'build/picocart-runtime-v2.3-experimental.uf2',
 'evidence/ECM-results.json':r/'build/ajtaji/resident/arm-results.json',
 'evidence/mode7-results.json':r/'build/ajtaji/resident7/arm-results.json',
 'evidence/ECM.png':r/'build/ajtaji/resident/ARM-print.png',
 'evidence/mode7.png':r/'build/ajtaji/resident7/ARM-print.png',
 'evidence/memory-results.json':r/'build/ajtaji/resident/memory-results.json',
 'evidence/cpu-results.json':r/'build/ajtaji/resident/cpu-results.json',
 'evidence/diagnostics-results.json':r/'build/ajtaji/diagnostics/diagnostics-results.json',
 'evidence/native-sanitizers.log':r/'build/ajtaji/sanitize.log',
 'evidence/instruction-cases.txt':r/'build/ajtaji/diff-aj.txt',
}
for directory,stem in [('resident','QLAJ'),('resident7','QLAJ7')]:
 for ext in ['DCK','APC']:files['cartridges/'+stem+'.'+ext]=r/f'build/ajtaji/{directory}/{stem}.{ext}'
for directory in ['ql','include','src','tools','runtime','third_party','docs','references']:
 for base,dirs,names in os.walk(r/directory):
  dirs[:]=[d for d in dirs if d not in {'target','__pycache__','.git','node_modules','z80'}]
  for name in names:
   p=Path(base)/name;files['source/'+p.relative_to(r).as_posix()]=p
for name in ['README.md','BUILD.md','NOTICES.md','DEPENDENCIES.json','.gitignore']:files['source/'+name]=r/name
manifest={name:{'bytes':p.stat().st_size,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for name,p in files.items()}
archive=r/'build/QLEmu2068_AJCPU_Experimental.zip'
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED) as z:
 for name,p in files.items():z.writestr(name,p.read_bytes())
 z.writestr('manifest.json',json.dumps(manifest,indent=2)+'\n')
 z.writestr('SHA256SUMS.txt',''.join(v['sha256']+'  '+n+'\n' for n,v in manifest.items()))
with zipfile.ZipFile(archive) as z:
 assert z.testzip() is None
 for name,v in manifest.items():assert hashlib.sha256(z.read(name)).hexdigest()==v['sha256']
digest=hashlib.sha256(archive.read_bytes()).hexdigest();archive.with_suffix('.zip.sha256').write_text(digest+'  '+archive.name+'\n')
print(archive,archive.stat().st_size,digest)
