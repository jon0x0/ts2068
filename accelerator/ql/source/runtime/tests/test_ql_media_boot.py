import os,struct,json,hashlib
from mailbox_driver import Firmware,root
os.environ['QL_RUNTIME_FIRMWARE']=str(root/os.environ.get('QL_TEST_FIRMWARE','build/io-push-runtime/romemu'))
os.environ['QL_RUNTIME_DISK']=str(root/'build/ql-storage/ql-media-fat12.img')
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
 r=packet(22,bytes(2));assert struct.unpack_from('<i',r,64)[0]==0,r[64:80];print('listed',r[80:176].split(b'\0')[0],flush=True)
 r=packet(22,struct.pack('<H',struct.unpack_from('<I',r,68)[0]));assert struct.unpack_from('<i',r,64)[0]==0;print('listed',r[80:176].split(b'\0')[0],flush=True)
 r=packet(23,bytes([0]));assert struct.unpack_from('<i',r,64)[0]==0;key(0x3b)
 for i in range(120):
  run(100);r=packet(7,bytes([0x90,0xd0,3,0,1]));value=r[64]
  s=packet(25);t=packet(0);print('boot',i,'PC',hex(struct.unpack_from('<I',t,8)[0]),'marker',value,'io',struct.unpack_from('<i',s,68)[0],'sel',s[75],'pos',struct.unpack_from('<I',s,76)[0],'reads',struct.unpack_from('<I',s,272)[0],'empty',struct.unpack_from('<I',s,340)[0],flush=True)
  if value==123:break
 else:
  (root/'build/ql-storage/failed-screen.bin').write_bytes(packet(13,bytes([0,2])))
  raise AssertionError('QL ROM did not load/execute mdv1_boot')
 (root/'build/ql-storage/media-boot-results.json').write_text(json.dumps({'passed':True,'stock_rom_boot_loaded':True,'marker':value,'arm_cycles':fw.cycles,'sha256':{n:hashlib.sha256((root/n).read_bytes()).hexdigest() for n in ['build/ajtaji/storage/QL2068.APC',os.environ.get('QL_TEST_FIRMWARE','build/io-push-runtime/romemu')+'.elf','build/ql-storage/ql-media-fat12.img']}})+'\n')
 print('PASS stock QL ROM loaded and executed MDV boot BASIC',flush=True)
finally:fw.close()
