from pathlib import Path
import hashlib,json,zipfile,sys
sys.path.insert(0,'tools')
from algorithm import validate,dck_hash
from module_v2 import validate as validate_module
root=Path('build');files={}
def add(src,dst=None):
 p=Path(src);files[dst or p.name]=p.read_bytes()
for name in ['Terrain Flight Demo','Terrain Flight Detail','Pattern Demo']:
 d=(root/(name+'.dck')).read_bytes();a=(root/(name+'.apc')).read_bytes();validate(a,'picocart');assert int.from_bytes(a[20:24],'little')==dck_hash(d);validate_module(a[32:])
 folder='' if name=='Terrain Flight Demo' else 'optional/'
 add(root/(name+'.dck'),folder+name+'.dck');add(root/(name+'.apc'),folder+name+'.apc')
add(root/'picocart-runtime-v2.uf2')
add(root/'megabank-runtime-v2.uf2','megabank/megabank-runtime-v2.uf2')
add(root/'terrain-v2.amb','megabank/terrain-flight.amb')
add(root/'terrain-flight-v2-megabank.tap','megabank/terrain-flight.tap')
add(root/'terrain-flight-v2-picocart.tap','tspico/terrain-flight-picocart.tap')
add('docs/accelerator-v2.md','docs/accelerator-v2.md')
files['READ-ME.txt']=b'''GENERIC ACCELERATOR RUNTIME ABI 2 - experimental hardware release

1. Put PicoCart into BOOTSEL and copy picocart-runtime-v2.uf2 to the
   RP2350 BOOTSEL drive. This one-time upgrade adds the generic ABI-2 loader.
2. After it restarts as PICOCART, copy Terrain Flight Demo.dck and
   Terrain Flight Demo.apc from this package to that drive.
3. Safely eject, then start the DCK from the PicoCart menu.
   If necessary hold MENU while powering on the TS2068.

The complete flight engine is in the APC, including terrain, flight physics,
mesh rendering, colors, shading, dithering and ECM conversion. The firmware
has no resident terrain or flight functions. Future compatible algorithm
revisions require replacing the APC, without reflashing the UF2.
Keep this DCK: it is the reusable input/display client. A changed host protocol
or hardware driver may still require a DCK or firmware update.
Old ABI-1 APC files do not run on this ABI-2 runtime.

Full display resolution is retained. Optional Detail uses a denser terrain
mesh; Pattern Demo proves a separate native algorithm uses this same runtime.
Native TS2068 joystick in either port: left/right bank; forward pitches down,
back pitches up; fire adds throttle. O/P, Q/A, Space also work. H exits to BASIC.

The tspico TAP embeds and uploads the entire APC then runs the client.
It does not independently open an adjacent APC by filename. Repacking that
TAP is necessary for a changed module when using this upload path.

Validation: actual ARM module activation/relocation/INIT/RUN; flight, pattern
and detail loaded sequentially into one unchanged runtime; exact Z80 ECM
output; ROM startup, dynamic palette uploads and H exit; malformed update
rejection, initialized data and zero BSS; nine ARM instruction regressions.
The Megabank adapter builds, but has not been exercised on hardware.
This ABI-2 release has not been flashed/tested on physical hardware here.
The change establishes independent modules; it does not yet achieve 20 fps
or remove screen tearing. See docs/accelerator-v2.md for API and limits.
'''
report={'runtime_sha256':hashlib.sha256((root/'picocart/romemu.bin').read_bytes()).hexdigest(),'module_bytes':len((root/'terrain-v2.apc').read_bytes()),'module_ram':int.from_bytes((root/'terrain-v2.mbp').read_bytes()[12:16],'little'),'hardware_tested':False}
files['validation.json']=json.dumps(report,indent=2).encode()
files['SHA256SUMS.txt']=''.join(hashlib.sha256(v).hexdigest()+'  '+k+'\n' for k,v in sorted(files.items())).encode()
zipname=root/'accelerator-runtime-v2.zip'
with zipfile.ZipFile(zipname,'w',zipfile.ZIP_DEFLATED) as z:
 for name,data in files.items():z.writestr(name,data)
print(zipname,zipname.stat().st_size,'bytes; all accelerator bindings validated')
