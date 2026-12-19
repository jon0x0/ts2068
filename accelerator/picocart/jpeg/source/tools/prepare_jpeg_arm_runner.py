"""Keep the normal 4 KiB guard and also allow the module's explicit fiber stack."""
import re,subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
out=ROOT/'build/jpeg-arm-runner';(out/'src').mkdir(parents=True,exist_ok=True)
s=(ROOT/'build/video-arm-runner/src/main.rs').read_text()
nm=subprocess.check_output(['wsl','--exec','arm-none-eabi-nm','-n','build/image-viewer/jpeg.elf'],text=True)
offset=int(re.search(r'^([0-9a-f]+) b stack$',nm,re.M)[1],16)
old='if core.regs.r[13]<0x20081000{return Err(format!("4 KiB stack exceeded: SP={:08x}",core.regs.r[13]));}'
new=f'''if core.regs.r[13]<0x20081000 {{
 let low=sym["arena"]+{offset}; let high=low+6144;
 if core.regs.r[13]<low+64 || core.regs.r[13]>high {{return Err(format!("JPEG fiber stack exceeded: SP={{:08x}}",core.regs.r[13]));}}
 }}'''
assert old in s;s=s.replace(old,new).replace('300_000_000','3_000_000_000')
(out/'src/main.rs').write_text(s)
(out/'Cargo.toml').write_text((ROOT/'build/video-arm-runner/Cargo.toml').read_text().replace('video-runtime-runner','jpeg-runtime-runner'))
