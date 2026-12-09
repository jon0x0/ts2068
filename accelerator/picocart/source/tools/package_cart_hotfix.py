from pathlib import Path
import zipfile, hashlib
p=Path('tests/test_cart_full_rom.mjs');s=p.read_text();a=s.index('console.log({matched,standby');b=s.index('assert(matched)',a);p.write_text(s[:a]+s[b:])
readme='''Terrain Flight Demo - PicoCart cartridge fix v0.8.1

Use with the installed picocart-accelerator.uf2 v0.8. No reflash needed.

1. Switch the TS2068 off.
2. Connect PicoCart normally to show the PICOCART storage drive.
3. Replace BOTH Terrain Flight Demo.dck and Terrain Flight Demo.apc
   with these files. Their pairing fingerprint must match.
4. Eject the drive, reconnect normally, and start with MENU held as
   usual. Select Terrain Flight Demo.

Joystick: left/right bank, forward pitches down, back pitches up,
fire adds throttle. Keyboard: O/P bank, Q/A pitch, Space throttle,
H returns to BASIC. Requires PicoVideo ECM ULA+ support.

Fix: standalone cartridge video initialization avoids the ROM video
allocator during AROS startup. A private IM2 clock keeps ROM interrupts
away from ECM memory. The wrapper stack at D700 is separate from the
client stack at DFF0. IM2 uses D800-D900 and a D1D1 trampoline.
H restores normal interrupt mode and restarts BASIC through standby.

Validated with real TS2068 ROM emulation: cartridge boot, accelerator
request, exact 12288-byte ECM copy, advancing clock, and H exit.
The accelerator is modeled in that test; physical bus timing and ARM
rendering still require verification on hardware.
'''
files=['Terrain Flight Demo.dck','Terrain Flight Demo.apc']
z=Path('build/terrain-flight-demo-picocart-fix-v0.8.1.zip')
with zipfile.ZipFile(z,'w',zipfile.ZIP_DEFLATED) as f:
 for name in files:f.write(Path('build')/name,name)
 f.writestr('README.txt',readme)
 f.writestr('SHA256SUMS.txt',''.join(hashlib.sha256((Path('build')/name).read_bytes()).hexdigest()+'  '+name+'\n' for name in files))
with zipfile.ZipFile(z) as f:assert f.testzip() is None
p=Path('README.md');s=p.read_bytes();note=b'PicoCart startup hotfix v0.8.1: replace BOTH Terrain Flight Demo.dck and .apc from build/terrain-flight-demo-picocart-fix-v0.8.1.zip. No UF2 reflash needed. Real-ROM emulation verifies startup, both ECM planes, the private frame clock, and H returning to BASIC. Physical verification remains pending.\r\n\r\n';i=s.index(b'\n')+1;p.write_bytes(s[:i]+b'\r\n'+note+s[i:])
print(z,z.stat().st_size,'bytes; verified')
