"""Run actual ARM firmware loader and mapped PicoCart mailbox, not a host CPU shim."""
import hashlib,json,os,struct,subprocess
from pathlib import Path
root=Path(__file__).resolve().parents[2]
runner=root/'runtime/arm_runner/target/release/ql-runtime-runner'
upstream=root/'runtime/tests/fixtures/v2.1'
firmware_prefix=Path(os.environ.get('QL_RUNTIME_FIRMWARE',str(root/'build/runtime/romemu')))
if not firmware_prefix.is_absolute():firmware_prefix=root/firmware_prefix
firmware_name=firmware_prefix.relative_to(root).as_posix()
artifact_paths=[firmware_name+'.elf',firmware_name+'.bin','build/ql-probe-v2.2.apc',
 'build/resource-probe-v2.2.apc','build/memory-probe-v2.3.apc']
artifact_paths += [f'runtime/tests/fixtures/v2.1/{name}' for name in
 ('romemu.elf','romemu.bin','pattern-v2.apc','terrain-v2.apc','terrain-detail-v2.apc','fire-v2.apc','vu3d-native.apc')]
def artifact_hashes():
    return {name:hashlib.sha256((root/name).read_bytes()).hexdigest() for name in artifact_paths}
tested_artifacts=artifact_hashes()

class Firmware:
    def __init__(self,module,legacy=False):
        self.log=(root/'build/runtime-tests/arm.log').open('ab')
        env=os.environ.copy()
        if legacy:env['QL_RUNTIME_FIRMWARE']=str(upstream/'romemu')
        self.worker=subprocess.Popen([str(runner),str(root),'--mailbox',str(module)],
            stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=self.log,env=env)
        self.memory=bytearray(65536);self.seq=0;self.cycles=0
    def close(self):
        self.worker.terminate();self.worker.wait(timeout=10);self.log.close()
    def command(self,command,length=0,allow_error=False):
        self.seq=(self.seq+1)&255
        self.memory[0xb110]=command;self.memory[0xb111]=self.seq
        struct.pack_into('<H',self.memory,0xb114,length)
        self.worker.stdin.write(self.memory);self.worker.stdin.flush()
        out=bytearray()
        while len(out)<65544:
            chunk=self.worker.stdout.read(65544-len(out))
            if not chunk:raise RuntimeError('ARM worker exited; inspect build/runtime-tests/arm.log')
            out.extend(chunk)
        self.memory[:]=out[:65536];self.cycles+=struct.unpack_from('<Q',out,65536)[0]
        assert self.memory[0xb104]==self.seq
        error=self.memory[0xb103]
        if not allow_error:assert not error,(command,error)
        return error
    def upload(self,data,allow_error=False):
        self.command(1)
        for at in range(0,len(data),12288):
            chunk=data[at:at+12288];self.memory[0x8000:0x8000+len(chunk)]=chunk
            self.command(5,len(chunk))
        return self.command(2,allow_error=allow_error)
    def packet(self,data,publish=True):
        self.memory[0xb180:0xb1c0]=bytes(data).ljust(64,b'\0')
        self.command(12,len(data));self.command(3 if publish else 13)
        return bytes(self.memory[0x8000:0xb000]) if publish else None
    def run(self):
        self.command(3);return bytes(self.memory[0x8000:0xb000])

def pattern_and_flight(legacy):
    fw=Firmware(upstream/'pattern-v2.apc',legacy)
    try:
        frames=[]
        for n in (3,6,9):
            frame=fw.run();assert frame[0]==n;frames.append(hashlib.sha256(frame).hexdigest())
        # Reject corrupted replacement; the same running Pattern must continue.
        bad=bytearray((root/'build/ql-probe-v2.2.apc').read_bytes());bad[72]^=1
        if not legacy:
            assert fw.upload(bad,True)==1
            fw.command(19);assert fw.memory[0x8000:0x8004]==b'ACL1'
            assert fw.run()[0]==12
        for name in ('terrain-v2','terrain-detail-v2','fire-v2'):
            fw.upload((upstream/f'{name}.apc').read_bytes())
            frame=fw.run();assert len(frame)==12288 and any(frame)
            frames.append(hashlib.sha256(frame).hexdigest())
        fw.upload((upstream/'vu3d-native.apc').read_bytes())
        model=bytearray(3964);struct.pack_into('<H',model,0,12)
        for i,vertex in enumerate(((-30,-30,0),(30,-30,0),(0,30,0))):
            struct.pack_into('<hhh',model,2+6*i,*vertex)
        struct.pack_into('<HHHHH',model,1824,1,3,0,1,2)
        for i in (0,4,8):model[3900+i]=127
        struct.pack_into('<h',model,3911,128);model[3913]=128;model[3914]=104
        for at in range(0,len(model),59):
            part=model[at:at+59]
            fw.packet(bytes([0,1,at&255,at>>8,len(part)])+part,False)
        frame=fw.packet(bytes([0,2,0,0,0]));assert any(frame)
        frames.append(hashlib.sha256(frame).hexdigest())
        return frames
    finally:fw.close()

old=pattern_and_flight(True);new=pattern_and_flight(False)
# Pattern has no timing-derived HUD: its actual pixels must remain identical.
assert old[:3]==new[:3]
assert old==new
results={'pattern_matches_v2_1':True,'legacy_modules_executed':['pattern','terrain','terrain-detail','fire','vu3d'],
         'legacy_frame_hashes':old,'new_frame_hashes':new}
