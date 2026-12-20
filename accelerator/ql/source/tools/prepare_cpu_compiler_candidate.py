"""Stage the existing PicoCart clock-profile firmware for isolated CPU builds."""
from pathlib import Path
import hashlib,json,shutil
root=Path(__file__).resolve().parents[1]
picocart=root.parent.parent/'megabank'
source=picocart/'build/video-runtime'
stage=root/'build/cpu-next/clock-source'
for folder in ['firmware','include','video','ql']:
    shutil.copytree(source/folder,stage/folder,dirs_exist_ok=True)
(stage/'build').mkdir(parents=True,exist_ok=True)
for name in ['ajtaji-core-arm.c','ajtaji_state.h']:
    shutil.copy2(source/'build'/name,stage/'build'/name)
tracked=['firmware/romemu/main.c','firmware/romemu/picocart_clock_profiles.h','firmware/romemu/picocart_bus_strobed.inc','firmware/romemu/CMakeLists.txt','build/ajtaji-core-arm.c','ql/experimental/ajtaji_bridge.inc']
manifest={name:hashlib.sha256((stage/name).read_bytes()).hexdigest() for name in tracked}
(root/'build/cpu-next/source-manifest.json').write_text(json.dumps({'source':str(source),'files':manifest},indent=2)+'\n')
print('Staged PicoCart 300 MHz source; original project remains unchanged')
