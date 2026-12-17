from pathlib import Path
import hashlib,json,os,zipfile
r=Path(__file__).resolve().parents[1]
files={'README.md':r/'docs/QL2068_FAST_STORAGE_START_HERE.md','docs/storage-and-module-push.md':r/'docs/storage-and-module-push.md','docs/ql-storage.md':r/'docs/ql-storage.md','NOTICES.md':r/'NOTICES.md',
 'firmware/PicoCart_Fast_Storage_2.9_Experimental.uf2':r/'build/PicoCart_Fast_Storage_2.9_Experimental.uf2',
 'cartridges/QL2068.DCK':r/'build/ajtaji/storage/QL2068.DCK','cartridges/QL2068.APC':r/'build/ajtaji/storage/QL2068.APC',
 'rollback/PicoCart_68008_Bus_2.8_Experimental.uf2':r/'build/PicoCart_68008_Bus_2.8_Experimental.uf2',
 'rollback/QL2068.DCK':r/'build/fast-io/rollback/QL2068.DCK','rollback/QL2068.APC':r/'build/fast-io/rollback/QL2068.APC',
 'QL/DEMO.MDV':r/'build/ql-storage/DEMO.MDV','QL/BLANK.MDV':r/'build/ql-storage/BLANK.MDV'}
for name in ['browser-results.json','auto-results.json','keyboard-results.json']:
 files['evidence/'+name]=r/'build/ql-storage'/name
for name in ['performance-results.json','arm-dir-before-correct.json','arm-dir-after-correct.json','ql-native-results.json','quelite-native-results.json','final-sanitize.log','quelite-long.log','directory-after.png','legacy-stream-results.json','io-arm-results.json']:
 files['evidence/'+name]=r/'build/fast-io'/name
files['evidence/storage-native-results.json']=r/'build/io-push/storage-native-results.json'
files['evidence/storage-native.log']=r/'build/io-push/storage-native.log'
files['evidence/diagnostics-results.json']=r/'build/fast-io/diagnostics/diagnostics-results.json'
for profile in ['none','legacy','modern']:
 p=r/'build/ajtaji'/('storage-'+profile);report=json.loads((p/'arm-results.json').read_text())
 assert report['printed_four_verified'] and report['module_push'] and report['auto_profile']==profile
 if profile=='modern':assert report['mode9_printed_four_verified']
 files['evidence/display-'+profile+'.json']=p/'arm-results.json'
 files['evidence/display-'+profile+'.bin']=p/'ARM-print.bin'
for n,p in list(files.items()):
 if n.startswith('evidence/') and p.suffix=='.json':
  report=json.loads(p.read_text());assert report.get('passed',report.get('printed_four_verified',True))
  for source,sha in report.get('tested_artifacts',{}).items():assert hashlib.sha256((r/source).read_bytes()).hexdigest()==sha,(n,source)
diagnostics=json.loads((r/'build/fast-io/diagnostics/diagnostics-results.json').read_text());assert all(t['status']=='PASS' for t in diagnostics['tests'])
legacy=json.loads((r/'build/fast-io/legacy-stream-results.json').read_text());assert len(legacy['cases'])==3 and all(c['generated_z80_executed'] for c in legacy['cases'])
for directory in ['ql','include','src','video','tools','runtime','third_party','docs','references']:
 for base,dirs,names in os.walk(r/directory):
  dirs[:]=[d for d in dirs if d not in {'target','__pycache__','.git','node_modules','z80'}]
  for name in names:
   if name in {'picovideo-mode9.md','picovideo-features.md','picovideo-readme.md','picovideo-demo-source.py','picovideo-demo.asm'}:continue
   p=Path(base)/name;files['source/'+p.relative_to(r).as_posix()]=p
for name in ['README.md','BUILD.md','NOTICES.md','DEPENDENCIES.json','.gitignore']:files['source/'+name]=r/name
manifest={n:{'bytes':p.stat().st_size,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for n,p in files.items()}
archive=r/'build/QL2068_Fast_Storage_2.9_Experimental.zip'
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED) as z:
 for n,p in files.items():z.writestr(n,p.read_bytes())
 z.writestr('manifest.json',json.dumps(manifest,indent=2)+'\n')
 z.writestr('SHA256SUMS.txt',''.join(v['sha256']+'  '+n+'\n' for n,v in manifest.items()))
with zipfile.ZipFile(archive) as z:
 assert z.testzip() is None
 for n,v in manifest.items():assert hashlib.sha256(z.read(n)).hexdigest()==v['sha256']
digest=hashlib.sha256(archive.read_bytes()).hexdigest();archive.with_suffix('.zip.sha256').write_text(digest+'  '+archive.name+'\n')
print(archive,archive.stat().st_size,digest)
