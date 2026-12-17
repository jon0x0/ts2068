"""Publish the ROM-free release and guide into a local ts2068 hub checkout.

Run tools/release.py first. Requires Markdown==3.9.
"""
from pathlib import Path
import argparse
import hashlib
import json
import shutil
import zipfile
import markdown

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--hub', type=Path, required=True)
    args = parser.parse_args()
    page = args.hub.resolve() / 'accelerator/c64'
    page.mkdir(parents=True, exist_ok=True)
    downloads = page / 'downloads'
    downloads.mkdir(exist_ok=True)
    names = ['C64Emu2068-experimental.zip',
             'PicoCart_IO_PUSH_2.7.1_USB_Reload_Experimental.uf2',
             'PicoCart-USB-Reload-Fix.zip']
    manifest = {}
    for name in names:
        source = ROOT / 'dist' / name
        shutil.copyfile(source, downloads / name)
        manifest['downloads/' + name] = hashlib.sha256(source.read_bytes()).hexdigest()
    quick_zip = downloads / 'C64-PicoCart-Quickstart.zip'
    with zipfile.ZipFile(downloads / names[0]) as full, zipfile.ZipFile(quick_zip, 'w', zipfile.ZIP_DEFLATED) as install:
        for name in ['C64.DCK', 'C64.APC', 'C64AY.DCK', 'C64AY.APC', 'C64/C64CORE.DAT', 'C64/AYTEST.PRG']:
            install.writestr(name, full.read(name))
        install.writestr('QUICKSTART.txt',
            'C64Emu2068 for TS2068 + PicoCart\n\n'
            'Installation, firmware, ROM and demo links:\n'
            'https://jon0x0.github.io/ts2068/accelerator/c64/quickstart.html\n\n'
            'Copy DCK/APC pairs to PICOCART root and the C64 folder to /C64.\n'
            'Supply BASIC.ROM, KERNAL.ROM and CHAR.ROM in /C64 as described online.\n'
            'Eject PICOCART from the PC before starting the Timex.\n'
            'All binaries are from the matching full source package:\n'
            'https://jon0x0.github.io/ts2068/accelerator/c64/downloads/C64Emu2068-experimental.zip\n'
            'Emulator: GPL-2.0-or-later; see LICENSE and NOTICES.md in that package.\n')
        for name in ['LICENSE', 'MIT-LICENSE', 'NOTICES.md']:
            install.writestr(name, full.read(name))
    manifest['downloads/' + quick_zip.name] = hashlib.sha256(quick_zip.read_bytes()).hexdigest()
    # The release script owns the explicit public-source allowlist. Never copy
    # the development workspace, private fixtures, or its third-party trees wholesale.
    source_root = page / 'source'
    source_root.mkdir(exist_ok=True)
    with zipfile.ZipFile(downloads / names[0]) as archive:
        for member in archive.infolist():
            rel = Path(member.filename)
            assert not rel.is_absolute() and '..' not in rel.parts
            assert rel.suffix.lower() not in ('.rom', '.d64', '.crt', '.bin') or rel.name == 'c64_palette.bin'
            destination = source_root / rel
            destination.parent.mkdir(parents=True, exist_ok=True)
            destination.write_bytes(archive.read(member))
    text = (ROOT / 'docs/C64_PUBLIC_GUIDE.md').read_text(encoding='utf-8')
    (page / 'README.md').write_text(text, encoding='utf-8')
    body = markdown.markdown(text, extensions=['tables', 'fenced_code', 'toc'])
    css = '''body{margin:0;background:#10151c;color:#e7edf5;font:17px/1.65 system-ui,sans-serif}
main{max-width:1040px;margin:auto;padding:28px 24px 70px}a{color:#8ed8ff}h1,h2,h3{line-height:1.2;scroll-margin-top:24px}
h1{font-size:clamp(2rem,5vw,3.2rem)}h2{margin-top:2.3em;padding-top:.6em;border-top:1px solid #35414e}
table{display:block;overflow:auto;border-collapse:collapse;width:100%;margin:1.3em 0}th,td{border:1px solid #45515f;padding:10px 14px;text-align:left}
th{background:#263644}tr:nth-child(even){background:#19222c}pre{overflow:auto;background:#080c12;padding:18px;border-radius:8px}
code{font-size:.92em}strong{color:#fff}@media(max-width:600px){main{padding:18px 14px}th,td{padding:8px;font-size:15px}}'''
    (page / 'index.html').write_text('<!doctype html><html lang="en"><head><meta charset="utf-8">'
        '<meta name="viewport" content="width=device-width,initial-scale=1">'
        '<meta name="description" content="C64 on TS2068 and PicoCart: downloads, ROM paths, keyboard, media menu, video and performance.">'
        '<title>C64 emulator · TS2068 + PicoCart</title><style>' + css + '</style></head><body><main>'
        + body + '</main></body></html>\n', encoding='utf-8')
    quick_text = (ROOT / 'docs/C64_QUICKSTART.md').read_text(encoding='utf-8')
    (page / 'QUICKSTART.md').write_text(quick_text, encoding='utf-8')
    quick_body = markdown.markdown(quick_text, extensions=['tables', 'fenced_code', 'toc'])
    (page / 'quickstart.html').write_text('<!doctype html><html lang="en"><head><meta charset="utf-8">'
        '<meta name="viewport" content="width=device-width,initial-scale=1">'
        '<meta name="description" content="Install C64 on PicoCart: firmware, required ROMs and runtime files, Omega Race and Christmas demo.">'
        '<title>C64 PicoCart Quickstart</title><style>' + css + '</style></head><body><main>'
        + quick_body + '</main></body></html>\n', encoding='utf-8')
    (page / 'SHA256SUMS.txt').write_text(''.join(f'{digest}  {name}\n' for name, digest in manifest.items()), encoding='utf-8')
    (page / 'manifest.json').write_text(json.dumps({'downloads': manifest,
        'binary_hashes': json.loads((ROOT / 'build/sizes.json').read_text()),
        'validation': 'See source/docs/VALIDATION.md. Model results are not physical-board measurements.'}, indent=2) + '\n', encoding='utf-8')
    print(page)


if __name__ == '__main__':
    main()
