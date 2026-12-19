"""Execute the JPEG APC in the real ARM firmware and validate streaming/output."""
import json,struct,subprocess,sys,os
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
from build_picocart_video import linux,unix

def run(source,mode,prefix):
 module=ROOT/'build/image-viewer/PicoCart JPEG.apc'
 log=prefix.with_suffix('.arm.log').open('wb')
 runtime_root=Path(os.environ.get('JPEG_ARM_ROOT',str(ROOT))).resolve()
 proc=subprocess.Popen(unix([linux(ROOT/'emulator/rp2350_runner/target/release/jpeg-runtime-runner'),linux(runtime_root),'--mailbox',linux(module)]),stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=log,bufsize=0)
 memory=bytearray(65536);seq=0
 def command(op,n=0):
  nonlocal seq
  seq=(seq+1)&255;memory[0xb110]=op;memory[0xb111]=seq;struct.pack_into('<H',memory,0xb114,n)
  proc.stdin.write(memory);proc.stdin.flush();reply=bytearray()
  while len(reply)<65544:
   chunk=proc.stdout.read(65544-len(reply))
   if not chunk:raise RuntimeError('ARM worker exited: '+str(prefix.with_suffix('.arm.log')))
   reply+=chunk
  memory[:]=reply[:65536]
  assert memory[0xb104]==seq and not memory[0xb103],(op,memory[0xb103])
  return struct.unpack_from('<Q',reply,65536)[0]
 def packet(op,data=b''):
  memory[0x8000:0x8004+len(data)]=bytes([0,op])+struct.pack('<H',len(data))+data
  cycles=command(29,4+len(data))
  if op:assert memory[0xb130:0xb134]==b'JPG1'
  return cycles
 try:
  cycles=packet(1,bytes([mode,60,70,60]));data=source.read_bytes();offset=0;chunks=0
  while memory[0xb135]==1:
   chunk=data[offset:offset+4092];offset+=len(chunk);cycles+=packet(2,chunk);chunks+=1
   assert chunks<=len(data)//4092+2,'decoder requested input repeatedly after EOF'
  assert memory[0xb134]==0 and memory[0xb135]==2,(memory[0xb134],memory[0xb135])
  convert=packet(3);assert memory[0xb135]==3 and memory[0xb134]==0
  prefix.with_suffix('.pal').write_bytes(memory[0xb140:0xb180])
  if mode!=2:
   packet(4);packet(0);command(3)
   raw=bytearray()
   for y in range(192):
    at=((y&192)<<5)|((y&7)<<8)|((y&56)<<2)
    raw+=memory[0x8000+at:0x8020+at]+memory[0x9800+at:0x9820+at]
   prefix.with_suffix('.bin').write_bytes(raw)
   prefix.with_suffix('.pal').write_bytes(memory[0xb140:0xb180])
  else:
   raw=bytearray(98304)
   for band in range(18):
    packet(8,bytes([band])+struct.pack('<H',0xc100));packet(0);command(3)
    code=memory[0x8000:0xb000];assert code[0]==0x31;sp=code[1]|code[2]<<8;at=3;hl=0
    while code[at]!=0xed:
     if code[at]==0x21:hl=code[at+1]|code[at+2]<<8;at+=3
     elif code[at]==0xe5:
      sp-=2;absolute=(band//3)*16384+sp;raw[absolute:absolute+2]=struct.pack('<H',hl);at+=1
     else:raise AssertionError(('bad PUSH opcode',code[at]))
   prefix.with_suffix('.bin').write_bytes(raw)
  result=dict(source=str(source),mode=mode,jpeg_bytes=len(data),chunks=chunks,decode_cycles=cycles,convert_cycles=convert,clock_hz=150000000,decode_cpu_model_ms=cycles/150000,convert_cpu_model_ms=convert/150000,hardware_measured=False)
  if '--cache' in sys.argv:
   from tapio import symbols
   sp=symbols(ROOT/'build/image-viewer/live/AUTO/viewer.sym')['cache_sp']
   pages=[];cache_cycles=0
   while True:
    cache_cycles+=packet(10,bytes([not pages])+struct.pack('<H',sp))
    assert memory[0xb134]==0 and memory[0xb135]==3
    packet(0);command(3)
    page=bytes(memory[0x8000:0xa000]);pages.append(page)
    assert page[65]==mode
    if page[64]:break
    assert len(pages)<(25 if mode==2 else 4)
   prefix.with_suffix('.push').write_bytes(b''.join(pages))
   result.update(cache_pages=len(pages),cache_bytes=len(pages)*8192,cache_compile_cycles=cache_cycles,cache_sp=sp)
  prefix.with_suffix('.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result),flush=True)
 finally:
  proc.stdin.close()
  try:proc.wait(timeout=10)
  except subprocess.TimeoutExpired:proc.terminate();proc.wait()
  log.close()

if __name__=='__main__':run(Path(sys.argv[1]).resolve(),int(sys.argv[2]),Path(sys.argv[3]).resolve())
