"""Local regular-ECM demo archive, kept away from the public converter site."""
import hashlib,zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];files={}
for clip in ['starwars','bttf3']:
 d=ROOT/'build/video-standard-ecm'/clip
 for p in (d/'sdcard/TAP').rglob('*.TAP'):files['TSPICO/TAP/'+p.relative_to(d/'sdcard/TAP').as_posix()]=p.read_bytes()
 for p in [d/'manifest.json',*d.glob('*validation*.json')]:files['VALIDATION/'+clip+'/'+p.name]=p.read_bytes()
for p in (ROOT/'build/video-standard-ecm/smoke').glob('host-validation-*.json'):files['VALIDATION/smoke/'+p.name]=p.read_bytes()
for n in ['video-standard-ecm-tests.log','video-standard-ecm-format-tests.log','video-standard-ecm-browser-tests.log']:files['VALIDATION/'+n]=(ROOT/'build'/n).read_bytes()
files['README.md']=(ROOT/'docs/picocart-video-standard-ecm.md').read_bytes()
files['SOURCE/picocart-video-source.zip']=(ROOT/'web/picocart-video/dist/assets/picocart-video-source.zip').read_bytes()
files['SHA256SUMS.txt']=''.join(hashlib.sha256(b).hexdigest()+'  '+n+'\n' for n,b in sorted(files.items())).encode()
out=ROOT/'build/PicoCart-Video-Standard-ECM-v0.5.zip'
with zipfile.ZipFile(out,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
 for n,b in sorted(files.items()):z.writestr(n,b)
with zipfile.ZipFile(out) as z:assert z.testzip() is None
print(out,out.stat().st_size,'bytes')
