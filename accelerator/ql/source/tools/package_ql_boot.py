"""Create the local hardware-test bundle, retaining exact tested binaries."""
from pathlib import Path
import hashlib,json,zipfile,os
r=Path(__file__).resolve().parents[1]
out=r/'build/ql-boot'
evidence=json.loads((out/'arm-results.json').read_text())
assert evidence.get('printed_four_verified') is True
for name,digest in evidence['tested_artifacts'].items():
 assert hashlib.sha256((r/name).read_bytes()).hexdigest()==digest,('artifact changed',name)
files={
 'QL2068.DCK':out/'QL2068.DCK',
 'QL2068.APC':out/'QL2068.APC',
 'README.md':r/'ql/README.md',
 'NOTICES.md':r/'NOTICES.md',
 'licenses/runtime-MIT.txt':r/'runtime/LICENSE',
 'licenses/rocket68-MIT.txt':r/'third_party/rocket68/LICENSE',
 'licenses/QLRun-MIT.txt':r/'third_party/qlrun/LICENSE',
 'evidence/arm-results.json':out/'arm-results.json',
 'evidence/ARM-print.png':out/'ARM-print.png',
 'evidence/native-PRINT-2-plus-2.png':r/'build/ql-print.png',
 'evidence/native-mode7.png':r/'build/ql-mode7-native.png',
 'evidence/native-sanitizers.log':r/('build/ql-ecm-sanitize.log' if evidence['mode']==2 else 'build/ql-colour-sanitize.log'),
}
for directory in ['ql','include','src','tools','runtime','third_party','docs','references']:
 for base,dirs,names in os.walk(r/directory):
  dirs[:]=[d for d in dirs if d not in {'target','__pycache__','.git','node_modules','z80'}]
  for name in names:
   p=Path(base)/name
   files['source/'+p.relative_to(r).as_posix()]=p
for name in ['README.md','BUILD.md','NOTICES.md','DEPENDENCIES.json','.gitignore']:
 files['source/'+name]=r/name
for f in files.values():
 if not f.is_file():raise SystemExit('Missing evidence/artifact: '+str(f))
manifest={name:{'bytes':p.stat().st_size,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for name,p in files.items()}
archive=r/('build/QLEmu2068_ECM_Experimental.zip' if evidence['mode']==2 else 'build/QLEmu2068_Mode7_Experimental.zip')
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED) as z:
 for name,p in files.items():z.writestr(name,p.read_bytes())
 z.writestr('manifest.json',json.dumps(manifest,indent=2)+'\n')
 z.writestr('SHA256SUMS.txt',''.join(v['sha256']+'  '+name+'\n' for name,v in manifest.items()))
with zipfile.ZipFile(archive) as z:
 assert z.testzip() is None
 for name,v in manifest.items():assert hashlib.sha256(z.read(name)).hexdigest()==v['sha256']
digest=hashlib.sha256(archive.read_bytes()).hexdigest()
archive.with_suffix('.zip.sha256').write_text(digest+'  '+archive.name+'\n')
print(archive,archive.stat().st_size,digest)
