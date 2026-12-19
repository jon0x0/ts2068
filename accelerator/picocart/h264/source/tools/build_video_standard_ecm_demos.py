"""Reuse native-resolution clips with Timex ECM colours, no ULA+ enabled."""
import hashlib,json,shutil,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
import build_picocart_video as video
video.OUTPUT_MODE='ecm-standard'
for name,folder,title in [('starwars','SWECM','STAR WARS / STANDARD ECM'),('bttf3','BTECM','BTTF3 / STANDARD ECM')]:
 source=ROOT/'build/picocart-video-v03'/(name+'-full')
 out=ROOT/'build/video-standard-ecm'/name;out.mkdir(parents=True,exist_ok=True)
 m=json.loads((source/'manifest.json').read_text());video.WIDTH,video.HEIGHT=m['width'],m['height']
 for f in ['movie.h264','movie.pcv']:shutil.copyfile(source/f,out/f)
 (out/'palette.bin').write_bytes(bytes(video.standard_ecm_palette()));(out/'title.txt').write_text(title)
 video.package_tapes(out,(out/'movie.pcv').read_bytes(),m['target_fps'],folder,str(ROOT.parent/'PasmoAssembler/pasmo-0.5.5/pasmo'))
 validation=video.verify(out,m['target_fps'])
 with (out/'preview.ecm').open('rb') as f:
  f.read(64);frames=0
  while True:
   frame=f.read(12288)
   if not frame:break
   assert len(frame)==12288 and not any(a&128 for a in frame[6144:]),'FLASH must remain clear'
   frames+=1
 assert frames==m['frames']
 m.update(directory=folder,output_mode='ecm-standard',colors=15,border='black',native_validation=validation,flash_attributes=False,hardware_status='not tested')
 m['sha256']={str(p.relative_to(out)):hashlib.sha256(p.read_bytes()).hexdigest() for p in (out/'sdcard').rglob('*.TAP')}
 (out/'manifest.json').write_text(json.dumps(m,indent=2)+'\n');print(folder,'READY',flush=True)
