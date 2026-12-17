"""Actual linked ARM firmware, generic descriptors and executed generated code."""
import hashlib,json,os,struct,subprocess
from pathlib import Path
root=Path(__file__).resolve().parents[2]
prefix=root/'build/ajtaji/general-runtime/romemu'
module=root/'runtime/tests/fixtures/v2.1/pattern-v2.apc'
artifacts=[prefix.with_suffix('.elf'),prefix.with_suffix('.bin'),module]
hashes={str(p.relative_to(root)):hashlib.sha256(p.read_bytes()).hexdigest() for p in artifacts}
env=os.environ.copy();env['QL_RUNTIME_FIRMWARE']=str(prefix)
log=(root/'build/ajtaji/general/presenter-arm.log').open('wb')
worker=subprocess.Popen([str(root/'runtime/arm_runner/target/release/ql-runtime-runner'),str(root),'--mailbox',str(module)],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=log,env=env)
memory=bytearray(65536);home=bytearray(65536);sequence=0;phase=0;cycles=0;pages=0

def u16(a):return struct.unpack_from('<H',memory,a)[0]
def command(cmd,error=0):
 global sequence,cycles
 sequence=(sequence+1)&255;memory[0xb110]=cmd;memory[0xb111]=sequence
 worker.stdin.write(memory);worker.stdin.flush();data=bytearray()
 while len(data)<65544:
  part=worker.stdout.read(65544-len(data));assert part,'firmware exited';data.extend(part)
 memory[:]=data[:65536];cycles+=struct.unpack_from('<Q',data,65536)[0]
 assert memory[0xb104]==sequence and memory[0xb103]==error,(cmd,memory[0xb103],error)
def source():
 image=bytearray(12288)
 for y in range(192):
  for x in range(32):
   at=((y&192)<<5)|((y&7)<<8)|((y&56)<<2)|x
   image[at]=(phase+x+y)&255;image[6144+at]=((x+(phase>>3))&7)|(((y>>3)&7)<<3)
 return image
def prepare():
 global phase
 command(9);phase+=3
 return source()
def configure(planes,flags=0,capacity=128,budget=64,error=0):
 memory[0xb200:0xb250]=bytes(80)
 struct.pack_into('<4sBBBB4H',memory,0xb200,b'PPD1',1,len(planes),flags,0,0xc100,capacity,budget,0)
 for i,p in enumerate(planes):struct.pack_into('<6HBBH',memory,0xb210+i*16,*p,0,0)
 command(22,error)
def execute():
 global pages
 pc=0;sp=bc=hl=a=0;steps=writes=0;home[0xc100:0xc102]=b'\xf0\xdf';size=u16(0xb13a)
 while pc!=0xc102:
  assert pc<size and steps<20000;steps+=1;op=memory[pc];pc+=1
  if op==0xf3:continue
  if op==0x3e:a=memory[pc];pc+=1;continue
  if op in (1,0x21,0x31,0x32):
   w=u16(pc);pc+=2
   if op==1:bc=w
   elif op==0x21:hl=w
   elif op==0x31:sp=w
   else:assert 0x4000<=w<0x8000;home[w]=a;writes+=1
  elif op in (0xc5,0xe5):
   assert 0x4002<=sp<=0x8000;w=bc if op==0xc5 else hl;sp-=2;struct.pack_into('<H',home,sp,w);writes+=2
  elif op==0xed:
   assert memory[pc]==0x7b;pc+=1;w=u16(pc);pc+=2;sp=struct.unpack_from('<H',home,w)[0]
  elif op==0xc3:pc=u16(pc)
  else:raise AssertionError(hex(op))
 assert sp==0xdff0 and writes==u16(0xb13c)
 pages+=1;return writes
def ack(error=0):
 memory[0xb116:0xb11a]=memory[0xb136:0xb13a];command(24,error)
