import os,sys,struct,json,hashlib
from mailbox_driver import Firmware,root
firmware,module,label=sys.argv[1:4]
os.environ['QL_RUNTIME_FIRMWARE']=str(root/firmware);os.environ['QL_RUNTIME_DISK']=str(root/'build/ql-storage/quelite-fat12.img')
fw=Firmware(root/module)
def packet(op,data=b'',publish=True):return fw.packet(bytes([0,op])+data,publish)
def run(n):
 for _ in range(n):packet(4,bytes([0,16]),False)
def clocks():return struct.unpack_from('<I',packet(12),64)[0]
def hold():
 start=clocks()
 while (clocks()-start)&0xffffffff<300000:run(1)
def key(code,mods=0):
 matrix=bytearray(9);matrix[7-code//8]=1<<(code&7);matrix[8]=mods;packet(9,matrix,False);hold();packet(9,bytes(9),False);hold()
try:
 rom=(root/'build/js.rom').read_bytes();packet(1,publish=False)
 for at in range(0,len(rom),56):
  part=rom[at:at+56];packet(2,struct.pack('<HB',at,len(part))+bytes(3)+part,False)
 packet(3,publish=False);run(800);key(0x3b)
 warm=clocks()
 while ((clocks()-warm)&0xffffffff)<150000000:run(10)
 print(label,'startup wait complete',flush=True)
 codes={'d':0x1e,'i':0x12,'r':0x14,' ':0x36,'m':0x2e,'v':4,'1':0x1b,'_':0x15,'p':0x1d,'n':6,'t':0x0e,'2':9,'+':0x25}
 for ch in 'print 2+2':key(codes[ch],4 if ch=='+' else 0)
 key(0x30);run(100)
 test=packet(6,bytes([0,16,0]));expected=[0,12,60,204,780,1023,12,12,0,0]
 for y in range(10):
  bits=0
  for x in range(32,44):bits=(bits<<1)|(test[64+y*512+x]==255)
  assert bits==expected[y],('BASIC output not ready',y,bits)
 print(label,'BASIC PRINT 2+2 verified',flush=True)
 r=packet(22,struct.pack('<H',3));assert struct.unpack_from('<i',r,64)[0]==0;assert r[80:176].split(b'\0')[0]==b'QUELITE.MDV'
 assert struct.unpack_from('<i',packet(23,bytes([0])),64)[0]==0
 for ch in 'dir mdv1_':key(codes[ch],4 if ch=='_' else 0)
 start=clocks();before=fw.cycles;key(0x30);seen=False
 for i in range(600):
  run(10);s=packet(25);assert struct.unpack_from('<i',s,68)[0]==0
  if i%20==0:print(label,'DIR poll',i,'selected',s[75],'guest seconds',((clocks()-start)&0xffffffff)/7500000,flush=True)
  if s[75]:seen=True
  if seen and not s[75]:break
 else:
  (root/('build/fast-io/failed-dir-'+label+'.bin')).write_bytes(packet(13,bytes([0,2])))
  raise AssertionError('DIR did not finish')
 elapsed=fw.cycles-before;guest=(clocks()-start)&0xffffffff
 screen=packet(13,bytes([0,2]));(root/('build/fast-io/arm-dir-'+label+'.bin')).write_bytes(screen)
 names=[firmware+'.elf',module,'qlsoftware/quelite.mdv','build/ql-storage/quelite-fat12.img']
 report={'passed':True,'label':label,'arm_cycles':elapsed,'modeled_arm_seconds':elapsed/150000000,'guest_clocks':guest,'guest_seconds':guest/7500000,'method':'ENTER through motor idle; actual ARM firmware/model at150MHz, excludes Z80 and display conversion; typing excluded','tested_artifacts':{n:hashlib.sha256((root/n).read_bytes()).hexdigest() for n in names}}
 (root/('build/fast-io/arm-dir-'+label+'.json')).write_text(json.dumps(report,indent=2)+'\n');print(report,flush=True)
finally:fw.close()
