"""Stage the current verified QL project under a TS2068 hub checkout."""
from pathlib import Path
import argparse
import hashlib
import json
import os
import shutil
import zipfile
import markdown

ROOT = Path(__file__).resolve().parents[1]
STAMP = '2026-12-16'

def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()

def copy(src, dst):
    dst.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(src, dst)

def archive(path, files):
    hashes = {name: digest(p) for name, p in sorted(files.items())}
    with zipfile.ZipFile(path, 'w', zipfile.ZIP_DEFLATED) as z:
        for name, p in sorted(files.items()):
            info = zipfile.ZipInfo(name, (2026, 12, 16, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o100644 << 16
            z.writestr(info, p.read_bytes())
        z.writestr('SHA256SUMS.txt', ''.join(f'{sha}  {name}\n' for name, sha in hashes.items()))
    with zipfile.ZipFile(path) as z:
        assert z.testzip() is None
        for name, sha in hashes.items():
            assert hashlib.sha256(z.read(name)).hexdigest() == sha

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--hub', required=True, type=Path)
    args = parser.parse_args()
    page = args.hub.resolve()/'accelerator/ql'
    page.mkdir(parents=True, exist_ok=True)
    # Keep the published snapshot byte-identical to its manifest on all clients.
    (page/'.gitattributes').write_bytes(b'* -text\n')
    for profile in ['storage-legacy', 'storage-legacy-fast']:
        report = json.loads((ROOT/'build/ajtaji'/profile/'arm-results.json').read_text())
        assert report['printed_four_verified']
        for name, sha in report['tested_artifacts'].items():
            assert digest(ROOT/name) == sha, name
    source = page/'source'
    skip = {'.git', 'target', 'build', '__pycache__', 'node_modules', 'z80'}
    for directory in ['ql', 'include', 'src', 'video', 'tools', 'tests', 'runtime', 'third_party', 'docs']:
        for base, dirs, names in os.walk(ROOT/directory):
            dirs[:] = [d for d in dirs if d not in skip]
            for name in names:
                p = Path(base)/name
                if p.suffix in {'.pyc', '.pyo'}:
                    continue
                copy(p, source/p.relative_to(ROOT))
    for name in ['NOTICES.md', 'DEPENDENCIES.json', '.gitignore']:
        copy(ROOT/name, source/name)
    (source/'README.md').write_text('# QLEmu2068 source\n\nCurrent experimental QL emulator for TS2068 + PicoCart.\n\n'
        '[User guide](../README.md) · [Build and tests](BUILD.md) · [Notices](NOTICES.md).\n\n'
        'Start with those documents; other notes retain earlier experimental milestones.\n', encoding='utf-8')
    copy(ROOT/'docs/QL_PUBLIC_BUILD.md', source/'BUILD.md')
    evidence = {
        'display-normal.json': 'build/ajtaji/storage-legacy/arm-results.json',
        'display-fast.json': 'build/ajtaji/storage-legacy-fast/arm-results.json',
        'display-before-batching.json': 'build/cpu-fast/audio-baseline-results.json',
        'boot-batch512.json': 'build/cpu-fast/boot-prompt-batch512.json',
        'boot-v2.10.json': 'build/cpu-fast/boot-prompt-after.json',
        'boot-v2.9.json': 'build/cpu-fast/boot-prompt-before.json',
        'boot-v2.7.json': 'build/cpu-fast/boot-prompt-earlier.json',
        'render-before.json': 'build/ql-storage/mode7-before.json',
        'render-after.json': 'build/ql-storage/mode7-final.json',
        'storage.log': 'build/ql-storage/native-media.log',
        'sound.log': 'build/ql-storage/sound.log',
    }
    for name, original in evidence.items():
        copy(ROOT/original, page/'evidence'/name)
    copy(ROOT/'build/smartfit/boot-preview.png', page/'images/boot-smartfit.png')
    copy(ROOT/'docs/QL_PUBLIC_GUIDE.md', page/'README.md')
    body = markdown.markdown((page/'README.md').read_text(encoding='utf-8'), extensions=['tables', 'fenced_code', 'toc'])
    css = '''body{margin:0;background:#10151c;color:#e7edf5;font:17px/1.65 system-ui,sans-serif}
main{max-width:1040px;margin:auto;padding:28px 24px 70px}a{color:#8ed8ff}h1,h2,h3{line-height:1.2;scroll-margin-top:24px}
h1{font-size:clamp(2rem,5vw,3.2rem)}h2{margin-top:2.3em;padding-top:.6em;border-top:1px solid #35414e}
table{display:block;overflow:auto;border-collapse:collapse;width:100%;margin:1.3em 0}th,td{border:1px solid #45515f;padding:10px 14px;text-align:left}
th{background:#263644}tr:nth-child(even){background:#19222c}pre{overflow:auto;background:#080c12;padding:18px;border-radius:8px}
code{font-size:.92em}img{max-width:100%;height:auto;image-rendering:pixelated}nav{margin-bottom:25px}strong{color:#fff}
@media(max-width:600px){main{padding:18px 14px}th,td{padding:8px;font-size:15px}}'''
    (page/'index.html').write_text('<!doctype html><html lang="en"><head><meta charset="utf-8">'
        '<meta name="viewport" content="width=device-width,initial-scale=1">'
        '<meta name="description" content="Sinclair QL on TS2068 and PicoCart: installation, keyboard, microdrives, AY sound, video and performance.">'
        '<title>QL emulator · TS2068 + PicoCart</title><style>'+css+'</style></head><body><main>'
        '<nav><a href="../../">2068 projects</a> / <a href="../picocart/">PicoCart accelerator</a> / QL</nav>'
        +body+'</main></body></html>\n', encoding='utf-8')
    copy(ROOT/'docs/QL_QUICKSTART.md', page/'QUICKSTART.md')
    quickstart = markdown.markdown((page/'QUICKSTART.md').read_text(encoding='utf-8'),
                                  extensions=['tables', 'fenced_code', 'toc'])
    (page/'quickstart.html').write_text('<!doctype html><html lang="en"><head><meta charset="utf-8">'
        '<meta name="viewport" content="width=device-width,initial-scale=1">'
        '<title>QL PicoCart quickstart · TS2068</title><style>'+css+'</style></head><body><main>'
        +quickstart+'</main></body></html>\n', encoding='utf-8')
    package = ROOT/'build/public-ql-package'
    package.mkdir(parents=True, exist_ok=True)
    template = bytearray((ROOT/'build/ajtaji/storage/QL2068.DCK').read_bytes())
    assert len(template) == 65545
    template[9:32777] = bytes(32768)
    template[49161:65545] = bytes(16384)
    (package/'QL2068.DCK.template').write_bytes(template)
    # This is the original program in the already-tested QLAY fixture.
    demo_source = b'10 POKE 250000,123\n20 PRINT "QL STORAGE OK"\n'
    demo_image = (ROOT/'build/ql-storage/DEMO.MDV').read_bytes()
    assert demo_image[2*686+116:2*686+116+len(demo_source)] == demo_source
    (package/'boot.bas').write_bytes(demo_source)
    (package/'README.txt').write_text('QL2068 experimental snapshot — 16 December 2026\n\n'
        'User guide: https://jon0x0.github.io/ts2068/accelerator/ql/\n'
        'Exact tested ROM archive: https://www.sinclairql.net/djw/qlrom/jsrom.zip\n'
        'Extract js.rom (49152 bytes). SHA-256:\n'
        'fc6a683e44570d7e4a144580729e25ff4b3bd293a9eff5313cfdae11520d5efc\n'
        'Read the archive usage notice at https://www.sinclairql.net/djw/qlrom/index.html\n'
        'It requests permission for Sinclair ROM downloads/use in North America.\n'
        'On your PC, put your own 49152-byte QL JS ROM in this extracted folder,\n'
        'beside make_cartridge.py and QL2068.DCK.template. Name it js.rom. Run here:\n'
        '  python make_cartridge.py js.rom\n'
        'This creates QL2068.DCK with the ROM embedded. An existing output is not overwritten.\n'
        'Another ROM filename/path can be passed explicitly; quote paths containing spaces.\n'
        'Copy generated QL2068.DCK and supplied QL2068.APC directly to PICOCART root.\n'
        'Keep both names and use the matching pair. For drive F: the layout is:\n'
        '  F:/QL2068.DCK\n  F:/QL2068.APC\n'
        '  F:/QL/DEMO.MDV\n  F:/QL/BLANK.MDV\n  F:/QL/your-game.mdv\n'
        'Create QL if absent. Avoid QL/QL nesting. Images must be writable QLAY format.\n'
        'Keep js.rom, the template and builder on the PC; no separate ROM goes on PicoCart.\n'
        'Open both shifts+D, choose target 1 or 2, select an image with Enter, then Q.\n'
        'Image names on the PC differ from guest program names: DIR mdv1_ lists contents.\n'
        'For source builds only, the ROM goes at source/build/js.rom instead.\n'
        'Safely eject the PC volume, restart and select QL2068. Caps+1/2 selects QL F1/F2.\n'
        'Both shifts+D opens the media browser; both shifts+Space exits normally.\n'
        'Install the included v2.10 UF2 through BOOTSEL only if needed; keep matching v2.10.\n'
        'No PicoVideo firmware update. No QL ROM or commercial software is included.\n'
        'Full source: https://github.com/jon0x0/ts2068/tree/main/accelerator/ql/source\n', encoding='utf-8')
    files = {'README.txt': package/'README.txt', 'QL2068.DCK.template': package/'QL2068.DCK.template',
        'boot.bas': package/'boot.bas', 'QUICKSTART.md': ROOT/'docs/QL_QUICKSTART.md',
        'make_cartridge.py': ROOT/'tools/make_public_ql_cartridge.py',
        'QL2068.APC': ROOT/'build/ajtaji/storage/QL2068.APC',
        'firmware/PicoCart_CPU_Fast_2.10_Experimental.uf2': ROOT/'build/PicoCart_CPU_Fast_2.10_Experimental.uf2',
        'QL/DEMO.MDV': ROOT/'build/ql-storage/DEMO.MDV', 'QL/BLANK.MDV': ROOT/'build/ql-storage/BLANK.MDV',
        'NOTICES.md': ROOT/'NOTICES.md'}
    for name in ['LICENSE', 'PICO-SDK-LICENSE.txt', 'TINYUSB-LICENSE.txt', 'FATFS-LICENSE.txt', 'NEWLIB-LICENSE.txt', 'GCC-RUNTIME-LICENSE.txt']:
        files['notices/'+name] = ROOT/'runtime'/name
    for directory in ['runtime/firmware/picocart', 'runtime/boards', 'third_party/ajtaji68k', 'third_party/qlrun']:
        files['notices/'+directory.replace('/', '-')+'-LICENSE'] = ROOT/directory/'LICENSE'
    downloads = page/'downloads'
    downloads.mkdir(exist_ok=True)
    for name in ['firmware/PicoCart_CPU_Fast_2.10_Experimental.uf2', 'QL/DEMO.MDV', 'QL/BLANK.MDV', 'boot.bas']:
        copy(files[name], downloads/Path(name).name)
    archive(downloads/f'QL2068-experimental-{STAMP}.zip', files)
    source_files = {p.relative_to(page).as_posix():p for p in source.rglob('*') if p.is_file()}
    archive(downloads/f'QL2068-source-{STAMP}.zip', source_files)
    (page/'SHA256SUMS.txt').write_text(''.join(f'{digest(p)}  downloads/{p.name}\n' for p in sorted(downloads.iterdir()) if p.is_file()))
    manifest = {p.relative_to(page).as_posix(): {'bytes':p.stat().st_size, 'sha256':digest(p)}
        for p in sorted(page.rglob('*')) if p.is_file() and p.name != 'manifest.json'}
    (page/'manifest.json').write_text(json.dumps(manifest, indent=2)+'\n')
    print(f'Staged {len(manifest)} files at {page}')

if __name__ == '__main__':
    main()
