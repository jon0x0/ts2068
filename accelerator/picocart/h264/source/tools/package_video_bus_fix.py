"""Firmware + launcher update; no media or service replacement required."""
from pathlib import Path
import hashlib,json,zipfile
ROOT=Path(__file__).resolve().parents[1];files={}
uf2=ROOT/'build/picocart-video-runtime-bus-yield-v0.2.2.uf2'
files['FIRMWARE/'+uf2.name]=uf2.read_bytes()
for clip,old in [('starwars','picocart-video-starwars'),('bttf3','picocart-video-balanced')]:
 base=ROOT/'build/video-service-clips'/clip
 for p in (base/'sdcard/TAP').rglob('PV*.TAP'):
  assert p.read_bytes()==(ROOT/'build'/old/'sdcard/TAP'/p.parent.name/p.name).read_bytes()
 for p in (base/'sdcard/TAP').rglob('START.TAP'):files['TSPICO/TAP/'+p.parent.name+'/START.TAP']=p.read_bytes()
files['README.txt']=b'''PicoCart Video bus-yield fix v0.2.2\n\n1. With the TS2068 off, install FIRMWARE/picocart-video-runtime-bus-yield-v0.2.2.uf2\n   through PicoCart BOOTSEL. This is a firmware update, not a file for the\n   normal PICOCART data drive.\n2. Replace START.TAP in TSPico TAP/STARWARS and TAP/PCVIDEO.\n   Keep every numbered PVnn.TAP, and the existing Video Services DCK/APC.\n3. Power up and select PicoCart Video Services again. Enter the video\n   directory using TSPico's menu and run START.TAP there, or from HOME BASIC:\n    SAVE "tpi:cd /STARWARS"\n    LOAD "tpi:START.TAP"\n    LOAD ""\n   Use /PCVIDEO for BTTF3. Y authorizes video SRAM replacement; SPACE stops.\n\nWhy firmware is now required:\nThe previous player reached stage 03/code 0007 because SRAM readback did\nnot match. PicoCart's buffer responds to DOCK independently of Megabank\nownership. The original software model assumed that Megabank had sole\naccess. The new player explicitly parks PicoCart's physical bus buffer\nbefore each SRAM window, and resumes it afterwards using I/O markers.\nParked cycles also cannot overwrite PicoCart's cartridge/mailbox image.\n\nThe new launcher requires the YLD1 firmware capability. An older UF2 is\nrefused before loading: stage 04/code 0019. Existing packet APIs and the\nshared service are unchanged; older demo clients never send the markers.\n\nValidated: physical gate control logic, actual ARM decoding, exclusive\nSRAM accesses in the Z80 model, BASIC/palette restoration and default /\nextended legacy API suites. This fix still needs physical bench testing.\nIf it still fails, send the error screen including AT, EXP, GOT and BASE.\nLoading overwrites video SRAM pages and page 511, including a RAM disk.\n'''
files['SOURCE/picocart-video-source.zip']=(ROOT/'web/picocart-video/dist/assets/picocart-video-source.zip').read_bytes()
for clip in ['starwars','bttf3']:
 for p in (ROOT/'build/video-service-clips'/clip).glob('*validation*.json'):files['VALIDATION/'+clip+'/'+p.name]=p.read_bytes()
for name in ['legacy-yield.log','extended-yield.log']:files['VALIDATION/'+name]=(ROOT/'build/video-runtime/build'/name).read_bytes()
files['SHA256SUMS.txt']=''.join(hashlib.sha256(b).hexdigest()+'  '+n+'\n' for n,b in sorted(files.items())).encode()
out=ROOT/'build/PicoCart-Video-Bus-Yield-Fix-v0.2.2.zip'
with zipfile.ZipFile(out,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
 for n,b in sorted(files.items()):z.writestr(n,b)
print(out)
