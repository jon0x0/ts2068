"""Refresh decoded ECM references with the current shared module, without encoding."""
import subprocess,sys,json,hashlib
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
import build_picocart_video as video
from build_picocart_video import unix,linux
native=ROOT/'build/video-v03-bench/test-native'
subprocess.run(unix(['g++','-std=c++17','-O2','-w','-Ifirmware','-Ithird_party/TinyH264/src','tests/test_video_service.cpp','-o',linux(native)]),check=True,cwd=ROOT)
for name in sys.argv[1:]:
 d=Path(name).resolve();m=json.loads((d/'manifest.json').read_text());video.WIDTH,video.HEIGHT=m['width'],m['height']
 units=video.access_units((d/'movie.h264').read_bytes());data=video.stream(units,m['target_fps']);(d/'movie.pcv').write_bytes(data)
 palette=bytes(video.select_palette(d/'movie.h264',m['duration_seconds']));(d/'palette.bin').write_bytes(palette)
 pages,parts=video.package_tapes(d,data,m['target_fps'],m['directory'],str(ROOT.parent/'PasmoAssembler/pasmo-0.5.5/pasmo'))
 m.update(stream_bytes=len(data),sram_pages=pages,tap_parts=parts,max_access_unit=max(map(len,units)),palette_unique_colors=len(set(palette)))
 m['sha256']={str(p.relative_to(d)):hashlib.sha256(p.read_bytes()).hexdigest() for p in (d/'sdcard').rglob('*.TAP')};(d/'manifest.json').write_text(json.dumps(m,indent=2)+'\n')
 args=[linux(native),linux(d/'movie.pcv'),linux(d/'palette.bin'),linux(d/'preview.ecm')]
 if (d/'player.sym').exists():args += [linux(d/'player.sym'),linux(d/'pushes.bin')]
 subprocess.run(unix(args),check=True,cwd=ROOT)