def finish(check_lock=False):
 total=0
 while memory[0xb134]:
  if check_lock:
   old=bytes(memory[:u16(0xb13a)]);token=bytes(memory[0xb136:0xb13a])
   command(3,7);command(12,7);command(22,7)
   memory[0xb116:0xb11a]=bytes(4);command(24,6)
   assert bytes(memory[:len(old)])==old and bytes(memory[0xb136:0xb13a])==token
  total+=execute();ack()
 return total
def verify(planes,image):
 for offset,rows,width,stride,dest,dstride,layout in planes:
  for y in range(rows):
   row=((y&192)*32+(y&7)*256+(y&56)*4) if layout else y*dstride
   assert home[dest+row:dest+row+width]==image[offset+y*stride:offset+y*stride+width]
try:
 command(21);assert memory[0xb130:0xb134]==b'GPC1' and memory[0xb134]==1
 # Two native ECM-style planes; tight pages force hundreds of acknowledgements.
 planes=[(0,192,32,32,0x4000,32,0),(6144,192,32,32,0x6000,32,0)]
 configure(planes,capacity=128,budget=64);image=prepare();command(23);assert finish(True)==12288;verify(planes,image)
 # C64-sized rows, source padding, and odd-width rectangles over actual firmware.
 for planes in [[(0,60,160,168,0x4000,160,0)],[(17,19,17,23,0x4101,29,0)],[(0,192,32,32,0x4000,32,1)]]:
  configure(planes,capacity=96,budget=32);image=prepare();command(23);assert finish()==sum(p[1]*p[2] for p in planes);verify(planes,image)
 # Static second Pattern plane: phases 15 and 18 share a palette/bitmap segment.
 planes=[(6144,192,32,32,0x4000,32,0)]
 configure(planes,flags=2);image=prepare();command(23);assert finish()==6144;verify(planes,image)
 configure(planes,flags=2);image=prepare();command(23)
 # Workload phases may cross an 8-step boundary; record the computed difference.
 expected=sum(image[6144+i:6144+i+2]!=home[0x4000+i:0x4000+i+2] for i in range(0,6144,2))*2
 assert finish()==expected;verify(planes,image)
 # Phase 21 repeats the cached second plane exactly: no display writes.
 configure(planes,flags=2);image=prepare();command(23);assert finish()==0;verify(planes,image)
 # Starting without prepare, stale ACK and malformed layouts are rejected.
 command(23,7);command(24,7)
 configure([(0,2,32,32,0x7ff0,32,0)],error=6);command(23,7)
 configure([(0,192,32,32,0x4000,32,0),(6144,192,32,32,0x4000,32,0)],error=6)
 configure([(12000,20,32,32,0x4000,32,0)],error=6)
 # Cancellation releases the prepared frame; next generation can start normally.
 configure([(0,192,32,32,0x4000,32,0)]);prepare();command(23);command(25);command(24,7)
 configure([(0,192,32,32,0x4000,32,0)]);image=prepare();command(23);assert finish()==6144
 verify([(0,192,32,32,0x4000,32,0)],image)
 # A disjoint untracked attribute upload must preserve acknowledged bitmap history.
 planes=[(6144,192,32,32,0x4000,32,0)]
 while phase<33:
  configure(planes,flags=2);image=prepare();command(23);finish()
 attrs=[(0,24,32,32,0x5800,32,0)]
 configure(attrs);image=prepare();command(23);finish();verify(attrs,image)
 configure(planes,flags=2);image=prepare();command(23);assert finish()==0;verify(planes,image)
 assert hashes=={str(p.relative_to(root)):hashlib.sha256(p.read_bytes()).hexdigest() for p in artifacts}
 report={'passed':True,'executed_pages':pages,'arm_cycles':cycles,'checks':['multi-plane','bounded pages','C64 padded 160-byte rows','odd edges','TS row mapping','history','active ownership','stale ACK','invalid descriptors','abort/restart'],'tested_artifacts':hashes}
 (root/'build/ajtaji/general/presenter-results.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(report,indent=2))
finally:
 worker.terminate();worker.wait(timeout=10);log.close()
