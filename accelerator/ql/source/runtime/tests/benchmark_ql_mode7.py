import os,sys,struct,json,hashlib
from mailbox_driver import Firmware,root
os.environ['QL_RUNTIME_FIRMWARE']=str(root/'build/io-push-runtime/romemu')
fw=Firmware(root/sys.argv[1]);label=sys.argv[2]
def packet(op,data=b'',publish=True):return fw.packet(bytes([0,op])+data,publish)
def run(n):
 for _ in range(n):packet(4,bytes([0,16]),False)
try:
 rom=(root/'build/js.rom').read_bytes();packet(1,publish=False)
 for at in range(0,len(rom),56):
  part=rom[at:at+56];packet(2,struct.pack('<HB',at,len(part))+bytes(3)+part,False)
 packet(3,publish=False);run(800)
 matrix=bytearray(9);matrix[7-0x3b//8]=1<<(0x3b&7);packet(9,matrix,False);run(40);packet(9,bytes(9),False);run(800)
 samples=[]
 for _ in range(3):
  before=fw.cycles;screen=packet(10,bytes([0,2]));samples.append(fw.cycles-before)
 attrs=packet(11)[64:1600]
 report={'label':label,'render_cycles':samples,'screen_sha256':hashlib.sha256(screen).hexdigest(),'attributes_sha256':hashlib.sha256(attrs).hexdigest(),'apc_sha256':hashlib.sha256((root/sys.argv[1]).read_bytes()).hexdigest()}
 (root/('build/ql-storage/mode7-'+label+'.json')).write_text(json.dumps(report,indent=2)+'\n');print(report,flush=True)
finally:fw.close()
