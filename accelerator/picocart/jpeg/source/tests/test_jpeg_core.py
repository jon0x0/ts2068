"""Bounds, format rejection and display-layout checks under ASan/UBSan."""
import json,subprocess,sys
from pathlib import Path
from PIL import Image
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
from build_picocart_video import linux,unix
out=ROOT/'build/image-viewer/core-tests';out.mkdir(exist_ok=True)
subprocess.run(unix(['gcc','-std=c99','-O1','-g','-fsanitize=address,undefined','-fno-omit-frame-pointer','-fno-pie','-no-pie','-Imodules','-Ithird_party/tjpgd','tools/jpeg_image_bench.c','modules/jpeg_image.c','third_party/tjpgd/tjpgd.c','-lm','-o',linux(out/'bench')]),cwd=ROOT,check=True)
checks=0
for width,height in [(1,1),(7,9),(17,23),(513,193),(1536,1024)]:
 image=Image.new('RGB',(width,height),(255,0,0));source=out/f'{width}x{height}.jpg';image.save(source,quality=90,progressive=False)
 for mode in range(3):
  prefix=out/f'{width}x{height}-{mode}'
  command=unix(['env','ASAN_OPTIONS=handle_segv=0:abort_on_error=1:detect_leaks=0',linux(out/'bench'),linux(source),str(mode),linux(prefix)])
  process=subprocess.run(command,cwd=ROOT,capture_output=True,text=True,timeout=30)
  assert process.returncode==0 and not process.stderr,(source,mode,process.stderr[:4000])
  report=json.loads(process.stdout)
  raw=prefix.with_suffix('.bin').read_bytes();pal=prefix.with_suffix('.pal').read_bytes()
  assert len(raw)==(98304 if mode==2 else 12288) and len(pal)==64
  if mode==0:assert all(v<128 for y in range(192) for v in raw[y*64+32:(y+1)*64])
  if mode==1:assert pal[8]==0
  assert any(raw),('empty picture',width,height,mode)
  assert report['workspace_bytes']<180000
  checks+=1
source=out/'progressive.jpg';image.save(source,progressive=True)
bad=[source,out/'empty.jpg',out/'truncated.jpg'];bad[1].write_bytes(b'');bad[2].write_bytes((out/'17x23.jpg').read_bytes()[:64])
for source in bad:
 p=subprocess.run(unix(['env','ASAN_OPTIONS=handle_segv=0:abort_on_error=1:detect_leaks=0',linux(out/'bench'),linux(source),'1',linux(out/'bad')]),cwd=ROOT,capture_output=True,text=True,timeout=30)
 assert p.returncode==1 and 'JPEG error' in p.stderr,(source,p.stderr)
 checks+=1
report=dict(checks=checks,sanitizers=['address','undefined'],cases='tiny, odd dimensions, large scaled JPEG, all three modes, progressive, empty, truncated')
(out/'validation.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(report))
