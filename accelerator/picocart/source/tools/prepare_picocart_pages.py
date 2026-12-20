"""Assemble a GitHub Pages subtree and checked firmware/example/source downloads."""
from pathlib import Path
import hashlib, html, json, re, shutil, struct, subprocess, sys, zipfile

ROOT=Path(__file__).resolve().parents[1]
BUILD=ROOT/'build'
OUT=BUILD/'picocart-pages'
SITE=OUT/'accelerator/picocart'
sys.path.insert(0,str(ROOT/'tools'))
from algorithm import validate, dck_hash
from module_v2 import validate as validate_module

def put(path,data):
    path.parent.mkdir(parents=True,exist_ok=True)
    path.write_bytes(data.encode() if isinstance(data,str) else data)

def archive(path,files):
    files=dict(files)
    files['SHA256SUMS.txt']=''.join(hashlib.sha256(v).hexdigest()+'  '+k+'\n' for k,v in sorted(files.items())).encode()
    path.parent.mkdir(parents=True,exist_ok=True)
    with zipfile.ZipFile(path,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
        for name,data in sorted(files.items()):
            entry=zipfile.ZipInfo(name,(2026,12,9,0,0,0));entry.compress_type=zipfile.ZIP_DEFLATED
            entry.external_attr=(0o755 if name.endswith('.sh') else 0o644)<<16
            z.writestr(entry,data)
    with zipfile.ZipFile(path) as z:
        assert z.testzip() is None
        for name,data in files.items():assert z.read(name)==data

def inline(s):
    tokens=[]
    def token(v):tokens.append(v);return f'\x00{len(tokens)-1}\x00'
    s=re.sub(r'`([^`]+)`',lambda m:token('<code>'+html.escape(m[1])+'</code>'),s)
    s=re.sub(r'\[([^\]]+)\]\(([^)]+)\)',lambda m:token('<a href="'+html.escape(m[2],quote=True)+'">'+html.escape(m[1])+'</a>'),s)
    s=html.escape(s)
    s=re.sub(r'\*\*([^*]+)\*\*',r'<strong>\1</strong>',s)
    return re.sub('\x00(\d+)\x00',lambda m:tokens[int(m[1])],s)

def markdown(text):
    lines=text.splitlines();out=[];i=0
    while i<len(lines):
        line=lines[i]
        if not line.strip():i+=1;continue
        if line.startswith('```'):
            i+=1;code=[]
            while i<len(lines) and not lines[i].startswith('```'):code.append(lines[i]);i+=1
            out.append('<pre><code>'+html.escape('\n'.join(code))+'</code></pre>');i+=1
        elif line.startswith('#'):
            m=re.match(r'^(#{1,6}) (.*)',line);level=len(m[1]);label=m[2]
            ident=re.sub('[^a-z0-9]+','-',label.lower()).strip('-')
            out.append(f'<h{level} id="{ident}">{inline(label)}</h{level}>');i+=1
        elif line.startswith('|'):
            rows=[]
            while i<len(lines) and lines[i].startswith('|'):
                row=[x.strip() for x in lines[i].strip('|').split('|')]
                if not all(re.fullmatch(r':?-+:?',x) for x in row):rows.append(row)
                i+=1
            body='<thead><tr>'+''.join('<th scope="col">'+inline(c)+'</th>' for c in rows[0])+'</tr></thead><tbody>'
            body+=''.join('<tr>'+''.join('<td>'+inline(c)+'</td>' for c in row)+'</tr>' for row in rows[1:])
            out.append('<div class="table-scroll"><table>'+body+'</tbody></table></div>')
        elif re.match(r'^\d+\. ',line):
            items=[]
            while i<len(lines) and re.match(r'^\d+\. ',lines[i]):
                items.append('<li>'+inline(re.sub(r'^\d+\. ','',lines[i]))+'</li>');i+=1
            out.append('<ol>'+''.join(items)+'</ol>')
        elif line.startswith('- '):
            items=[]
            while i<len(lines) and lines[i].startswith('- '):
                items.append('<li>'+inline(lines[i][2:])+'</li>');i+=1
            out.append('<ul>'+''.join(items)+'</ul>')
        else:
            para=[line];i+=1
            while i<len(lines) and lines[i].strip() and not lines[i].startswith(('#','|','```')):para.append(lines[i]);i+=1
            out.append('<p>'+inline(' '.join(para))+'</p>')
    return '\n'.join(out)

STYLE='''*{box-sizing:border-box}html{color-scheme:dark;scroll-behavior:smooth}body{margin:0;background:#10151c;color:#edf2f8;font:17px/1.75 system-ui,sans-serif}main{max-width:1060px;margin:auto;padding:36px 24px 70px}a{color:#8de0ed;text-underline-offset:4px}a:hover{color:white}nav,.links{display:flex;flex-wrap:wrap;gap:12px 24px}nav{font-size:14px;margin-bottom:28px}h1{font-size:clamp(34px,6vw,57px);line-height:1.12;letter-spacing:-.035em}h2{font-size:28px;line-height:1.25;margin-top:48px}h3{font-size:22px;line-height:1.3}p,li{color:#c5d0df}article{max-width:850px}article h1{font-size:clamp(30px,5vw,46px)}.eyebrow{font-size:12px;letter-spacing:.16em;text-transform:uppercase}.notice{padding:16px 20px;border-left:4px solid #eab86e;background:#28251f}.cards{display:grid;grid-template-columns:repeat(auto-fit,minmax(270px,1fr));gap:20px}.card{padding:22px;background:#1a222d;border:1px solid #334354;border-radius:10px}.card h3{margin-top:0}.card p{font-size:15px}.download{font-weight:700}figure{margin:28px 0}img{max-width:100%;height:auto;border:1px solid #334354}figcaption{font-size:14px;color:#aab9cd}code{font: .9em ui-monospace,monospace;overflow-wrap:anywhere}pre{padding:18px;background:#080d13;overflow:auto}pre code{overflow-wrap:normal}.table-scroll{overflow-x:auto}table{border-collapse:collapse;width:100%;font-size:15px}th,td{padding:12px;border-bottom:1px solid #334354;text-align:left;vertical-align:top}th{color:#8de0ed}footer{margin-top:50px;border-top:1px solid #334354;padding-top:20px;font-size:14px}section,article{scroll-margin-top:20px}@media(max-width:500px){main{padding:24px 16px}body{font-size:16px}td,th{padding:9px}}'''

def page(title,body):
    return '<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><meta name="description" content="Loadable ARM modules, generated PUSH transfers and graphics acceleration for the Timex Sinclair 2068."><title>'+html.escape(title)+' · TS2068</title><style>'+STYLE+'</style></head><body><main><nav><a href="../../">TS2068 projects</a><a href="./">PicoCart accelerator</a><a href="./#downloads">Downloads</a><a href="./#article">Article</a><a href="simulator.html">ARM+TS2068 AI in-browser development emulator</a><a href="build.html">Build guide</a><a href="programming.html">Programming guide</a></nav>'+body+'<footer>Experimental accelerator runtime v2.1 · 12 December 2026 · <a href="https://github.com/jon0x0/ts2068/tree/main/accelerator/picocart">Source on GitHub</a><p>Projects retain their own attribution and licensing. Emulator timings are not physical board measurements.</p></footer></main></body></html>\n'

def prepare():
    SITE.mkdir(parents=True,exist_ok=True)
    put(SITE/'.gitattributes','* -text\n') # Preserve checksummed bytes on Windows checkouts.
    sources={}
    for folder in ['firmware','host','modules','tools','tests']:
        for p in sorted((ROOT/folder).rglob('*')):
            if p.is_file() and '__pycache__' not in p.parts:
                sources[p.relative_to(ROOT).as_posix()]=p.read_bytes()
    for name in ['LICENSE','NOTICE.txt','docs/picocart-source-build.md','docs/picocart-acceleration-article.md','docs/accelerator-v2.md','docs/accelerator-format.md','docs/accelerator-scheme.md','docs/accelerator-examples.md','docs/VU-3D-PicoCartAccel.md','references/wu3d/LICENSE.txt','references/wu3d/README.md','picocart-reference/firmware/boards/picocart.h','picocart-reference/firmware/LICENSE','upstream/firmware/bringup/pico_sdk_import.cmake','upstream/firmware/bringup/boards/megabank.h']:
        sources[name]=(ROOT/name).read_bytes()
    sources['README.md']=(ROOT/'docs/picocart-source-build.md').read_bytes()
    sources['build/COPROC.DCK']=(BUILD/'COPROC.DCK').read_bytes()
    sources['licenses/pico-sdk.txt']=(ROOT/'pico-sdk/LICENSE.TXT').read_bytes()
    sources['licenses/tinyusb.txt']=(ROOT/'pico-sdk/lib/tinyusb/LICENSE').read_bytes()
    sources['licenses/fatfs.txt']=(ROOT/'pico-sdk/lib/tinyusb/lib/fatfs/source/ff.c').read_bytes().split(b'#include',1)[0]
    # Preserve relative documentation links in the browsable source snapshot.
    for p in sorted((ROOT/'docs').iterdir()):
        if p.is_file() and p.suffix in ['.md','.txt']:sources[p.relative_to(ROOT).as_posix()]=p.read_bytes()
    # Portable simulator sources and tested deployed-code fixtures (no Timex ROM).
    for p in sorted((ROOT/'emulator').rglob('*')):
        if p.is_file() and 'target' not in p.parts and '__pycache__' not in p.parts:
            sources[p.relative_to(ROOT).as_posix()]=p.read_bytes()
    for name in ['build/picocart/romemu.elf','build/picocart/romemu.bin',
                 'build/picocart-client.bin','build/picocart-client.sym',
                 'build/terrain-v2.apc','build/terrain-detail-v2.apc','build/pattern-v2.apc','build/fire-v2.apc',
                 'references/castle-fireplace-original.png']:
        sources[name]=(ROOT/name).read_bytes()
    simulator=dict(sources)
    simulator['README.md']=(ROOT/'docs/accelerator-simulator.md').read_bytes()
    archive(SITE/'downloads/picocart-arm-ts2068-simulator-v0.1.zip',simulator)
    put(SITE/'images/accelerator-simulator.png',(BUILD/'accelerator-simulator-browser.png').read_bytes())
    put(SITE/'simulator.html',page('ARM+TS2068 AI in-browser development emulator','<p><a class="download" href="downloads/picocart-arm-ts2068-simulator-v0.1.zip">Download ARM+TS2068 AI in-browser development emulator v0.1</a></p><figure><img src="images/accelerator-simulator.png" alt="Fireplace Sim executing through the combined ARM and Z80 simulator with separate modeled and host frame rates"><figcaption>Deployed ARM module plus verified Z80 drawing in a local browser.</figcaption></figure>'+markdown((ROOT/'docs/accelerator-simulator.md').read_text(encoding='utf-8'))))
    put(SITE/'fireplace.html',page('Fireplace Sim v0.9',markdown((ROOT/'docs/fireplace-sim.md').read_text(encoding='utf-8')).replace('href="accelerator-simulator.md#','href="simulator.html#')))
    put(SITE/'downloads/fireplace-sim-v0.9.zip',(BUILD/'fireplace-sim-v0.9.zip').read_bytes())
    for ext in ['dck','apc']:put(SITE/f'examples/fireplace/Fireplace Sim.{ext}',(BUILD/f'Fireplace Sim.{ext}').read_bytes())
    put(SITE/'examples/fireplace/fireplace-sim-picocart.tap',(BUILD/'fireplace-sim-picocart.tap').read_bytes())
    put(SITE/'images/fireplace-sim.png',(BUILD/'fireplace-sim-smooth-arch.png').read_bytes())
    put(SITE/'evidence/fire-cycles.json',(BUILD/'fire-cycles.json').read_bytes())
    archive(SITE/'downloads/picocart-accelerator-source-v2.1.zip',sources)
    for name,data in sources.items():put(SITE/'source'/name,data)
    put(SITE/'downloads/writing-accelerator-modules.md',(ROOT/'docs/writing-accelerator-modules.md').read_bytes())
    runtime=(BUILD/'picocart-runtime-v2.1.uf2').read_bytes()
    put(SITE/'downloads/picocart-runtime-v2.1.uf2',runtime)
    archive(SITE/'downloads/picocart-runtime-v2.1.zip',{
        'picocart-runtime-v2.1.uf2':runtime,'INSTALL.txt':INSTALL.encode(),
        'LICENSE':sources['LICENSE'],'NOTICE.txt':sources['NOTICE.txt'],
        'PicoCart-LICENSE.txt':sources['firmware/picocart/LICENSE'],
        **{k:v for k,v in sources.items() if k.startswith('licenses/')},
    })
    terrain={'README.txt':TERRAIN.encode(),'NOTICE.txt':sources['NOTICE.txt'],'LICENSE':sources['LICENSE']}
    for prefix in ['Terrain Flight Demo','Terrain Flight Detail','Pattern Demo']:
        dck=(BUILD/(prefix+'.dck')).read_bytes();apc=(BUILD/(prefix+'.apc')).read_bytes()
        validate(apc,'picocart');validate_module(apc[32:]);assert int.from_bytes(apc[20:24],'little')==dck_hash(dck)
        folder='' if prefix=='Terrain Flight Demo' else 'optional/'
        for ext,data in [('dck',dck),('apc',apc)]:
            terrain[folder+prefix+'.'+ext]=data;put(SITE/'examples/terrain'/folder/(prefix+'.'+ext),data)
    tap=(BUILD/'terrain-flight-v2-picocart.tap').read_bytes();terrain['tspico/terrain-flight-picocart.tap']=tap
    # Validate every TAP checksum and the embedded, unbound native package.
    pos=0;blocks=[]
    while pos<len(tap):
        n=struct.unpack_from('<H',tap,pos)[0];pos+=2;block=tap[pos:pos+n];pos+=n
        assert len(block)==n and n>=2
        checksum=0
        for byte in block:checksum^=byte
        assert checksum==0;blocks.append(block)
    assert pos==len(tap) and len(blocks)==8
    embedded=blocks[5][1:-1];validate(embedded,'picocart');validate_module(embedded[32:])
    assert embedded[32:]==(BUILD/'terrain-v2.apc').read_bytes()[32:]
    put(SITE/'examples/terrain/terrain-flight-picocart.tap',tap)
    archive(SITE/'downloads/terrain-flight-picocart-abi2.zip',terrain)
    for ext in ['dck','apc']:put(SITE/f'examples/vu3d/VU-3D-PicoCartAccel.{ext}',(BUILD/f'VU-3D-PicoCartAccel.{ext}').read_bytes())
    put(SITE/'downloads/VU-3D-PicoCartAccel-v0.14.zip',(BUILD/'VU-3D-PicoCartAccel-v0.14.zip').read_bytes())
    from package_vu3d_accel import gray_screen
    from PIL import Image
    gray_screen(BUILD/'vu3d-red.ecm').resize((1024,768),Image.Resampling.NEAREST).save(BUILD/'vu3d-red-review.png')
    for src,dst in [('abi2-flight.png','terrain-flight.png'),('VU-3D-PicoCartAccel-hires.png','vu3d-hires.png'),('vu3d-red-review.png','vu3d-red.png'),('VU-3D-PicoCartAccel-features.png','vu3d-features.png')]:put(SITE/'images'/dst,(BUILD/src).read_bytes())
    evidence={name:(BUILD/name).read_bytes() for name in ['vu3d-original-timing.json','vu3d-performance.json']}
    for name in ['picocart-source-rebuild.json','vu3d-gray-report.json','vu3d-all-tints.json','vu3d-rotation-performance.json','vu3d-view-profile.json','vu3d-benchmark-optimized.json','vu3d-fallback-absent.json','vu3d-gouraud-ecm.json','vu3d-gouraud-normal.json']:
        evidence[name]=(BUILD/name).read_bytes()
    node=shutil.which('node')
    modern=Path('C:/Users/Jon/.cache/codex-runtimes/codex-primary-runtime/dependencies/node/bin/node.exe')
    if modern.exists():node=str(modern)
    result=subprocess.run([node,'tests/test_compiled_transfer.js'],cwd=ROOT,text=True,capture_output=True,check=True)
    evidence['push-transfer-z80.txt']=result.stdout.encode()
    measured=[]
    for line in result.stdout.splitlines():
        match=re.match(r'(\w+) (\w+) (\d+) T-states',line)
        if match:
            kind,method,cycles=match.groups();cycles=int(cycles)
            measured.append(dict(frame=kind,method=method,z80_tstates=cycles,ms=cycles/3528,transfer_only_fps=3528000/cycles))
    evidence['push-transfer-z80.json']=json.dumps(dict(z80_hz=3528000,hardware_measured=False,cases=measured),indent=2).encode()
    for name,data in evidence.items():put(SITE/'evidence'/name,data)
    article=(ROOT/'docs/picocart-acceleration-article.md').read_text(encoding='utf-8')
    put(SITE/'article.md',article)
    put(SITE/'build.html',page('Source and build guide',markdown((ROOT/'docs/picocart-source-build.md').read_text(encoding='utf-8')).replace('href="accelerator-simulator.md"','href="simulator.html"')))
    guide=markdown((ROOT/'docs/writing-accelerator-modules.md').read_text(encoding='utf-8'))
    guide=guide.replace('href="picocart-source-build.md"','href="build.html"')
    guide_intro='<p class="eyebrow">Developer guide · runtime v2.1</p><p>Start with the minimal module below, then use the interface reference as you build your own application.</p><nav aria-label="Guide sections"><a href="#how-the-accelerator-interface-works">How the interface works</a><a href="#native-entry-and-lifetime">First module</a><a href="#build-and-install">Build and install</a><a href="#custom-z80-mailbox-client">Z80 interface</a><a href="downloads/writing-accelerator-modules.md">Download Markdown</a></nav>'
    put(SITE/'programming.html',page('Writing accelerator modules',guide_intro+'<article>'+guide+'</article>'))

    article_html=markdown(article)
    article_html=re.sub(r'href="((?:[^"/:]+\.(?:md|txt))(?:#[^"]*)?)"',lambda m:'href="source/docs/'+m[1]+'"',article_html)
    article_html=article_html.replace('href="source/docs/writing-accelerator-modules.md"','href="programming.html"')
    article_html=article_html.replace('href="source/docs/accelerator-simulator.md','href="simulator.html').replace('href="source/docs/fireplace-sim.md"','href="fireplace.html"')
    article_html=article_html.replace('href="../upstream/docs/picovideo-merge.md"','href="https://github.com/timex-sinclair-projects/TS-2068-Megabank/blob/main/docs/picovideo-merge.md"')
    put(SITE/'index.html',page('Loadable PicoCart acceleration',INTRO+'<section id="downloads">'+DOWNLOADS+'</section><section id="examples">'+EXAMPLES+'</section><article id="article">'+article_html+'</article><section id="evidence"><h2>Evidence and implementation</h2><p><a href="evidence/push-transfer-z80.json">Full-frame transfer cycles</a> · <a href="evidence/push-transfer-z80.txt">Z80 test log</a> · <a href="evidence/vu3d-rotation-performance.json">VU-3D frame estimates</a> · <a href="source/firmware/picocart/compiled_frame.inc">PUSH compiler source</a> · <a href="build.html">Build instructions and source map</a></p></section>'))
    controls=(ROOT/'docs/fireplace-sim.md').read_text(encoding='utf-8').split('## Controls\n',1)[1].split('## Desktop preview',1)[0]
    put(SITE/'README.md',INSTALL+'\n\n## Fireplace Sim keyboard commands\n\n'+controls.replace('accelerator-simulator.md#','simulator.html#')+'\n\n'+(ROOT/'docs/picocart-source-build.md').read_text(encoding='utf-8'))
    from publish_fire_quickstart import publish as publish_quickstart
    publish_quickstart(SITE)
    manifest={p.relative_to(SITE).as_posix():dict(bytes=p.stat().st_size,sha256=hashlib.sha256(p.read_bytes()).hexdigest()) for p in sorted(SITE.rglob('*')) if p.is_file() and p.name not in ['manifest.json','SHA256SUMS.txt']}
    put(SITE/'manifest.json',json.dumps(manifest,indent=2)+'\n')
    put(SITE/'SHA256SUMS.txt',''.join(v['sha256']+'  '+k+'\n' for k,v in manifest.items()))
    print(SITE,';',len(manifest),'files; native pairs, TAP upload, archives and Z80 transfer checks passed')

INSTALL='''PicoCart accelerator runtime v2.1 — experimental hardware evaluation

Install downloads/picocart-runtime-v2.1.uf2 through the PicoCart BOOTSEL drive.
This updates the firmware region; it is not a replacement FAT disk image.
Then copy both matching DCK/APC files to the PICOCART drive root, safely eject,
and select the DCK from MENU. Install firmware only once for these ABI-2 demos.
VU-3D v0.14 requires both new files; an existing runtime v2.1 needs no reflash.

The Terrain TAP embeds its native module and uploads it to an already running
compatible accelerator before starting the client. A separate APC beside a TAP
is not read. Repack the TAP when changing its embedded module.

Physical hardware validation remains pending. Emulator cycle estimates exclude
physical bus contention and are not sustained board frame-rate measurements.
See article.md, build.html, source/ and evidence/. Preserve all license notices.
'''
TERRAIN='''Terrain Flight — generic native ABI-2 PicoCart example

Use the separately provided general-purpose PicoCart runtime v2.1.
Copy Terrain Flight Demo.dck AND Terrain Flight Demo.apc to PICOCART and select
the DCK. Optional Detail and Pattern are matching pairs for the same firmware.

Either native TS2068 joystick: left/right bank, forward descends, back climbs,
fire adds throttle. Keyboard: O/P, Q/A, Space. H returns to BASIC standby.
Fast and Detail retain full display resolution; Detail has denser geometry.

tspico/terrain-flight-picocart.tap embeds the module and uploads it through the
PicoCart mailbox, then starts the client. Select a compatible accelerator cart
first; the H-to-BASIC standby path permits the uploader to reconnect.
The TAP does not open a separate APC by filename. Repack it for module changes.

Experimental: software-verified, physical board timing unmeasured.
'''
INTRO='''<p class="eyebrow">Timex Sinclair 2068 · ARM coprocessor experiments</p><h1>Loadable PicoCart acceleration</h1><p>Keep the Timex in charge. Let a loadable ARM module calculate the picture, then let generated Z80 PUSH instructions draw it faster.</p><p class="notice"><strong>Experimental hardware-evaluation release.</strong> Runtime v2.1 and VU-3D v0.14 are software-verified. Physical board timing and sustained operation remain unmeasured.</p><nav aria-label="On this page"><a href="#downloads">Get the firmware and demos</a><a href="#article">Read the article</a><a href="simulator.html">ARM+TS2068 AI in-browser development emulator</a><a href="#evidence">Timing evidence</a></nav><p class="links"><a href="https://github.com/jon0x0/ts2068/tree/main/accelerator/picocart/source">Accelerator source on GitHub</a><a href="https://github.com/timex-sinclair-projects/2068PicoCart">David Anderson: PicoCart project</a><a href="https://github.com/timex-sinclair-projects/TS-2068-Megabank">David Anderson: Megabank project</a></p>'''
DOWNLOADS='''<h2>Firmware, examples and source</h2><div class="cards"><div class="card"><h3>General-purpose firmware</h3><p>A version of the standard PicoCart firmware with general-purpose cooperative ARM accelerator support. Includes the normal PicoCart functions: on-screen menu, cartridge loading from USB storage and cartridge serving. One runtime runs Terrain, VU-3D, Fireplace Sim and the optional Pattern module. Install once through BOOTSEL.</p><p><a class="download" href="downloads/picocart-runtime-v2.1.zip">Runtime v2.1 + notices</a> · <a href="downloads/picocart-runtime-v2.1.uf2">UF2 only</a></p></div><div class="card"><h3>Terrain Flight</h3><p>Flight physics, terrain and rendering in a loadable ARM module. Includes Fast, optional Detail and Pattern pairs, plus the embedded-module upload TAP.</p><p><a class="download" href="downloads/terrain-flight-picocart-abi2.zip">Download Terrain examples</a></p></div><div class="card"><h3>VU-3D-PicoCartAccel</h3><p>The original modelling experience with live Gouraud rotation, enhanced palettes and 512-pixel graphics with 64-column text.</p><p><a class="download" href="downloads/VU-3D-PicoCartAccel-v0.14.zip">Download VU-3D v0.14</a></p></div><div class="card"><h3>Fireplace Sim v0.9</h3><p><strong>12 December update:</strong> full-width menu auto-hide cleanup. Replace both DCK and APC (or the TAP); version stays 0.9 and no UF2 update is needed.</p><p>Controllable pixel flames, embers, AY pops and crackle, and five scenes including digitized stone, snowy and festive surrounds. Matching DCK/APC plus upload TAP; runtime v2.1 needs no reflash.</p><p><strong>Keyboard:</strong> Q/A select parameter; O/P decrease/increase; Space stokes; S cycles sound; H returns to BASIC on the cartridge. Select Scene (sixth bar), then tap O/P to change surrounds. Controls hide after three seconds.</p><p><strong>Parameters:</strong> Draft (−2 to +2), Fuel (0–2), Air (0–2), Turbulence (0–8), Speed (0.5–4×), Scene (five surrounds). Bars follow this order.</p><p><a class="download" href="downloads/fireplace-sim-v0.9.zip">Download Fireplace Sim v0.9</a> · <a href="fireplace.html">Controls and details</a></p></div><div class="card"><h3>ARM+TS2068 AI in-browser development emulator v0.1</h3><p>Run deployed ARM modules and the shared compiler in picoem, then verify the generated Z80 drawing code in TSRun. Local browser and AI-tool preview with controls and cycle estimates. Includes source and tested fixtures; Python, Rust, Node and pinned emulator dependencies are required.</p><p><a class="download" href="downloads/picocart-arm-ts2068-simulator-v0.1.zip">Download development emulator</a> · <a href="simulator.html">Setup and usage</a></p></div><div class="card"><h3>Source and reproducibility</h3><p>Firmware, ARM modules, Z80 clients, uploaders, format tools, test sources and licenses. SDK/compiler are separate dependencies.</p><p><a class="download" href="downloads/picocart-accelerator-source-v2.1.zip">Download source</a> · <a href="build.html">Build guide</a> · <a href="programming.html">Programming guide</a> · <a href="downloads/writing-accelerator-modules.md">Markdown version</a> · <a href="manifest.json">Checksums</a></p></div></div><h3>Installation</h3><ol><li>Install the runtime UF2 on PicoCart through its BOOTSEL drive. Keep your previous firmware for rollback.</li><li>Copy a matching DCK and APC pair into the PICOCART drive root, then safely eject it.</li><li>Select the DCK from the PicoCart menu. The same-basename APC supplies its ARM application.</li></ol><p>Direct example files: <a href="examples/terrain/Terrain%20Flight%20Demo.dck">Terrain DCK</a> + <a href="examples/terrain/Terrain%20Flight%20Demo.apc">APC</a> · <a href="examples/terrain/terrain-flight-picocart.tap">Terrain upload-and-run TAP</a> · <a href="examples/vu3d/VU-3D-PicoCartAccel.dck">VU-3D DCK</a> + <a href="examples/vu3d/VU-3D-PicoCartAccel.apc">APC</a>.</p>'''
EXAMPLES='''<h2>Three applications, one runtime</h2><figure><img src="images/terrain-flight.png" width="1024" alt="Terrain Flight output captured during software validation"><figcaption>Terrain Flight: the native module owns flight physics, terrain generation and rendering.</figcaption></figure><figure><img src="images/vu3d-red.png" width="1024" alt="VU-3D wineglass with Gouraud shading in the C-selected red palette"><figcaption>VU-3D red Gouraud view: from the editor press P (Picture), then G (enhanced viewer), then S (shaded surfaces). B toggles Gouraud; V cycles ECM STD, ECM ULA+, highres and Mode 9 where supported. Tap C twice for gray → green → red. Rotate with 5–8 (CAPS SHIFT for fine motion); M/R magnify/reduce and N/F near/far take small steps once per press. Q returns to Picture; Q again returns to the editor. Standard ECM works without ULA+; enhanced modes are detected separately.</figcaption></figure><figure><img src="images/fireplace-sim.png" width="740" alt="Fireplace Sim original digitized castle with pixel flames and smooth arched opening"><figcaption>Fireplace Sim v0.9: controllable ULA+ ECM fire, native-pixel stone detail and optional winter scenes.</figcaption></figure><p>These are captured outputs and hardware downloads. The simulator download provides a separate local ARM/Z80 browser preview.</p>'''

if __name__=='__main__':prepare()
