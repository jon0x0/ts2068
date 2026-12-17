from pathlib import Path
import hashlib,json,os,zipfile
r=Path(__file__).resolve().parents[1]
files={'README.md':r/'ql/experimental/VIEWS.md','AJCPU.md':r/'ql/experimental/README.md',
 'docs/presenter-mailbox.md':r/'docs/presenter-mailbox.md','docs/emulator-presentation.md':r/'docs/emulator-presentation.md',
 'NOTICES.md':r/'NOTICES.md',
 'firmware/PicoCart_GeneralPresenter_Experimental.uf2':r/'build/ajtaji/general/PicoCart_GeneralPresenter_Experimental.uf2',
 'rollback/PicoCart_AJPUSH_Experimental.uf2':r/'build/ajtaji/push/PicoCart_AJPUSH_Experimental.uf2'}
for name in ['comparison.json','firmware-results.json','presenter-results.json']:
 files['evidence/'+name]=r/'build/ajtaji/general'/name
files['evidence/native-presenter-results.json']=r/'build/video/push-presenter-results.json'
files['evidence/native-presenter.log']=r/'build/video/push-presenter.log'
files['evidence/diagnostics-results.json']=r/'build/ajtaji/general-diagnostics/diagnostics-results.json'
for directory,stem in [('views','QLVW'),('views7','QLVW7'),('general','QLGP'),('general7','QLGP7')]:
 p=r/'build/ajtaji'/directory
 for ext in ['DCK','APC']:files['cartridges/'+stem+'.'+ext]=p/(stem+'.'+ext)
 report=json.loads((p/'arm-results.json').read_text());assert report['printed_four_verified']
 for name,sha in report['tested_artifacts'].items():assert hashlib.sha256((r/name).read_bytes()).hexdigest()==sha
 files['evidence/'+directory+'-results.json']=p/'arm-results.json'
 files['evidence/'+directory+'.png']=p/'ARM-print.png'
 baseline=r/'build/ajtaji'/('resident7' if directory.endswith('7') else 'resident')
 if not directory.startswith('views'):assert (p/'ARM-print.bin').read_bytes()==(baseline/'ARM-print.bin').read_bytes()
for name in ['native-results.json','view-controls-results.json','sanitize.log','sanitize-errors.log']:
 files['evidence/views-'+name]=r/'build/ajtaji/views'/name
files['evidence/mode9-page.png']=r/'build/ajtaji/views7/mode9-page.png'
assert json.loads((r/'build/ajtaji/views7/arm-results.json').read_text())['mode9_printed_four_verified']
for name in ['native-results.json','view-controls-results.json']:
 report=json.loads((r/'build/ajtaji/views'/name).read_text());assert report['passed']
 for source,sha in report['tested_artifacts'].items():assert hashlib.sha256((r/source).read_bytes()).hexdigest()==sha
with zipfile.ZipFile(r/'build/QLEmu2068_GeneralPresenter_Experimental.zip') as z:
 assert z.read('firmware/PicoCart_GeneralPresenter_Experimental.uf2')==files['firmware/PicoCart_GeneralPresenter_Experimental.uf2'].read_bytes()
for stem in ['MEMTEST','RSCHECK']:
 for ext in ['DCK','APC']:files['cartridges/'+stem+'.'+ext]=r/'build/diagnostics'/(stem+'.'+ext)
for name in ['firmware-results.json','presenter-results.json','native-presenter-results.json','diagnostics-results.json']:
 report=json.loads(files['evidence/'+name].read_text())
 for source,sha in report['tested_artifacts'].items():assert hashlib.sha256((r/source).read_bytes()).hexdigest()==sha
assert json.loads(files['evidence/presenter-results.json'].read_text())['passed']
with zipfile.ZipFile(r/'build/QLEmu2068_AJCPU_PUSH_Experimental.zip') as z:
 assert z.read('firmware/PicoCart_AJPUSH_Experimental.uf2')==files['rollback/PicoCart_AJPUSH_Experimental.uf2'].read_bytes()
for directory in ['ql','include','src','video','tools','runtime','third_party','docs','references']:
 for base,dirs,names in os.walk(r/directory):
  dirs[:]=[d for d in dirs if d not in {'target','__pycache__','.git','node_modules','z80'}]
  for name in names:
   if name=='picovideo-mode9.md':continue # upstream reference; URL/hash included instead
   p=Path(base)/name;files['source/'+p.relative_to(r).as_posix()]=p
for name in ['README.md','BUILD.md','NOTICES.md','DEPENDENCIES.json','.gitignore']:files['source/'+name]=r/name
manifest={n:{'bytes':p.stat().st_size,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for n,p in files.items()}
archive=r/'build/QLEmu2068_SelectableViews_Experimental.zip'
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED) as z:
 for n,p in files.items():z.writestr(n,p.read_bytes())
 z.writestr('manifest.json',json.dumps(manifest,indent=2)+'\n')
 z.writestr('SHA256SUMS.txt',''.join(v['sha256']+'  '+n+'\n' for n,v in manifest.items()))
with zipfile.ZipFile(archive) as z:
 assert z.testzip() is None
 for n,v in manifest.items():assert hashlib.sha256(z.read(n)).hexdigest()==v['sha256']
digest=hashlib.sha256(archive.read_bytes()).hexdigest();archive.with_suffix('.zip.sha256').write_text(digest+'  '+archive.name+'\n')
print(archive,archive.stat().st_size,digest)
