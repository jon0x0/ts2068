from pathlib import Path
import zipfile,hashlib
readme='''Terrain Flight Demo - full-resolution timing diagnostic

This keeps the original 128x96 terrain sampling, full ECM output,
ULA+ palette, ridge refinement, dithering and flight controls.
Do not select Terrain Flight Fast for this measurement.

1. Flash picocart-terrain-diagnostic.uf2 through the RP2350 BOOTSEL
   drive, using the same successful procedure as before.
2. Copy BOTH Terrain Flight Demo.dck and Terrain Flight Demo.apc
   to the normal PICOCART drive and eject it.
3. Start Terrain Flight Demo from the PicoCart menu.

The top screen line shows four times in milliseconds:
R = complete renderer; B = base terrain rays;
E = ridge/sky edge refinement; F = ECM color fitting.
Example: R 1000 B 0700 E 0200 F 0100.
The display updates once per completed frame. R excludes the Z80 frame
copy and host polling. Rounding can make B+E+F differ slightly from R.

Please report the four numbers in a slow scene, then near the ground.
No lower-resolution preset is needed. The optional palette-fitting
optimization is included, but ray-search behavior and terrain quality
are unchanged. This build is for diagnosis, not a claimed speed fix.

Software validation: both ECM planes and H exit with real TS2068 ROMs;
48 rendered frames identical outside the top eight HUD scanlines.
Physical stage timings remain unmeasured until this runs on the board.

To remove the timing overlay, flash picocart-accelerator-fast.uf2 from
the previous performance package; it also supports the normal-resolution
Terrain Flight Demo pair. The standard UF2 also remains compatible.
'''
files=['Terrain Flight Demo.dck','Terrain Flight Demo.apc','picocart-terrain-diagnostic.uf2']
z=Path('build/terrain-flight-full-resolution-diagnostic.zip')
with zipfile.ZipFile(z,'w',zipfile.ZIP_DEFLATED) as f:
 for name in files:f.write(Path('build')/name,name)
 f.writestr('README.txt',readme)
 f.writestr('SHA256SUMS.txt',''.join(hashlib.sha256((Path('build')/n).read_bytes()).hexdigest()+'  '+n+'\n' for n in files))
with zipfile.ZipFile(z) as f:assert f.testzip() is None
Path('docs/full-resolution-diagnostic.txt').write_text(readme)
print(z,z.stat().st_size,'bytes; verified')
