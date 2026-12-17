from pathlib import Path
import hashlib,json,os,zipfile
r=Path(__file__).resolve().parents[1]
files={'README.md':r/'docs/IO_PUSH_START_HERE.md',
 'docs/storage-and-module-push.md':r/'docs/storage-and-module-push.md',
 'NOTICES.md':r/'NOTICES.md',
 'firmware/PicoCart_IO_PUSH_2.7_Experimental.uf2':r/'build/PicoCart_IO_PUSH_2.7_Experimental.uf2',
 'cartridges/QLMP.DCK':r/'build/ajtaji/module-push/QLMP.DCK',
 'cartridges/QLMP.APC':r/'build/ajtaji/module-push/QLMP.APC',
 'developer/IOPROBE.APC':r/'build/io-push/IOPROBE.APC',
 'rollback/PicoCart_GeneralPresenter_2.6_Experimental.uf2':r/'build/ajtaji/general/PicoCart_GeneralPresenter_Experimental.uf2'}
for name in ['storage-native-results.json','io-arm-results.json','legacy-firmware-results.json','legacy-stream-results.json','absent-services.json']:
 files['evidence/'+name]=r/'build/io-push'/name
files['evidence/diagnostics-results.json']=r/'build/io-push/diagnostics/diagnostics-results.json'
files['evidence/storage-native.log']=r/'build/io-push/storage-native.log'
files['evidence/ql-native-sanitizers.json']=r/'build/ajtaji/views/native-results.json'
files['evidence/ql-native-sanitizers.log']=r/'build/ajtaji/views/sanitize.log'
for name,p in list(files.items()):
 if name.startswith('evidence/') and p.suffix=='.json':
  report=json.loads(p.read_text())
  for source,sha in report.get('tested_artifacts',{}).items():assert hashlib.sha256((r/source).read_bytes()).hexdigest()==sha,(name,source)
for profile in ['none','legacy','modern']:
 p=r/'build/ajtaji'/('module-'+profile);report=json.loads((p/'arm-results.json').read_text())
 assert report['printed_four_verified'] and report['module_push'] and report['auto_profile']==profile
 if profile=='modern':assert report['mode9_printed_four_verified']
 for source,sha in report['tested_artifacts'].items():assert hashlib.sha256((r/source).read_bytes()).hexdigest()==sha
 files['evidence/ql-'+profile+'.json']=p/'arm-results.json'
 files['evidence/ql-'+profile+'.png']=p/'ARM-print.png'
legacy=json.loads((r/'build/io-push/legacy-stream-results.json').read_text())
assert len(legacy['cases'])==3 and all(c['generated_z80_executed'] for c in legacy['cases'])
for case in legacy['cases']:
 for frame in case['frames']:
  for source in frame.values():files['evidence/legacy-streams/'+Path(source).name]=r/source
for stem in ['MEMTEST','RSCHECK']:
 for ext in ['DCK','APC']:files['diagnostics/'+stem+'.'+ext]=r/'build/diagnostics'/(stem+'.'+ext)
with zipfile.ZipFile(r/'build/QLEmu2068_GeneralPresenter_Experimental.zip') as z:
 assert z.read('firmware/PicoCart_GeneralPresenter_Experimental.uf2')==files['rollback/PicoCart_GeneralPresenter_2.6_Experimental.uf2'].read_bytes()
for directory in ['ql','include','src','video','tools','runtime','third_party','docs','references']:
 for base,dirs,names in os.walk(r/directory):
  dirs[:]=[d for d in dirs if d not in {'target','__pycache__','.git','node_modules','z80'}]
  for name in names:
   if name in {'picovideo-mode9.md','picovideo-features.md','picovideo-readme.md','picovideo-demo-source.py','picovideo-demo.asm'}:continue
   p=Path(base)/name;files['source/'+p.relative_to(r).as_posix()]=p
for name in ['README.md','BUILD.md','NOTICES.md','DEPENDENCIES.json','.gitignore']:files['source/'+name]=r/name
manifest={n:{'bytes':p.stat().st_size,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for n,p in files.items()}
archive=r/'build/PicoCart_GenericIO_ModulePUSH_2.7_Experimental.zip'
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED) as z:
 for n,p in files.items():z.writestr(n,p.read_bytes())
 z.writestr('manifest.json',json.dumps(manifest,indent=2)+'\n')
 z.writestr('SHA256SUMS.txt',''.join(v['sha256']+'  '+n+'\n' for n,v in manifest.items()))
with zipfile.ZipFile(archive) as z:
 assert z.testzip() is None
 for n,v in manifest.items():assert hashlib.sha256(z.read(n)).hexdigest()==v['sha256']
digest=hashlib.sha256(archive.read_bytes()).hexdigest();archive.with_suffix('.zip.sha256').write_text(digest+'  '+archive.name+'\n')
print(archive,archive.stat().st_size,digest)
