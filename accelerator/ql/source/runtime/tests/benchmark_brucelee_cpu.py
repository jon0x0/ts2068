"""Private real-game CPU workload: repeat Bruce Lee's QSound music routines."""
import hashlib,json,os,struct,sys
from mailbox_driver import Firmware,root
variants=dict(arg.split('=',1) for arg in sys.argv[1:])
assert variants,'Supply label=firmware-prefix arguments'
module=root/'build/ajtaji/storage/QL2068.APC'
game=(root/'build/brucelee-unpacked.bin').read_bytes();assert len(game)==56252
rom=bytearray(49152);struct.pack_into('>II',rom,0,0x3fff0,0x1000)
rom[0x2000:0xa800]=game[:0x8800]
code=bytearray()
def word(v):code.extend(struct.pack('>H',v&65535))
def lng(v):code.extend(struct.pack('>I',v))
def jsr(offset):word(0x4eb9);lng(0x2000+offset)
word(0x4bf9);lng(0x32000);jsr(0x564c)
outer=0x1000+len(code);word(0x7000);jsr(0x571c);word(0x7e1f)
inner=0x1000+len(code);word(0x2f07);word(0x7001);jsr(0x56b8);word(0x2e1f)
at=0x1000+len(code);word(0x51cf);word(inner-at-2)
at=0x1000+len(code);word(0x6000|((outer-at-2)&255))
rom[0x1000:0x1000+len(code)]=code
report={}
for label,prefix in variants.items():
 os.environ['QL_RUNTIME_FIRMWARE']=str(root/prefix);fw=Firmware(module)
 def packet(op,data=b'',publish=True):return fw.packet(bytes([0,op])+data,publish)
 try:
  packet(1,publish=False)
  for at in range(0,len(rom),56):
   part=rom[at:at+56];packet(2,struct.pack('<HB',at,len(part))+bytes(3)+part,False)
  packet(3,publish=False);before=fw.cycles
  for _ in range(1000):packet(4,bytes([0,1]),False)
  cycles=fw.cycles-before;s=packet(0);t=packet(12)
  guest=dict(pc=struct.unpack_from('<I',s,8)[0],d0=struct.unpack_from('<I',s,12)[0],steps=struct.unpack_from('<I',s,16)[0],clocks=struct.unpack_from('<I',t,64)[0])
  assert guest['steps']==256000 and not s[41]
  data=b''
  for address in range(0x32a80,0x32b40,64):data+=packet(7,address.to_bytes(3,'little')+bytes([0,64]))[64:128]
  packet(13,bytes([0,2]));audio=bytes(fw.memory[0xb160:0xb176]);assert audio[:2]==b'QY'
  guest['sound_state_sha256']=hashlib.sha256(data).hexdigest();guest['audio_sha256']=hashlib.sha256(audio).hexdigest()
  report[label]=dict(arm_cycles=cycles,guest=guest,firmware_sha256=hashlib.sha256((root/(prefix+'.elf')).read_bytes()).hexdigest());print(label,report[label],flush=True)
 finally:fw.close()
base=report[next(iter(variants))]
for label in list(variants)[1:]:
 assert report[label]['guest']==base['guest']
 report[label]['cpu_cost_reduction_percent']=100*(1-report[label]['arm_cycles']/base['arm_cycles'])
report['method']='Actual ARM model executing supplied Bruce Lee init/song/tick routines, 256000 instructions with fixed 256-instruction calls; no game OS or graphics workload. Guest state and resulting AY metadata must agree. Not hardware FPS.'
(root/'build/cpu-next/brucelee-cpu-benchmark.json').write_text(json.dumps(report,indent=2)+'\n')
print('PASS: real Bruce Lee music execution and AY state agree',flush=True)
