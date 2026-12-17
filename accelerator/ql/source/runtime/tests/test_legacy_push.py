"""Exact legacy demo modules: old/new firmware streams and raw pixel oracle."""
import os,struct,json,hashlib,shutil
from mailbox_driver import Firmware,root
base=os.environ.get('QL_LEGACY_OUTPUT','build/io-push');firmware=os.environ.get('QL_LEGACY_FIRMWARE','build/io-push-runtime/romemu')
out=root/base/'legacy';out.mkdir(parents=True,exist_ok=True)
modules=[('terrain','Terrain Flight Demo.apc','Terrain Flight Demo.dck',0,0,192,0xc100),
 ('fireplace','Fireplace Sim.apc','Fireplace Sim.dck',0,0,192,0xc1c9),
 ('vu3d','VU-3D-PicoCartAccel.apc','VU-3D-PicoCartAccel.dck',1,24,184,0x6661)]
source=root.parent.parent/'megabank/build';cases=[];identities={}
def setup(fw,name):
 if name!='vu3d':return
 model=bytearray(3964);struct.pack_into('<H',model,0,12)
 for i,v in enumerate(((-30,-30,0),(30,-30,0),(0,30,0))):struct.pack_into('<hhh',model,2+i*6,*v)
 struct.pack_into('<HHHHH',model,1824,1,3,0,1,2)
 for i in (0,4,8):model[3900+i]=127
 struct.pack_into('<h',model,3911,128);model[3913]=128;model[3914]=104
 for at in range(0,len(model),59):
  part=model[at:at+59];fw.packet(bytes([0,1,at&255,at>>8,len(part)])+part,False)
 fw.memory[0xb180:0xb1c0]=bytes([0,2,0,0,0]).ljust(64,b'\0');fw.command(12,64)
def run(module,name,legacy,compiled,fmt,top,bottom,sp):
 os.environ['QL_RUNTIME_FIRMWARE']=str(root/('runtime/tests/fixtures/v2.1/romemu' if legacy else firmware))
 fw=Firmware(module);output=[]
 try:
  setup(fw,name)
  if compiled:
   struct.pack_into('<HBBB',fw.memory,0xb116,sp,fmt,top,bottom);fw.command(11)
  for keys in ([0,16,0,32,0,8,0,2,0] if name=='fireplace' else [0,1,0,2,0,4]):
   fw.memory[0xb112]=keys;fw.memory[0xb113]=16;raw=fw.run()
   output.append(bytes(fw.memory) if compiled else raw)
  return output
 finally:fw.close()
for name,apc,dck,fmt,top,bottom,sp in modules:
 module=out/apc;shutil.copyfile(source/apc,module);shutil.copyfile(source/dck,out/dck)
 identities[name]={n:hashlib.sha256((out/n).read_bytes()).hexdigest() for n in [apc,dck]}
 old=run(module,name,True,True,fmt,top,bottom,sp);new=run(module,name,False,True,fmt,top,bottom,sp);raw=run(module,name,False,False,fmt,top,bottom,sp)
 digests=[];frames=[]
 for i,(a,b,c) in enumerate(zip(old,new,raw)):
  assert a[:0x3ff0]+a[0x8000:0xb000]==b[:0x3ff0]+b[0x8000:0xb000],(name,i,'legacy stream changed')
  code=out/(name+f'-{i}.dock');frame=out/(name+f'-{i}.frame');code.write_bytes(b);frame.write_bytes(c)
  frames.append({'dock':str(code.relative_to(root)),'frame':str(frame.relative_to(root))})
  digests.append(hashlib.sha256(b[:0x3ff0]+b[0x8000:0xb000]).hexdigest())
 cases.append({'demo':name,'format':fmt,'top':top,'bottom':bottom,'sp':sp,'frames':frames,'stream_hashes':digests})
 print('PASS exact legacy compiled streams:',name,len(frames))
report={'passed':True,'demo_identities':identities,'cases':cases,'tested_artifacts':{str((out/n).relative_to(root)):sha for v in identities.values() for n,sha in v.items()}}
for p in [root/(firmware+'.elf'),root/'runtime/tests/fixtures/v2.1/romemu.elf']:report['tested_artifacts'][str(p.relative_to(root))]=hashlib.sha256(p.read_bytes()).hexdigest()
(root/base/'legacy-stream-results.json').write_text(json.dumps(report,indent=2)+'\n')
