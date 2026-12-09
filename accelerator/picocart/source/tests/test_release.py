from pathlib import Path
import sys,zipfile,json,hashlib,struct
sys.path.insert(0,str(Path('tools').resolve()))
from algorithm import dck_hash,validate
zpath=Path('build/terrain-flight-demo-v0.8.zip')
with zipfile.ZipFile(zpath) as z:
 manifest=json.loads(z.read('manifest.json'))
 for name,record in manifest.items():
  value=z.read(name);assert len(value)==record['bytes'];assert hashlib.sha256(value).hexdigest()==record['sha256']
 dck=z.read('picocart/Terrain Flight Demo.dck');apc=z.read('picocart/Terrain Flight Demo.apc');validate(apc,'picocart');assert struct.unpack_from('<I',apc,20)[0]==dck_hash(dck);assert struct.unpack_from('<I',apc,8)[0]==3
 assert z.read('tspico/terrain-flight-demo-megabank.tap')==Path('build/terrain-megabank.tap').read_bytes()
 assert z.read('tspico/terrain-flight-demo-picocart.tap')==Path('build/terrain-picocart.tap').read_bytes()
 assert {'emulator/serve.py','emulator/runtime.c','emulator/index.html','tools/build_emulator.sh','tools/algorithm.py','firmware/module_abi.h'}.issubset(z.namelist())
print('Release manifest, named companion, capability requirements, current TAPs and toolkit completeness: PASS')
