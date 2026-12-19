"""Small launcher-only update: compressed video TAPs and service are unchanged."""
from pathlib import Path
import hashlib,zipfile
ROOT=Path(__file__).resolve().parents[1]
if 'yield_magic' in (ROOT/'build/video-service-clips/starwars/player.sym').read_text():
 raise SystemExit('Current launchers require bus-yield firmware; use tools/package_video_bus_fix.py instead.')
files={}
for clip,old in [('starwars','picocart-video-starwars'),('bttf3','picocart-video-balanced')]:
 base=ROOT/'build/video-service-clips'/clip
 for p in (base/'sdcard/TAP').rglob('PV*.TAP'):
  assert p.read_bytes()==(ROOT/'build'/old/'sdcard/TAP'/p.parent.name/p.name).read_bytes()
 for p in (base/'sdcard/TAP').rglob('START.TAP'):files['TSPICO/TAP/'+p.parent.name+'/START.TAP']=p.read_bytes()
files['README.txt']=b'''PicoCart Video launcher fix v0.2.1\n\nReplace only START.TAP in the STARWARS and PCVIDEO directories.\nKeep all existing numbered PVnn.TAP parts. No UF2, DCK or APC update.\n\nFix: the previous launcher used an absolute path with TSPico LOAD_TPI,\nwhich looks up filenames from the current directory listing. It now\nselects the video's directory separately, then mounts each part by name.\nThe installed ROM identity is reported instead of hardcoding ROM 2.5.\n\nYou can enter the video directory in TSPico's menu and run START.TAP there.\nOr use HOME BASIC with the shared PicoCart Video Services already selected:\n SAVE "tpi:cd /STARWARS"\n LOAD "tpi:START.TAP"\n LOAD ""\nFor BTTF3 use /PCVIDEO. The video directory remains current afterwards.\n\nLoading overwrites video SRAM pages and page 511, including a RAM disk.\nIf an error remains, record the new T and S values as well as STAGE/CODE.\nT=01/02: CD handshake/reply; T=03: tape mount. S is the last TSPico status.\nFF means no reply yet. Physical testing of this correction is still needed.\n'''
for n in ['host/picocart_video.asm','tools/build_picocart_video.py','tests/test_video_tspico_mount.py']:files['SOURCE/'+n]=(ROOT/n).read_bytes()
files['SHA256SUMS.txt']=''.join(hashlib.sha256(b).hexdigest()+'  '+n+'\n' for n,b in sorted(files.items())).encode()
out=ROOT/'build/PicoCart-Video-Launcher-Fix-v0.2.1.zip'
with zipfile.ZipFile(out,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
 for n,b in sorted(files.items()):z.writestr(n,b)
print(out)
