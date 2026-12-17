"""Finish the experimental package, gated by artifact-specific passing evidence."""
from pathlib import Path
import hashlib,json,zipfile
from verify_release import verify
root=Path(__file__).resolve().parents[2]
evidence={}
for name in ('native-results','native-sanitized-results','firmware-results','diagnostics-results'):
    record=json.loads((root/f'build/runtime-tests/{name}.json').read_text())
    for path,digest in record['tested_artifacts'].items():
        assert hashlib.sha256((root/path).read_bytes()).hexdigest()==digest,f'stale {name}: {path}'
    evidence[name]=record
assert evidence['native-results']['passed'] and evidence['native-sanitized-results']['asan_ubsan']
assert evidence['firmware-results']['memory_pool_reused_across_modules']
assert evidence['firmware-results']['legacy_frame_hashes']==evidence['firmware-results']['new_frame_hashes']
assert {t['cartridge'] for t in evidence['diagnostics-results']['tests']}=={'MEMTEST','RSCHECK'}
assert all(t['status']=='PASS' and t['returned_to_reset'] for t in evidence['diagnostics-results']['tests'])
files={}
def add(path,name=None):
    path=Path(path);name=name or path.relative_to(root).as_posix()
    assert name not in files,name
    files[name]=path.read_bytes()
for folder in ('runtime/firmware','runtime/boards','runtime/bootstrap','runtime/host',
               'runtime/tests','runtime/tools','include','src','tests','docs',
               'third_party/rocket68','third_party/qlrun','third_party/picoem'):
    for path in sorted((root/folder).rglob('*')):
        if path.is_file() and not any(p in ('__pycache__','target','.git') for p in path.parts):add(path)
for path in sorted((root/'tools').glob('*')):
    if path.is_file() and path.suffix in ('.sh','.py','.ld'):add(path)
for folder in ('runtime/arm_runner','tools/arm_runner'):
    for name in ('Cargo.toml','Cargo.lock','src/main.rs'):add(root/folder/name)
for name in ('README.md','START_HERE.md','BUILD.md','CHANGELOG.md','NOTICES.md',
             'DEPENDENCIES.json','runtime/README.md','runtime/LICENSE','runtime/PICO-SDK-LICENSE.txt','runtime/SOURCE.json'):
    add(root/name)
for path in (root/'runtime').glob('*LICENSE*'):
    if path.relative_to(root).as_posix() not in files:add(path)
for name in ('runtime/romemu.elf','runtime/romemu.bin','runtime-build.json','toolchain.json',
             'ql-probe.elf','ql-probe-v2.2.apc','resource-probe-v2.2.apc','memory-probe-v2.3.apc',
             'diagnostic-client.bin','diagnostic-client.sym','diagnostic-cart.bin','diagnostic-cart.sym'):
    add(root/'build'/name)
add(root/'build/picocart-runtime-v2.3-experimental.uf2','firmware/PicoCart_Runtime_2.3_Experimental.uf2')
for name in ('MEMTEST','RSCHECK'):
    for extension in ('DCK','APC'):
        add(root/f'build/diagnostics/{name}.{extension}',f'cartridges/{name}.{extension}')
        add(root/f'build/diagnostics/{name}.{extension}')
    for extension in ('scr','png'):add(root/f'build/runtime-tests/{name}.{extension}',f'evidence/{name}.{extension}')
for name in ('native-results','native-sanitized-results','firmware-results','diagnostics-results'):
    add(root/f'build/runtime-tests/{name}.json',f'evidence/{name}.json')
    add(root/f'build/runtime-tests/{name}.json')
for name in ('runtime-build.json','toolchain.json'):add(root/'build'/name,'evidence/'+name)
reproduction=json.loads((root/'build/reproduction-results.json').read_text())
assert reproduction['passed']
for name,digest in reproduction['artifacts'].items():
    assert hashlib.sha256(files[name]).hexdigest()==digest,f'reproduction evidence mismatch: {name}'
add(root/'build/reproduction-results.json','evidence/reproduction-results.json')
add(root/'build/reproduction-results.json')
manifest={'version':'2.3-experimental','date':'2026-12-13','native_abi':2,
          'board':'TS2068 PicoCart RP2354B','physical_hardware_tested':False,
          'implemented_interfaces':['SYSTEM v1','MEMORY v1'],
          'files':{name:{'bytes':len(data),'sha256':hashlib.sha256(data).hexdigest()} for name,data in sorted(files.items())}}
files['release-manifest.json']=(json.dumps(manifest,indent=2)+'\n').encode()
files['SHA256SUMS.txt']=(''.join(f'{hashlib.sha256(data).hexdigest()}  {name}\n' for name,data in sorted(files.items()))).encode()
out=root/'build/PicoCart_ACX_2.3_Experimental.zip'
with zipfile.ZipFile(out,'w',zipfile.ZIP_DEFLATED) as archive:
    for name,data in sorted(files.items()):
        info=zipfile.ZipInfo(name,date_time=(2026,12,13,0,0,0));info.compress_type=zipfile.ZIP_DEFLATED
        info.external_attr=0o100644<<16;archive.writestr(info,data)
print(json.dumps(verify(out),indent=2))
digest=hashlib.sha256(out.read_bytes()).hexdigest()
(out.with_suffix('.zip.sha256')).write_text(f'{digest}  {out.name}\n')
print(out.name,out.stat().st_size,'bytes',digest)
