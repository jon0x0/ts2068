from pathlib import Path
import struct,subprocess,sys
root=Path(__file__).resolve().parents[1];sys.path.insert(0,str(root/'emulator'))
from cycle_engine import CycleEngine,PipelineClock,MASTER_HZ,RP_HZ,Z80_HZ
node=r'C:\Users\Jon\.cache\codex-runtimes\codex-primary-runtime\dependencies\node\bin\node.exe'
# Exact integer common-clock scheduler: initial fill, steady overlap, changing
# draw duration and no accumulated rounding drift.
a=PipelineClock();x=a.advance(15_000_000,150_000,35_280);assert x['frame_ms']==111
x=a.advance(15_000_000,150_000,35_280);assert x['frame_ms']==101
assert MASTER_HZ%RP_HZ==MASTER_HZ%Z80_HZ==0
engine=CycleEngine(root,True,node)
try:
 frames=[]
 for keys in [0,2]:
  data,timing=engine.frame(keys,4);assert len(data)==12356
  assert timing['rp_render_cycles']>1_000_000 and timing['rp_present_cycles']>0 and timing['z80_tstates']>0
  frames.append(data)
  print(timing,flush=True)
 assert frames[0][64:12352]!=frames[1][64:12352]
 print('Actual ARM renderer/compiler + actual Z80 output, pipeline clock, input and no calibration: PASS')
finally:engine.close()
