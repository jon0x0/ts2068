"""Fetch pinned, same-origin browser engines for static GitHub Pages hosting."""
import hashlib,json,urllib.request
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'web/picocart-video/dist/vendor'
packages={'@ffmpeg/ffmpeg':'0.12.15','@ffmpeg/core':'0.12.10','fflate':'0.8.2'}
want={
 '@ffmpeg/ffmpeg':['/dist/umd/ffmpeg.js','/dist/umd/814.ffmpeg.js','/package.json'],
 '@ffmpeg/core':['/dist/umd/ffmpeg-core.js','/dist/umd/ffmpeg-core.wasm','/package.json'],
 'fflate':['/umd/index.js','/LICENSE','/package.json'],
}
manifest={}
for package,version in packages.items():
 folder=OUT/({'@ffmpeg/ffmpeg':'ffmpeg','@ffmpeg/core':'core','fflate':'fflate'}[package]);folder.mkdir(parents=True,exist_ok=True)
 for path in want[package]:
  url=f'https://unpkg.com/{package}@{version}{path}';dest=folder/Path(path).name
  data=urllib.request.urlopen(url,timeout=90).read();dest.write_bytes(data)
  manifest[str(dest.relative_to(OUT))]={'url':url,'bytes':len(data),'sha256':hashlib.sha256(data).hexdigest()}
(OUT/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
print(json.dumps({k:v['bytes'] for k,v in manifest.items()},indent=2))
