"""Build the AY-first experimental cartridge; shared APC retains DAC playback."""
from pathlib import Path
import os, shutil, subprocess
out=Path('build/ay');out.mkdir(parents=True,exist_ok=True)
s=Path('client/client.asm').read_text().replace('audio_enabled: db 1','audio_enabled: db 2',1)
(out/'client.asm').write_text(s)
(out/'cart.asm').write_text(Path('client/cart.asm').read_text().replace('build/client.bin','build/ay/client.bin'))
pasmo=os.environ.get('PASMO') or shutil.which('pasmo') or str(Path('../../PasmoAssembler/pasmo-0.5.5/pasmo').resolve())
for stem in ['client','cart']:
    subprocess.run([pasmo,str(out/(stem+'.asm')),str(out/(stem+'.bin')),str(out/(stem+'.sym'))],check=True)
body=(out/'cart.bin').read_bytes();assert len(body)==16384
(out/'C64AY.DCK').write_bytes(bytes([0,2,2,2,2,2,3,2,2])+bytes(32768)+body+bytes(16384))
shutil.copyfile('build/C64.APC',out/'C64AY.APC')
(out/'C64').mkdir(exist_ok=True)
shutil.copyfile('build/C64CORE.DAT',out/'C64/C64CORE.DAT')
print('C64AY: experimental SID-guided AY playback; sound chord cycles AY / mute / DAC')
