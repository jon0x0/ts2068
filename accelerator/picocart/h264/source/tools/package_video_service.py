"""One non-autostart service cartridge, shared by every video TAP."""
import hashlib,json,struct,sys,zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
import module_v2
module_v2.FILE_MAX=69632
out=ROOT/'build/video-service';out.mkdir(exist_ok=True)
payload=module_v2.from_elf(out/'service.elf')
apc=b'APC1'+struct.pack('<HH6I',1,32,129,len(payload),module_v2.fnv(payload),0,0,0)+payload
image=bytearray(16384);image[0x31f0:0x31f4]=b'MBPC'
dck=bytes((0,0,0,0,0,2,3,0,0))+image
files={f'PICOCART/PicoCart Video Services.{ext}':data for ext,data in [('dck',dck),('apc',apc)]}
for name,data in files.items():(out/Path(name).name).write_bytes(data)
readme='''PicoCart Video Services v0.4

This is ONE shared DCK/APC pair for all videos. The DCK has no autostart
program. Select PicoCart Video Services in the menu: it leaves you at HOME
BASIC. The TAP launcher controls which video is loaded and played.

Use the bus-yield video runtime v0.2.2 or later (YLD1 capability). Older
experimental video UF2 builds must be replaced once through BOOTSEL. The
v0.3 DCK/APC replaces the previous shared pair once. Copy both files to the PICOCART root. The
old per-video DCK/APC pairs are obsolete for the new TAP-controlled format.

From TSPico BASIC, for example:
  SAVE "tpi:cd /STARWARS"
  LOAD "tpi:START.TAP"
  LOAD ""
or
  SAVE "tpi:cd /PCVIDEO"
  LOAD "tpi:START.TAP"
  LOAD ""

The TAP contains the video settings and palette, loads its numbered TAPs
from that subdirectory, then loops from SRAM without reloading. Loading
shows elapsed time and estimated time remaining. Y permits SRAM replacement.
SPACE cancels loading or stops playback and returns to BASIC.
Profiles: full-width 256x96 inter-frame (scanlines doubled to 256x192),
native 256x192 intra-only, and the older 128x96/176x144 windows. The larger
profiles use bank-aware palette selection and fixed flat-area colour mixing.
HDMI mode 9 is optional: PVC2 configuration, 18 generated PUSH bands per frame,
double buffering, 512x192 fixed GRB332 pixels. It needs the HDMI memory window.
Gamma is matched in conversion (default 1.3), never changed on the card.
The same service still plays all existing ECM TAPs.
No further UF2 flash is needed if bus-yield v0.2.2 is already installed.
Readable error codes replace the previous unexplained red border.

TSPico cartridge-slot mode is SAVE "tpi:dock" CODE 0,3. This setting persists.
The setup still requires Megabank and compatible PicoVideo ECM/ULA+ hardware.
Original v0.2.2 playback is hardware-confirmed. New v0.3 quality modes need a
physical comparison; do not infer hardware fps from software tests.
'''
files['README.txt']=readme.encode()
(out/'README.txt').write_text(readme)
for name in ['modules/video_h264.cpp','modules/video_support.cpp','firmware/accelerator_v2.h','tools/build_video_service.sh','tools/module_v2.py','tools/modules/module_v2.ld']:
 files['SOURCE/'+name]=(ROOT/name).read_bytes()
for f in (ROOT/'third_party/TinyH264/src').rglob('*'):
 if f.is_file():files['SOURCE/third_party/TinyH264/src/'+f.relative_to(ROOT/'third_party/TinyH264/src').as_posix()]=f.read_bytes()
files['SOURCE/third_party/TinyH264/LICENSE']=(ROOT/'third_party/TinyH264/LICENSE').read_bytes()
files['SHA256SUMS.txt']=''.join(hashlib.sha256(b).hexdigest()+'  '+n+'\n' for n,b in sorted(files.items())).encode()
archive=ROOT/'build/PicoCart-Video-Services-v0.4.zip'
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
 for n,b in sorted(files.items()):z.writestr(n,b)
print(json.dumps({'archive':str(archive),'apc_bytes':len(apc),'ram_bytes':struct.unpack_from('<I',payload,12)[0],'autostart':False},indent=2))
