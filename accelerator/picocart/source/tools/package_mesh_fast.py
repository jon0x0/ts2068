from pathlib import Path
import zipfile,hashlib
readme='''Terrain Flight Mesh Fast v0.10 - 20 fps target experiment

INSTALL:
Flash picocart-terrain-mesh-fast.uf2 through RP2350 BOOTSEL, NOT the
PICOCART storage drive. Then copy the matching .dck/.apc pairs to the
normal PICOCART drive, eject, start the TS2068 holding MENU and choose
Terrain Flight Mesh Fast. This new UF2 is required.

Both pairs are included:
- Terrain Flight Mesh Fast: 20-fps-target preset, fewer triangles and
  material-local color fitting where possible. SAME 256x192 pixel
  coverage and 128x96 interior color sampling; not the old 64x48 mode.
- Terrain Flight Mesh Detail: normal geometry and full palette fitting,
  with the new analytic normals, pipelining and compiled PUSH transport.

The goal is 20 fps; it is NOT yet measured or claimed on hardware.
The Fast preset trades distant geometric detail for throughput.

HUD (milliseconds):
R total rendering; B terrain generation/rasterization;
P actual frame period between RP2350 render requests; F ECM fitting.
P includes the pipeline's rendering, drawing and compilation/handshake
cost. Ignore the first few warm-up frames. 1000/P gives display fps:
P50 = 20fps, P67 = about15fps, P100 = 10fps.
P uses the RP2350 clock rather than interrupt counts. Please report
R/B/P/F in a normal flight view and a near-ground/banked view.

CHANGES:
1. Analytic terrain normals reuse three noise evaluations rather than
   five complete height samples. Rows behind the near plane are skipped.
2. Repeated fitting colors are deduplicated without changing normal-mode
   fitting results. Fast mode prefers a material's own palette ramp.
3. RP2350 compiles the finished ECM frame into LD BC/HL,value + PUSH
   strips with two-register reuse, following the local SpyHunter2068
   compile-scenery.py technique discussed in this chat. Unchanged spans
   are omitted exactly, using a previous-frame copy, not hash matching.
4. Drawing instructions live in DOCK 0000-3FEF and 8000-AFFF. The host
   temporarily maps those chunks, redirects SP for drawing, restores
   the normal stack and returns to HOME before restoring mappings.
   IRQs are disabled during drawing and restored afterward. Flight dt
   comes from RP2350 request timestamps so missed IRQs do not slow flight.
5. Next-frame rendering overlaps current-frame drawing. Publishing a
   new instruction stream is explicit and occurs only after the Z80
   finishes the previous stream. Existing RAM-frame clients still work.
6. Bitmap and attribute spans are drawn close together by physical row,
   reducing the mixed-color transient. This is not an atomic/video-synced
   screen swap: some tearing can remain.

ACTUAL Z80 CPU TESTS (3.5MHz, excluding video/bus contention):
LDIR complete 12KB frame:       73.76ms
Unrolled LDI:                  57.29ms
Compiled PUSH, captured frame: 28.54ms
Compiled PUSH, random stress:  38.00ms
Unchanged frame:                0.04ms, zero screen writes
Small delta:                    0.07ms, six screen writes

With pipelining the steady-state budget is approximately the larger of
rendering and drawing, plus compilation and protocol overhead, rather
than their sum. Hardware render timing is the remaining measurement.

TESTS:
Actual generated Z80 code, both display planes, random instruction-stream
window crossing, unchanged/delta frames, SP/F4 restoration, three-frame
real-ROM cartridge run and H exit, backend immutable queued stream and
explicit present, ASAN/UBSAN, seven flight poses and the P0050 HUD.
Firmware was built and inspected, not flashed automatically.

Controls: either TS2068 joystick; forward pitches down, back pitches up,
left/right bank, fire throttle. O/P bank, Q/A pitch, Space throttle, H exit.

Emulator: refresh http://127.0.0.1:8068. Fast and normal mesh are selectable.
Their new hardware timing is uncalibrated and labeled as desktop preview;
no 20fps result is inferred from desktop speed. The prior ray marcher
hardware model remains selectable.
'''
files=['picocart-terrain-mesh-fast.uf2','Terrain Flight Mesh Fast.dck','Terrain Flight Mesh Fast.apc','Terrain Flight Mesh Detail.dck','Terrain Flight Mesh Detail.apc','mesh-fast-comparison.png']
z=Path('build/terrain-flight-mesh-fast-v0.10.zip')
with zipfile.ZipFile(z,'w',zipfile.ZIP_DEFLATED) as f:
 for n in files:f.write(Path('build')/n,n)
 f.writestr('README.txt',readme)
 f.writestr('SHA256SUMS.txt',''.join(hashlib.sha256((Path('build')/n).read_bytes()).hexdigest()+'  '+n+'\n' for n in files))
 for n in ['firmware/picocart/compiled_frame.inc','modules/flight_mesh_fast.c','host/picocart_client.asm']:f.write(n,'source/'+n)
with zipfile.ZipFile(z) as f:assert f.testzip() is None
Path('docs/terrain-mesh-fast-v0.10.txt').write_text(readme)
print(z,z.stat().st_size,'bytes; verified')
