"""Generate the static hub and cartridge catalog without external dependencies."""
from pathlib import Path
from html import escape
import re

ROOT = Path(__file__).resolve().parents[1]
GITHUB = 'https://github.com/jon0x0/'
groups = {
    'TSPico personalities': [
        ('tpzx128', "Working. Spectrum 128 BASIC implementation with banked memory and AY sound. Uses TSPico's bank-switchable memory to provide a Spectrum 128-style memory layout and banking system on the Timex TS2068. Hardware revision V2.2 / RP2040; firmware/protocol v1.00. General Spectrum software compatibility is not guaranteed.", [('Procedure and downloads', GITHUB+'ts2068/tree/main/personalities/tpzx128'), ('Technical description', GITHUB+'ts2068/blob/main/personalities/tpzx128/TECHNICAL.md')]),
        ('tpzx128sd', "Working. Spectrum 128 BASIC with TSPico disk-interface handling accessible from the Spectrum environment. Uses TSPico's bank-switchable memory to provide a Spectrum 128-style memory layout and banking system on the Timex TS2068. Hardware revision V2.2 / RP2040; firmware/protocol v1.00. General Spectrum software compatibility is not guaranteed.", [('Procedure and downloads', GITHUB+'ts2068/tree/main/personalities/tpzx128sd'), ('Technical description', GITHUB+'ts2068/blob/main/personalities/tpzx128sd/TECHNICAL.md')]),
    ],
    'Remastered games': [
        ('The Crown 3D / PicoVideo', 'The full three-level quest in first person: 120 rooms, 25 animated creature species, original controls and sounds, browser saves, and optional Cortex-M33 PicoVideo instruction emulation. Physical cartridge port remains separate.', [('Play in browser', 'accelerator/picovideo/crown/'), ('Release, source and validation', 'accelerator/picovideo/')]),
        ('R-Type Remastered', 'ZX Spectrum conversion remastered in 8x1 Extended Colour Mode, with selected arcade-derived artwork and AY audio. The TSPico edition uses 512KB RAM: preload the entire eight-level game, or load and play one level at a time; loaded levels remain cached.', [('Project and downloads', 'R-Type/'), ('Play in the browser with TSRun: Virtual DPad (phone touchscreen) or keyboard', 'R-Type/play/'), ('TSPico full-game archive', 'R-Type/downloads/RType_TS2068_TSPico_r161.zip')]),
        ('The Crown', 'Three dungeon levels, Leap v2 bytecode, TSVideoCodec startup animation and hardware joystick support.', [('Release', 'ts2068-cartridges/remastered/TheCrown/'), ('Play with virtual DPad', 'ts2068-cartridges/remastered/TheCrown/play/'), ('Download TheCrown.dck', 'ts2068-cartridges/remastered/TheCrown/TheCrown.dck')]),
    ],
    'TS2068 Arcade ports': [
        ('R-Type Remastered', 'ZX Spectrum conversion remastered in 8x1 Extended Colour Mode, with selected arcade-derived artwork and AY audio. The TSPico edition uses 512KB RAM: preload the entire eight-level game, or load and play one level at a time; loaded levels remain cached.', [('Project and downloads', 'R-Type/'), ('Play in the browser with TSRun: Virtual DPad (phone touchscreen) or keyboard', 'R-Type/play/'), ('TSPico full-game archive', 'R-Type/downloads/RType_TS2068_TSPico_r161.zip')]),
        ('Sinistar', 'Mine crystals, build your Sinibomb supply and survive the hunt.', [('Play · virtual D-pad', 'arcade-ports/sinistar/play-dpad/'), ('Newer TSRun comparison', 'arcade-ports/sinistar/play/'), ('Original 60 Hz demo', 'arcade-ports/sinistar/web/'), ('Source', GITHUB+'ts2068/tree/main/arcade-ports/sinistar'), ('Graphics & optimization article', 'articles/drawing-less/')]),
        ('Berzerk', 'The arcade port with virtual D-pad and touch controls.', [('Play', 'https://jon0x0.github.io/berzerk_ts2068/'), ('Project', GITHUB+'berzerk_ts2068')]),
    ],
    'Spectrum ports': [
        ('R-Type Remastered', 'ZX Spectrum conversion remastered in 8x1 Extended Colour Mode, with selected arcade-derived artwork and AY audio. The TSPico edition uses 512KB RAM: preload the entire eight-level game, or load and play one level at a time; loaded levels remain cached.', [('Project and downloads', 'R-Type/'), ('Play in the browser with TSRun: Virtual DPad (phone touchscreen) or keyboard', 'R-Type/play/'), ('TSPico full-game archive', 'R-Type/downloads/RType_TS2068_TSPico_r161.zip')]),
    ],
    'Development tools': [
        ('TS2068 Diagnostic Lab', 'ROM-based hardware diagnostics and RAM chip/bit reporting; cartridge and simplified HOME ROM editions.', [('Project', 'DiagnosticLab2068/'), ('Download v0.3', 'DiagnosticLab2068/release/TS2068DiagnosticLab-v0.3.zip'), ('Manual', 'DiagnosticLab2068/docs/manual/')]),
        ('AI skill', 'Reusable skills, tools, examples and technical references for TS2068 development.', [('Project', GITHUB+'AISkill_TS2068')]),
        ('TSRun', 'Josef Jelinek’s TS2068 browser emulator.', [('Emulator', 'https://josef-jelinek.github.io/TSRun/'), ('Project', 'https://github.com/josef-jelinek/TSRun')]),
    ],
    'Accelerators': [
        ('DOOM', 'First playable PicoCart firmware: shareware episode and harmonic AY effects in internal flash/RAM. ECM, ULA+ 256/128/64 and Mode 9; 252 and 300 MHz downloads.', [('Project and downloads', 'accelerator/doom/'), ('Source', GITHUB+'ts2068/tree/main/accelerator/doom/source'), ('Release', GITHUB+'ts2068/releases/tag/picocart-doom-v0.1')]),
        ('H264 video acceleration', 'TinyH264 on PicoCart with MegaBank SRAM looping and compiled Z80 PUSH output. Standard ECM, ULA+ and Pico Video 512x192x256 color mode; local browser converter, samples, source and performance tables.', [('Project and downloads', 'accelerator/picocart/h264/'), ('Browser video converter', 'accelerator/picocart/video-converter/'), ('GitHub source', GITHUB+'ts2068/tree/main/accelerator/picocart/h264/source'), ('252 / 300 MHz firmware', 'accelerator/picocart/media-firmware/')]),
        ('JPEG image acceleration', 'JPEG decode, fit-to-screen scaling and Sierra Lite conversion on PicoCart. Cursor menu, single-image filename/delay program, slideshow, and a fast MegaBank PUSH-cache demo; automatic ECM/ULA+/Pico Video 512x192x256 color mode modes.', [('Project and downloads', 'accelerator/picocart/jpeg/'), ('Controls and timing', 'accelerator/picocart/jpeg/#megabank-demo-and-performance'), ('GitHub source', GITHUB+'ts2068/tree/main/accelerator/picocart/jpeg/source'), ('Shared firmware and recovery', 'accelerator/picocart/media-firmware/')]),
        ('Commodore 64 emulator', 'C64 BASIC, PRG/D64 loading and CRT/BIN cartridges on TS2068 + PicoCart. Keyboard and media menu, exact PICOCART file paths, adaptive video, SID/AY sound, modeled performance and future PicoVideo possibilities.', [('Quickstart', 'accelerator/c64/quickstart.html'), ('Guide and downloads', 'accelerator/c64/'), ('Keyboard and menus', 'accelerator/c64/#keyboard-commands'), ('Video and performance', 'accelerator/c64/#video-system-and-display-limitations'), ('Project source', GITHUB+'ts2068/tree/main/accelerator/c64/source')]),
        ('Sinclair QL emulator', 'A QL on the TS2068 + PicoCart: SuperBASIC, two virtual microdrives, SmartFit, cached Mode 9 when detected, paired joysticks and QSound AY music. Includes controls, source, modeled performance and future PicoVideo possibilities.', [('Quickstart and firmware', 'accelerator/ql/quickstart.html'), ('Guide and downloads', 'accelerator/ql/'), ('Keyboard and menus', 'accelerator/ql/#keyboard-commands'), ('Video and performance', 'accelerator/ql/#video-system-and-display-limitations'), ('Project source', GITHUB+'ts2068/tree/main/accelerator/ql/source')]),
        ('PicoCart accelerator', 'Loadable ARM modules and generated Z80 PUSH transfers. General-purpose runtime v2.1 and compatible CPU Fast v2.10, Terrain Flight, VU-3D v0.14 with optional Mode 9, Fireplace Sim v0.9, a ARM+TS2068 AI in-browser development emulator, source and an explanatory article. Experimental; physical hardware timing is unmeasured.', [('PicoCart quickstart', 'accelerator/picocart/quickstart.html'), ('Article and downloads', 'accelerator/picocart/'), ('ARM+TS2068 AI in-browser development emulator', 'accelerator/picocart/simulator.html'), ('Firmware and demos', 'accelerator/picocart/#downloads'), ('Source and build guide', 'accelerator/picocart/build.html')]),
    ],
    'Demos': [
        ('SCLD Display Lab', 'Twelve families of native mode-mixing and attribute-timing demos. Switch cartridges instantly in a minimal TSRun player, with CRT disabled, explanations and downloads.', [('Run the demos', 'demos/SCLD/'), ('Cartridge collection', 'demos/SCLD/downloads/SCLD-cartridges.zip'), ('Source & notes', GITHUB+'ts2068/tree/main/demos/SCLD')]),
        ('512K video · TS2068 + TSPico', 'Star Wars trench-run video preloaded into TSPico’s 512 KiB SRAM, then looped from RAM. Extended color at 12/15 fps targets; original and Colour Detail 2 versions.', [('Preview & instructions', 'demos/512kvideo/'), ('Download · Colour Detail 2', 'demos/512kvideo/downloads/tspico-starwars-colour2-512k.zip'), ('Source & converter', GITHUB+'ts2068/tree/main/demos/512kvideo/source')]),
        ('Boing Ball', 'Amiga-inspired bouncing ball in TS2068 Extended Colour Mode with AY sound.', [('Play', 'https://jon0x0.github.io/TSVideoCodec/?demo=boing'), ('Project', GITHUB+'TSVideoCodec')]),
        ('Juggler', 'Banked video cartridge demonstrating temporal reconstruction.', [('Play', 'https://jon0x0.github.io/TSVideoCodec/?demo=juggler'), ('Project', GITHUB+'TSVideoCodec')]),
        ('Newton', 'Tape-loadable TSVideoCodec RAM-player demo.', [('Play', 'https://jon0x0.github.io/TSVideoCodec/?demo=newton'), ('Project', GITHUB+'TSVideoCodec')]),
        ('Beast demo', 'Shadow of the Beast inspired parallax cartridge.', [('Play', 'https://jon0x0.github.io/beastdemo_ts2068/'), ('Project', GITHUB+'beastdemo_ts2068')]),
        ('Aqueduct', 'Aqueduct and speedboat parallax demo.', [('Play', 'https://jon0x0.github.io/aqueduct_ts2068/'), ('Project', GITHUB+'aqueduct_ts2068')]),
    ],
    'Applications': [
        ('VU-3D', 'Cartridge conversion with the wineglass example and Shade keyboard fix; run the original in TSRun or visit Josef’s WU-3D recreation.', [('Release & downloads', 'ts2068-cartridges/conversions/VU3D/'), ('Run in TSRun', 'ts2068-cartridges/conversions/VU3D/play/'), ('Josef’s WU-3D', 'https://josef-jelinek.github.io/WU-3D/')]),
        ('ZXDesk2068', 'A TS2068 port of mindbox77’s original ZX Spectrum ZXDesk, with 256×192 and 512×192 desktops, notes, clock, calendar and RAM files.', [('Project & downloads', 'ZXDesk2068/'), ('Original ZXDesk · mindbox77', 'https://github.com/mindbox77/zxdesk'), ('Normal screen', 'ZXDesk2068/?mode=normal#try'), ('High resolution', 'ZXDesk2068/?mode=hires#try'), ('Mouse interface proposal', 'ZXDesk2068/#mouse')]),
        ('CP/M 2.2', 'Cartridge CP/M with TSPico RAMDisk, Oliger/Fuse disk images, 64/80 columns and a browser environment.', [('Project & downloads', 'CPM_2.2_2068/'), ('Run CP/M', 'CPM_2.2_2068/play/'), ('Quickstart', 'CPM_2.2_2068/docs/quickstart.html')]),
        ('TSWriter', 'Native word processor with proportional fonts, extended color, pictures and RTF interchange.', [('Run in browser', 'https://jon0x0.github.io/TSWriter/play/'), ('Project page', 'https://jon0x0.github.io/TSWriter/'), ('Project', GITHUB+'TSWriter')]),
    ],
    'Audio and video': [
        ('speech2ay', 'Harmonic AY synthesis for speech and effects, with the TS2068 Audio Lab.', [('Audio Lab', 'https://jon0x0.github.io/speech2ay/'), ('Project', GITHUB+'speech2ay')]),
        ('TSVideoCodec', 'SCLD-aware video codec, including Boing and Juggler cartridge demos.', [('Project', GITHUB+'TSVideoCodec')]),
    ],
}
style = '''*{box-sizing:border-box}html{color-scheme:dark}body{margin:0;background:#10151c;color:#edf2f8;font:16px/1.65 system-ui,sans-serif}main{max-width:1120px;margin:auto;padding:45px 24px}a{color:#8de0ed;text-underline-offset:4px}a:hover{color:white}h1{font-size:clamp(38px,7vw,66px);line-height:1.1;letter-spacing:-.04em;margin:12px 0}h2{font-size:23px;margin:34px 0 14px}h3{font-size:20px;margin:0 0 8px}p{color:#b8c6d7;margin:8px 0 16px}.eyebrow{font-size:12px;letter-spacing:.18em;text-transform:uppercase}.feature{border:1px solid #53707f;background:#192d36;padding:22px;border-radius:12px;margin:28px 0}.feature a{font-size:24px;font-weight:700}.cards{display:grid;grid-template-columns:repeat(auto-fit,minmax(260px,1fr));gap:16px}.card{background:#1a222d;border:1px solid #334354;border-radius:10px;padding:22px}.card p{font-size:14px}.links{display:flex;gap:16px;flex-wrap:wrap;font-size:14px}footer{border-top:1px solid #334354;margin-top:38px;padding-top:18px;font-size:13px}nav{display:flex;gap:24px;flex-wrap:wrap;font-size:14px}.download{font-weight:700}'''

