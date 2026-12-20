"""Publish the verified December 19 pair, candidate and curated multi-demo update."""
from pathlib import Path
import argparse,hashlib,html,json,os,re,shutil,zipfile
import markdown
from publish_ql import archive,copy,digest

ROOT=Path(__file__).resolve().parents[1]
STAMP='2026-12-19'

def write(path,text):
    path.parent.mkdir(parents=True,exist_ok=True)
    path.write_bytes(text.encode('utf-8'))

def inventory(page,downloads_only=False):
    files={p.relative_to(page).as_posix():p for p in sorted(page.rglob('*'))
           if p.is_file() and p.name not in {'manifest.json','SHA256SUMS.txt'}}
    checks={n:p for n,p in files.items() if not downloads_only or n.startswith('downloads/')}
    write(page/'SHA256SUMS.txt',''.join(f'{digest(p)}  {n}\n' for n,p in checks.items()))
    manifest={p.relative_to(page).as_posix():{'bytes':p.stat().st_size,'sha256':digest(p)}
              for p in sorted(page.rglob('*')) if p.is_file() and p!=page/'manifest.json'}
    write(page/'manifest.json',json.dumps(manifest,indent=2)+'\n')

def render(page,name,source):
    old=(page/name).read_text(encoding='utf-8')
    css=re.search(r'<style>(.*?)</style>',old,re.S).group(1)
    body=markdown.markdown(source,extensions=['tables','fenced_code','toc'])
    write(page/name,'<!doctype html><html lang="en"><head><meta charset="utf-8">'
          '<meta name="viewport" content="width=device-width,initial-scale=1">'
          '<title>QL emulator · TS2068 + PicoCart</title><style>'+css+'</style></head>'
          '<body><main><nav><a href="../../">2068 projects</a> / '
          '<a href="../picocart/">PicoCart accelerator</a> / QL</nav>'+body+'</main></body></html>\n')

