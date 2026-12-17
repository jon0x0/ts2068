"""Package only named install/source inputs, never private ROMs or caches."""
from pathlib import Path
import hashlib,json,zipfile
root=Path(__file__).resolve().parents[1]
dist=root/'dist';dist.mkdir(exist_ok=True)
sizes=json.loads((root/'build/sizes.json').read_text())
for name in ['C64.DCK','C64.APC','C64CORE.DAT']:
    b=(root/'build'/name).read_bytes()
    assert hashlib.sha256(b).hexdigest()==sizes[name]['sha256']
paths=['README.md','START_HERE.md','NOTICES.md','LICENSE','MIT-LICENSE','build/sizes.json','build/C64.DCK','build/C64.APC','build/c64_palette.bin']
paths.append('build/C64CORE.DAT')
for suffix in ['DCK','APC']:
    p=root/'build/video7'/('C64V7.'+suffix)
    if p.exists():paths.append(str(p.relative_to(root)).replace('\\','/'))
for name in ['C64AY.DCK','C64AY.APC','C64/AYTEST.PRG']:
    p=root/'build/ay'/name
    if p.exists():paths.append(str(p.relative_to(root)).replace('\\','/'))
for folder in ['include','src','tools','video','tests','client','docs','firmware']:
    paths += [str(p.relative_to(root)).replace('\\','/') for p in (root/folder).rglob('*') if p.is_file() and '__pycache__' not in p.parts and p.suffix!='.pyc' and p.name!='client.asm']
for name in ['chips_common','m6502','m6526','m6569','m6581','kbd','mem','clk']:
    paths.append('third_party/chips/chips/'+name+'.h')
paths.append('third_party/chips/systems/c64.h')
for name in ['CPUC64.h','CPUC64.cpp','CPU_emulline.h','VIC.h','VIC.cpp','CIA.h','CIA.cpp','SID.h','SID_wave_tables.h','sid_env.h','sid_osc.h','Version.h','rp2350/SID_rp2350.cpp']:
    paths.append('third_party/frank-c64/src/'+name)
paths.append('third_party/frank-c64/LICENSE')
archive=dist/'C64Emu2068-experimental.zip'
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED) as z:
    for name in sorted(set(paths)):
        dest='C64/C64CORE.DAT' if name=='build/C64CORE.DAT' else name[6:] if name.startswith('build/C64.') else name[13:] if name.startswith('build/video7/C64V7.') else name[9:] if name.startswith('build/ay/') else name
        z.write(root/name,dest)
    for profile in ['none','legacy','legacy-zero','modern']:
        p=root/'build'/f'cartridge-{profile}.json'
        if p.exists():
            evidence=json.loads(p.read_text())
            # Include only evidence explicitly bound to the release binaries.
            if evidence.get('artifacts')=={n:sizes[n]['sha256'] for n in ['C64.DCK','C64.APC','C64CORE.DAT']}:
                z.write(p,'evidence/'+p.name)
    diagnostic=root/'build/cartridge-legacy-zero-v7.json'
    if diagnostic.exists():
        expected={n:hashlib.sha256((root/'build/video7'/n).read_bytes()).hexdigest() for n in ['C64V7.DCK','C64V7.APC']}
        expected['C64CORE.DAT']=sizes['C64CORE.DAT']['sha256']
        if json.loads(diagnostic.read_text()).get('artifacts')==expected:z.write(diagnostic,'evidence/'+diagnostic.name)
    for p in (root/'build').glob('cartridge-*-ay*.json'):
        expected={n:hashlib.sha256((root/'build/ay'/n).read_bytes()).hexdigest() for n in ['C64AY.DCK','C64AY.APC']}
        expected['C64CORE.DAT']=sizes['C64CORE.DAT']['sha256']
        if json.loads(p.read_text()).get('artifacts')==expected:z.write(p,'evidence/'+p.name)
    z.writestr('DEPENDENCIES.json',json.dumps({'frank-c64':{'url':'https://github.com/rh1tech/frank-c64','revision':'6ac2537a5864a74cb16d1efd455e163aff1c2151','license':'GPL-2.0-or-later'},'chips':{'url':'https://github.com/floooh/chips','revision':'7ef8776f637a6424ac615da64de6b968b06de791','license':'zlib/libpng','use':'keyboard utility only'},'research_only':{'PicoVideo':'fe66d3544ef21c3e644339e4d798a5338a121e80'}},indent=2)+'\n')
checksum=hashlib.sha256(archive.read_bytes()).hexdigest()
checksums=checksum+'  '+archive.name+'\n'
if (root/'build/ay/C64AY.DCK').exists():
    assert (root/'build/ay/C64AY.APC').read_bytes()==(root/'build/C64.APC').read_bytes()
    ay_archive=dist/'C64AY-PicoCart.zip'
    with zipfile.ZipFile(ay_archive,'w',zipfile.ZIP_DEFLATED) as z:
        for source,dest in [('build/ay/C64AY.DCK','C64AY.DCK'),('build/ay/C64AY.APC','C64AY.APC'),('build/C64CORE.DAT','C64/C64CORE.DAT'),('build/ay/C64/AYTEST.PRG','C64/AYTEST.PRG')]:
            z.write(root/source,dest)
    checksums+=hashlib.sha256(ay_archive.read_bytes()).hexdigest()+'  '+ay_archive.name+'\n'
(dist/'SHA256SUMS.txt').write_text(checksums)
print(archive,archive.stat().st_size,'bytes')
