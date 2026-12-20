"""Stage a scoped VU-3D release without changing unrelated apps or firmware."""
from pathlib import Path
import argparse,hashlib,json,re,shutil,subprocess,sys,zipfile
from prepare_picocart_pages import markdown,page,put,archive

ROOT=Path(__file__).resolve().parents[1]
BUILD=ROOT/'build'
VERSION='0.14'
DATE='2026-12-20'

def sha(data):return hashlib.sha256(data).hexdigest()

def checked_zip(path):
    with zipfile.ZipFile(path) as z:
        assert z.testzip() is None,path
        files={n:z.read(n) for n in z.namelist() if not n.endswith('/')}
    if 'SHA256SUMS.txt' in files:
        for line in files['SHA256SUMS.txt'].decode().splitlines():
            digest,name=line.split('  ',1);assert sha(files[name])==digest,(path,name)
    return files

def publish(hub):
    hub=Path(hub).resolve();site=hub/'accelerator/picocart';multi=site/'multidemo'
    previous=json.loads((multi/'manifest.json').read_text(encoding='utf-8'))
    if previous['archive_date']==DATE:
        # A staged rerun must still compare against the published predecessor,
        # rather than treating its own new archive as the old release.
        name=previous['previous_archive'];data=(multi/'downloads'/name).read_bytes()
        previous['archive_date']=name[len('PicoCart-Multi-Demo-'):-4]
        previous['downloads']={n:v for n,v in previous['downloads'].items() if n.endswith('.uf2')}
        previous['downloads'][name]={'bytes':len(data),'sha256':sha(data)}
    previous_name=next(n for n in previous['downloads'] if n.endswith('.zip'))
    previous_bytes=(multi/'downloads'/previous_name).read_bytes()
    assert sha(previous_bytes)==previous['downloads'][previous_name]['sha256']
    baseline=checked_zip(multi/'downloads'/previous_name)
    old_multi_html=(multi/'index.html').read_text(encoding='utf-8')
    carried_ql_note=re.search(r'<p><strong>QL update.*?</p>',old_multi_html,re.S)
    old_emulators=re.search(r'<section id="emulators".*?</section>',old_multi_html,re.S)
    old_files={p.relative_to(site).as_posix():sha(p.read_bytes()) for p in site.rglob('*') if p.is_file()}
    release=checked_zip(BUILD/f'VU-3D-PicoCartAccel-v{VERSION}.zip')
    pair={name:release[name] for name in ['VU-3D-PicoCartAccel.dck','VU-3D-PicoCartAccel.apc']}
    put(site/f'downloads/VU-3D-PicoCartAccel-v{VERSION}.zip',(BUILD/f'VU-3D-PicoCartAccel-v{VERSION}.zip').read_bytes())
    source={k[7:]:v for k,v in release.items() if k.startswith('source/')}
    source['README.md']=release['README.md'];source['LICENSE']=release['LICENSE-new-source.txt'];source['NOTICE.txt']=release['NOTICE.txt']
    source['docs/VU-3D-PicoCartAccel.md']=release['README.md']
    source['docs/VU-3D-PicoCartAccel-history.md']=release['docs/history-through-v0.12.md']
    archive(site/f'downloads/VU-3D-PicoCartAccel-v{VERSION}-Source.zip',source)
    for name,data in pair.items():put(site/'examples/vu3d'/name,data)
    for name,data in release.items():
        if name.startswith('source/'):
            # The generic runtime remains the published v2.1 baseline; this
            # update owns the application, its bridge, tests and tools only.
            rel=name[7:]
            if rel.startswith(('host/vu3d','modules/vu3d','tests/test_vu3d','tests/vu3d','tools/build_vu3d','tools/package_vu3d')):
                put(site/name,data)
    for name in ['tools/publish_vu3d.py','tools/build_picocart_multidemo.py','tools/prepare_picocart_pages.py','docs/accelerator-examples.md','docs/picocart-acceleration-article.md','docs/picocart-source-build.md']:
        put(site/'source'/name,(ROOT/name).read_bytes())
    put(site/'source/docs/VU-3D-PicoCartAccel.md',release['README.md'])
    put(site/'source/docs/VU-3D-PicoCartAccel-history.md',release['docs/history-through-v0.12.md'])
    put(site/'VU-3D-PicoCartAccel.md',release['README.md'])
    for name in ['vu3d-v14-hdmi.json','vu3d-v14-native.json','vu3d-v14-ula.json','vu3d-v14-fallback.json']:
        put(site/'evidence'/name,(BUILD/name).read_bytes())
    put(site/'evidence/vu3d-v0.14-validation.json',release['validation.json'])
    for src,dst in [('mode9-window','vu3d-mode9'),('plain','vu3d-plain'),('hires','vu3d-hires')]:
        put(site/f'images/{dst}.png',release[f'previews/{src}.png'])
    guide=release['README.md'].decode('utf-8')
    body=f'<p class="notice"><strong>VU-3D-PicoCartAccel v{VERSION}</strong> · <a href="downloads/VU-3D-PicoCartAccel-v{VERSION}.zip">Matching DCK/APC, guide and source</a> · <a href="downloads/VU-3D-PicoCartAccel-v{VERSION}-Source.zip">Source ZIP</a> · <a href="multidemo/">Multi-demo bundle</a></p>'
    body+='<figure><img src="images/vu3d-mode9.png" alt="VU-3D red Gouraud wineglass in 512-pixel Mode 9"><figcaption>Mode 9 software capture. Original hardware confirmation of the updated build remains pending.</figcaption></figure>'
    body+='<figure><img src="images/vu3d-plain.png" alt="VU-3D standard ECM with native red ink and dithered shading"><figcaption>ECM STD: native ink/paper attributes, with ULA+ disabled.</figcaption></figure>'+markdown(guide)
    rendered=page('VU-3D-PicoCartAccel v'+VERSION,body)
    rendered=re.sub(r'Experimental accelerator runtime v2\.1 · [^<]+ · ',f'VU-3D-PicoCartAccel v{VERSION} · 20 December 2026 · ',rendered)
    put(site/'vu3d.html',rendered)
    article=(ROOT/'docs/picocart-acceleration-article.md').read_text(encoding='utf-8')
    for name in ['execution-cycles.txt','terrain-mesh-fast-v0.10.txt','writing-accelerator-modules.md','picocart-source-build.md','fireplace-sim.md','accelerator-simulator.md']:
        article=article.replace(']('+name,'](https://jon0x0.github.io/ts2068/accelerator/picocart/source/docs/'+name)
    put(site/'article.md',article)
    p=site/'index.html';text=p.read_text(encoding='utf-8')
    text=text.replace('VU-3D-PicoCartAccel-v0.12.zip',f'VU-3D-PicoCartAccel-v{VERSION}.zip')
    text=text.replace('Download VU-3D v0.12',f'Download VU-3D v{VERSION}')
    text=text.replace('VU-3D v0.12',f'VU-3D v{VERSION}')
    marker='<article id="article">';a=text.index(marker)+len(marker);b=text.index('</article>',a)
    text=text[:a]+markdown(article)+text[b:]
    caption='VU-3D v0.14: P for Picture, G for the enhanced viewer, S for surfaces. B toggles Gouraud; V cycles ECM STD, ECM ULA+, highres and Mode 9 where supported. C twice selects red. Hold 5–8 to rotate; M/R and N/F take one small step per press. Standard ECM works without ULA+. <a href="vu3d.html">Current guide and downloads</a>.'
    text,n=re.subn(r'<figure><img src="images/vu3d-(?:red|mode9)\.png".*?</figure>',lambda _: '<figure><img src="images/vu3d-mode9.png" width="1024" alt="VU-3D v0.14 red Gouraud shading in Mode 9"><figcaption>'+caption+'</figcaption></figure>',text,count=1,flags=re.S)
    assert n==1,'VU-3D figure not found'
    if '>Controls and video modes</a>' not in text:
        text=text.replace(f'<a class="download" href="downloads/VU-3D-PicoCartAccel-v{VERSION}.zip">Download VU-3D v{VERSION}</a>',f'<a class="download" href="downloads/VU-3D-PicoCartAccel-v{VERSION}.zip">Download VU-3D v{VERSION}</a> · <a href="vu3d.html">Controls and video modes</a>')
    text=re.sub(r'Experimental accelerator runtime v2\.1 · [^<]+ · ',f'Accelerator examples · VU-3D v{VERSION} update · 20 December 2026 · ',text)
    put(p,text)
    put(site/'source/README.md',(ROOT/'docs/picocart-source-build.md').read_bytes())
    p=site/'README.md';text=p.read_text(encoding='utf-8')
    text=text.replace('VU-3D v0.12 requires both new files; an existing runtime v2.1 needs no reflash.', 'VU-3D v0.14 requires both matching files. Existing v2.1 supports ECM/highres; Mode 9 uses CPU Fast v2.10. See [the VU-3D guide](vu3d.html).')
    put(p,text)
    # Update the general source download in place, preserving its unrelated
    # files and the existing firmware source. Its entry path stays stable.
    general_path=site/'downloads/picocart-accelerator-source-v2.1.zip'
    general=checked_zip(general_path);general.pop('SHA256SUMS.txt',None)
    for name in list(general):
        candidate=site/'source'/name
        if candidate.is_file():general[name]=candidate.read_bytes()
    for name in ['host/vu3d_mode9.inc','tools/package_vu3d_accel_v14.py','tools/publish_vu3d.py','tools/build_picocart_multidemo.py','build/vu3d-current-compiled.inc','docs/VU-3D-PicoCartAccel-history.md']:
        candidate=site/'source'/name
        if not candidate.is_file():put(candidate,(ROOT/name).read_bytes())
        general[name]=candidate.read_bytes()
    archive(general_path,general)
    # Curate from the latest published archive. Do not scan the physical
    # drive, which may contain private media or unrelated local experiments.
    stage=BUILD/f'vu3d-multidemo-content-{DATE}';stage.mkdir(exist_ok=True)
    for name,data in baseline.items():
        target=(stage/name).resolve();assert target.is_relative_to(stage.resolve()),name;put(target,data)
    changed=[]
    for name,data in pair.items():
        key=next(k for k in baseline if k.casefold()==name.casefold());put(stage/key,data);changed.append(key)
    runtime=next(n for n in previous['downloads'] if n.startswith('PicoCart_CPU_') and n.endswith('.uf2'))
    development=next(n for n in previous['downloads'] if n.endswith('.uf2') and n!=runtime)
    note=f'Curated update of the {previous["archive_date"]} published multi-demo: only the VU-3D pair is replaced with v{VERSION}.'
    subprocess.run([sys.executable,str(ROOT/'tools/build_picocart_multidemo.py'),'--drive',str(stage),'--site',str(hub),'--development-firmware',str(multi/'downloads'/development),'--development-name',development,'--runtime-firmware',str(multi/'downloads'/runtime),'--date',DATE,'--source-note',note,'--change-note','Only the matching VU-3D v0.14 DCK/APC pair has changed; all other content files are byte-identical to the previous archive.'],check=True)
    multi_html=(multi/'index.html').read_text(encoding='utf-8')
    if carried_ql_note:
        ql_note=carried_ql_note[0].replace('All other archived files are unchanged.', 'That December 19 update changed only the QL pair; this December 20 archive also updates VU-3D as described below.')
        multi_html=multi_html.replace('<section id="firmware">',ql_note+'<section id="firmware">',1)
    if old_emulators:
        new_emulators=re.search(r'<section id="emulators".*?</section>',multi_html,re.S)
        if new_emulators:multi_html=multi_html[:new_emulators.start()]+old_emulators[0]+multi_html[new_emulators.end():]
    put(multi/'index.html',multi_html)
    put(multi/'build_snapshot.py',(ROOT/'tools/build_picocart_multidemo.py').read_bytes())
    current=json.loads((multi/'manifest.json').read_text(encoding='utf-8'))
    current.update(previous_archive=previous_name,previous_archive_sha256=sha(previous_bytes),
        added_or_updated_files=changed,vu3d_version=VERSION)
    for key in ['original_archive_date','base_archive','base_archive_sha256']:
        if key in previous:current[key]=previous[key]
    put(multi/'manifest.json',json.dumps(current,indent=2)+'\n')
    new_name=f'PicoCart-Multi-Demo-{DATE}.zip';new_files=checked_zip(multi/'downloads'/new_name)
    assert new_files.keys()==baseline.keys()
    for name,data in baseline.items():assert new_files[name]==(pair[name] if name in pair else data),name
    for name,record in previous['downloads'].items():
        if name.endswith('.uf2'):assert sha((multi/'downloads'/name).read_bytes())==record['sha256'],name
    assert (multi/'downloads'/previous_name).read_bytes()==previous_bytes
    for suffix in ['dck','apc']:
        name=f'VU-3D-PicoCartAccel.{suffix}';assert new_files[name]==(site/'examples/vu3d'/name).read_bytes()==release[name]
    # Refresh only after all nested archives, instructions and source copies.
    manifest={p.relative_to(site).as_posix():{'bytes':p.stat().st_size,'sha256':sha(p.read_bytes())} for p in sorted(site.rglob('*')) if p.is_file() and p not in [site/'manifest.json',site/'SHA256SUMS.txt']}
    put(site/'manifest.json',json.dumps(manifest,indent=2)+'\n')
    put(site/'SHA256SUMS.txt',''.join(v['sha256']+'  '+k+'\n' for k,v in manifest.items()))
    changed_paths=[n for n,v in manifest.items() if old_files.get(n)!=v['sha256']]
    report=dict(version=VERSION,archive=new_name,previous_archive=previous_name,files=current['file_count'],
        cartridges=current['root_cartridge_count'],only_vu3d_content_changed=True,firmware_unchanged=True,
        old_archives_preserved=True,source_and_binary_pair_match=True,changed_paths=changed_paths)
    put(BUILD/'vu3d-v14-publication.json',json.dumps(report,indent=2)+'\n')
    print(json.dumps({k:v for k,v in report.items() if k!='changed_paths'},indent=2))

if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('--hub',type=Path,required=True);publish(parser.parse_args().hub)
