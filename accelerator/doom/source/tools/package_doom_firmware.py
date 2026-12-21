"""Compose the dedicated RP2354 image; no filesystem or external assets needed."""
from pathlib import Path
import hashlib,json,sys
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
import uf2

def main():
    clock=int(sys.argv[1]) if len(sys.argv)>1 else 150
    if clock not in (150,200,252,300):raise ValueError('Unsupported clock profile')
    out=ROOT/'build/doom'
    code=(out/'picocart/src/doom_tiny.bin').read_bytes()
    assets=(ROOT/'third_party/rp2040-doom/doom1.whx').read_bytes()
    if len(code)>0x40000:raise ValueError('Native code overlaps WHX assets at flash +0x40000')
    audio=(out/'doom-ay.bin').read_bytes()
    audio_report=json.loads((out/'doom-ay.json').read_text())
    if (audio_report['offset']!=0x40000+len(assets) or audio_report['bytes']!=len(audio)
        or audio_report['sha256']!=hashlib.sha256(audio).hexdigest()):
        raise ValueError('Regenerate harmonic audio: layout/checksum mismatch')
    end=0x40000+len(assets)+len(audio)
    if end>0x200000:raise ValueError('Image exceeds RP2354 2 MiB internal flash')
    image=bytearray(b'\xff'*end);image[:len(code)]=code;image[0x40000:0x40000+len(assets)]=assets;image[0x40000+len(assets):]=audio
    binary=out/'picocart-doom-experimental.bin';binary.write_bytes(image)
    target=out/'picocart-doom-experimental.uf2'
    uf2.convert(binary,target,0x200000)
    cart=(out/'doom-cart.bin').read_bytes();assert len(cart)==16384
    (out/'DOOM Frontend.dck').write_bytes(bytes([0,0,0,0,0,2,3,0,0])+cart)
    evidence={'target':'RP2354B PicoCart only','experimental':True,'code_bytes':len(code),
              'asset_offset':0x40000,'asset_bytes':len(assets),'audio_bytes':len(audio),'flash_bytes':end,
              'internal_flash_remaining':0x200000-end,'external_assets_required':False,
              'sound':'speech2ay harmonic3 SFX, one effect, 60 Hz AY IRQ','clock_mhz':clock,'sha256':hashlib.sha256(target.read_bytes()).hexdigest()}
    (out/'firmware-layout.json').write_text(json.dumps(evidence,indent=2)+'\n')
    (out/f'picocart-doom-{clock}mhz-experimental.uf2').write_bytes(target.read_bytes())
    print(json.dumps(evidence,indent=2))

if __name__=='__main__':main()
