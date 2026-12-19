"""Reassemble video START.TAP files without re-encoding or changing data TAPs."""
import hashlib,json,subprocess,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
import build_picocart_video as video
for name in sys.argv[1:]:
 d=Path(name).resolve();m=json.loads((d/'manifest.json').read_text());video.WIDTH,video.HEIGHT=m['width'],m['height']
 video.OUTPUT_MODE=m.get('output_mode','ecm');video.HDMI_GAMMA=m.get('hdmi_gamma',1.3)
 start=video.assemble(d,m['sram_pages'],m['frames'],m['target_fps'],m['directory'],str(ROOT.parent/'PasmoAssembler/pasmo-0.5.5/pasmo'))
 target=d/'sdcard/TAP'/m['directory']/'START.TAP';target.write_bytes(start)
 m['border']='black';m.setdefault('sha256',{})[str(target.relative_to(d))]=hashlib.sha256(start).hexdigest()
 (d/'manifest.json').write_text(json.dumps(m,indent=2)+'\n')
 # Short model fixtures contain PUSH code with a relocated stack-save address.
 if 'video-v03-bench' in str(d):
  subprocess.run(video.unix([video.linux(ROOT/'build/video-v03-bench/test-native'),video.linux(d/'movie.pcv'),video.linux(d/'palette.bin'),video.linux(d/'preview.ecm'),video.linux(d/'player.sym'),video.linux(d/'pushes.bin')]),check=True,cwd=ROOT)
 print(target,flush=True)
