from pathlib import Path
import hashlib,json,os,zipfile
r=Path(__file__).resolve().parents[1]
files={'README.md':r/'ql/experimental/UNIFIED.md','NOTICES.md':r/'NOTICES.md',
 'firmware/PicoCart_GeneralPresenter_Experimental.uf2':r/'build/ajtaji/general/PicoCart_GeneralPresenter_Experimental.uf2',
 'cartridges/QLALL.DCK':r/'build/ajtaji/unified/QLALL.DCK',
 'cartridges/QLALL.APC':r/'build/ajtaji/unified/QLALL.APC',
 'evidence/control-results.json':r/'build/ajtaji/unified/view-controls-results.json',
 'evidence/native-results.json':r/'build/ajtaji/views/native-results.json',
 'evidence/native-sanitizers.log':r/'build/ajtaji/views/sanitize.log',
 'evidence/firmware-results.json':r/'build/ajtaji/general/firmware-results.json',
 'evidence/diagnostics-results.json':r/'build/ajtaji/general-diagnostics/diagnostics-results.json'}
for name in ['control-results.json','native-results.json','firmware-results.json','diagnostics-results.json']:
 report=json.loads(files['evidence/'+name].read_text())
 for source,sha in report['tested_artifacts'].items():assert hashlib.sha256((r/source).read_bytes()).hexdigest()==sha
same=None
for profile in ['none','legacy','modern']:
 p=r/'build/ajtaji'/('unified-'+profile);report=json.loads((p/'arm-results.json').read_text())
 assert report['printed_four_verified'] and report['auto_profile']==profile
 if profile=='modern':assert report['mode9_printed_four_verified'] and report['mode9_pixel_writes']>=98304
 for source,sha in report['tested_artifacts'].items():assert hashlib.sha256((r/source).read_bytes()).hexdigest()==sha
 if same is None:same=report['tested_artifacts']
 else:assert report['tested_artifacts']==same,'profiles must use the same cartridge and firmware'
 files['evidence/'+profile+'-results.json']=p/'arm-results.json'
 files['evidence/'+profile+'.png']=p/'ARM-print.png'
assert 'centre-sampled cursor geometry at all 247 alignments' in (r/'build/ajtaji/views/sanitize.log').read_text()
with zipfile.ZipFile(r/'build/QLEmu2068_GeneralPresenter_Experimental.zip') as z:
 assert z.read('firmware/PicoCart_GeneralPresenter_Experimental.uf2')==files['firmware/PicoCart_GeneralPresenter_Experimental.uf2'].read_bytes()
for stem in ['MEMTEST','RSCHECK']:
 for ext in ['DCK','APC']:files['diagnostics/'+stem+'.'+ext]=r/'build/diagnostics'/(stem+'.'+ext)
for directory in ['ql','include','src','video','tools','runtime','third_party','docs','references']:
 for base,dirs,names in os.walk(r/directory):
  dirs[:]=[d for d in dirs if d not in {'target','__pycache__','.git','node_modules','z80'}]
  for name in names:
   if name in {'picovideo-mode9.md','picovideo-features.md','picovideo-readme.md','picovideo-demo-source.py','picovideo-demo.asm'}:continue
   p=Path(base)/name;files['source/'+p.relative_to(r).as_posix()]=p
for name in ['README.md','BUILD.md','NOTICES.md','DEPENDENCIES.json','.gitignore']:files['source/'+name]=r/name
manifest={n:{'bytes':p.stat().st_size,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for n,p in files.items()}
archive=r/'build/QLEmu2068_Unified_CursorFit_Fix.zip'
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED) as z:
 for n,p in files.items():z.writestr(n,p.read_bytes())
 z.writestr('manifest.json',json.dumps(manifest,indent=2)+'\n')
 z.writestr('SHA256SUMS.txt',''.join(v['sha256']+'  '+n+'\n' for n,v in manifest.items()))
with zipfile.ZipFile(archive) as z:
 assert z.testzip() is None
 for n,v in manifest.items():assert hashlib.sha256(z.read(n)).hexdigest()==v['sha256']
digest=hashlib.sha256(archive.read_bytes()).hexdigest();archive.with_suffix('.zip.sha256').write_text(digest+'  '+archive.name+'\n')
print(archive,archive.stat().st_size,digest)
