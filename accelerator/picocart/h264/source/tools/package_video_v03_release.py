"""Local demo release; user footage must never be staged to the public site."""
from pathlib import Path
import hashlib,json,zipfile
ROOT=Path(__file__).resolve().parents[1]
with zipfile.ZipFile(ROOT/'build/PicoCart-Video-Services-v0.3.zip') as src:
 files={n:src.read(n) for n in src.namelist() if n!='SHA256SUMS.txt'}
names=['starwars','bttf3','starwars-full','bttf3-full']
for clip in names:
 d=ROOT/'build/picocart-video-v03'/clip
 for p in (d/'sdcard/TAP').rglob('*.TAP'):files['TSPICO/TAP/'+p.relative_to(d/'sdcard/TAP').as_posix()]=p.read_bytes()
 for p in [d/'manifest.json',*d.glob('*validation*.json')]:files['VALIDATION/'+clip+'/'+p.name]=p.read_bytes()
for p in (ROOT/'build/video-v03-bench').glob('*.json'):files['VALIDATION/'+p.name]=p.read_bytes()
for name in ['full','fullpel','original']:
 for p in (ROOT/'build/video-v03-bench'/name).glob('*validation*.json'):files['VALIDATION/bench-'+name+'/'+p.name]=p.read_bytes()
files['README.txt']+=b'''
Included local demos (copy these folders into the TSPico card's TAP directory):
 STARWARS : whole opening battle, 182 seconds source, balanced full screen
 PCVIDEO  : BTTF3 train, 120 seconds source, balanced full screen
 SWFULL   : Star Wars, native 256x192, intra-only, more detail/slower
 PCFULL   : BTTF3, native 256x192, intra-only, more detail/slower

All four loop from Megabank until SPACE. Loading shows ELAPSED and LEFT.
Balanced decodes 256x96 and doubles scanlines to 256x192. Native decodes
256x192. Cinema bars preserve the original aspect ratio; the converter's
crop option fills the screen by removing edges. All use PUSH frame output.
6 fps is the source/cap, not a hardware speed claim. These new quality
profiles pass software tests and need a physical comparison.

Replace BOTH shared DCK/APC files once, then reselect PicoCart Video Services.
Keep the working bus-yield v0.2.2 UF2: no further firmware flash is needed.
Select a video with its folder's START.TAP; there are no per-video cartridges.
From HOME BASIC, e.g. SAVE "tpi:cd /SWFULL", LOAD "tpi:START.TAP", LOAD "".
Running START.TAP after navigating into its subdirectory also works.
Use all the new TAP parts in each folder; do not mix with older conversions.

Colour: four separately trained ULA+ banks, fixed flat-area colour mixing,
and BT.601-normalized re-encoding matching the Pico decoder. The palette has
64 programmable slots; duplicates can improve legal ink/paper coverage.
No audio. The complete compressed clip is staged into SRAM before playback.
These user-provided movies are for the local demo, not the public Pages site.
'''
files['SOURCE/picocart-video-source.zip']=(ROOT/'web/picocart-video/dist/assets/picocart-video-source.zip').read_bytes()
files['SHA256SUMS.txt']=''.join(hashlib.sha256(b).hexdigest()+'  '+n+'\n' for n,b in sorted(files.items())).encode()
out=ROOT/'build/PicoCart-Video-Demo-v0.3.zip'
with zipfile.ZipFile(out,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
 for n,b in sorted(files.items()):z.writestr(n,b)
with zipfile.ZipFile(out) as z:assert z.testzip() is None
print(out, out.stat().st_size,'bytes')
