"""Actual ARM storage read/probe and trusted code transport lifecycle."""
import os,struct,json,hashlib
from pathlib import Path
from mailbox_driver import Firmware,root
firmware=os.environ.get('QL_TEST_FIRMWARE','build/io-push-runtime/romemu');os.environ['QL_RUNTIME_FIRMWARE']=str(root/firmware)
os.environ['QL_RUNTIME_DISK']=str(root/'build/io-push/storage-fat12.img')
artifacts=[firmware+'.elf',firmware+'.bin','build/io-push/IOPROBE.APC','build/io-push/storage-fat12.img']
hashes={p:hashlib.sha256((root/p).read_bytes()).hexdigest() for p in artifacts}
fw=Firmware(root/'build/io-push/IOPROBE.APC')
def signed(r):return struct.unpack_from('<i',r,4)[0]
try:
 r=fw.packet(bytes([0,0]));assert r[:4]==b'IOP1' and signed(r)==0;assert struct.unpack_from('<II',r,8)==(512,16368)
 r=fw.packet(bytes([0,1,1]));assert signed(r)==0
 r=fw.packet(bytes([0,2]));assert signed(r)==0 and r[76:86]==b'SAMPLE.BIN'
 r=fw.packet(bytes([0,2]));assert signed(r)==0 and r[76:84]==b'DEMO.MDV'
 r=fw.packet(bytes([0,2]));assert signed(r)==3
 r=fw.packet(bytes([0,3]));assert signed(r)==0
 r=fw.packet(bytes([0,4])+struct.pack('<I',508)+bytes([16]));assert signed(r)==0 and struct.unpack_from('<I',r,8)[0]==16;assert r[64:80]==bytes(((508+i)*37+11)&255 for i in range(16))
 r=fw.packet(bytes([0,5]));assert signed(r)==0
 r=fw.packet(bytes([0,6]));assert signed(r)==0
 r=fw.packet(bytes([0,4,0,0,0,0,1]));assert signed(r)==-5
 r=fw.packet(bytes([0,9]));assert signed(r)==-2
 r=fw.packet(bytes([0,7]));assert signed(r)==0 and struct.unpack_from('<i',r,12)[0]==-6
 fw.command(26);assert fw.memory[0xb130:0xb134]==b'MP01';token=bytes(fw.memory[0xb136:0xb13a]);code=bytes(fw.memory[:15]);assert code==bytes.fromhex('f3310240013412c5ed7b00c1c302c1')
 assert fw.command(3,allow_error=True)==7;assert fw.command(12,allow_error=True)==7
 fw.memory[0xb116:0xb11a]=bytes(4);assert fw.command(27,allow_error=True)==6;assert bytes(fw.memory[:15])==code
 fw.command(26);assert bytes(fw.memory[:15])==code and bytes(fw.memory[0xb136:0xb13a])==token
 fw.memory[0xb116:0xb11a]=token;fw.command(27)
 r=fw.packet(bytes([0,8]));assert struct.unpack_from('<III',r,68)==(0,0,struct.unpack('<I',token)[0])
 fw.packet(bytes([0,7]));fw.command(26);aborted=bytes(fw.memory[0xb136:0xb13a]);fw.command(28)
 r=fw.packet(bytes([0,8]));assert struct.unpack_from('<I',r,80)[0]==struct.unpack('<I',aborted)[0]
 # Successful module activation closes storage leases and invalidates old handles.
 fw.packet(bytes([0,1,1]));assert signed(fw.packet(bytes([0,3])))==0;fw.upload((root/'build/io-push/IOPROBE.APC').read_bytes());assert signed(fw.packet(bytes([0,1,1])))==0
 report={'passed':True,'checks':['native storage table','FAT12 listing','cross-sector file read','stale handle','invalid stream','submit busy','immutable published code','stale ACK','republish','ACK completion','abort','activation cleanup'],'tested_artifacts':hashes,'arm_cycles':fw.cycles}
 assert hashes=={p:hashlib.sha256((root/p).read_bytes()).hexdigest() for p in artifacts}
 (root/os.environ.get('QL_IO_RESULTS','build/io-push/io-arm-results.json')).write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(report,indent=2))
finally:fw.close()
