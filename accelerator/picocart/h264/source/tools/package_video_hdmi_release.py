"""Local HDMI demo bundle; never publish user-supplied movies to Pages."""
import hashlib,zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
with zipfile.ZipFile(ROOT/'build/PicoCart-Video-Services-v0.4.zip') as src:files={n:src.read(n) for n in src.namelist() if n!='SHA256SUMS.txt'}
for name in ['starwars','bttf3']:
 d=ROOT/'build/video-hdmi'/name
 for p in (d/'sdcard/TAP').rglob('*.TAP'):files['TSPICO/TAP/'+p.relative_to(d/'sdcard/TAP').as_posix()]=p.read_bytes()
 for p in [d/'manifest.json',*d.glob('*validation*.json')]:files['VALIDATION/'+name+'/'+p.name]=p.read_bytes()
for p in (ROOT/'build/video-hdmi/bench').glob('*validation*.json'):files['VALIDATION/bench/'+p.name]=p.read_bytes()
files['VALIDATION/sanitizer.log']=(ROOT/'build/video-hdmi/sanitizer.log').read_bytes()
files['SOURCE/picocart-video-source.zip']=(ROOT/'web/picocart-video/dist/assets/picocart-video-source.zip').read_bytes()
files['README.txt']+=b'''
HDMI trial folders:
 SWHDMI : Star Wars opening battle, 182 seconds source
 BTHDMI : BTTF3 train, 120 seconds source
Native 256x192 decoding; horizontal duplication fills HDMI's 512x192 mode 9.
Each pixel independently selects one of 256 fixed GRB332 colours. Black border,
double buffering, SRAM looping, loading estimates, SPACE to return to BASIC.

Copy both shared DCK/APC files to PicoCart once and reselect Video Services.
Keep bus-yield UF2 v0.2.2. All existing ECM video folders still use this pair.
Copy SWHDMI and BTHDMI into the TSPico SD card's TAP directory.
Run START.TAP after entering a folder, or from HOME BASIC:
 SAVE "tpi:cd /SWHDMI"
 LOAD "tpi:START.TAP"
 LOAD ""
Press Y to replace video SRAM. Requires HDMI mode 9 with its ROM write window.
Matches HDMI gamma 1.3; the card's gamma setting is never changed.
Frame rate is a cap, not a hardware measurement. More data crosses the bus
than ECM, so expect slower playback. New HDMI mode needs a physical trial.
No per-video cartridge, new UF2, or Megabank firmware is needed.
These local user-provided samples are not part of the public Pages site.
'''
files['SHA256SUMS.txt']=''.join(hashlib.sha256(b).hexdigest()+'  '+n+'\n' for n,b in sorted(files.items())).encode()
out=ROOT/'build/PicoCart-Video-HDMI-v0.4.zip'
with zipfile.ZipFile(out,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
 for n,b in sorted(files.items()):z.writestr(n,b)
with zipfile.ZipFile(out) as z:assert z.testzip() is None
print(out,out.stat().st_size,'bytes')