def link(label, url):
    return f'<a href="{escape(url, quote=True)}">{escape(label)}</a>'

def page(title, body, back=''):
    return '<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>'+escape(title)+'</title><style>'+style+'</style></head><body><main>'+back+body+'<footer>Timex Sinclair 2068 projects · '+link('GitHub', GITHUB+'ts2068')+'<p>Projects retain their own attribution and licensing. Existing project URLs remain unchanged.</p></footer></main></body></html>\n'

body='<p class="eyebrow">Timex Sinclair 2068</p><h1>TS2068</h1><p>Arcade and Spectrum ports, demos, applications and development tools — together in one place.</p>'
body+='<div class="feature">'+link('TS2068 Cartridges →', 'ts2068-cartridges/')+'<p>Get all nineteen available .dck cartridge downloads from one catalog.</p></div>'
for heading, projects in groups.items():
    body+='<section><h2>'+escape(heading)+'</h2><div class="cards">'
    for title, description, links in projects:
        body+='<article class="card"><h3>'+escape(title)+'</h3><p>'+escape(description)+'</p><div class="links">'+''.join(link(*pair) for pair in links)+'</div></article>'
    body+='</div></section>'
body+='<p>Elite conversion work is currently local; its public links will follow when ready.</p>'
(ROOT/'index.html').write_text(page('TS2068 · Projects and cartridges', body), encoding='utf-8')

