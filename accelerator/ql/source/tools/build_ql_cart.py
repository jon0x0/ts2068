"""Pair a user-supplied 48 KiB QL ROM with the boot client and native core."""
import argparse,hashlib,json,shutil,os
from pathlib import Path
r=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--rom',type=Path,required=True);a=p.parse_args()
rom=a.rom.read_bytes()
if len(rom)!=49152:raise SystemExit('Expected a 49152-byte QL ROM')
body=(r/'build/ql-cart.bin').read_bytes();assert len(body)==16384
out=r/'build/ql-boot';out.mkdir(exist_ok=True)
(out/'QL2068.DCK').write_bytes(bytes([0,2,2,2,2,2,3,2,2])+rom[:32768]+body+rom[32768:])
shutil.copyfile(r/'build/QL2068.APC',out/'QL2068.APC')
manifest={f.name:{'bytes':f.stat().st_size,'sha256':hashlib.sha256(f.read_bytes()).hexdigest()} for f in out.glob('QL2068.*')}
manifest['rom_sha256']=hashlib.sha256(rom).hexdigest()
manifest['video_mode']=int(os.environ.get('VIDEO_MODE','2'))
(out/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
print('Built',out,'— ROM-bearing cartridge for local testing; ROM is not MIT licensed.')
