"""Build an isolated PicoCart reload fix using the adjacent QLEmu2068 toolchain.
No adjacent source, device firmware, or filesystem is modified.
"""
from pathlib import Path
import difflib,hashlib,json,os,shutil,subprocess

root=Path(__file__).resolve().parents[1]
ql=root.parent/'QLEmu2068'
patch=root/'firmware/usb-reload'
source=root/'build/reload-firmware-source'
out=root/'build/reload-firmware'
sdk=(root/'../../megabank/pico-sdk').resolve()
cmake=(root/'../../megabank/build/python-tools/cmake/data/bin/cmake').resolve()
if not cmake.exists():cmake=Path(shutil.which('cmake') or 'cmake')
source.mkdir(parents=True,exist_ok=True)
shutil.copytree(ql/'runtime/firmware',source/'runtime/firmware',dirs_exist_ok=True)
shutil.copytree(ql/'video',source/'video',dirs_exist_ok=True)
shutil.copytree(ql/'include',source/'include',dirs_exist_ok=True)
for name in ['loader.c','loader.h','main.c']:
    # Avoid silently applying this fix to a different or concurrently edited baseline.
    assert (ql/'runtime/firmware/picocart'/name).read_bytes() in [(patch/'baseline'/name).read_bytes(),(patch/name).read_bytes()], 'Baseline changed: '+name
    shutil.copyfile(patch/name,source/'runtime/firmware/picocart'/name)
cmakefile=source/'runtime/firmware/picocart/CMakeLists.txt'
s=cmakefile.read_text()
for name in ['QL_ROOT','PRESENTER_ROOT']:
    old=f'get_filename_component({name} "${{CMAKE_CURRENT_LIST_DIR}}/../../.." ABSOLUTE)'
    assert s.count(old)==1
    s=s.replace(old,f'set({name} "{ql}")')
s=s.replace('${CMAKE_CURRENT_LIST_DIR}/../../../include',str(ql/'include'))
cmakefile.write_text(s)
args=[str(cmake),'-S',str(cmakefile.parent),'-B',str(out),
      '-DPICO_SDK_PATH='+str(sdk),'-DPICO_NO_PICOTOOL=1',
      '-DPICO_BOARD_HEADER_DIRS='+str(ql/'runtime/boards'),
      '-DEXPERIMENTAL_AJTAJI_CORE=ON','-DEXPERIMENTAL_PUSH_ATTRIBUTES=ON',
      '-DEXPERIMENTAL_GENERAL_PRESENTER=ON','-DEXPERIMENTAL_IO_PUSH=ON',
      '-DPICOCART_VERSION=accelerator-runtime-2.7.1-usb-reload-experimental',
      '-DROM_IMAGE='+str(ql/'runtime/bootstrap/COPROC.DCK')]
subprocess.run(args,check=True)
subprocess.run([str(cmake),'--build',str(out),'-j4'],check=True)
subprocess.run(['arm-none-eabi-size',str(out/'romemu.elf')],check=True)
dist=root/'dist';dist.mkdir(exist_ok=True)
uf2=dist/'PicoCart_IO_PUSH_2.7.1_USB_Reload_Experimental.uf2'
subprocess.run(['python3',str(ql/'runtime/tools/uf2.py'),'--source',str(out/'romemu.bin'),'--output',str(uf2),'--limit','0x80000'],check=True)
delta=''
for name in ['loader.c','loader.h','main.c']:
    delta+=''.join(difflib.unified_diff((patch/'baseline'/name).read_text().splitlines(True),(patch/name).read_text().splitlines(True),fromfile='a/runtime/firmware/picocart/'+name,tofile='b/runtime/firmware/picocart/'+name))
(dist/'picocart-usb-reload.patch').write_text(delta)
manifest={str(p.relative_to(root)):hashlib.sha256(p.read_bytes()).hexdigest() for p in [uf2,out/'romemu.elf',out/'romemu.bin',*(patch/n for n in ['loader.c','loader.h','main.c'])]}
(dist/'picocart-usb-reload-SHA256.json').write_text(json.dumps(manifest,indent=2)+'\n')
print(uf2)
