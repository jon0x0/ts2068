"""Refresh bundled build/test inputs from the local, read-only reference tree.
Not needed to build an extracted release. Does not download or modify sources.
"""
from pathlib import Path
import hashlib,json,shutil,subprocess
root=Path(__file__).resolve().parents[1]
upstream=root.parent.parent/'megabank'
def copy(source,destination):
    destination.parent.mkdir(parents=True,exist_ok=True)
    if source.is_dir():shutil.copytree(source,destination,dirs_exist_ok=True)
    else:shutil.copy2(source,destination)
fixtures=root/'runtime/tests/fixtures/v2.1'
for name in ('pattern-v2.apc','terrain-v2.apc','terrain-detail-v2.apc','fire-v2.apc','vu3d-native.apc'):
    copy(upstream/'build'/name,fixtures/name)
for suffix in ('bin','elf'):
    copy(upstream/f'build/picocart/romemu.{suffix}',fixtures/f'romemu.{suffix}')
copy(upstream/'build/picocart-runtime-v2.1.uf2',fixtures/'picocart-runtime-v2.1.uf2')
for name in ('pattern_v2.c','flight_mesh_fast.c','flight_mesh.c','fire_v2.c','vu3d_accel.c','module_v2_support.c'):
    copy(upstream/'modules'/name,fixtures/'source/modules'/name)
copy(upstream/'modules/terrain_flight',fixtures/'source/modules/terrain_flight')
copy(upstream/'firmware',fixtures/'source/firmware')
copy(upstream/'references/wu3d/LICENSE.txt',fixtures/'source/WU3D-LICENSE.txt')
copy(upstream/'LICENSE',fixtures/'LICENSE')
picoem=upstream/'third_party/picoem'
for name in ('bootrom-combined.bin','bootrom-combined.bin.sha256'):
    copy(picoem/'roms/rp2350'/name,root/'third_party/picoem/roms/rp2350'/name)
notice=(picoem/'NOTICE').read_text()
section=notice[notice.index('Raspberry Pi RP2350 Bootrom'):notice.index('Raspberry Pi RP2040 B2 Bootrom')]
(root/'third_party/picoem/BOOTROM-NOTICE.txt').write_text(section)
copy(upstream/'pico-sdk/LICENSE.TXT',root/'runtime/PICO-SDK-LICENSE.txt')
copy(upstream/'picocart-reference/firmware/picocart/LICENSE' if (upstream/'picocart-reference/firmware/picocart/LICENSE').exists() else root/'runtime/firmware/picocart/LICENSE',root/'runtime/boards/LICENSE')
manifest={
 'pico_sdk':{'url':'https://github.com/raspberrypi/pico-sdk','revision':'a1438dff1d38bd9c65dbd693f0e5db4b9ae91779','bundled':False},
 'picoem':{'url':'https://github.com/0x4D44/picoem','revision':'8e20a82e64ef0a416e21af20edd964138ecd41be','bundled_crates':['picoem-common','rp2350-emu'],'local_changes':['execute_fpu.rs','execute_thumb32.rs'],'workspace':'minimal two-crate manifest'},
 'z80_test_engine':{'url':'https://github.com/josef-jelinek/TSRun','revision':'3cfca24b184ebe6106f8e88f9edd94a660dfc68d','file':'z80.js','sha256':hashlib.sha256((root/'third_party/z80/z80.js').read_bytes()).hexdigest(),'bundled_in_release':False},
 'bootstrap_sha256':hashlib.sha256((root/'runtime/bootstrap/COPROC.DCK').read_bytes()).hexdigest(),
 'fixtures':{}
}
for path in fixtures.glob('*'):
    if path.is_file():manifest['fixtures'][path.name]=hashlib.sha256(path.read_bytes()).hexdigest()
(root/'DEPENDENCIES.json').write_text(json.dumps(manifest,indent=2)+'\n')
print('Bundled board/bootstrap, baseline fixtures/sources, emulator and licence notices recorded')