env=os.environ.copy();env['QL_RUNTIME_FIRMWARE']=str(upstream/'romemu')
reject=subprocess.run([str(runner),str(root),'--mailbox',str(root/'build/resource-probe-v2.2.apc')],
    input=b'',stdout=subprocess.PIPE,stderr=subprocess.PIPE,env=env,timeout=60)
assert reject.returncode!=0 and b'module activation failed' in reject.stderr
results['v2_1_rejects_extended_requirement']=True

def compiled_pattern(legacy):
    fw=Firmware(upstream/'pattern-v2.apc',legacy)
    try:
        struct.pack_into('<H',fw.memory,0xb116,0x6000)
        fw.command(11)
        digests=[]
        for _ in range(3):
            fw.run()
            code=fw.memory[:0x3ff0]+fw.memory[0x8000:0xb000]
            digests.append(hashlib.sha256(code).hexdigest())
        return digests
    finally:fw.close()
assert compiled_pattern(True)==compiled_pattern(False)
results['compiled_push_matches_v2_1']=True

fw=Firmware(root/'build/resource-probe-v2.2.apc')
try:
    fw.command(19);assert fw.memory[0x8000:0x8004]==b'ACL1'
    assert struct.unpack_from('<I',fw.memory,0x800c)[0]==32768
    assert fw.memory[0xb107]&64 and not fw.memory[0xb107]&32
    r=fw.run();assert r[:4]==b'RSC1'
    limits=struct.unpack_from('<10I',r,4)
    assert limits[:4]==(32768,212992,64,12288)
    assert limits[4]==1 and limits[5]>0 and limits[6:]==(2000,1,68,0)
    fw.upload((root/'build/ql-probe-v2.2.apc').read_bytes())
    r=fw.packet(bytes([0,0]));assert r[:4]==b'QLP1' and r[6]==0
    image=bytearray(49152);struct.pack_into('>II',image,0,0x3fffc,0x100)
    image[0x100:0x110]=bytes.fromhex('7000207c0002000030bc55aa528060fc')
    fw.packet(bytes([0,1]),False)
    for at in range(0,len(image),56):
        part=image[at:at+56];packet=bytearray(8)+part
        packet[1]=2;struct.pack_into('<H',packet,2,at);packet[4]=len(part)
        fw.packet(packet,False)
    r=fw.packet(bytes([0,3]));assert r[4]==0 and r[6]==1 and struct.unpack_from('<I',r,8)[0]==0x100
    r=fw.packet(bytes([0,4,4,0]));assert struct.unpack_from('<I',r,12)[0]==1
    r=fw.packet(bytes([0,4,4,0]));assert struct.unpack_from('<I',r,12)[0]==3
    r=fw.packet(bytes([0,6,0,0,0]));assert r[64:66]==bytes([28,224])
    results.update(extended_discovery_passed=True,ql_loaded_through_mailbox=True,
        ql_rom_streamed_through_mailbox=True,ql_persistent_cpu_and_video_passed=True,
        arm_mailbox_cycles=fw.cycles)
    # QL owns 201,312 bytes; a native module immediately gets that space back.
    fw.command(20);assert fw.memory[0x8000:0x8004]==b'MEM1'
    ql_free=struct.unpack_from('<I',fw.memory,0x8018)[0];assert ql_free==11680
    memory_module=(root/'build/memory-probe-v2.3.apc').read_bytes()
    declared=struct.unpack_from('<I',memory_module,44)[0]
    fw.upload(memory_module)
    first=None
    for phase in range(1,5):
        r=fw.run();assert r[:4]==b'MP01'
        result,total,free,largest,count,actual_phase=struct.unpack_from('<6I',r,4)
        assert result==0 and total==212992-((declared+15)&~15)
        assert free==total-143360 and largest==free and count==3 and actual_phase==phase
        if first is None:first=r
        assert r[28:40]==first[28:40]
    fw.command(20);assert struct.unpack_from('<I',fw.memory,0x8028)[0]==3
    bad=bytearray((root/'build/ql-probe-v2.2.apc').read_bytes());bad[72]^=1
    assert fw.upload(bad,True)==1
    r=fw.run();assert r[:4]==b'MP01' and struct.unpack_from('<I',r,4)[0]==0 and r[28:40]==first[28:40]
    fw.upload((upstream/'pattern-v2.apc').read_bytes());fw.command(20)
    assert struct.unpack_from('<I',fw.memory,0x8028)[0]==0
    fw.upload(memory_module);r=fw.run()
    assert r[:4]==b'MP01' and struct.unpack_from('<I',r,4)[0]==0 and r[28:40]!=first[28:40]
    results.update(memory_pool_reused_across_modules=True,ql_tail_free_bytes=ql_free,
        native_module_declared_bytes=declared,native_pool_bytes=total,
        native_allocated_bytes=143360,native_pool_free_after_allocations=free,
        persistent_framebuffers_and_game_data=True)
finally:fw.close()
assert tested_artifacts==artifact_hashes(),'artifacts changed during tests'
results['tested_artifacts']=tested_artifacts
(root/os.environ.get('QL_FIRMWARE_RESULTS','build/runtime-tests/firmware-results.json')).write_text(json.dumps(results,indent=2)+'\n')
print(json.dumps(results,indent=2))
