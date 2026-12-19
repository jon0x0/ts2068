"""Add HDMI mode-9 variants of existing encoded clips without re-encoding."""
import hashlib,json,shutil,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
import build_picocart_video as video
video.OUTPUT_MODE='hdmi256';video.HDMI_GAMMA=1.3
items=[('starwars','SWHDMI','STAR WARS / HDMI 256'),('bttf3','BTHDMI','BTTF3 / HDMI 256')]
if '--bench' in sys.argv:items=[('bench','HDTEST','HDMI 256 TEST')]
for name,folder,title in items:
 source=ROOT/('build/video-v03-bench/fullpel' if name=='bench' else 'build/picocart-video-v03/'+name+'-full')
 out=ROOT/'build/video-hdmi'/name;out.mkdir(parents=True,exist_ok=True)
 m=json.loads((source/'manifest.json').read_text());video.WIDTH,video.HEIGHT=m['width'],m['height']
 for f in ['movie.h264','movie.pcv']:shutil.copyfile(source/f,out/f)
 (out/'palette.bin').write_bytes(video.hdmi_quantizer(1.3));(out/'title.txt').write_text(title)
 video.package_tapes(out,(out/'movie.pcv').read_bytes(),m['target_fps'],folder,str(ROOT.parent/'PasmoAssembler/pasmo-0.5.5/pasmo'))
 validation=video.verify_hdmi(out,24 if name=='bench' else 2)
 m.update(format='PCV1 / TAP-controlled HDMI256 v0.4',directory=folder,output_mode='hdmi256',display_width=512,display_height=192,pixel_aspect_ratio='1:2',colors=256,hdmi_gamma=1.3,border='black',native_validation=validation,hardware_status='not tested')
 m.pop('palette_unique_colors',None);m['sha256']={str(p.relative_to(out)):hashlib.sha256(p.read_bytes()).hexdigest() for p in (out/'sdcard').rglob('*.TAP')}
 (out/'manifest.json').write_text(json.dumps(m,indent=2)+'\n');print(folder,'READY',flush=True)
