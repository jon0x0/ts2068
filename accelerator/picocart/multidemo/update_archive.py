"""Curate the previous drive archive plus the released Fire 256 pair."""
from pathlib import Path
import argparse,hashlib,json,subprocess,sys,zipfile
ROOT=Path(__file__).resolve().parents[1]
def sha(data):return hashlib.sha256(data).hexdigest()
def main():
 parser=argparse.ArgumentParser();parser.add_argument('--site',type=Path,required=True);parser.add_argument('--date',default='2026-12-17');args=parser.parse_args()
 site=args.site.resolve();page=site/'accelerator/picocart/multidemo'
 before=json.loads((page/'manifest.json').read_text())
 archive_name=next(n for n in before['downloads'] if n.endswith('.zip'))
 archive_path=page/'downloads'/archive_name
 assert sha(archive_path.read_bytes())==before['downloads'][archive_name]['sha256']
 with zipfile.ZipFile(archive_path) as z:
  assert z.testzip() is None
  payload={n:z.read(n) for n in z.namelist()}
 assert set(payload)==set(before['files'])
 for name,data in payload.items():assert sha(data)==before['files'][name]['sha256'],name
 original=dict(payload);application=site/'accelerator/picocart/examples/fireplace256'
 for ext in ['dck','apc']:
  name='Fireplace Sim 256.'+ext
  payload[name]=(application/name).read_bytes()
 stage=Path.cwd()/'build'/('multidemo-content-'+args.date);stage.mkdir(parents=True,exist_ok=True)
 for name,data in payload.items():
  target=(stage/name).resolve();assert target.is_relative_to(stage.resolve())
  target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(data)
 assert {p.relative_to(stage).as_posix() for p in stage.rglob('*') if p.is_file()}==set(payload)
 development=next(n for n in before['downloads'] if 'Local_Updates' in n)
 base_date=before.get('original_archive_date',before['archive_date'])
 note=f'Curated update of the {base_date} PICOCART snapshot, adding the published Fireplace Sim 256 pair.'
 builder=ROOT/'tools/build_picocart_multidemo.py'
 if not builder.is_file():builder=Path(__file__).with_name('build_snapshot.py')
 subprocess.run([sys.executable,str(builder),'--drive',str(stage),'--site',str(site),'--development-firmware',str(page/'downloads'/development),'--development-name',development,'--source-note',note,'--date',args.date],check=True)
 manifest=json.loads((page/'manifest.json').read_text())
 manifest['original_archive_date']=base_date
 manifest['base_archive']=before.get('base_archive',archive_name)
 manifest['base_archive_sha256']=before.get('base_archive_sha256',sha(archive_path.read_bytes()))
 manifest['added_or_updated_files']=['Fireplace Sim 256.apc','Fireplace Sim 256.dck']
 (page/'manifest.json').write_bytes((json.dumps(manifest,indent=2)+'\n').encode())
 for ext in ['apc','dck']:
  assert manifest['files']['Fireplace Sim 256.'+ext]['sha256']==sha((application/('Fireplace Sim 256.'+ext)).read_bytes())
 for name,data in original.items():
  if name not in manifest['added_or_updated_files']:assert manifest['files'][name]['sha256']==sha(data),name
 text=(page/'index.html').read_text(encoding='utf-8')
 assert 'Fireplace Sim in 256 colours' in text and 'starts in 256 colours when HDMI is detected' in text
 assert 'No application files were renamed, replaced or added.' not in text
 assert 'Captured read-only from PICOCART' not in text
 assert 'A snapshot of the contents of the <strong>PICOCART drive' not in text
 (page/'build_snapshot.py').write_bytes(builder.read_bytes())
 (page/'update_archive.py').write_bytes(Path(__file__).read_bytes())
 print('Multi-demo ZIP verified: matching new pair added; all other archived files unchanged.')
if __name__=='__main__':main()
