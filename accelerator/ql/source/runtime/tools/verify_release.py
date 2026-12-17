"""Verify archive completeness, path safety, every checksum and installable files."""
from pathlib import Path,PurePosixPath
import hashlib,json,struct,sys,zipfile
from package import validate
def verify(path,extract=None):
    with zipfile.ZipFile(path) as archive:
        names=archive.namelist();assert len(names)==len(set(names)),'duplicate archive entry'
        for name in names:
            p=PurePosixPath(name)
            assert not p.is_absolute() and '..' not in p.parts and '\\' not in name and ':' not in name,name
        sums=archive.read('SHA256SUMS.txt').decode().splitlines()
        covered={}
        for line in sums:
            digest,name=line.split('  ',1)
            assert name not in covered and len(digest)==64,name
            assert hashlib.sha256(archive.read(name)).hexdigest()==digest,name
            covered[name]=digest
        assert set(covered)==set(names)-{'SHA256SUMS.txt'},'uncovered archive entries'
        manifest=json.loads(archive.read('release-manifest.json'))
        assert manifest['version']=='2.3-experimental' and manifest['physical_hardware_tested'] is False
        for name,record in manifest['files'].items():
            assert record['sha256']==covered[name] and record['bytes']==len(archive.read(name)),name
        assert set(manifest['files'])==set(names)-{'SHA256SUMS.txt','release-manifest.json'}
        firmware=archive.read('firmware/PicoCart_Runtime_2.3_Experimental.uf2')
        assert len(firmware)%512==0
        for offset in range(0,len(firmware),512):
            fields=struct.unpack_from('<8I',firmware,offset)
            assert fields[:3]==(0x0a324655,0x9e5d5157,0x2000)
            assert fields[7]==0xe48bff59 and fields[4]==256
            assert fields[3]==0x10000000+(offset//512)*256 and fields[3]+256<=0x10080000
            assert fields[5]==offset//512 and fields[6]==len(firmware)//512
            assert struct.unpack_from('<I',firmware,offset+508)[0]==0x0ab16f30
        for name in ('MEMTEST','RSCHECK'):
            dck=archive.read(f'cartridges/{name}.DCK')
            assert len(dck)==16393 and dck[:9]==bytes([0,0,0,0,0,2,3,0,0])
            assert dck[9+0x31f0:9+0x31f4]==b'MBPC'
            validate(archive.read(f'cartridges/{name}.APC'))
        assert archive.testzip() is None
        if extract:
            destination=Path(extract).resolve();destination.mkdir(parents=True,exist_ok=True)
            for name in names:
                target=(destination/name).resolve();target.relative_to(destination)
                target.parent.mkdir(parents=True,exist_ok=True)
                data=archive.read(name)
                if target.exists():assert target.read_bytes()==data,f'existing file differs: {name}'
                else:target.write_bytes(data)
        return {'archive':Path(path).name,'files':len(names),'checksums_passed':True,
                'firmware_and_pairs_passed':True,'extracted':bool(extract)}
if __name__=='__main__':
    if len(sys.argv)<2:raise SystemExit('usage: verify_release.py ZIP [EXTRACT_DIRECTORY]')
    print(json.dumps(verify(sys.argv[1],sys.argv[2] if len(sys.argv)>2 else None),indent=2))
