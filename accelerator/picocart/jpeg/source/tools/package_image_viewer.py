"""Package the local JPEG hardware-test build, examples, source and evidence."""
import hashlib,json,math,struct,zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def main():
 files={};live=ROOT/'build/image-viewer/live'
 files['README.md']=(ROOT/'docs/jpeg-viewer.md').read_bytes()
 for name in ['PicoCart JPEG.dck','PicoCart JPEG.apc']:files['PICOCART/'+name]=(live/name).read_bytes()
 for launcher in ['MENU.TAP','JPGVIEW.TAP']:files['TAP/JPGVIEW/'+launcher]=(live/'AUTO'/launcher).read_bytes()
 for f in (ROOT/'build/image-viewer/prepared').glob('*.jpg'):files[f'TAP/JPGVIEW/{f.name}']=f.read_bytes()
 for f in (live/'AUTO').glob('validation*.json'):files[f'VALIDATION/live-AUTO/{f.name}']=f.read_bytes()
 for mode,folder in [('ecm','JPGECM'),('ula','JPGULA'),('hdmi','JPGHDMI')]:
  directory=ROOT/f'build/jpeg-gallery-{mode}'
  manifest=json.loads((directory/'manifest.json').read_text());parts=math.ceil(manifest['pages']/7)
  for f in (directory/'sdcard/TAP'/folder).glob('*.TAP'):
   if f.stem.startswith('MV') and int(f.stem[2:])>=parts:continue
   if f.stem.startswith('MV') and f.stat().st_size>=65536:raise ValueError('Oversized TAP part')
   files[f'TAP/{folder}/{f.name}']=f.read_bytes()
  for name in ['manifest.json','validation.json']:files[f'VALIDATION/demo-{mode}/{name}']=(directory/name).read_bytes()
  files[f'PREVIEWS/{mode}.png']=(directory/'preview.png').read_bytes()
 for f in (ROOT/'build/image-viewer').glob('arm-*.json'):files['VALIDATION/ARM/'+f.name]=f.read_bytes()
 for f in (ROOT/'build/image-viewer/cache-fixtures').rglob('*.json'):files['VALIDATION/cache-compiler/'+str(f.relative_to(ROOT/'build/image-viewer/cache-fixtures')).replace('\\','/')]=f.read_bytes()
 files['VALIDATION/core.json']=(ROOT/'build/image-viewer/core-tests/validation.json').read_bytes()
 files['VALIDATION/native-comparison.json']=(ROOT/'build/image-viewer/native-comparison.json').read_bytes()
 files['VALIDATION/hdmi-optimization.json']=(ROOT/'build/image-viewer/hdmi-optimization/comparison.json').read_bytes()
 sources=['modules/jpeg_image.c','modules/jpeg_image.h','modules/jpeg_linear.inc','modules/jpeg_service.c','modules/jpeg_fiber.S','modules/jpeg-LICENSE.txt','modules/module_v2_support.c',
 'host/jpeg_viewer.asm','host/jpeg_menu.inc','host/jpeg_bulk.inc','host/jpeg_browser.inc','host/jpeg_modes.inc','host/jpeg_megabank.inc','host/image_viewer.asm','host/tspico_jpeg_read.inc','host/megavideo_ecm.asm','host/megavideo_ecm_tape.inc','host/picocart_video.asm','host/picocart_video_hdmi.inc',
 'tools/build_jpeg_service.sh','tools/build_live_jpeg_viewer.py','tools/build_image_viewer.py','tools/prepare_jpeg_images.py','tools/jpeg_image_bench.c','tools/package_image_viewer.py',
 'tools/tapio.py','tools/module_v2.py','tools/modules/module_v2.ld','tools/build_picocart_video.py',
 'tests/test_jpeg_service.py','tests/test_jpeg_core.py','tests/test_image_viewer.cjs','tests/test_live_jpeg_viewer.cjs','tests/test_jpeg_package.py','tests/compare_jpeg_hdmi.py','tools/prepare_jpeg_arm_runner.py',
 'firmware/accelerator_v2.h','LICENSE','NOTICE.txt']
 for name in sources:files['SOURCE/'+name]=(ROOT/name).read_bytes()
 for f in (ROOT/'third_party/tjpgd').iterdir():
  if f.is_file():files['SOURCE/third_party/tjpgd/'+f.name]=f.read_bytes()
 apc=files['PICOCART/PicoCart JPEG.apc'];ram=struct.unpack_from('<I',apc,44)[0]
 manifest=dict(version='0.6',single_image_viewer=True,hdmi_stale_page_fixed=True,megabank_push_cache=True,automatic_mode=True,session_mode_selection=True,key_debounce_frames=2,directory_menu='native cursor browser',bulk_input=True,hardware_tested=False,apc_bytes=len(apc),module_ram_bytes=ram,runtime_clock_changed=False,
  runtime='bus-yield video v0.2.2+',profiles=['ECM','ECM ULA+','HDMI mode 9'],source_included=True)
 files['manifest.json']=(json.dumps(manifest,indent=2)+'\n').encode()
 files['SHA256SUMS.txt']=''.join(hashlib.sha256(data).hexdigest()+'  '+name+'\n' for name,data in sorted(files.items())).encode()
 archive=ROOT/'build/PicoCart-JPEG-Viewer-v0.6.zip'
 with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
  for name,data in sorted(files.items()):z.writestr(name,data)
 print(json.dumps(dict(archive=str(archive),bytes=archive.stat().st_size,**manifest),indent=2))
if __name__=='__main__':main()