# Cartridge rows are maintained in the catalog README, including exact download URLs.
body='<p class="eyebrow">Downloads</p><h1>TS2068 Cartridges</h1><p>All available cartridges in one place. Files stay with their owning projects; external downloads follow their current main branches.</p>'
count=0; opened=False
for line in (ROOT/'ts2068-cartridges/README.md').read_text(encoding='utf-8').splitlines():
    if line.startswith('## '):
        if opened: body+='</div></section>'
        body+='<section><h2>'+escape(line[3:])+'</h2><div class="cards">';opened=True
    if not line.startswith('| '): continue
    cells=[x.strip() for x in line.strip('|').split('|')]
    if len(cells)!=3: continue
    download=re.search(r'\[([^]]+)\]\(([^)]+)\)',cells[1])
    if not download: continue
    count+=1;name,url=download.groups()
    body+='<article class="card"><h3>'+escape(cells[0])+'</h3><p class="download">'+link('Download '+name,url)+'</p><div class="links">'
    for label,target in re.findall(r'\[([^]]+)\]\(([^)]+)\)',cells[2]):
        if target=='../arcade-ports/sinistar/':target=GITHUB+'ts2068/tree/main/arcade-ports/sinistar'
        if target=='../arcade-ports/sinistar/play/':target='../arcade-ports/sinistar/play-dpad/';label='Play with virtual D-pad'
        body+=link(label,target)
    body+='</div></article>'
if opened:body+='</div></section>'
assert count==19, f'Update the hub download count: found {count}'
body+='<p>Sinistar is a playable development port verified in emulators; physical hardware validation is pending. See each project for controls and compatibility.</p>'
(ROOT/'ts2068-cartridges/index.html').write_text(page('TS2068 Cartridges', body, '<nav>'+link('← TS2068 hub','../')+'</nav>'),encoding='utf-8')
(ROOT/'.nojekyll').touch()
print('Generated hub and cartridge catalog:',count,'downloads')