def update_multi(site,pair):
    page=site/'accelerator/picocart/multidemo'
    before=json.loads((page/'manifest.json').read_text())
    if before['archive_date']==STAMP:
        for n in ['QL2068.DCK','QL2068.APC']:assert before['files'][n]['sha256']==digest(pair/n)
        copy(Path(__file__),page/'update_ql.py')
        return
    oldname=next(n for n in before['downloads'] if n.endswith('.zip'))
    oldpath=page/'downloads'/oldname
    assert digest(oldpath)==before['downloads'][oldname]['sha256']
    with zipfile.ZipFile(oldpath) as z:
        assert z.testzip() is None
        payload={n:z.read(n) for n in z.namelist()}
    assert set(payload)==set(before['files'])
    for n,data in payload.items():assert hashlib.sha256(data).hexdigest()==before['files'][n]['sha256'],n
    changed=['QL2068.DCK','QL2068.APC']
    for n in changed:payload[n]=(pair/n).read_bytes()
    name=f'PicoCart-Multi-Demo-{STAMP}.zip'
    with zipfile.ZipFile(page/'downloads'/name,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
        for n,data in sorted(payload.items()):z.writestr(n,data)
    after=dict(before)
    after.update(archive_date=STAMP,original_archive_date=before.get('original_archive_date',before['archive_date']),
        previous_archive=oldname,previous_archive_sha256=digest(oldpath),
        source_volume='Curated previous multi-demo compilation with the December 19 QL cartridge pair.',
        added_or_updated_files=changed,uncompressed_bytes=sum(map(len,payload.values())),
        files={n:{'bytes':len(b),'sha256':hashlib.sha256(b).hexdigest()} for n,b in sorted(payload.items())})
    after['downloads']={n:v for n,v in before['downloads'].items() if n!=oldname}
    after['downloads'][name]={'bytes':(page/'downloads'/name).stat().st_size,'sha256':digest(page/'downloads'/name)}
    write(page/'manifest.json',json.dumps(after,indent=2)+'\n')
    write(page/'CONTENTS-SHA256.txt',''.join(v['sha256']+'  '+n+'\n' for n,v in after['files'].items()))
    write(page/'SHA256SUMS.txt',''.join(v['sha256']+'  downloads/'+n+'\n' for n,v in after['downloads'].items()))
    text=(page/'index.html').read_text(encoding='utf-8').replace(oldname,name)
    text=text.replace(before['archive_date'],STAMP).replace('17 December 2026','19 December 2026')
    text=text.replace(before['source_volume'].rstrip('.'),after['source_volume'].rstrip('.'))
    text=text.replace(f"{before['uncompressed_bytes']:,}",f"{after['uncompressed_bytes']:,}")
    text=text.replace(f"{(oldpath.stat().st_size+1023)//1024} KiB",f"{((page/'downloads'/name).stat().st_size+1023)//1024} KiB")
    note=('<p><strong>QL update · 19 December:</strong> the compilation now includes the matched '
          'QSound/cached-display cartridge pair. Mode 9 starts when detected, with Mode 7/native fallback; '
          'the right joystick socket defaults to CTL1. Existing compatible shared firmware remains supported. '
          'All other archived files are unchanged. The optional write-tracked build requires its separate '
          'new 300 MHz firmware and is <a href="../../ql/#december-19-update">available from the QL page</a>, '
          'rather than replacing this compilation’s shared firmware.</p>')
    assert '<section id="firmware">' in text
    text=text.replace('<section id="firmware">',note+'<section id="firmware">',1)
    write(page/'index.html',text)
    text=(page/'INSTALL.txt').read_text(encoding='utf-8').replace(oldname,name)
    text=text.replace('17 December 2026','19 December 2026').replace(before['source_volume'],after['source_volume'])
    text=text.replace(f"{before['uncompressed_bytes']:,}",f"{after['uncompressed_bytes']:,}")
    text+='\nDecember 19 QL update: replace both QL2068.DCK and QL2068.APC together.\nMode 9 is preferred when detected; Mode 7/native display are fallbacks.\nThe right joystick socket is CTL1 by default; both shifts + J swaps sockets.\nAll other content and the shared firmware downloads remain unchanged.\nThe separate write-tracked candidate is not the pair in this compilation.\n'
    write(page/'INSTALL.txt',text)
    copy(Path(__file__),page/'update_ql.py')
    with zipfile.ZipFile(page/'downloads'/name) as z:
        assert z.testzip() is None
        for n,data in payload.items():assert z.read(n)==data
    for n in payload:
        if n not in changed:assert after['files'][n]==before['files'][n],n

def main():
    parser=argparse.ArgumentParser();parser.add_argument('--hub',type=Path,required=True);args=parser.parse_args()
    site=args.hub.resolve();page=site/'accelerator/ql';source=page/'source';downloads=page/'downloads'
    # Exact functional evidence is required before public artifacts are copied.
    for case in ['full-modern','defaults-existing-firmware']:
        report=json.loads((ROOT/'build/ql-spans'/case/'arm-results.json').read_text())
        assert report['printed_four_verified'] and report['mode9_printed_four_verified']
        for name,sha in report['tested_artifacts'].items():assert digest(ROOT/name)==sha,name
    skip={'.git','target','build','__pycache__','node_modules','z80'}
    for directory in ['ql','include','src','video','tools','tests','runtime','third_party','docs']:
        for base,dirs,names in os.walk(ROOT/directory):
            dirs[:]=[d for d in dirs if d not in skip]
            for name in names:
                p=Path(base)/name
                if p.suffix not in {'.pyc','.pyo','.log','.o','.stackdump'}:copy(p,source/p.relative_to(ROOT))
    for n in ['NOTICES.md','DEPENDENCIES.json','.gitignore']:copy(ROOT/n,source/n)
    write(source/'.gitignore',(ROOT/'.gitignore').read_text()+'\n# Exact generated core used by the published firmware candidate.\n!runtime/clock300/build/\n!runtime/clock300/build/*\n')
    copy(ROOT/'docs/QL_PUBLIC_BUILD.md',source/'BUILD.md')
    write(source/'README.md','# QLEmu2068 source\n\nDecember 19 QSound, cached-display and default update.\n\n[Guide](../README.md) · [Build](BUILD.md) · [Candidate](docs/QL_WRITE_SPANS.md) · [Notices](NOTICES.md).\n')
    # Bundle exact clock-profile source, not the SDK, build cache or machine paths.
    clock=ROOT/'build/cpu-next/clock-source'
    for folder in ['firmware','include','video','ql']:
        for p in (clock/folder).rglob('*'):
            if p.is_file():copy(p,source/'runtime/clock300'/p.relative_to(clock))
    for n in ['ajtaji-core-arm.c','ajtaji_state.h']:copy(clock/'build'/n,source/'runtime/clock300/build'/n)
    copy(ROOT/'runtime/firmware/picocart/LICENSE',source/'runtime/clock300/ACCELERATOR-LICENSE')
    write(source/'runtime/clock300/README.md','Exact source for the optional 300 MHz QL span candidate. Pico SDK is external and pinned by DEPENDENCIES.json.\n300 MHz / 1.20 V / flash divider 6; strobe-qualified server; experimental 68008 bus model disabled.\nBuild from the source root using tools/build_ql_spans_portable.sh. This firmware has not been flashed.\n')
    for doc,name in [('QL_PUBLIC_GUIDE.md','README.md'),('QL_QUICKSTART.md','QUICKSTART.md')]:copy(ROOT/'docs'/doc,page/name)
    render(page,'index.html',(page/'README.md').read_text(encoding='utf-8'))
    render(page,'quickstart.html',(page/'QUICKSTART.md').read_text(encoding='utf-8'))
    evidence={'write-spans-benchmark.json':'arm-benchmark.json','write-spans-z80.json':'z80-results.json',
              'write-spans-boot.json':'full-modern/arm-results.json','current-defaults-boot.json':'defaults-existing-firmware/arm-results.json',
              'default-controls.json':'app/view-controls-results.json','public-source-rebuild.json':'public-source-rebuild.json'}
    for name,original in evidence.items():copy(ROOT/'build/ql-spans'/original,page/'evidence'/name)
    pair=ROOT/'build/ajtaji/storage'
    for n in ['QL2068.DCK','QL2068.APC']:copy(pair/n,downloads/n)
    # Preserve the earlier downloadable package and publish a new dated standard pair.
    with zipfile.ZipFile(downloads/'QL2068-experimental-2026-12-16.zip') as z:
        payload={n:z.read(n) for n in z.namelist() if n!='SHA256SUMS.txt'}
    for n in ['QL2068.DCK','QL2068.APC']:payload[n]=(pair/n).read_bytes()
    payload['QUICKSTART.md']=(page/'QUICKSTART.md').read_bytes()
    payload['README.txt']=('QL2068 experimental update — 19 December 2026\n\n'
        'Copy the matching QL2068.DCK/APC pair to PICOCART root. No firmware replacement is needed on an existing compatible installation.\n'
        'Mode 9 is preferred when detected; Mode 7/native ECM are fallbacks. Right socket defaults to CTL1; both shifts + J swaps.\n'
        'This is the cached-tile build. The optional eight-pixel write-tracking build needs its separate new 300 MHz firmware.\n'
        'Keep the supplied QL media folder and component notices. No commercial games have been added.\n'
        'Guide: https://jon0x0.github.io/ts2068/accelerator/ql/\n').encode('utf-8')
    with zipfile.ZipFile(downloads/f'QL2068-experimental-{STAMP}.zip','w',zipfile.ZIP_DEFLATED) as z:
        for n,b in sorted(payload.items()):z.writestr(n,b)
        z.writestr('SHA256SUMS.txt',''.join(hashlib.sha256(b).hexdigest()+'  '+n+'\n' for n,b in sorted(payload.items())))
    source_files={p.relative_to(page).as_posix():p for p in source.rglob('*') if p.is_file()}
    archive(downloads/f'QL2068-source-{STAMP}.zip',source_files)
    # Give the candidate its complete published source and component notices too.
    candidate=ROOT/'build/ql-spans/QL_WriteSpans_300MHz_Candidate.zip'
    with zipfile.ZipFile(candidate) as z:contents={n:z.read(n) for n in z.namelist() if n not in {'SHA256.json','SHA256SUMS.txt'}}
    contents['README.md']=(ROOT/'docs/QL_WRITE_SPANS.md').read_bytes()
    contents['complete-source.zip']=(downloads/f'QL2068-source-{STAMP}.zip').read_bytes()
    contents['NOTICES.md']=(ROOT/'NOTICES.md').read_bytes()
    for p in (ROOT/'runtime').glob('*LICENSE*'):contents['notices/'+p.name]=p.read_bytes()
    with zipfile.ZipFile(downloads/candidate.name,'w',zipfile.ZIP_DEFLATED) as z:
        for n,b in sorted(contents.items()):z.writestr(n,b)
        z.writestr('SHA256SUMS.txt',''.join(hashlib.sha256(b).hexdigest()+'  '+n+'\n' for n,b in sorted(contents.items())))
    inventory(page,True)
    update_multi(site,pair)
    inventory(site/'accelerator/picocart')
    print('Published tree staged: standard pair, complete source, separate tracked candidate and multi-demo; other compilation files unchanged.')

if __name__=='__main__':main()
