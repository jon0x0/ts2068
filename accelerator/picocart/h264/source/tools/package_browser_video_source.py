"""Publish source without user video, desktop dependencies or local logs."""
import hashlib,json,subprocess,zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];DIST=ROOT/'web/picocart-video/dist';files={}
names=['docs/h264-fps-by-mode.md','LICENSE','NOTICE.txt','modules/video_h264.cpp','modules/video_support.cpp','firmware/accelerator_v2.h','host/picocart_video.asm','host/megavideo_ecm.asm','host/megavideo_ecm_tape.inc','tools/module_v2.py','tools/modules/module_v2.ld','tools/tapio.py','tools/build_picocart_video.py','tools/build_video_service.sh','tools/package_video_service.py','tools/prepare_video_runtime.py','tools/build_video_runtime.sh','tools/build_browser_video_wasm.sh','tools/build_browser_video_templates.py','tools/fetch_browser_video_dependencies.py','tools/package_browser_video_source.py','docs/picocart-video.md','web/picocart-video/decoder.cpp','build/picocart-video/font.bin','tests/test_video_service.cpp','tests/test_video_service_boot.mjs','tests/test_video_arm.py','tests/test_picocart_video.cjs','tests/test_video_package.py','tests/test_browser_video.mjs','tests/test_browser_video_format.mjs']
for n in names:files[n]=(ROOT/n).read_bytes()
for n in ['web/picocart-video/README.md','tools/stage_browser_video_pages.py','tests/test_video_tspico_mount.py','tools/package_video_launcher_fix.py','tools/prepare_video_bus_yield.py','tests/test_video_bus_gate.py','tools/package_video_bus_fix.py','tests/test_video_mailbox.c','tools/check_browser_video_pages.py']:
 files[n]=(ROOT/n).read_bytes()
for n in ['tools/select_video_palette.mjs','tools/refresh_video_native.py','tools/refresh_video_launchers.py','tools/measure_video_quality.py','tools/validate_video_v03.py','tools/package_video_v03_release.py','tests/test_video_service_features.cpp','tests/run_video.sh']:
 files[n]=(ROOT/n).read_bytes()
for n in ['host/picocart_video_hdmi.inc','docs/picocart-video-hdmi.md','tools/build_video_hdmi_demos.py','tools/package_video_hdmi_release.py','tests/test_video_hdmi.cpp','tests/test_video_mode_switch.cpp']:
 files[n]=(ROOT/n).read_bytes()
for n in ['docs/picocart-video-standard-ecm.md','tools/build_video_standard_ecm_demos.py','tests/test_video_standard_ecm.py','tools/package_video_standard_ecm.py','tools/build_picocart_fast_default.sh','tools/validate_picocart_fast_default.py','tools/prepare_picocart_clock_profiles.py','tools/picocart_clock_profiles.h','tools/picocart_overclock.h','tools/picocart_bus_stock.inc','tools/picocart_bus_strobed.inc','tools/build_picocart_profile.sh','tools/build_picocart_clock.sh','docs/picocart-clock-profiles.md']:
 files[n]=(ROOT/n).read_bytes()
for p in DIST.iterdir():
 if p.is_file():files['web/picocart-video/dist/'+p.name]=p.read_bytes()
for p in (DIST/'assets').glob('player-*.bin'):files['web/picocart-video/dist/assets/'+p.name]=p.read_bytes()
files['web/picocart-video/dist/assets/templates.json']=(DIST/'assets/templates.json').read_bytes()
runtime=ROOT/'build/video-runtime'
for n in subprocess.check_output(['git','-C',str(runtime),'ls-files'],text=True).splitlines():
 p=runtime/n
 if p.is_file() and (n.startswith(('firmware/','tools/')) or n in ['LICENSE.md','ACCELERATOR-LICENSE','ACCELERATOR-NOTICE.txt','README.md']):files['build/video-runtime/'+n]=p.read_bytes()
vendor=ROOT/'third_party/TinyH264'
for n in ['picocart_clock_profiles.h','picocart_overclock.h','picocart_bus_stock.inc','picocart_bus_strobed.inc']:
 files['build/video-runtime/firmware/romemu/'+n]=(runtime/'firmware/romemu'/n).read_bytes()
for p in vendor.rglob('*'):
 if p.is_file() and (p.is_relative_to(vendor/'src') or p.parent==vendor and p.name in ['LICENSE','README.md','CMakeLists.txt']):files['third_party/TinyH264/'+p.relative_to(vendor).as_posix()]=p.read_bytes()
files['README.txt']=b'''PicoCart Video v0.5 source snapshot\n\nTinyH264 and its integration/browser decoder: GPL-3.0. Other files retain\ntheir source notices. Browser converter source is GPL-3.0.\n\nRuntime source: jon0x0/2068PicoCart branch feature/jpeg-h264-fast-default (9f6a420); base 122fbbe33945e908c384d0214b5ac9a94622875a\nTinyH264: f106c67d468063b45ee168662ec3480a2a315ff3, two local UB fixes plus opt-in intra-only mode\nPico SDK: a1438dff1d38bd9c65dbd693f0e5db4b9ae91779\nEmscripten: 3.1.74 (browser decoder)\nARM GNU GCC and Pasmo required for native service/player templates.\n\nSee docs/picocart-video.md. Fetch browser engines using\npython tools/fetch_browser_video_dependencies.py.\nBuild shared service, package it, build browser decoder, then build templates:\n bash tools/build_video_service.sh\n python tools/package_video_service.py\n bash tools/build_browser_video_wasm.sh\n python tools/build_browser_video_templates.py\nServe web/picocart-video/dist over HTTP(S), without COOP/COEP requirements.\n\nThe browser encoder is the unmodified @ffmpeg/core 0.12.10 package. The site\nlicenses page links the upstream build recipe and all dependency sources.\nNo media, ROMs, serial logs or installed build tools are included.\n'''
files['SHA256SUMS.txt']=''.join(hashlib.sha256(b).hexdigest()+'  '+n+'\n' for n,b in sorted(files.items())).encode()
with zipfile.ZipFile(DIST/'assets/picocart-video-source.zip','w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
 for n,b in sorted(files.items()):z.writestr(n,b)
print('Browser/native source files:',len(files))
