"""Verify the static publication manifest, ZIPs and internal converter links."""
import hashlib,json,zipfile
from html.parser import HTMLParser
from pathlib import Path
from urllib.parse import unquote,urlsplit
ROOT=Path(__file__).resolve().parents[1];base=ROOT/'build/video-pages-publish/accelerator/picocart/video-converter'
meta=json.loads((base/'publication.json').read_text())
for n,m in meta['files'].items():
 p=base/n;assert p.stat().st_size==m['bytes'];assert hashlib.sha256(p.read_bytes()).hexdigest()==m['sha256']
 assert p.suffix.lower() not in ['.mp4','.pcv','.ecm','.tap']
for p in (base/'assets').glob('*.zip'):
 with zipfile.ZipFile(p) as z:assert z.testzip() is None
class Links(HTMLParser):
 def handle_starttag(self,tag,attrs):
  for k,v in attrs:
   if k not in ['href','src'] or not v:continue
   u=urlsplit(v)
   if u.scheme or u.netloc or not u.path:continue
   p=base/unquote(u.path)
   assert p.exists(),(tag,k,v)
for p in base.glob('*.html'):Links().feed(p.read_text(encoding='utf-8'))
assert not list((base/'assets').glob('module-*.apc'))
print('Static publication: hashes, source/service ZIPs, local links and no user media: PASS')
