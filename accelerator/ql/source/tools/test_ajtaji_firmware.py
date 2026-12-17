"""Resident-core negative compatibility and CPU-loop comparison, actual firmware."""
from pathlib import Path
import json,os,struct,subprocess
r=Path(__file__).resolve().parents[1]
class Firmware:
 def __init__(self,prefix,module):
  env=os.environ.copy();env['QL_RUNTIME_FIRMWARE']=str(r/prefix)
  self.log=(r/'build/ajtaji/cpu-firmware.log').open('ab')
  self.p=subprocess.Popen([str(r/'runtime/arm_runner/target/release/ql-runtime-runner'),str(r),'--mailbox',str(r/module)],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=self.log,env=env)
  self.m=bytearray(65536);self.seq=0
 def command(self,cmd):
  self.seq=(self.seq+1)&255;self.m[0xb110]=cmd;self.m[0xb111]=self.seq
  self.p.stdin.write(self.m);self.p.stdin.flush();data=bytearray()
  while len(data)<65544:
   part=self.p.stdout.read(65544-len(data))
   if not part:raise RuntimeError('firmware worker exited')
   data.extend(part)
  self.m[:]=data[:65536];assert self.m[0xb104]==self.seq and self.m[0xb103]==0
  return struct.unpack_from('<Q',data,65536)[0]
 def packet(self,p,publish=True):
  self.m[0xb180:0xb1c0]=bytes(p).ljust(64,b'\0');struct.pack_into('<H',self.m,0xb114,64)
  self.command(12);cycles=self.command(3 if publish else 13)
  return bytes(self.m[0x8000:0xb000]),cycles
 def close(self):self.p.stdin.close();self.p.wait(timeout=10);self.log.close()
def test(prefix,module):
 fw=Firmware(prefix,module)
 try:
  fw.packet([0,1],False)
  rom=bytearray(49152);rom[:4]=struct.pack('>I',0x3fffc);rom[4:8]=struct.pack('>I',0x100)
  rom[0x100:0x110]=bytes.fromhex('7000207c0002000030bc55aa528060fc')
  for at in range(0,49152,56):
   part=rom[at:at+56];fw.packet(bytes([0,2,at&255,at>>8,len(part),0,0,0])+part,False)
  fw.packet([0,3],False);fw.packet([0,4,4,0],False);fw.packet([0,4,4,0],False)
  _,cycles=fw.packet([0,4,0,16],False)
  frame,_=fw.packet([0,0]);assert frame[:4]==b'QLP1' and not frame[4]
  assert struct.unpack_from('<I',frame,12)[0]==2051
  return {'run_4096_cycles':cycles,'D0':2051,'loader_used':True,'clock':'firmware model, not initialized hardware timer'}
 finally:fw.close()
old=test('build/runtime/romemu','build/ql-boot/QL2068.APC')
new=test('build/ajtaji/runtime/romemu','build/ajtaji/resident/QLAJ.APC')
fw=Firmware('build/runtime/romemu','build/ajtaji/resident/QLAJ.APC')
try:
 frame,_=fw.packet([0,0]);assert frame[:4]==b'QLP1' and frame[4]==2
finally:fw.close()
report={'rocket68':old,'resident_ajtaji':new,'CPU_loop_speed_ratio':old['run_4096_cycles']/new['run_4096_cycles'],'missing_service_rejected_without_ARM_fault':True}
(r/'build/ajtaji/resident/cpu-results.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(report,indent=2))
