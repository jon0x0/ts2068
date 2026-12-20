"""Compare cached row/tile transfers and raw decoder work on the real ARM model."""
import hashlib,json,os,struct
from mailbox_driver import Firmware,root
os.environ['QL_RUNTIME_FIRMWARE']=str(root/'build/ql-spans/firmware/romemu')
report={}
for label,module,tiles in [('baseline','build/ql-spans/baseline/QL2068.APC',False),('candidate','build/ql-spans/app/QL2068.APC',True)]:
 report[label]={}
 for mode in [0,8]:
  fw=Firmware(root/module)
  def packet(op,data=b'',publish=True):return fw.packet(bytes([0,op])+data,publish)
  try:
   rom=bytearray(49152);struct.pack_into('>II',rom,0,0x3fff0,0x1000);code=bytearray()
   def word(v):code.extend(struct.pack('>H',v&65535))
   def lng(v):code.extend(struct.pack('>I',v))
   word(0x13fc);word(mode);lng(0x18063);word(0x207c);lng(0x20000);word(0x7000)
   loop=0x1000+len(code);word(0x10c0);word(0x5200);word(0xb1fc);lng(0x30000)
   pc=0x1000+len(code);word(0x6600|((loop-pc-2)&255))
   loop=0x1000+len(code)
   for y in range(70,86):word(0x5239);lng(0x20000+y*128+70)
   pc=0x1000+len(code);word(0x6000|((loop-pc-2)&255));rom[0x1000:0x1000+len(code)]=code
   packet(1,publish=False)
   for at in range(0,len(rom),56):
    part=rom[at:at+56];packet(2,struct.pack('<HB',at,len(part))+bytes(3)+part,False)
   packet(3,publish=False)
   for _ in range(600):packet(4,bytes([0,2]),False)
   state=packet(0);assert not state[41];assert struct.unpack_from('<I',state,16)[0]==307200
   before=fw.cycles;raw=bytearray()
   for y in range(0,192,16):raw+=packet(18,bytes([0,0,y,16]))[:8192]
   raw_cycles=fw.cycles-before
   pages=[bytearray(98304),bytearray(98304)]
   def render(page):
    first=0;before=fw.cycles;written=0;commands=0
    while first<(12288 if tiles else 768):
     result=packet(31 if tiles else 30,bytes([0,0])+struct.pack('<HBB',first,page,0));commands+=1
     assert result[:4]==(b'Q9S1' if tiles else b'Q9T1');at=64
     count=int.from_bytes(result[4:6],'little') if tiles else result[4]
     for _ in range(count):
      y=result[at];col=result[at+1];at+=2
      if tiles:
       if col&128:size=(((col>>2)&3)+1)*128;col=(col&3)*128
       else:size=result[at]*8;at+=1;col*=8
      else:size=(1+(col>>2))*128;col=(col&3)*128
      pages[page][y*512+col:y*512+col+size]=result[at:at+size];at+=size;written+=size
     first=int.from_bytes(result[6:8] if tiles else result[5:7],'little')
    if tiles:packet(32,bytes([page]),False);commands+=1
    return dict(arm_cycles=fw.cycles-before,pixel_bytes=written,commands=commands,screen_sha256=hashlib.sha256(pages[page]).hexdigest())
   full=render(1);render(0);assert pages[0]==pages[1]==raw
   quiet=render(1);before=fw.cycles;packet(4,bytes([17,0]),False);cpu_cycles=fw.cycles-before;sparse=render(0)
   assert sparse['pixel_bytes']==(128 if tiles else 2560),sparse
   report[label][str(mode)]=dict(raw_decode_cycles=raw_cycles,cpu_update_arm_cycles=cpu_cycles,full=full,quiet=quiet,narrow_animation=sparse)
   print(label,mode,report[label][str(mode)],flush=True)
  finally:fw.close()
for mode in ['0','8']:
 a=report['baseline'][mode];b=report['candidate'][mode]
 for case in ['full','quiet','narrow_animation']:assert a[case]['screen_sha256']==b[case]['screen_sha256']
 report['candidate'][mode]['raw_decode_cost_reduction_percent']=100*(1-b['raw_decode_cycles']/a['raw_decode_cycles'])
report['method']='Same new 300MHz write-tracking firmware model and fixed guest instruction counts; all 512x192 output pixels must agree. Narrow scene updates modify sixteen source rows within one 128-pixel column. Excludes physical bus waits and flash/cache timing; not game FPS.'
(root/'build/ql-spans/arm-benchmark.json').write_text(json.dumps(report,indent=2)+'\n')
print('PASS: all baseline/candidate pixels agree',flush=True)
