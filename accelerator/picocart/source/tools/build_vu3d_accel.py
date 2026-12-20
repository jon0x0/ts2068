"""Reproducible accelerated cartridge, retaining the original compressed VU-3D.

No original media is modified. This builder requires the finished cartridge
with the wineglass example and direct keyboard scanner.
"""
from pathlib import Path
import argparse, hashlib, struct, sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from algorithm import fnv,validate
from tapio import symbols
ROOT=Path(__file__).resolve().parents[1]

def build(source,bridge,apc,output):
    source=Path(source).read_bytes();bridge_path=Path(bridge);bridge=bridge_path.read_bytes()
    expected='a0610cab84f05ae3dcbbc70c4134bdd5d2caf83ff0270f3c73071a7f15e6826c'
    if hashlib.sha256(source).hexdigest()!=expected:
        raise ValueError('Expected the final VU-3D.dck; refuse to patch another revision')
    if len(bridge)>0x5c0:raise ValueError('Bridge overlaps its private stack')
    original=source[9:];image=bytearray(b'\xff'*65536)
    image[:0x6000]=bytes(0x6000)
    image[:0x54e2]=original[0x600:0x5ae2]
    image[0x8000:0xa000]=original[:0x2000]
    syms=symbols(bridge_path.with_suffix('.sym'))
    # Equal-width numeric substitutions preserve every BASIC line length.
    for old,label in [(b'\xc030720','startup_entry'),(b'\xc030725','application_entry')]:
        new=b'\xc0'+str(syms[label]).encode('ascii')
        assert len(new)==len(old)
        assert image[0x8000:0x8400].count(old)==1
        image[0x8000:0x8400]=image[0x8000:0x8400].replace(old,new)
    # Expand the initial copy from 0120 to 0160 bytes without moving any
    # tokenized BASIC lines. This includes the new hook after the scanner.
    needle=b'"26706",\xb0"32"'
    assert image[0x8000:0x8400].count(needle)==1
    image[0x8000:0x8400]=image[0x8000:0x8400].replace(needle,b'"26706",\xb0"96"')
    image[0xa000:0xc000]=bytes(0x2000)
    image[0xb1f0:0xb1f4]=b'MBPC'
    image[0xe000:0x10000]=bytes(0x2000)
    image[0xe000:0xe000+len(bridge)]=bridge
    # Relocate the existing LZSS streams into DOCK chunks 0, 1, 2.
    for addr,old,new in [(0x840b,0x8600,0),(0x840e,0x8d25,0x725),
                         (0x8417,0x8d25,0x725),(0x841a,0xdae2,0x54e2)]:
        assert struct.unpack_from('<H',image,addr)[0]==old
        struct.pack_into('<H',image,addr,new)
    assert image[0x8422:0x8427]==bytes.fromhex('afd3fffbc9')
    image[0x8422:0x8427]=bytes.fromhex('c3406a0000')
    # Reader: choose chunk 0/1/2 for source ranges 0000/2000/4000.
    image[0x848f]=0x20;image[0x8493]=0x40
    image[0x8497]=4;image[0x849b]=1;image[0x849f]=2
    # Bootstrap copies 8400..855F to 6900..6A5F, including this hook.
    hook=bytes.fromhex('3e80d3f42100e011006201')+struct.pack('<H',len(bridge))+bytes.fromhex('edb0afd3f4c30062')
    image[0x8540:0x8540+len(hook)]=hook
    for a in (0x8414,0x8420):
        assert struct.unpack_from('<H',image,a)[0]==0x6927
    gray=(ROOT/'build/vu3d-gray.bin').read_bytes()
    assert len(gray)<0x1200
    image[0xec00:0xec00+len(gray)]=gray
    controls=bytearray((ROOT/'build/vu3d-controls.bin').read_bytes())
    assert len(controls)<0xf0
    cs=symbols(ROOT/'build/vu3d-controls.sym')
    struct.pack_into('<H',controls,cs['view_mode_ptr']-0x6800,syms['view_mode'])
    image[0x8600:0x8600+len(controls)]=controls
    descriptors=[2,2,3,0,2,3,0,3]
    dck=bytes([0]+descriptors)+b''.join(image[i*8192:(i+1)*8192] for i,d in enumerate(descriptors) if d)
    module=bytearray(Path(apc).read_bytes());validate(module,'picocart')
    binding=fnv(image);binding=((binding^0x30)*16777619)&0xffffffff;binding=((binding^0x20)*16777619)&0xffffffff
    struct.pack_into('<I',module,20,binding)
    output=Path(output);output.parent.mkdir(parents=True,exist_ok=True)
    output.with_suffix('.dck').write_bytes(dck);output.with_suffix('.apc').write_bytes(module)
    print(output, len(dck),'DCK bytes;',len(module),'APC bytes')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--source',default='../cartridges/VU-3D.dck');p.add_argument('--bridge',default='build/vu3d-bridge.bin')
    p.add_argument('--apc',default='build/vu3d-native.apc');p.add_argument('--output',default='build/VU-3D-PicoCartAccel')
    a=p.parse_args();build(a.source,a.bridge,a.apc,a.output)
