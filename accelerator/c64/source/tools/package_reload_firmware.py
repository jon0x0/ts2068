"""Verify UF2 payload/address bounds and package firmware with source/evidence."""
from pathlib import Path
import hashlib,json,struct,zipfile
root=Path(__file__).resolve().parents[1];dist=root/'dist'
uf2=dist/'PicoCart_IO_PUSH_2.7.1_USB_Reload_Experimental.uf2'
raw=(root/'build/reload-firmware/romemu.bin').read_bytes();packed=uf2.read_bytes()
assert len(packed)%512==0 and len(packed)//512==(len(raw)+255)//256
for i,at in enumerate(range(0,len(packed),512)):
    a,b,flags,address,n,index,total,family=struct.unpack_from('<8I',packed,at)
    assert (a,b,flags,n,index,total,family)==(0x0a324655,0x9e5d5157,0x2000,256,i,len(packed)//512,0xe48bff59)
    assert address==0x10000000+i*256 and address+n<=0x10080000
    assert struct.unpack_from('<I',packed,at+508)[0]==0x0ab16f30
    assert packed[at+32:at+288]==raw[i*256:(i+1)*256].ljust(256,b'\0')
archive=dist/'PicoCart-USB-Reload-Fix.zip'
paths=[uf2,dist/'picocart-usb-reload.patch',dist/'picocart-usb-reload-SHA256.json',root/'docs/PICOCART_USB_RELOAD.md',root/'tools/build_reload_firmware.py',root/'tools/test_cart_reload.sh',root/'tools/package_reload_firmware.py',root/'tests/test_cart_reload.c',root/'build/usb-reload-tests.log',root/'build/usb-reload-baseline-test.log']
paths+=sorted((root/'firmware/usb-reload').rglob('*'))
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED) as z:
    for p in paths:
        if p.is_file():z.write(p,p.name if p.parent==dist else str(p.relative_to(root)))
    ql=root.parent/'QLEmu2068';sdk=(root/'../../megabank/pico-sdk').resolve()
    for p,name in [(ql/'runtime/firmware/picocart/LICENSE','licenses/PicoCart-MIT.txt'),(sdk/'LICENSE.TXT','licenses/Pico-SDK.txt'),(sdk/'lib/tinyusb/LICENSE','licenses/TinyUSB.txt'),(ql/'third_party/ajtaji68k/LICENSE','licenses/ajtaji68k.txt')]:
        if p.exists():z.write(p,name)
    for name in ['LICENSE','FATFS-LICENSE.txt','NEWLIB-LICENSE.txt','GCC-RUNTIME-LICENSE.txt']:
        p=ql/'runtime'/name
        if p.exists():z.write(p,'licenses/runtime-'+name)
    evidence=root/'build/cartridge-legacy-zero-ay-cycle-joystick-reloadfw.json'
    if evidence.exists():
        report=json.loads(evidence.read_text());assert report['firmware']['bin']==hashlib.sha256(raw).hexdigest()
        z.write(evidence,'evidence/'+evidence.name)
with zipfile.ZipFile(archive) as z:assert z.testzip() is None
(dist/'PicoCart-USB-Reload-Fix.SHA256.txt').write_text(hashlib.sha256(archive.read_bytes()).hexdigest()+'  '+archive.name+'\n'+hashlib.sha256(packed).hexdigest()+'  '+uf2.name+'\n')
print('UF2 verified: all blocks below filesystem/settings; payload exactly matches built binary.')
print(archive,archive.stat().st_size,'bytes')
