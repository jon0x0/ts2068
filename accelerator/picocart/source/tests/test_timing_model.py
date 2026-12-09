import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'emulator'))
from timing import TimingModel,COPY_TSTATES,CPU_HZ
m=TimingModel();r=m.reference
x=m.estimate(r)
assert x['render_ms']==1702 and x['frame_ms']==1787
assert 73<COPY_TSTATES/CPU_HZ*1000<74
assert m.estimate([v//2 for v in r])['render_ms']<852
assert m.estimate([v*2 for v in r])['render_ms']==3404
assert m.estimate([0,0,0])['frame_ms']==85
assert m.estimate([r[0],0,r[2]])['edge_ms']==0
print('Measured-work calibration, scene scaling, stage separation and Z80 copy lower bound: PASS')
