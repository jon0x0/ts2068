"""Validate the isolated 300 MHz shared-service firmware before installation."""
import hashlib,json,re,struct,subprocess
from pathlib import Path
from build_picocart_video import linux,unix
ROOT=Path(__file__).resolve().parents[1]
d=ROOT/'build/picocart-fast-default';work=d/'cmake'
commands=json.loads((work/'compile_commands.json').read_text())
main=next(c['command'] for c in commands if c['file'].endswith('/romemu/main.c'))
for flag in ['-DPICOCART_OVERCLOCK_KHZ=300000','-mcpu=cortex-m33','-DCP_VIDEO_STREAM=1','-DCP_SHARED_UPLOAD=1','-DCP_IO_PUSH=1','-DCP_GENERAL_PRESENTER=1','-DCP_PUSH_ATTRIBUTES=1']:
 assert flag in main,flag
boot=next(c['command'] for c in commands if c['file'].endswith('/boot_stage2/compile_time_choice.S'))
assert '-DPICO_FLASH_SPI_CLKDIV=6' in boot
header=(ROOT/'build/video-runtime/firmware/romemu/picocart_clock_profiles.h').read_text()
assert 'if(!gpio_get(PIN_MENU))return;' not in header
assert '#define PICOCART_OVERCLOCK_KHZ 300000' in header
assert 'set_sys_clock_khz(150000,true)' in header
binary=(work/'romemu.bin').read_bytes();uf2=(d/'PicoCart-300MHz-default.uf2').read_bytes()
assert len(binary)<0x80000 and len(uf2)%512==0
rebuilt=bytearray()
for index in range(len(uf2)//512):
 b=uf2[index*512:(index+1)*512]
 assert struct.unpack_from('<8I',b)==(0x0a324655,0x9e5d5157,0x2000,0x10000000+index*256,256,index,len(uf2)//512,0xe48bff59)
 assert 0x10000000+index*256+256<=0x10080000
 assert struct.unpack_from('<I',b,508)[0]==0x0ab16f30
 rebuilt+=b[32:288]
assert rebuilt[:len(binary)]==binary
for marker in [b'YLD1',b'VID1',b'oc300-strobed',b'video-clock-profiles-v0.3-fast-default']:
 assert marker in binary,marker
symbols=subprocess.check_output(unix(['arm-none-eabi-nm','--defined-only',linux(work/'romemu.elf')]),text=True,cwd=ROOT)
for name in ['bus_core_150','bus_core_clocked']:
 m=re.search(r'(?m)^([0-9a-f]+)\s+\w\s+'+name+r'$',symbols)
 assert m and int(m[1],16)>>28==2,name
for name in ['cp_set_video_input','pc_poll','cp_poll']:
 assert re.search(r'\s'+name+r'$',symbols,re.M),name
report=dict(default_mhz=300,core_mv=1200,flash_mhz=50,menu_selects_slow_clock=False,
 shared_jpeg_h264_runtime=True,firmware_bytes=len(binary),sha256=hashlib.sha256(uf2).hexdigest(),
 firmware_only_below='0x10080000',hardware_tested=False)
(d/'validation.json').write_text(json.dumps(report,indent=2)+'\n')
print(json.dumps(report))
