"""Package the tested VU-3D build, comparison and reproducible evidence."""
from pathlib import Path
from statistics import median
import hashlib,json,sys,zipfile
from PIL import Image,ImageDraw,ImageFont
ROOT=Path(__file__).resolve().parents[1]
BUILD=ROOT/'build'
sys.path.insert(0,str(ROOT/'tools'))
from algorithm import validate,fnv

def screen(path):
    data=Path(path).read_bytes();im=Image.new('RGB',(256,192));pixels=im.load()
    for y in range(192):
        for x in range(256):
            on=data[0x4000+((y&192)<<5)+((y&7)<<8)+((y&56)<<2)+(x>>3)]&(128>>(x&7))
            attr=data[0x5800+(y//8)*32+x//8]
            colour=attr&7 if on else (attr>>3)&7
            level=255 if attr&64 else 215
            pixels[x,y]=(level if colour&2 else 0,level if colour&4 else 0,level if colour&1 else 0)
    return im

def gray_screen(path):
    data=Path(path).read_bytes();assert len(data)==64+12288
    palette=data[:64];im=Image.new('RGB',(256,192));p=im.load()
    for y in range(192):
        for x in range(256):
            at=((y&192)<<5)+((y&7)<<8)+((y&56)<<2)+(x>>3)
            attr=data[64+6144+at];on=data[64+at]&(128>>(x&7))
            index=((attr>>6)&3)*16+((attr&7) if on else 8+((attr>>3)&7))
            v=palette[index];p[x,y]=(((v>>2)&7)*255//7,((v>>5)&7)*255//7,(v&3)*255//3)
    return im

def hires_screen(path):
    data=Path(path).read_bytes();assert len(data)==12288
    im=Image.new('RGB',(512,192));p=im.load()
    for y in range(192):
        for x in range(512):
            at=((y&192)<<5)+((y&7)<<8)+((y&56)<<2)+(x>>4)+((x>>3)&1)*6144
            v=255 if data[at]&(128>>(x&7)) else 0
            p[x,y]=(v,v,v)
    return im

def package():
    baseline=json.loads((BUILD/'vu3d-benchmark-baseline.json').read_text())
    optimized=json.loads((BUILD/'vu3d-benchmark-optimized.json').read_text())
    assert len(optimized)==6 and all(x['changed_bits']==0 for x in optimized)
    old_views=json.loads((BUILD/'vu3d-view-profile-baseline.json').read_text())
    new_views=json.loads((BUILD/'vu3d-view-profile.json').read_text())
    rotation=[]
    for group in ['gray4','color8','hires']:
        old=next(x for x in baseline if x['name']==group+'-smooth')
        new=next(x for x in optimized if x['name']==group+'-smooth')
        before_z80=median(x['z80_tstates'] for x in old_views if x['group']==group and x['smooth'])/3528
        after_z80=median(x['z80_tstates'] for x in new_views if x['group']==group and x['smooth'] and x['cached_controls'])/3528
        before=old['render_compile_ms']+before_z80;after=new['render_compile_ms']+after_z80
        rotation.append(dict(mode=group,estimated_frame_before_ms=before,estimated_frame_after_ms=after,estimated_speedup=before/after,
                             arm_before_ms=old['render_compile_ms'],arm_after_ms=new['render_compile_ms'],z80_before_ms=before_z80,z80_cached_after_ms=after_z80))
    (BUILD/'vu3d-rotation-performance.json').write_text(json.dumps({'status':'cycle-model estimates; physical hardware unmeasured','six_identical_viewports':True,'smooth_views':rotation},indent=2))
    original=json.loads((BUILD/'vu3d-original-timing.json').read_text())
    accelerated=json.loads((BUILD/'vu3d-accel-timing.json').read_text())
    native_wire=next(x for x in accelerated if x['mode']==0)
    native_shade=next(x for x in accelerated if x['mode']==2)
    live_wire=[x['modeled_ms'] for x in accelerated if x['mode']==0 and x['input_calls']<=3]
    old_wire=next(x for x in original if x['kind']=='wire')
    old_shade=next(x for x in original if x['kind']=='picture')
    summary={'status':'emulator verified; physical hardware untested',
             'z80_hz':3528000,'rp2350_hz':150000000,
             'wire':{'original_ms':old_wire['ms'],'accelerated_ms':native_wire['modeled_ms'],'estimated_speedup':old_wire['ms']/native_wire['modeled_ms']},
             'shade':{'original_ms':old_shade['ms'],'accelerated_ms':native_shade['modeled_ms'],'estimated_speedup':old_shade['ms']/native_shade['modeled_ms']},
             'cached_wire_ms':live_wire,
             'limitations':['Physical bus service, contention, USB and core scheduling latency unmeasured','Native rasterizer differs from original; application-operation comparison','Device file/printer I/O untested; file gateway boundary tested','512-pixel mode requires compatible detected video hardware; physical validation pending']}
    (BUILD/'vu3d-performance.json').write_text(json.dumps(summary,indent=2)+'\n')
    font_path=Path('C:/Windows/Fonts/consola.ttf')
    font=ImageFont.truetype(str(font_path),18) if font_path.exists() else ImageFont.load_default()
    preview=Image.new('RGB',(1024,840),'#111827');draw=ImageDraw.Draw(preview)
    panels=[('Original wireframe: 1,850 ms','vu3d-original-wire.ram'),
            (f"PicoCart wireframe: {native_wire['modeled_ms']:.1f} ms (model)",f"vu3d-accel-{native_wire['render']}.ram"),
            ('Original shading: 34,005 ms','vu3d-original-picture.ram'),
            (f"PicoCart shading: {native_shade['modeled_ms']:.1f} ms (model)",f"vu3d-accel-{native_shade['render']}.ram")]
    for i,(label,name) in enumerate(panels):
        x=(i%2)*512;y=(i//2)*420
        draw.text((x+8,y+6),label,font=font,fill='#f9fafb')
        preview.paste(screen(BUILD/name).resize((512,384),Image.Resampling.NEAREST),(x,y+32))
    preview_path=BUILD/'VU-3D-PicoCartAccel-comparison.png';preview.save(preview_path)
    gallery=Image.new('RGB',(1152,628),'#111827');gd=ImageDraw.Draw(gallery)
    for mode,label in enumerate(['Wireframe','Hidden lines','Bayer 65 levels','Pattern 9 tiles','Shaded + edges']):
        sample=next(x for x in accelerated if x['mode']==mode)
        x=(mode%3)*384;y=(mode//3)*314
        gd.text((x+6,y+3),label,font=font,fill='#f9fafb')
        gallery.paste(screen(BUILD/f"vu3d-live-mode-{mode}.ram").resize((384,288),Image.Resampling.NEAREST),(x,y+26))
    gallery_path=BUILD/'VU-3D-PicoCartAccel-modes.png';gallery.save(gallery_path)
    gray=gray_screen(BUILD/'vu3d-gray.ecm')
    gd.text((774,317),'ULA+ ECM four grays',font=font,fill='#f9fafb')
    gallery.paste(gray.resize((384,288),Image.Resampling.NEAREST),(768,340));gallery.save(gallery_path)
    gray_path=BUILD/'VU-3D-PicoCartAccel-gray.png';gray.resize((768,576),Image.Resampling.NEAREST).save(gray_path)
    hires_path=BUILD/'VU-3D-PicoCartAccel-hires.png';hires_screen(BUILD/'vu3d-hires.bin').resize((1024,768),Image.Resampling.NEAREST).save(hires_path)
    ramps={name:gray_screen(BUILD/f'vu3d-{name}.ecm') for name in ['green','red']}
    for name,im in ramps.items():im.resize((768,576),Image.Resampling.NEAREST).save(BUILD/f'VU-3D-PicoCartAccel-{name}.png')
    colour_path=BUILD/'VU-3D-PicoCartAccel-colour.png';screen(BUILD/'vu3d-colour.ram').resize((768,576),Image.Resampling.NEAREST).save(colour_path)
    gouraud_path=BUILD/'VU-3D-PicoCartAccel-gouraud.png';screen(BUILD/'vu3d-live-mode-9.ram').resize((768,576),Image.Resampling.NEAREST).save(gouraud_path)
    features=Image.new('RGB',(1152,314),'#111827');fd=ImageDraw.Draw(features)
    for i,(label,im) in enumerate([
        ('ECM antialiased wireframe',gray_screen(BUILD/'vu3d-wire-aa.ecm')),
        ('Gouraud smooth shading',gray_screen(BUILD/'vu3d-smooth.ecm')),
        ('512-pixel graphics + 64col text',hires_screen(BUILD/'vu3d-hires.bin'))]):
        fd.text((i*384+6,3),label,font=font,fill='#f9fafb')
        features.paste(im.resize((384,288),Image.Resampling.NEAREST),(i*384,26))
    feature_path=BUILD/'VU-3D-PicoCartAccel-features.png';features.save(feature_path)
    custom_path=BUILD/'VU-3D-PicoCartAccel-custom.png';gray_screen(BUILD/'vu3d-custom.ecm').resize((768,576),Image.Resampling.NEAREST).save(custom_path)

    apc=(BUILD/'VU-3D-PicoCartAccel.apc').read_bytes();validate(apc,'picocart')
    dck=(BUILD/'VU-3D-PicoCartAccel.dck').read_bytes();assert dck[:9]==bytes([0,2,2,2,0,2,3,0,3])
    image=bytearray(b'\xff'*65536);p=9
    for i,d in enumerate(dck[1:9]):
        if d&2:image[i*8192:(i+1)*8192]=dck[p:p+8192];p+=8192
    binding=fnv(image);binding=((binding^0x30)*16777619)&0xffffffff;binding=((binding^0x20)*16777619)&0xffffffff
    assert int.from_bytes(apc[20:24],'little')==binding
    assert b'VU-3D' not in (BUILD/'picocart/romemu.bin').read_bytes(),'Application leaked into generic firmware'
    files={
        'VU-3D-PicoCartAccel.dck':dck,'VU-3D-PicoCartAccel.apc':apc,
        'picocart-runtime-v2.1.uf2':(BUILD/'picocart-runtime-v2.1.uf2').read_bytes(),
        'README.md':(ROOT/'docs/VU-3D-PicoCartAccel.md').read_bytes(),
        'comparison.png':preview_path.read_bytes(),
        'modes.png':gallery_path.read_bytes(),
        'gray.png':gray_path.read_bytes(),
        'hires.png':hires_path.read_bytes(),
        'green.png':(BUILD/'VU-3D-PicoCartAccel-green.png').read_bytes(),
        'red.png':(BUILD/'VU-3D-PicoCartAccel-red.png').read_bytes(),
        'colour.png':colour_path.read_bytes(),
        'gouraud.png':gouraud_path.read_bytes(),
        'features.png':feature_path.read_bytes(),
        'custom.png':custom_path.read_bytes(),
        'NOTICE.txt':(ROOT/'NOTICE.txt').read_bytes(),
        'LICENSE-new-source.txt':(ROOT/'LICENSE').read_bytes(),
        'references/wu3d/LICENSE.txt':(ROOT/'references/wu3d/LICENSE.txt').read_bytes(),
        'references/wu3d/README.md':(ROOT/'references/wu3d/README.md').read_bytes(),
    }
    for name in ['vu3d-accel-timing.json','vu3d-desktop-stress.json','vu3d-original-timing.json','vu3d-performance.json','vu3d-native-entry.su',
                 'vu3d-gray-report.json','vu3d-gray-desktop.json','vu3d-gray-unknown-mode.json','vu3d-gray-rejected-mode.json','vu3d-gray-failed-request.json','vu3d-gray.ecm','vu3d-hires.bin','vu3d-hires-rejected.json','vu3d-green.ecm','vu3d-red.ecm','vu3d-colour-report.json','vu3d-colour.ram','vu3d-print-report.json','vu3d-wire-aa.ecm','vu3d-smooth.ecm','vu3d-custom.ecm','vu3d-all-tints.json']:
        files['evidence/'+name]=(BUILD/name).read_bytes()
    for name in ['vu3d-benchmark-baseline.json','vu3d-benchmark-optimized.json','vu3d-view-profile-baseline.json','vu3d-view-profile.json','vu3d-rotation-performance.json','vu3d-baseline.apc','vu3d-fallback-absent.json','vu3d-fallback-unknown.json','vu3d-fallback-rejected.json','vu3d-gouraud-normal.json','vu3d-gouraud-ecm.json','vu3d-gouraud-unknown.json']:
        files['evidence/'+name]=(BUILD/name).read_bytes()
    for group in ['gray4','color8','hires']:
        files[f'evidence/vu3d-profile-{group}.model']=(BUILD/f'vu3d-profile-{group}.model').read_bytes()
        for style in ['flat','smooth']:
            for tag in ['baseline','optimized']:
                name=f'vu3d-bench-{tag}-{group}-{style}.raw';files['evidence/'+name]=(BUILD/name).read_bytes()
    for name in ['host/vu3d_accel.asm','host/vu3d_gray.asm','host/vu3d_controls.asm','modules/vu3d_accel.c','tools/build_vu3d_accel.py',
                 'tools/build_vu3d_accel.sh','tools/build_module_v2.sh','tools/package_vu3d_accel.py',
                 'firmware/coprocessor.c','firmware/picocart/coprocessor_cart.c',
                 'firmware/picocart/compiled_frame.inc','tests/test_vu3d_accel.mjs',
                 'tests/test_vu3d_renderer.c','tests/test_mailbox_packets.c',
                 'tests/test_vu3d_bank_restore.mjs','tests/vu3d_desktop_worker.c',
                 'tests/fixtures/vu3d_bridge_v01.asm',
                 'tests/benchmark_vu3d_original.mjs','emulator/rp2350_runner/src/main.rs']:
        files['source/'+name]=(ROOT/name).read_bytes()
    files['source/tests/benchmark_vu3d_views.mjs']=(ROOT/'tests/benchmark_vu3d_views.mjs').read_bytes()
    files['SHA256SUMS.txt']=''.join(f'{hashlib.sha256(b).hexdigest()}  {name}\n' for name,b in sorted(files.items())).encode()
    archive=BUILD/'VU-3D-PicoCartAccel-v0.12.zip'
    with zipfile.ZipFile(archive,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=9) as z:
        for name,b in sorted(files.items()):
            info=zipfile.ZipInfo(name,(2026,12,8,0,0,0));info.compress_type=zipfile.ZIP_DEFLATED;info.external_attr=0o644<<16
            z.writestr(info,b)
    with zipfile.ZipFile(archive) as z:
        assert z.testzip() is None
        for name,b in files.items():assert z.read(name)==b
    archive.with_suffix('.zip.sha256').write_text(hashlib.sha256(archive.read_bytes()).hexdigest()+'  '+archive.name+'\n')
    print(archive,archive.stat().st_size,'bytes;',len(files),'verified files')
    print(json.dumps(summary,indent=2))

if __name__=='__main__':package()
