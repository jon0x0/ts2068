"""Build a mode-7 startup diagnostic without changing the ARM module."""
from pathlib import Path
import shutil,subprocess,os
out=Path('build/video7');out.mkdir(parents=True,exist_ok=True)
s=Path('client/client.asm').read_text()
s=s.replace('    di\n    ld sp,0dff0h','    di\n    ld a,1\n    out (0feh),a\n    ld sp,0dff0h',1)
s=s.replace('hello_ok:\n','hello_ok:\n    ld a,3\n    out (0feh),a\n',1)
s=s.replace('    jp z,boot_failed\n    call view_auto','    jp z,boot_failed\n    ld a,5\n    out (0feh),a\n    call view_auto',1)
s=s.replace('audio_enabled: db 1','audio_enabled: db 0',1)
(out/'client.asm').write_text(s)
# Only startup policy changes. Manual mode controls are retained.
v=Path('build/view_display.inc').read_text()
a=v.index('view_auto:\n');b=v.index('view_cycle:\n',a)
v=v[:a]+'''view_auto:
    xor a
    ld (view_automatic),a
    ld a,7
view_auto_set:
    ld (view_backend),a
    jp view_apply
'''+v[b:]
(out/'view_display.inc').write_text(v)
(out/'client.asm').write_text(s.replace('include "build/view_display.inc"','include "build/video7/view_display.inc"'))
(out/'cart.asm').write_text(Path('client/cart.asm').read_text().replace('build/client.bin','build/video7/client.bin'))
pasmo=os.environ.get('PASMO') or shutil.which('pasmo') or str(Path('../../PasmoAssembler/pasmo-0.5.5/pasmo').resolve())
for stem in ['client','cart']:
    subprocess.run([pasmo,str(out/(stem+'.asm')),str(out/(stem+'.bin')),str(out/(stem+'.sym'))],check=True)
body=(out/'cart.bin').read_bytes();assert len(body)==16384
(out/'C64V7.DCK').write_bytes(bytes([0,2,2,2,2,2,3,2,2])+bytes(32768)+body+bytes(16384))
shutil.copyfile('build/C64.APC',out/'C64V7.APC')
(out/'C64').mkdir(exist_ok=True)
shutil.copyfile('build/C64CORE.DAT',out/'C64/C64CORE.DAT')
print('Mode-7 diagnostic: blue = client entered, magenta = handshake, cyan = ROMs loaded; red = error')
