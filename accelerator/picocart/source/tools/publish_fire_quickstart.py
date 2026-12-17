"""Publish the Fireplace install guide and verified ready-to-copy support bundle."""
from pathlib import Path
import argparse,hashlib,json,zipfile
from prepare_picocart_pages import page,markdown,archive,put
ROOT=Path(__file__).resolve().parents[1]

def publish(site):
 site=Path(site)
 guide=(ROOT/'docs/fireplace-picocart-quickstart.md').read_text(encoding='utf-8')
 put(site/'QUICKSTART.md',guide)
 put(site/'quickstart.html',page('Fireplace Sim on PicoCart: Quickstart',markdown(guide)))
 put(site/'source/docs/fireplace-picocart-quickstart.md',guide)
 put(site/'source/tools/publish_fire_quickstart.py',Path(__file__).read_bytes())
 files={'README.md':guide.encode(),
  'firmware/picocart-runtime-v2.1.uf2':(site/'downloads/picocart-runtime-v2.1.uf2').read_bytes(),
  'PICOCART/Fireplace Sim.dck':(site/'examples/fireplace/Fireplace Sim.dck').read_bytes(),
  'PICOCART/Fireplace Sim.apc':(site/'examples/fireplace/Fireplace Sim.apc').read_bytes(),
  'LICENSE':(site/'source/LICENSE').read_bytes(),
  'NOTICE.txt':(site/'source/NOTICE.txt').read_bytes(),
  'PicoCart-LICENSE.txt':(site/'source/firmware/picocart/LICENSE').read_bytes()}
 for p in (site/'source/licenses').glob('*'):
  if p.is_file():files['licenses/'+p.name]=p.read_bytes()
 archive(site/'downloads/Fireplace-Sim-PicoCart-Quickstart.zip',files)
 # Update the existing publication without rebuilding application binaries.
 for p in site.glob('*.html'):
  s=p.read_text(encoding='utf-8')
  if 'href="quickstart.html"' not in s:
   s=s.replace('<nav>','<nav><a href="quickstart.html">PicoCart quickstart</a>',1)
  if p.name=='index.html' and 'Install Fireplace Sim on PicoCart' not in s:
   s=s.replace('<section id="downloads">','<p class="notice"><a href="quickstart.html"><strong>Install Fireplace Sim on PicoCart</strong></a> — firmware, ready-to-copy files and step-by-step instructions.</p><section id="downloads">',1)
  p.write_bytes(s.encode())
 p=site/'README.md';s=p.read_text(encoding='utf-8')
 if '[PicoCart installation quickstart]' not in s:
  s='[PicoCart installation quickstart](QUICKSTART.md) — firmware, support bundle and exact file locations.\n\n'+s
 p.write_bytes(s.encode())
 manifest={p.relative_to(site).as_posix():dict(bytes=p.stat().st_size,sha256=hashlib.sha256(p.read_bytes()).hexdigest()) for p in sorted(site.rglob('*')) if p.is_file() and p.name not in ['manifest.json','SHA256SUMS.txt']}
 put(site/'manifest.json',json.dumps(manifest,indent=2)+'\n')
 put(site/'SHA256SUMS.txt',''.join(v['sha256']+'  '+k+'\n' for k,v in manifest.items()))
 print('Quickstart page, firmware/program bundle and publication hashes updated')

if __name__=='__main__':
 parser=argparse.ArgumentParser();parser.add_argument('--site',type=Path,default=ROOT/'build/ts2068-picocart-publish/accelerator/picocart');args=parser.parse_args();publish(args.site)
