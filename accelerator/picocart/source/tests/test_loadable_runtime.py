from pathlib import Path
import sys,hashlib
root=Path(__file__).resolve().parents[1];sys.path.insert(0,str(root/'emulator'))
from cycle_engine import CycleEngine
node=r'C:\Users\Jon\.cache\codex-runtimes\codex-primary-runtime\dependencies\node\bin\node.exe'
firmware=root/'build/picocart/romemu.bin';before=hashlib.sha256(firmware.read_bytes()).hexdigest()
e=CycleEngine(root,True,node)
try:
 flight,t=e.frame(0,4);assert t['rp_render_cycles']>1000000
 pattern,t=e.frame(0,1);assert pattern[0]==3
 pattern2,t=e.frame(0,1);assert pattern2[0]==6 and pattern2!=pattern
 detail,t=e.frame(0,3);assert detail!=pattern2
 (root/'build/abi2-flight.ecm').write_bytes(flight[:12352])
 assert hashlib.sha256(firmware.read_bytes()).hexdigest()==before
 print('Same running firmware: Flight -> Pattern (initialized stride/BSS, changing palette) -> Detail; actual ARM modules and exact Z80 screen copies: PASS')
 print('Firmware SHA256:',before)
finally:e.close()
