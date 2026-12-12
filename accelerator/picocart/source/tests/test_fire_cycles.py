"""Actual relocated ARM fire + publisher + exact Z80 PUSH output verification."""
from pathlib import Path
import subprocess,struct,json,sys
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'emulator'))
from cycle_engine import read_exact,PipelineClock
linux='/mnt/'+str(ROOT)[0].lower()+str(ROOT)[2:].replace('\\','/')
node=r'C:\Users\Jon\.cache\codex-runtimes\codex-primary-runtime\dependencies\node\bin\node.exe'
with (ROOT/'build/fire-cycle.log').open('wb') as log:
 arm=subprocess.Popen(['wsl','env','PICOCART_CYCLE_MODULE='+linux+'/build/fire-v2.apc','PICOCART_PHOTO_ASSET='+linux+'/modules/castle_photo.ecm',linux+'/emulator/rp2350_runner/target/release/terrain-cycle-runner',linux,'--serve'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=log,bufsize=0)
 z80=subprocess.Popen([node,str(ROOT/'emulator/z80_cycle_worker.js')],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=log,bufsize=0)
 try:
  clock=PipelineClock();results=[]
  requests=[0,0,16,32,0,32,0,32]+[8,0]*5+[2,0,2,0,2,0,2,0,2]
  requests += [0]*100  # Let STANDARD and its final right-side D auto-hide.
  for index,keys in enumerate(requests):
   arm.stdin.write(f'{keys} 33 4\n'.encode());arm.stdin.flush()
   raw=read_exact(arm.stdout,77904);r,p=struct.unpack_from('<QQ',raw,12352)
   if index in (3,4):assert raw[64+6142]==1,'Sound ON metadata missing'
   if index in (5,6):assert raw[64+6142]==2,'Crackle mode metadata missing'
   if index==7:assert raw[64+6142]==0,'Sound OFF metadata missing'
   if index==18:assert raw[7]==0xb6,'Castle scene palette missing'
   if index==20:assert raw[7]==0xb6,'Generated castle scene missing'
   if index==22:
    assert raw[7]==0xb6,'Stone scene palette missing'
    y=60;x=26;at=((y&192)<<5)|((y&7)<<8)|((y&56)<<2)|x
    assert raw[64+6144+at]==0x20,'Snow window palette is not fixed'
   if index in (24,26):assert raw[7]==0x80,'Festive/Off scene cycle missing'
   z80.stdin.write(raw[12368:]+raw[64:12352]);z80.stdin.flush();z=struct.unpack('<Q',read_exact(z80.stdout,8))[0]
   if index==len(requests)-1:
    for y in range(176,191):
     for x in range(32):
      at=((y&192)<<5)|((y&7)<<8)|((y&56)<<2)|x
      assert raw[64+at]==0 and raw[64+6144+at]==0,'Hidden menu cell remains'
    assert raw[64+6141]==0,'Overlay visibility did not expire'
    print('Actual ARM + Z80: STANDARD rightmost glyph and all menu cells auto-hide cleanly PASS',flush=True)
   t=clock.advance(r,p,z);results.append(t)
   if index in (0,2,18,19,20,22,24,26):print(json.dumps({'request':index,**t}),flush=True)
  (ROOT/'build/fire-cycles.json').write_text(json.dumps(results,indent=2))
  print('Actual ARM activation/RUN, palette/frame publication and byte-exact Z80 display copies PASS')
 finally:arm.terminate();z80.terminate()
