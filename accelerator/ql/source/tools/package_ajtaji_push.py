from pathlib import Path
import hashlib,json,os,zipfile
r=Path(__file__).resolve().parents[1]
files={'README.md':r/'ql/experimental/PUSH.md','AJCPU.md':r/'ql/experimental/README.md','NOTICES.md':r/'NOTICES.md',
 'firmware/PicoCart_AJPUSH_Experimental.uf2':r/'build/ajtaji/push/PicoCart_AJPUSH_Experimental.uf2',
 'rollback/PicoCart_AJCPU_Experimental.uf2':r/'build/ajtaji/resident/PicoCart_AJCPU_Experimental.uf2'}
for name in ['comparison.json','firmware-results.json','compiler.log','sanitize.log','sanitize-errors.log']:
 files['evidence/'+name]=r/'build/ajtaji/push'/name
assert not files['evidence/sanitize-errors.log'].read_bytes()
assert 'PASS: PUSH raw attributes' in files['evidence/sanitize.log'].read_text()
assert 'PASS: generated PUSH streams' in files['evidence/compiler.log'].read_text()
files['evidence/diagnostics-results.json']=r/'build/ajtaji/push-diagnostics/diagnostics-results.json'
for directory,stem in [('push','QLAP'),('push7','QLAP7'),('dirty','QLAD'),('dirty7','QLAD7')]:
 p=r/'build/ajtaji'/directory
 for ext in ['DCK','APC']:files['cartridges/'+stem+'.'+ext]=p/(stem+'.'+ext)
 report=json.loads((p/'arm-results.json').read_text());assert report['printed_four_verified']
 for name,sha in report['tested_artifacts'].items():assert hashlib.sha256((r/name).read_bytes()).hexdigest()==sha
 files['evidence/'+directory+'-results.json']=p/'arm-results.json'
 files['evidence/'+directory+'.png']=p/'ARM-print.png'
 baseline=r/'build/ajtaji'/('resident7' if directory.endswith('7') else 'resident')
 assert (p/'ARM-print.bin').read_bytes()==(baseline/'ARM-print.bin').read_bytes()
for name in ['firmware-results.json','diagnostics-results.json']:
 report=json.loads(files['evidence/'+name].read_text())
 for source,sha in report['tested_artifacts'].items():assert hashlib.sha256((r/source).read_bytes()).hexdigest()==sha
with zipfile.ZipFile(r/'build/QLEmu2068_AJCPU_Experimental.zip') as z:
 assert z.read('firmware/PicoCart_AJCPU_Experimental.uf2')==files['rollback/PicoCart_AJCPU_Experimental.uf2'].read_bytes()
for directory in ['ql','include','src','tools','runtime','third_party','docs','references']:
 for base,dirs,names in os.walk(r/directory):
  dirs[:]=[d for d in dirs if d not in {'target','__pycache__','.git','node_modules','z80'}]
  for name in names:
   p=Path(base)/name;files['source/'+p.relative_to(r).as_posix()]=p
for name in ['README.md','BUILD.md','NOTICES.md','DEPENDENCIES.json','.gitignore']:files['source/'+name]=r/name
manifest={n:{'bytes':p.stat().st_size,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for n,p in files.items()}
archive=r/'build/QLEmu2068_AJCPU_PUSH_Experimental.zip'
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED) as z:
 for n,p in files.items():z.writestr(n,p.read_bytes())
 z.writestr('manifest.json',json.dumps(manifest,indent=2)+'\n')
 z.writestr('SHA256SUMS.txt',''.join(v['sha256']+'  '+n+'\n' for n,v in manifest.items()))
with zipfile.ZipFile(archive) as z:
 assert z.testzip() is None
 for n,v in manifest.items():assert hashlib.sha256(z.read(n)).hexdigest()==v['sha256']
digest=hashlib.sha256(archive.read_bytes()).hexdigest();archive.with_suffix('.zip.sha256').write_text(digest+'  '+archive.name+'\n')
print(archive,archive.stat().st_size,digest)
