from pathlib import Path
import zipfile,json,hashlib
readme='''Terrain Flight Demo performance experiment v0.8.2

FIRST TRY (no UF2 change required):
Copy BOTH Terrain Flight Fast.dck and Terrain Flight Fast.apc to the
normal PICOCART drive, eject, then select Terrain Flight Fast in MENU.
This uses 64x48 base terrain samples rather than 128x96. Ridge edges
still receive full-resolution geometry refinement. The 12288-byte ECM
transfer and palette are unchanged. Controls are the same.

OPTIONAL firmware optimization:
Flash picocart-accelerator-fast.uf2 through BOOTSEL (not PICOCART).
This replaces exhaustive color-pair fitting with an exact partition
search for ordinary cells. It retains the legal ULA+ colors and shading.
It is compatible with the existing Terrain Flight Demo pair and this
Fast pair. No speedup on real hardware has been measured yet.

On the desktop test of 48 bank/climb/dive frames, original high quality
rendering took 0.879s total; optimized high quality 0.856s; original low
quality 0.650s; optimized low quality 0.604s. These are CPU-render-only
figures and do not predict RP2350 frame times. All output frames matched
byte-for-byte against exhaustive fitting at each quality setting.

The Z80 LDIR copy alone needs about 258000 CPU cycles (roughly 80ms at
3.5MHz before contention and interrupts); reducing terrain resolution
does not reduce those 12288 transfer bytes. Rendering needs further
hardware profiling if the Fast preset remains slow.

Joystick: left/right bank; forward pitch down; back pitch up;
fire throttle. Keyboard O/P bank, Q/A pitch, Space throttle, H exit.
Startup/exit fixes from v0.8.1 are included in the cartridge.
Physical performance verification is pending.
'''
files=['Terrain Flight Fast.dck','Terrain Flight Fast.apc','picocart-accelerator-fast.uf2']
z=Path('build/terrain-flight-demo-performance-v0.8.2.zip')
with zipfile.ZipFile(z,'w',zipfile.ZIP_DEFLATED) as f:
 for name in files:f.write(Path('build')/name,name)
 f.writestr('README.txt',readme)
 f.writestr('SHA256SUMS.txt',''.join(hashlib.sha256((Path('build')/n).read_bytes()).hexdigest()+'  '+n+'\n' for n in files))
with zipfile.ZipFile(z) as f:assert f.testzip() is None
Path('docs/performance-v0.8.2.txt').write_text(readme)
print(z,z.stat().st_size,'bytes; verified')
