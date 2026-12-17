"""Execute the deployed optional APC through the actual v2.10 mailbox runtime."""
from pathlib import Path
import os,struct,subprocess,json
ROOT=Path(__file__).resolve().parents[1]
QL=ROOT.parent/'AcceleratorDemos/QLEmu2068'
def linux(p):
 p=str(p.resolve());return '/mnt/'+p[0].lower()+p[2:].replace('\\','/')
def exact(pipe,n):
 out=bytearray()
 while len(out)<n:
  part=pipe.read(n-len(out))
  if not part:raise RuntimeError('ARM worker exited: build/fire9-arm.log')
  out+=part
 return out
def main():
 report=[]
 all_packets={}
 for mode in (1,2):
  with (ROOT/'build/fire9-arm.log').open('ab') as log:
   cmd=['wsl','--exec','env','QL_RUNTIME_FIRMWARE='+linux(QL/'build/cpu-fast-runtime/romemu'),linux(QL/'runtime/arm_runner/target/release/ql-runtime-runner'),linux(QL),'--mailbox',linux(ROOT/'build/fire-mode9.apc')]
   proc=subprocess.Popen(cmd,stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=log,bufsize=0)
   memory=bytearray(65536);seq=0;elapsed=0
   def command(op,length=0):
    nonlocal seq,elapsed
    seq=(seq+1)&255;memory[0xb110]=op;memory[0xb111]=seq;struct.pack_into('<H',memory,0xb114,length)
    proc.stdin.write(memory);proc.stdin.flush();reply=exact(proc.stdout,65544);memory[:]=reply[:65536]
    assert memory[0xb104]==seq and memory[0xb103]==0,(op,memory[0xb103])
    elapsed+=struct.unpack_from('<Q',reply,65536)[0]
   try:
    with (ROOT/f'build/fire9-arm-{mode}.packets').open('wb') as out:
     for frame in range(26):
      elapsed=0;packets=[];timings=[];continuation=0
      while True:
       memory[0xb180:0xb1c0]=bytes([0,0xf9,0,0xdf,mode,continuation,0,0]).ljust(64,b'\0')
       before=elapsed;command(12,8);stage=elapsed-before
       memory[0xb112]=16 if frame==0 else 0;memory[0xb113]=120 if frame<20 else 33
       before=elapsed;command(9 if continuation else 3);compute=elapsed-before;publish=0
       if continuation:
        before=elapsed;command(10);publish=elapsed-before
       timings.append({'stage':stage,'compute':compute,'publish':publish})
       packet=bytes(memory[0x8000:0xb000]);assert packet[:4]==b'F9C\1';assert 32<struct.unpack_from('<H',packet,10)[0]<=12288
       packets.append(packet);assert len(packets)<128
       if packet[4]:break
       continuation=1
      out.write(struct.pack('<HQ',len(packets),elapsed));out.write(b''.join(packets))
      all_packets[f'{mode}:{frame}']=timings
      if frame>=20:
       sample={'mode':mode,'frame':frame,'packets':len(packets),'armCycles':elapsed,'armMs':elapsed/150000}
       report.append(sample);print(json.dumps(sample),flush=True)
    # Exercise every new material path inside the real relocated module too;
    # the runtime checks its stack canary after every mailbox job.
    for scene in range(1,5):
     # The runtime owns input[0], so use the cartridge's actual key protocol.
     for keys in ([4,0,2] if scene==1 else [0,2]):
      continuation=0;count=0
      while True:
       memory[0xb180:0xb1c0]=bytes([0,0xf9,0,0xdf,mode,continuation,0,0]).ljust(64,b'\0')
       command(12,8);memory[0xb112]=keys;command(3)
       packet=memory[0x8000:0xb000];assert packet[:4]==b'F9C\1'
       assert 32<struct.unpack_from('<H',packet,10)[0]<=12288
       count+=1;assert count<128
       if packet[4]:break
       continuation=1
     assert packet[8]==scene,(scene,packet[8])
     print(f'Actual ARM scene {scene}, path {mode}, {count} bounded packets PASS',flush=True)
   finally:proc.terminate();proc.wait(timeout=10)
 (ROOT/'build/fire9-arm-packets.json').write_text(json.dumps(all_packets))
 (ROOT/'build/fire9-arm.json').write_text(json.dumps(report,indent=2))
 print('Actual v2.10 ARM activation, 208-KiB arena, stack canary, bounded native drawing packets PASS')
if __name__=='__main__':main()
