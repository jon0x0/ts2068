import os,struct,json,hashlib
from mailbox_driver import Firmware,root
os.environ['QL_RUNTIME_FIRMWARE']=str(root/os.environ.get('QL_TEST_FIRMWARE','build/io-push-runtime/romemu'))
os.environ['QL_RUNTIME_DISK']=str(root/'build/ql-storage/quelite-fat12.img')
fw=Firmware(root/'build/ajtaji/storage/QL2068.APC')
def packet(op,data=b'',publish=True):return fw.packet(bytes([0,op])+data,publish)
def run(n):
 for _ in range(n):packet(4,bytes([0,16]),False)
def key(code):
 matrix=bytearray(9);matrix[7-code//8]=1<<(code&7);packet(9,matrix,False);run(40);packet(9,bytes(9),False);run(40)
try:
 rom=(root/'build/js.rom').read_bytes();packet(1,publish=False)
 for at in range(0,len(rom),56):
  part=rom[at:at+56];packet(2,struct.pack('<HB',at,len(part))+bytes(3)+part,False)
 packet(3,publish=False);run(400)
 r=packet(22,struct.pack('<H',3));assert struct.unpack_from('<i',r,64)[0]==0;assert r[80:176].split(b'\0')[0]==b'QUELITE.MDV'
 r=packet(23,bytes([0]));assert struct.unpack_from('<i',r,64)[0]==0;key(0x3b)
 seen=set();final=0
 for i in range(260):
  run(100);state=packet(0);pc=struct.unpack_from('<I',state,8)[0];status=packet(25);assert struct.unpack_from('<i',status,68)[0]==0
  data=packet(7,bytes([0x92,0x8a,3,0,2]));scene=int.from_bytes(data[64:66],'big')
  if i>40:assert pc>=0x100,('exception-vector execution',i,hex(pc),hex(scene))
  if scene<=0x1ec and scene%12==0:seen.add(scene)
  if scene==0x1ec:final+=1
  if i%5==0:print('QUELITE',i,'pc',hex(pc),'scene',hex(scene),'final samples',final,flush=True)
  if final>=12:break
 else:raise AssertionError('did not reach and remain in final QuELite scene')
 report={'passed':True,'final_scene':scene,'final_samples':final,'seen_scenes':sorted(seen),'arm_cycles':fw.cycles,'tested_artifacts':{n:hashlib.sha256((root/n).read_bytes()).hexdigest() for n in ['qlsoftware/quelite.mdv','build/ajtaji/storage/QL2068.APC',os.environ.get('QL_TEST_FIRMWARE','build/io-push-runtime/romemu')+'.elf','build/ql-storage/quelite-fat12.img']}}
 (root/'build/ql-storage/quelite-arm-results.json').write_text(json.dumps(report,indent=2)+'\n');print('PASS QuELite passed failing scene and remained executing in final scene',flush=True)
finally:fw.close()
