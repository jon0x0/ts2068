"""Package the experimental build and its exact review evidence; no device writes."""
from pathlib import Path
import hashlib,json,zipfile
root=Path(__file__).resolve().parents[2]
evidence=json.loads((root/'build/runtime-tests/firmware-results.json').read_text())
assert evidence['ql_loaded_through_mailbox'] and evidence['compiled_push_matches_v2_1']
assert evidence['legacy_frame_hashes']==evidence['new_frame_hashes']
assert evidence['memory_pool_reused_across_modules']
files=[]
for folder in ('runtime/firmware','runtime/tests','runtime/tools','include'):
    files.extend(p for p in (root/folder).rglob('*') if p.is_file() and '__pycache__' not in p.parts)
for folder in ('src','tests','third_party/rocket68','third_party/qlrun'):
    files.extend(p for p in (root/folder).rglob('*') if p.is_file() and '__pycache__' not in p.parts)
files.extend((root/'tools').glob('*.sh'));files.extend((root/'tools').glob('*.py'))
files.extend(root/p for p in ('tools/module_v2.ld','runtime/arm_runner/Cargo.toml',
    'runtime/arm_runner/Cargo.lock','runtime/arm_runner/src/main.rs',
    'tools/arm_runner/Cargo.toml','tools/arm_runner/Cargo.lock','tools/arm_runner/src/main.rs',
    'README.md','docs/protocol.md','docs/williams-modes-draft.json'))
files.extend(root/p for p in ('runtime/README.md','runtime/LICENSE','runtime/SOURCE.json',
    'docs/accelerator-api-vnext.md','docs/video-firmware-requirements.md','docs/module-memory.md',
    'build/runtime-build.json','build/runtime-tests/firmware-results.json',
    'build/picocart-runtime-v2.3-experimental.uf2','build/ql-probe-v2.2.apc',
    'build/resource-probe-v2.2.apc','build/memory-probe-v2.3.apc'))
out=root/'build/picocart-runtime-v2.3-review.zip'
with zipfile.ZipFile(out,'w',zipfile.ZIP_DEFLATED) as archive:
    hashes=[]
    for path in sorted(set(files)):
        data=path.read_bytes();name=path.relative_to(root).as_posix()
        info=zipfile.ZipInfo(name,date_time=(2026,12,13,0,0,0));info.compress_type=zipfile.ZIP_DEFLATED
        archive.writestr(info,data);hashes.append(f'{hashlib.sha256(data).hexdigest()}  {name}')
    archive.writestr('SHA256SUMS.txt','\n'.join(hashes)+'\n')
with zipfile.ZipFile(out) as archive:
    assert archive.testzip() is None
print(out.name,out.stat().st_size,'bytes',hashlib.sha256(out.read_bytes()).hexdigest())
