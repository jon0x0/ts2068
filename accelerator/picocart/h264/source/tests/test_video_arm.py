"""Run H264 APC through the actual firmware's ARM mailbox and compare frames."""
import argparse,json,struct,subprocess,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
from build_picocart_video import linux,unix

def main():
 p=argparse.ArgumentParser();p.add_argument('directory',type=Path);p.add_argument('--frames',type=int,default=8);p.add_argument('--service-apc',type=Path);a=p.parse_args();d=a.directory.resolve()
 manifest=json.loads((d/'manifest.json').read_text());hdmi=manifest.get('output_mode')=='hdmi256'
 movie=(d/'movie.pcv').read_bytes();reference=(d/('bands.bin' if hdmi else 'preview.ecm')).read_bytes()
 log=(d/'arm-validation.log').open('wb')
 module=a.service_apc.resolve() if a.service_apc else d/'PicoCart Video.apc'
 generic=bool(a.service_apc)
 cmd=unix([linux(ROOT/'emulator/rp2350_runner/target/release/video-runtime-runner'),linux(ROOT),'--mailbox',linux(module)])
 proc=subprocess.Popen(cmd,stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=log,bufsize=0)
 memory=bytearray(65536);seq=0;timings=[]
 def exact(n):
  out=bytearray()
  while len(out)<n:
   b=proc.stdout.read(n-len(out))
   if not b:raise RuntimeError('ARM worker exited; inspect '+str(d/'arm-validation.log'))
   out+=b
  return out
 def command(op,n=0):
  nonlocal seq
  seq=(seq+1)&255;memory[0xb110]=op;memory[0xb111]=seq;struct.pack_into('<H',memory,0xb114,n)
  proc.stdin.write(memory);proc.stdin.flush();reply=exact(65544);memory[:]=reply[:65536]
  assert memory[0xb104]==seq and memory[0xb103]==0,(op,memory[0xb103])
  return struct.unpack_from('<Q',reply,65536)[0]
 def packet(op,payload=b''):
  memory[0x8000:0x8004+len(payload)]=bytes([0,op])+struct.pack('<H',len(payload))+payload
  cycles=command(29,4+len(payload));assert memory[0xb130:0xb134]==(b'VSV1' if generic else b'VDS1');assert memory[0xb134]==0
  return cycles
 try:
  packet(1);pos=32
  if generic:
   width,height=struct.unpack_from('<II',movie,8)
   packet(2,(b'PVC2' if hdmi else b'PVC1')+struct.pack('<HH',width,height)+(d/'palette.bin').read_bytes());packet(4);assert memory[0xb135]==1
  for frame in range(min(a.frames,struct.unpack_from('<I',movie,20)[0])):
   n=struct.unpack_from('<H',movie,pos)[0];pos+=2;unit=movie[pos:pos+n];pos+=n
   stage=0
   for off in range(0,n,4092):stage+=packet(2,unit[off:off+4092])
   decode=packet(3)
   assert struct.unpack_from('<I',memory,0xb138)[0]==frame+1
   if hdmi:
    from tapio import symbols
    sp=symbols(d/'player.sym')['compiled_sp'];publish=0;band_cycles=0
    for band in range(18):
     band_cycles+=packet(8,bytes([band])+struct.pack('<H',sp));packet(0);publish+=command(3)
     expected=reference[(frame*18+band)*12288:(frame*18+band+1)*12288];assert len(expected)==12288
     at=3
     while at<12288:
      opcode=expected[at];at+=1
      if opcode==0x21:at+=2
      elif opcode==0xe5:pass
      else:
       assert opcode==0xed and expected[at]==0x7b;at+=6;break
     assert memory[0x8000:0x8000+at]==expected[:at],('ARM/native HDMI band mismatch',frame,band)
    row=dict(frame=frame,stage_cycles=stage,decode_cycles=decode,band_cycles=band_cycles,publish_cycles=publish,decode_and_bands_ms=(decode+band_cycles)/150000)
    timings.append(row);print(json.dumps(row),flush=True);continue
   # Disable compiled mode: read exact ECM framebuffer from normal publication.
   packet(0);publish=command(3)
   expected=reference[64+frame*12288:64+(frame+1)*12288]
   first=0 if json.loads((d/'manifest.json').read_text()).get('loop') else 16
   assert memory[0x8000+first:0xb000]==expected[first:],('ARM/native picture mismatch',frame)
   assert memory[0xb140:0xb180]==reference[:64]
   row=dict(frame=frame,stage_cycles=stage,decode_fit_cycles=decode,publish_cycles=publish,decode_fit_ms=decode/150000)
   timings.append(row);print(json.dumps(row),flush=True)
  result={'hardware_tested':False,'clock_hz':150000000,'stack_limit':4096,'frames':timings,'checks':'Actual ARM firmware activation, relocation, chunk input, TinyH264 decode, ECM fit and native frame equality'}
  (d/'arm-validation.json').write_text(json.dumps(result,indent=2)+'\n')
 finally:
  proc.stdin.close()
  try:proc.wait(timeout=10)
  except subprocess.TimeoutExpired:proc.terminate();proc.wait()
  log.close()

if __name__=='__main__':main()
