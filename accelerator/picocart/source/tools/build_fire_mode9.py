"""Build the optional 32-KiB-runtime Fire client and paired mode-9 module."""
from pathlib import Path
import sys,struct
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
import generate_fire_client,module_v2,algorithm
from tapio import symbols

def generate():
 generate_fire_client.generate()
 s=(ROOT/'build/fire-client.asm').read_text()
 s=s.replace('    call fire_photo_load','    call fire9_init\n    call fire_photo_load',1)
 s=s.replace('    and 4\n','    and 0\n').replace('    and 2\n','    and 0\n')
 s=s.replace('    call fire_photo_sync\n    call copy_frame\n    call fire_ui_frame\n    call fire_audio_frame','    call fire9_copy',1)
 s=s.replace('    call fire_audio_restore','    call fire9_restore\n    call fire_audio_restore',1)
 s=s.replace('    ; First render publishes palette and frame.','    ; Stage the detected default before the very first module render.\n    call fire9_stage\n    ; First render publishes palette and frame.',1)
 s=s.replace('set_dt:\n','set_dt:\n',1)
 needle='    call data_write\n    ret\n\nupload_palette:'
 assert needle in s;s=s.replace(needle,'    call data_write\n    call fire9_inputs\n    ret\n\nupload_palette:',1)
 photo=(ROOT/'host/fire_photo.inc').read_text();a=photo.index('fire_photo_load:');b=photo.index('fire_photo_sync:')
 photo=photo[:a]+"fire_photo_load:\n    ld a,00ch\n    out (0f4h),a\n    ld hl,04000h\n    ld de,08000h\n    ld bc,03000h\n    ldir\n    ld a,030h\n    out (0f4h),a\n    ret\n\n"+photo[b:]
 photo=photo.replace('    and 2\n','    and 0\n');(ROOT/'build/fire9-photo.inc').write_bytes(photo.encode())
 s=s.replace('include "host/fire_photo.inc"','include "build/fire9-photo.inc"\ninclude "host/fire_mode9.inc"')
 (ROOT/'build/fire9-client.asm').write_bytes(s.encode())

def cart():
 sy=symbols(ROOT/'build/fire9-client.sym');code=(ROOT/'build/fire9-client.bin').read_bytes();assert 0xc000+len(code)<0xd1d1,'IM2 trampoline overlap'
 # Place the photo in DOCK 4000..6FFF; the expanded client stays above 8000.
 asm=(ROOT/'host/picocart_cart.asm').read_text()
 asm=asm[:asm.index(' defs 0b1f0h-$')]+" defs 0b1f0h-$,0\n db \"MBPC\"\n defs 0c000h-$,0\nend\n"
 asm=asm.replace('build/picocart-client','build/fire9-client')
 (ROOT/'build/fire9-client.inc').write_text(f"cart_entry EQU {sy['cart_entry']}\nclient_length EQU {len(code)}\n")
 (ROOT/'build/fire9-cart.asm').write_bytes(asm.encode())

def finish():
 cart=(ROOT/'build/fire9-cart.bin').read_bytes();assert len(cart)==16384
 asset=(ROOT/'modules/castle_photo.ecm').read_bytes()
 photo=bytes([255])*16+(ROOT/'modules/castle_photo_mode9.bin').read_bytes();assert 32<len(photo)<=20480
 low=photo[:16384].ljust(16384,b'\xff')+asset+photo[16384:].ljust(4096,b'\xff')
 dck=bytes([0,2,2,2,2,2,3,0,0])+low+cart
 (ROOT/'build/Fireplace Sim 256.dck').write_bytes(dck)
 module_v2.FILE_MAX=32768;algorithm.MAXIMUM=32768
 native=module_v2.from_elf(ROOT/'build/fire-mode9.elf')
 image=bytearray(b'\xff'*65536);image[0:0xc000]=dck[9:]
 envelope=bytearray(algorithm.envelope(native,'picocart',129));struct.pack_into('<I',envelope,20,algorithm.fnv(image+bytes([0x30,0x20])))
 (ROOT/'build/Fireplace Sim 256.apc').write_bytes(envelope)
 (ROOT/'build/fire-mode9.apc').write_bytes(algorithm.envelope(native,'picocart',129))
 print('256-colour module:',len(envelope),'bytes;',struct.unpack_from('<I',native,12)[0],'RAM bytes; runtime >=32 KiB package capacity required')

if __name__=='__main__':
 {'generate':generate,'cart':cart,'finish':finish}[sys.argv[1]]()
