"""Check the generated article/download tree without external dependencies."""
from pathlib import Path
from html.parser import HTMLParser
from urllib.parse import unquote, urlsplit
import hashlib, json, re, sys, zipfile

ROOT=Path(__file__).resolve().parents[1]
SITE=Path(sys.argv[1]) if len(sys.argv)>1 else ROOT/'build/picocart-pages/accelerator/picocart'
SITE=SITE.resolve()

class Links(HTMLParser):
    def __init__(self):super().__init__();self.links=[];self.ids=[];self.h1=0;self.tables=0
    def handle_starttag(self,tag,attrs):
        attrs=dict(attrs)
        if 'id' in attrs:self.ids.append(attrs['id'])
        if tag=='h1':self.h1+=1
        if tag=='table':self.tables+=1
        if tag=='a' and 'href' in attrs:self.links.append(attrs['href'])
        if tag=='img':
            assert attrs.get('alt'),'Image missing descriptive alt text'
            self.links.append(attrs['src'])

for file in [SITE/'index.html',SITE/'build.html',SITE/'programming.html',SITE/'simulator.html',SITE/'fireplace.html',SITE/'quickstart.html']:
    parser=Links();parser.feed(file.read_text(encoding='utf-8'))
    assert len(parser.ids)==len(set(parser.ids)),f'Duplicate IDs in {file}'
    assert parser.h1>=1 and (parser.tables>=1 or file.name=='fireplace.html')
    for link in parser.links:
        url=urlsplit(link)
        if url.scheme or url.netloc:continue
        target=(file.parent/unquote(url.path or file.name)).resolve()
        if not target.is_relative_to(SITE):continue # Hub is validated by its own generator.
        if target.is_dir():target/= 'index.html'
        assert target.is_file(),f'Broken local link: {file.name}: {link}'
        if url.fragment and target.suffix=='.html':
            other=Links();other.feed(target.read_text(encoding='utf-8'))
            assert url.fragment in other.ids,f'Missing anchor: {link}'
manifest=json.loads((SITE/'manifest.json').read_text())
assert 'source/build/COPROC.DCK' in manifest
for name,record in manifest.items():
    data=(SITE/name).read_bytes()
    assert len(data)==record['bytes'] and hashlib.sha256(data).hexdigest()==record['sha256'],name
actual={p.relative_to(SITE).as_posix() for p in SITE.rglob('*') if p.is_file()}
assert actual==set(manifest)|{'manifest.json','SHA256SUMS.txt'},'Unmanifested or missing publication files'
for file in (SITE/'downloads').glob('*.zip'):
    with zipfile.ZipFile(file) as z:
        assert z.testzip() is None
        if 'SHA256SUMS.txt' in z.namelist():
            for line in z.read('SHA256SUMS.txt').decode().splitlines():
                digest,name=line.split('  ',1)
                assert hashlib.sha256(z.read(name)).hexdigest()==digest,(file.name,name)
with zipfile.ZipFile(SITE/'downloads/VU-3D-PicoCartAccel-v0.12.zip') as z:
    for ext in ['dck','apc']:
        name='VU-3D-PicoCartAccel.'+ext
        assert z.read(name)==(SITE/'examples/vu3d'/name).read_bytes()
    assert z.read('picocart-runtime-v2.1.uf2')==(SITE/'downloads/picocart-runtime-v2.1.uf2').read_bytes()
timing=json.loads((SITE/'evidence/push-transfer-z80.json').read_text())
assert timing['z80_hz']==3528000 and timing['hardware_measured'] is False
cases={(c['frame'],c['method']):c for c in timing['cases']}
assert cases['solid','compiled']['z80_tstates']==71575
assert cases['full','ldir']['z80_tstates']/cases['full','compiled']['z80_tstates']>2.5
print(f'Pages article, local links/anchors, {len(manifest)} hashes, archive contents and timing evidence: PASS')

with zipfile.ZipFile(SITE/'downloads/fireplace-sim-v0.9.zip') as z:
    for ext in ['dck','apc']:
        name='Fireplace Sim.'+ext
        assert z.read(name)==(SITE/'examples/fireplace'/name).read_bytes()
with zipfile.ZipFile(SITE/'downloads/picocart-arm-ts2068-simulator-v0.1.zip') as z:
    for name in ['emulator/simulator.py','emulator/simulator.html','tools/setup_simulator.py','emulator/rp2350_runner/Cargo.lock','build/picocart/romemu.elf','build/picocart-client.bin','build/fire-v2.apc']:
        assert z.read(name)==(SITE/'source'/name).read_bytes()
    assert not any('/target/' in n or '__pycache__' in n or n.endswith('.rom') for n in z.namelist())
print('Fireplace release equality and portable ARM/Z80 simulator fixtures: PASS')

with zipfile.ZipFile(SITE/'downloads/Fireplace-Sim-PicoCart-Quickstart.zip') as z:
    for name,source in [('firmware/picocart-runtime-v2.1.uf2','downloads/picocart-runtime-v2.1.uf2'),('PICOCART/Fireplace Sim.dck','examples/fireplace/Fireplace Sim.dck'),('PICOCART/Fireplace Sim.apc','examples/fireplace/Fireplace Sim.apc')]:
        assert z.read(name)==(SITE/source).read_bytes()
print('Quickstart firmware and matching cartridge bundle: PASS')
