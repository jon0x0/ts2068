from pathlib import Path
import hashlib,json,os,zipfile
r=Path(__file__).resolve().parents[1]
files={'README.md':r/'docs/QL_STORAGE_START_HERE.md','docs/ql-storage.md':r/'docs/ql-storage.md','NOTICES.md':r/'NOTICES.md',
 'firmware/PicoCart_IO_PUSH_2.7_Experimental.uf2':r/'build/PicoCart_IO_PUSH_2.7_Experimental.uf2',
 'cartridges/QL2068.DCK':r/'build/ajtaji/storage/QL2068.DCK',
 'cartridges/QL2068.APC':r/'build/ajtaji/storage/QL2068.APC',
 'QL/DEMO.MDV':r/'build/ql-storage/DEMO.MDV','QL/BLANK.MDV':r/'build/ql-storage/BLANK.MDV'}
for name in ['browser-results.json','auto-results.json','performance-results.json','keyboard-results.json','media-boot-results.json','native-results.json','sanitize.log']:
 files['evidence/'+name]=r/'build/ql-storage'/name
for name,p in list(files.items()):
 if name.startswith('evidence/') and p.suffix=='.json':
  report=json.loads(p.read_text());assert report['passed']
  for source,sha in report.get('tested_artifacts',report.get('sha256',{})).items():assert hashlib.sha256((r/source).read_bytes()).hexdigest()==sha,(name,source)
for profile in ['none','legacy','modern']:
 p=r/'build/ajtaji'/('storage-'+profile);report=json.loads((p/'arm-results.json').read_text())
 assert report['printed_four_verified'] and report['module_push'] and report['auto_profile']==profile
 if profile=='modern':assert report['mode9_printed_four_verified']
 for source,sha in report['tested_artifacts'].items():assert hashlib.sha256((r/source).read_bytes()).hexdigest()==sha
 files['evidence/display-'+profile+'.json']=p/'arm-results.json'
 files['evidence/display-'+profile+'.bin']=p/'ARM-print.bin'
# Firmware is unchanged from the previously released compatibility-tested v2.7.
with zipfile.ZipFile(r/'build/PicoCart_GenericIO_ModulePUSH_2.7_Experimental.zip') as z:
 assert z.read('firmware/PicoCart_IO_PUSH_2.7_Experimental.uf2')==files['firmware/PicoCart_IO_PUSH_2.7_Experimental.uf2'].read_bytes()
 files['evidence/legacy-stream-results.json']=r/'build/io-push/legacy-stream-results.json'
for directory in ['ql','include','src','video','tools','runtime','third_party','docs','references']:
 for base,dirs,names in os.walk(r/directory):
  dirs[:]=[d for d in dirs if d not in {'target','__pycache__','.git','node_modules','z80'}]
  for name in names:
   if name in {'picovideo-mode9.md','picovideo-features.md','picovideo-readme.md','picovideo-demo-source.py','picovideo-demo.asm'}:continue
   p=Path(base)/name;files['source/'+p.relative_to(r).as_posix()]=p
for name in ['README.md','BUILD.md','NOTICES.md','DEPENDENCIES.json','.gitignore']:files['source/'+name]=r/name
manifest={n:{'bytes':p.stat().st_size,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for n,p in files.items()}
archive=r/'build/QL2068_Mode7_Performance_Update.zip'
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED) as z:
 for n,p in files.items():z.writestr(n,p.read_bytes())
 z.writestr('manifest.json',json.dumps(manifest,indent=2)+'\n')
 z.writestr('SHA256SUMS.txt',''.join(v['sha256']+'  '+n+'\n' for n,v in manifest.items()))
with zipfile.ZipFile(archive) as z:
 assert z.testzip() is None
 for n,v in manifest.items():assert hashlib.sha256(z.read(n)).hexdigest()==v['sha256']
digest=hashlib.sha256(archive.read_bytes()).hexdigest();archive.with_suffix('.zip.sha256').write_text(digest+'  '+archive.name+'\n')
print(archive,archive.stat().st_size,digest)
