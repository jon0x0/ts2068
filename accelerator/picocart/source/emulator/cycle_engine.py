"""Execution-cycle backend. No calibration values or host render multipliers."""
import math,struct,subprocess,os
from pathlib import Path
RP_HZ=150_000_000
Z80_HZ=3_528_000
MASTER_HZ=math.lcm(RP_HZ,Z80_HZ)
class PipelineClock:
 def __init__(self):self.next_render=0;self.draw_end=0
 def advance(self,render_cycles,present_cycles,z80_tstates):
  r=render_cycles*(MASTER_HZ//RP_HZ);p=present_cycles*(MASTER_HZ//RP_HZ);z=z80_tstates*(MASTER_HZ//Z80_HZ)
  draw_start=max(self.next_render+r,self.draw_end)+p
  end=draw_start+z
  result={'render_ms':render_cycles*1000/RP_HZ,'present_ms':present_cycles*1000/RP_HZ,'transfer_ms':z80_tstates*1000/Z80_HZ,
          'frame_ms':(end-self.draw_end)*1000/MASTER_HZ,'rp_period_ms':(draw_start-self.next_render)*1000/MASTER_HZ,'model_ticks':end,
          'rp_render_cycles':render_cycles,'rp_present_cycles':present_cycles,'z80_tstates':z80_tstates}
  self.next_render=draw_start;self.draw_end=end;return result

def read_exact(pipe,count):
 out=bytearray()
 while len(out)<count:
  b=pipe.read(count-len(out))
  if not b:raise RuntimeError('Cycle worker exited; inspect build/cycle-engine.log')
  out.extend(b)
 return bytes(out)
class CycleEngine:
 def __init__(self,root,wsl,node,module=None,photo=None):
  root=Path(root);self.clock=PipelineClock();self.dt=16
  self.log=(root/'build/cycle-engine.log').open('ab')
  binary=root/'emulator/rp2350_runner/target/release/terrain-cycle-runner'
  if wsl:
   linux='/mnt/'+str(root)[0].lower()+str(root)[2:].replace('\\','/')
   cmd=['wsl',linux+'/emulator/rp2350_runner/target/release/terrain-cycle-runner',linux,'--serve']
  else:cmd=[str(binary),str(root),'--serve']
  env=os.environ.copy()
  def worker_path(value):
   value=str(Path(value).resolve())
   return '/mnt/'+value[0].lower()+value[2:].replace('\\','/') if wsl else value
  if module:env['PICOCART_CYCLE_MODULE']=worker_path(module)
  if photo:env['PICOCART_PHOTO_ASSET']=worker_path(photo)
  if wsl:
   settings=[key+'='+env[key] for key in ('PICOCART_CYCLE_MODULE','PICOCART_PHOTO_ASSET') if key in env]
   cmd=['wsl','env',*settings,*cmd[1:]]
  self.arm=subprocess.Popen(cmd,stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=self.log,bufsize=0,env=env)
  try:self.z80=subprocess.Popen([node,str(root/'emulator/z80_cycle_worker.js')],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=self.log,bufsize=0)
  except Exception:self.arm.terminate();self.log.close();raise
 def frame(self,keys,quality):
  self.arm.stdin.write(f'{keys} {self.dt} {quality}\n'.encode());self.arm.stdin.flush()
  raw=read_exact(self.arm.stdout,77904);render,present=struct.unpack_from('<QQ',raw,12352)
  self.z80.stdin.write(raw[12368:]+raw[64:12352]);self.z80.stdin.flush()
  tstates=struct.unpack('<Q',read_exact(self.z80.stdout,8))[0]
  timing=self.clock.advance(render,present,tstates);self.dt=max(10,min(240,int(timing['rp_period_ms'])))
  data=raw[:12352]+struct.pack('<I',min(0xffffffff,round(timing['render_ms']*1000)))
  return data,timing
 def close(self):
  self.arm.terminate();self.z80.terminate();self.log.close()
