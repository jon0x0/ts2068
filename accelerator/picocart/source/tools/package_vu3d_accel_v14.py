"""Package the v0.14 colour-cache fix and optional direct-colour viewer."""
from pathlib import Path
import hashlib,json,struct,sys,zipfile
from PIL import Image
ROOT=Path(__file__).resolve().parents[1];BUILD=ROOT/'build'
sys.path.insert(0,str(ROOT/'tools'))
from algorithm import validate,fnv
from module_v2 import validate as validate_module

def preview(data,kind):
    im=Image.new('RGB',(512 if kind in ('hires','mode9') else 256,192));p=im.load()
    for y in range(192):
        for x in range(im.width):
            if kind=='mode9':v=data[y*512+x]
            elif kind=='hires':
                at=((y&192)<<5)+((y&7)<<8)+((y&56)<<2)+(x>>4)+((x>>3)&1)*6144
                v=255 if data[at]&(128>>(x&7)) else 0
            else:
                at=((y&192)<<5)+((y&7)<<8)+((y&56)<<2)+(x>>3)
                attr=data[64+6144+at];on=data[64+at]&(128>>(x&7))
                v=data[((attr>>6)&3)*16+((attr&7) if on else 8+((attr>>3)&7))]
            p[x,y]=(((v>>2)&7)*255//7,((v>>5)&7)*255//7,(v&3)*255//3)
    return im.resize((1024,768),Image.Resampling.NEAREST)

def package():
    files={}
    def add(src,dest=None):
        p=ROOT/src;files[dest or p.name]=p.read_bytes()
    dck=(BUILD/'VU-3D-PicoCartAccel.dck').read_bytes();apc=(BUILD/'VU-3D-PicoCartAccel.apc').read_bytes()
    validate(apc,'picocart');validate_module(apc[32:])
    assert dck[:9]==bytes([0,2,2,3,0,2,3,0,3])
    image=bytearray(b'\xff'*65536);at=9
    for bank,descriptor in enumerate(dck[1:9]):
        if descriptor&2:image[bank*8192:(bank+1)*8192]=dck[at:at+8192];at+=8192
    assert at==len(dck)
    binding=fnv(image);binding=((binding^0x30)*16777619)&0xffffffff;binding=((binding^0x20)*16777619)&0xffffffff
    assert struct.unpack_from('<I',apc,20)[0]==binding
    assert hashlib.sha256((ROOT.parent/'cartridges/VU-3D.dck').read_bytes()).hexdigest()=='a0610cab84f05ae3dcbbc70c4134bdd5d2caf83ff0270f3c73071a7f15e6826c'
    files['VU-3D-PicoCartAccel.dck']=dck;files['VU-3D-PicoCartAccel.apc']=apc
    add('docs/VU-3D-PicoCartAccel.md','README.md')
    add('docs/VU-3D-PicoCartAccel-history.md','docs/history-through-v0.12.md')
    add('NOTICE.txt');add('LICENSE','LICENSE-new-source.txt')
    for name,kind,source in [('mode9-window','mode9','vu3d-mode9-window.grb'),('mode9-ports','mode9','vu3d-mode9-ports.grb'),('plain','ecm','vu3d-plain.ecm'),('red','ecm','vu3d-red.ecm'),('hires','hires','vu3d-hires.bin')]:
        path=BUILD/f'VU-3D-PicoCartAccel-v0.14-{name}.png';preview((BUILD/source).read_bytes(),kind).save(path)
        files['previews/'+name+'.png']=path.read_bytes();add('build/'+source,'evidence/'+source)
    sources=['host/vu3d_accel.asm','host/vu3d_gray.asm','host/vu3d_mode9.inc','host/vu3d_controls.asm',
             'modules/vu3d_accel.c','tools/build_vu3d_accel.sh','tools/build_vu3d_accel.py',
             'tools/build_module_v2.sh','tools/module_v2.py','tools/algorithm.py','tools/tapio.py',
             'tools/modules/module_v2.ld','tools/package_vu3d_accel_v14.py',
             'tests/test_vu3d_accel.mjs','tests/test_vu3d_renderer.c','tests/vu3d_desktop_worker.c',
             'tests/test_vu3d_bank_restore.mjs','tests/test_mailbox_packets.c','tests/test_compiled_frame.c',
             'tests/test_module_v2.c','tests/fixtures/vu3d_bridge_v01.asm',
             'firmware/accelerator_v2.h','firmware/accelerator_format.h','firmware/module_v2_format.h',
             'firmware/coprocessor.c','firmware/coprocessor.h','firmware/picocart/coprocessor_cart.c',
             'firmware/picocart/coprocessor_cart.h','firmware/picocart/compiled_frame.inc',
             'references/wu3d/LICENSE.txt','references/wu3d/README.md']
    for name in sources:add(name,'source/'+name)
    add('build/vu3d-current-compiled.inc','source/build/vu3d-current-compiled.inc')
    add('LICENSE','source/LICENSE');add('NOTICE.txt','source/NOTICE.txt')
    reports={}
    for name in ['vu3d-v14-hdmi.json','vu3d-v14-native.json','vu3d-v14-ula.json','vu3d-v14-fallback.json','vu3d-native-entry.su']:
        add('build/'+name,'evidence/'+name)
        if name.endswith('.json'):reports[name]=json.loads((BUILD/name).read_text())
    assert reports['vu3d-v14-hdmi.json']['backend']=='actual ARM + real Z80'
    assert reports['vu3d-v14-hdmi.json']['visited']==[0,1,2,3,0]
    assert reports['vu3d-v14-native.json']['visited']==[3,1,3]
    assert reports['vu3d-v14-native.json']['nativeRegisterWrites']==0
    files['validation.json']=json.dumps(dict(version='0.14',hardware_fix_confirmed=False,
        module_bytes=len(apc),module_ram_bytes=struct.unpack_from('<I',apc,44)[0],
        standard_ecm=True,standard_ecm_without_ula=True,video_cycle=['ECM STD','ECM ULA+','highres','Mode 9'],mode9_routes=['HDMI window','pixel ports'],
        continuous_cursor_rotation=True,debounced_camera_steps=[4,1],
        current_compiler_sha256=hashlib.sha256((BUILD/'vu3d-current-compiled.inc').read_bytes()).hexdigest(),
        matching_pair=True,generic_runtime_unchanged=True),indent=2).encode()
    files['INSTALL.txt']=b'''Replace both VU-3D-PicoCartAccel.dck and .apc together.
Use the existing general-purpose runtime: no application-specific UF2.
CPU Fast v2.10 supports the optional Mode 9 raw output. Earlier v2.1 supports
ECM/native highres. No older firmware is bundled for accidental downgrade.

Enhanced viewer: V cycles video modes; B toggles Gouraud; C cycles colours.
Hold 5/6/7/8 for continuous rotation, Shift for fine rotation.
M/R and N/F take one small fixed step per press (4, or 1 with Shift).
Q returns to Picture. Original Picture V still selects Gouraud.

Mode 9 needs compatible PicoVideo HDMI/OpenSpand or VGA video firmware.
See README.md for the supported-register probes, fallbacks and build guide.
Software checks pass; please confirm the reported glitch fix on your hardware.
'''
    files['SHA256SUMS.txt']=''.join(hashlib.sha256(data).hexdigest()+'  '+name+'\n' for name,data in sorted(files.items())).encode()
    out=BUILD/'VU-3D-PicoCartAccel-v0.14.zip'
    with zipfile.ZipFile(out,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
        for name,data in sorted(files.items()):
            entry=zipfile.ZipInfo(name,(2026,12,20,0,0,0));entry.compress_type=zipfile.ZIP_DEFLATED;entry.external_attr=0o644<<16;z.writestr(entry,data)
    with zipfile.ZipFile(out) as z:
        assert z.testzip() is None
        for name,data in files.items():assert z.read(name)==data
    out.with_suffix('.zip.sha256').write_bytes((hashlib.sha256(out.read_bytes()).hexdigest()+'  '+out.name+'\n').encode())
    print(out,len(files),'verified files;',out.stat().st_size,'bytes')

if __name__=='__main__':package()
