"""Historical calibration experiment. Not used by serve.py; see cycle_engine.py."""
import json
from pathlib import Path
COPY_BYTES=12288
COPY_TSTATES=21*(COPY_BYTES-2)+16*2
CPU_HZ=3_500_000
# Allowance above the 73.7 ms LDIR lower bound for contention/ISR/mailbox.
DEFAULT_TRANSFER_MS=85.0
class TimingModel:
 def __init__(self,path=None):
  self.profile=json.loads(Path(path or Path(__file__).with_name('timing_profile.json')).read_text())
  self.reference=self.profile['reference_work']
  if len(self.reference)!=3 or any(x<=0 for x in self.reference):raise ValueError('Invalid timing reference')
 def estimate(self,work):
  if len(work)!=3 or any(x<0 for x in work):raise ValueError('Invalid timing workload')
  stages=[ms*count/reference for ms,count,reference in zip(self.profile['stage_ms'],work,self.reference)]
  transfer=self.profile.get('transfer_ms',DEFAULT_TRANSFER_MS)
  return {'render_ms':sum(stages),'base_ms':stages[0],'edge_ms':stages[1],'fit_ms':stages[2],
          'transfer_ms':transfer,'frame_ms':sum(stages)+transfer}
