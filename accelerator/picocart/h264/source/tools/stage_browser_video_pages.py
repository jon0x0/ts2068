"""Copy only public converter assets into the isolated GitHub Pages checkout."""
from pathlib import Path
import hashlib,json,shutil,subprocess
ROOT=Path(__file__).resolve().parents[1];src=ROOT/'web/picocart-video/dist';dest=ROOT/'build/video-pages-publish/accelerator/picocart/video-converter'
manifest={}
for p in src.rglob('*'):
 if not p.is_file() or p.name.startswith('module-'):continue
 rel=p.relative_to(src);out=dest/rel;out.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(p,out)
 manifest[rel.as_posix()]={'bytes':p.stat().st_size,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()}
(dest/'publication.json').write_bytes((json.dumps({'version':'0.5','hardware_tested':False,'media_included':False,'files':manifest},indent=2)+'\n').encode())
print('Public converter staged:',dest,'files:',len(manifest))
parent=dest.parent/'index.html'
html=parent.read_bytes()
link=b'<a href="video-converter/">Video to TAP converter</a>'
original=subprocess.check_output(['git','-C',str(ROOT/'build/video-pages-publish'),'show','HEAD:accelerator/picocart/index.html'])
if html.replace(link,b'').replace(b'\r\n',b'\n')==original.replace(b'\r\n',b'\n'):
 html=original
if link not in html:
 html=html.replace(b'</nav>',link+b'</nav>',1);parent.write_bytes(html)
