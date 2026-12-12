"""Derive a Fire-only client; leave Terrain/Pattern clients and runtime alone."""
from pathlib import Path
from tapio import symbols
ROOT=Path(__file__).resolve().parents[1]
def generate():
 s=(ROOT/'host/picocart_client.asm').read_text()
 s=s.replace('    call joystick_init','    call joystick_init\n    call fire_audio_init',1)
 s=s.replace('    call copy_frame','    call fire_photo_sync\n    call copy_frame\n    call fire_audio_frame',1)
 s=s.replace('no_boost:\n    call joystick_controls','''no_boost:
    ld bc,0fdfeh ; S toggles sound (module key bit 5)
    in a,(c)
    bit 1,a
    jr nz,fire_no_sound_key
    set 5,e
fire_no_sound_key:
    call joystick_controls''',1)
 s=s.replace('restore:\n    call joystick_restore','restore:\n    call fire_audio_restore\n    call joystick_restore',1)
 s=s.replace('frame_loop:\n','    ld a,0\n    out (0feh),a ; true black ULA+ paper entry 8\nframe_loop:\n',1)
 a=s.index('cart_entry:');b=s.index('    xor a',a);s=s[:b]+'    call fire_photo_load\n'+s[b:]
 s=s.rsplit('\nend',1)[0]+'\ninclude "host/fire_audio.inc"\ninclude "host/fire_photo.inc"\nend\n'
 (ROOT/'build/fire-client.asm').write_text(s)
def cart():
 asset=(ROOT/'modules/castle_photo.ecm').read_bytes();assert len(asset)==12288
 (ROOT/'build/castle-photo-0.bin').write_bytes(asset[:0x2500]);(ROOT/'build/castle-photo-1.bin').write_bytes(asset[0x2500:])
 sy=symbols(ROOT/'build/fire-client.sym');length=(ROOT/'build/fire-client.bin').stat().st_size
 (ROOT/'build/fire-client.inc').write_text(f"cart_entry EQU {sy['cart_entry']}\nclient_length EQU {length}\n")
 s=(ROOT/'host/picocart_cart.asm').read_text().replace('build/picocart-client','build/fire-client')
 s=s[:s.index(' defs 0b1f0h-$')]+''' defs 08c00h-$,0
 incbin "build/castle-photo-0.bin"
 defs 0b1f0h-$,0
 db "MBPC"
 defs 0b400h-$,0
 incbin "build/castle-photo-1.bin"
 defs 0c000h-$,0
end
'''
 assert length<0x8c00-0x8021, 'Fire client overlaps the photo ROM asset'
 (ROOT/'build/fire-cart.asm').write_text(s)
if __name__=='__main__':
 import sys
 cart() if len(sys.argv)>1 and sys.argv[1]=='cart' else generate()
