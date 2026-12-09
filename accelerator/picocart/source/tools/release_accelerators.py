from pathlib import Path
import zipfile,hashlib,json
ROOT=Path(__file__).resolve().parents[1];B=ROOT/'build';entries={}
def add(source,destination=None):
 p=ROOT/source;assert p.is_file(),p;entries[destination or source]=p.read_bytes()
for name in ['README.md','NOTICE.txt','LICENSE']:add(name)
for p in (ROOT/'docs').glob('*.md'):add(p.relative_to(ROOT).as_posix())
add('build/VALIDATION-v0.8.txt','VALIDATION.txt')
add('build/megabank-accelerator.uf2','firmware/megabank-accelerator.uf2');add('build/picocart-accelerator.uf2','firmware/picocart-accelerator.uf2')
for prefix in ['Terrain Flight Demo','PATTERN']:
 for ext in ['dck','apc']:add(f'build/{prefix}.{ext}',f'picocart/{prefix}.{ext}')
for name in ['terrain-flight-demo-megabank.tap','terrain-flight-demo-picocart.tap','picocart-client.tap','megabank-client.tap','pattern-megabank.tap','pattern-picocart.tap']:
 add('build/'+name,'tspico/'+name)
for name in ['terrain-flight-demo.amb','pattern.amb']:add('build/'+name,'accelerators/'+name)
for name in ['algorithm.py','tapio.py','build_algorithm.sh','build_emulator.sh','build_loaders.sh','build_accelerators.sh','generate_picocart_client.py','cart_entry.py','make_cart.py','package.py','uf2.py','preview.py','ridge_compare.py']:
 add('tools/'+name)
add('tools/modules/module.ld')
for p in (ROOT/'emulator').glob('*'):
 if p.is_file():add(p.relative_to(ROOT).as_posix())
for p in (ROOT/'host').glob('*.asm'):add(p.relative_to(ROOT).as_posix())
for p in (ROOT/'modules').glob('*.c'):add(p.relative_to(ROOT).as_posix())
for p in (ROOT/'firmware').rglob('*'):
 if p.is_file():add(p.relative_to(ROOT).as_posix())
for name in ['flight','picocart-client','upload-megabank','upload-picocart']:
 for ext in ['bin','sym']:add(f'build/{name}.{ext}')
for name in ['COPROC.DCK','picocart-client.inc','terrain.mbp','terrain.apc','terrain.amb','pattern.mbp','pattern.apc','pattern.amb']:add('build/'+name)
for name in ['pico_sdk_import.cmake','boards/megabank.h']:add('upstream/firmware/bringup/'+name)
add('picocart-reference/firmware/boards/picocart.h');add('picocart-reference/firmware/LICENSE')
for p in (ROOT/'tests').rglob('*'):
 if p.is_file() and p.suffix in ('.c','.py','.js','.h'):add(p.relative_to(ROOT).as_posix())
add('pico-sdk/LICENSE.TXT','licenses/pico-sdk.txt');add('pico-sdk/lib/tinyusb/LICENSE','licenses/tinyusb.txt')
ff=(ROOT/'pico-sdk/lib/tinyusb/lib/fatfs/source/ff.c').read_bytes();entries['licenses/fatfs.txt']=ff.split(b'#include',1)[0]
manifest={n:{'bytes':len(data),'sha256':hashlib.sha256(data).hexdigest()} for n,data in sorted(entries.items())}
entries['manifest.json']=(json.dumps(manifest,indent=2)+'\n').encode()
out=B/'terrain-flight-demo-v0.8.zip'
with zipfile.ZipFile(out,'w',zipfile.ZIP_DEFLATED) as z:
 for name,data in sorted(entries.items()):z.writestr(name,data)
with zipfile.ZipFile(out) as z:
 assert z.testzip() is None
 for name,record in manifest.items():assert hashlib.sha256(z.read(name)).hexdigest()==record['sha256']
print(out,':',out.stat().st_size,'bytes,',len(entries),'files; manifest verified')
