"""Check staged Pages links, archives, manifests and multi-demo pair equality."""
from pathlib import Path
from html.parser import HTMLParser
from urllib.parse import urlsplit,unquote
import argparse,hashlib,json,zipfile

def sha(data):return hashlib.sha256(data).hexdigest()
class Links(HTMLParser):
    def __init__(self):super().__init__();self.links=[];self.ids=[]
    def handle_starttag(self,tag,attrs):
        attrs=dict(attrs)
        if 'id' in attrs:self.ids.append(attrs['id'])
        if tag=='a' and 'href' in attrs:self.links.append(attrs['href'])
        if tag=='img':self.links.append(attrs['src']);assert attrs.get('alt')

def main():
    p=argparse.ArgumentParser();p.add_argument('hub',type=Path);a=p.parse_args();hub=a.hub.resolve()
    ql=hub/'accelerator/ql';multi=hub/'accelerator/picocart/multidemo'
    for path in [hub/'index.html',ql/'index.html',ql/'quickstart.html',multi/'index.html']:
        parser=Links();parser.feed(path.read_text(encoding='utf-8'));assert len(parser.ids)==len(set(parser.ids))
        for link in parser.links:
            url=urlsplit(link)
            if url.scheme or url.netloc:continue
            target=(path.parent/unquote(url.path or path.name)).resolve()
            assert target.is_relative_to(hub)
            if target.is_dir():target/='index.html'
            assert target.is_file(),(path,link)
            if url.fragment and target.suffix=='.html':
                other=Links();other.feed(target.read_text(encoding='utf-8'));assert url.fragment in other.ids,(path,link)
    manifest=json.loads((ql/'manifest.json').read_text())
    actual={p.relative_to(ql).as_posix() for p in ql.rglob('*') if p.is_file() and p.name!='manifest.json'}
    # Nested manifests belong to source and remain part of the outer inventory.
    actual={p.relative_to(ql).as_posix() for p in ql.rglob('*') if p.is_file() and p!=ql/'manifest.json'}
    assert actual==set(manifest)
    for n,info in manifest.items():
        b=(ql/n).read_bytes();assert len(b)==info['bytes'] and sha(b)==info['sha256'],n
    for path in (ql/'downloads').glob('*.zip'):
        with zipfile.ZipFile(path) as z:
            assert z.testzip() is None
            if 'SHA256SUMS.txt' in z.namelist():
                for line in z.read('SHA256SUMS.txt').decode().splitlines():
                    digest,n=line.split('  ',1);assert sha(z.read(n))==digest,(path,n)
    pair={n:(ql/'downloads'/n).read_bytes() for n in ['QL2068.DCK','QL2068.APC']}
    with zipfile.ZipFile(ql/'downloads/QL2068-experimental-2026-12-19.zip') as z:
        for n,b in pair.items():assert z.read(n)==b
        assert not any('brucelee' in n.lower() for n in z.namelist())
    with zipfile.ZipFile(ql/'downloads/QL2068-source-2026-12-19.zip') as z:
        for n in z.namelist():
            if n!='SHA256SUMS.txt':assert z.read(n)==(ql/n).read_bytes(),n
        assert 'source/runtime/clock300/build/ajtaji-core-arm.c' in z.namelist()
        assert 'source/tools/build_ql_spans_portable.sh' in z.namelist()
        assert not any('/target/' in n or '__pycache__' in n or 'CMakeCache' in n for n in z.namelist())
    with zipfile.ZipFile(ql/'downloads/QL_WriteSpans_300MHz_Candidate.zip') as z:
        assert z.read('compatible-defaults/QL2068.DCK')==pair['QL2068.DCK']
        assert z.read('tracked-cartridge/QL2068.APC')!=pair['QL2068.APC']
        assert z.read('complete-source.zip')==(ql/'downloads/QL2068-source-2026-12-19.zip').read_bytes()
        assert 'firmware/PicoCart_300MHz_QL_WriteSpans.uf2' in z.namelist()
        assert 'not been flashed' in z.read('README.md').decode()
    record=json.loads((multi/'manifest.json').read_text())
    name=next(n for n in record['downloads'] if n.endswith('.zip'))
    with zipfile.ZipFile(multi/'downloads'/name) as z,zipfile.ZipFile(multi/'downloads'/record['previous_archive']) as old:
        assert z.testzip() is None;assert set(z.namelist())==set(old.namelist())==set(record['files'])
        for n in z.namelist():
            b=z.read(n);assert sha(b)==record['files'][n]['sha256']
            assert b==(pair[n] if n in pair else old.read(n)),n
    print('PASS: Pages links/anchors, complete QL manifest, archive hashes, extracted source, candidate separation, matching main/multi-demo pair; all other compilation files unchanged.')

if __name__=='__main__':main()
