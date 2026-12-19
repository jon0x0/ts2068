"""Real PUSH/Z80 native-ECM display, loop, subdirectory and restoration checks."""
import json,os,struct,subprocess,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
import build_picocart_video as video
video.OUTPUT_MODE='ecm-standard'
base=ROOT/'build/video-standard-ecm';out=base/'smoke';out.mkdir(exist_ok=True)
source=base/'starwars';m=json.loads((source/'manifest.json').read_text());data=(source/'movie.pcv').read_bytes();pos=32
for _ in range(3):pos+=2+struct.unpack_from('<H',data,pos)[0]
movie=bytearray(data[:pos]);struct.pack_into('<II',movie,20,3,pos-32);(out/'movie.pcv').write_bytes(movie)
palette=bytes(video.standard_ecm_palette());assert len(palette)==64 and palette[:32]==palette[32:]
(out/'palette.bin').write_bytes(palette);video.WIDTH,video.HEIGHT=m['width'],m['height']
pages,parts=video.package_tapes(out,movie,m['target_fps'],'ECMTEST',str(ROOT.parent/'PasmoAssembler/pasmo-0.5.5/pasmo'))
m.update(directory='ECMTEST',frames=3,sram_pages=pages,tap_parts=parts);(out/'manifest.json').write_text(json.dumps(m))
subprocess.run(video.unix([video.linux(ROOT/'build/picocart-video/verify-native'),video.linux(out/'movie.pcv'),video.linux(out/'palette.bin'),video.linux(out/'preview.ecm'),video.linux(out/'player.sym'),video.linux(out/'pushes.bin')]),cwd=ROOT,check=True)
node=os.environ.get('VIDEO_NODE',str(Path.home()/'.cache/codex-runtimes/codex-primary-runtime/dependencies/node/bin/node.exe'))
for scenario in ['normal','loop','already-in-directory','space-stop','cancel-loading']:
 subprocess.run([node,str(ROOT/'tests/test_picocart_video.cjs'),str(out),scenario],cwd=ROOT,check=True)
for clip in ['starwars','bttf3']:
 d=base/clip
 subprocess.run([sys.executable,str(ROOT/'tests/test_video_package.py'),str(d)],cwd=ROOT,check=True)
 subprocess.run([sys.executable,str(ROOT/'tests/test_video_arm.py'),str(d),'--frames','2','--service-apc',str(ROOT/'build/video-service/PicoCart Video Services.apc')],cwd=ROOT,check=True)
print('Regular ECM: TAP packages, ARM/native equality, PUSH execution, ULA+ disabled, palette preserved, SRAM loop, subdirectory and BASIC restoration: PASS')
