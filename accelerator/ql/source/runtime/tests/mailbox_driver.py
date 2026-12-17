import os,struct,subprocess
from pathlib import Path
root=Path(__file__).resolve().parents[2]
runner=root/'runtime/arm_runner/target/release/ql-runtime-runner'
upstream=root/'runtime/tests/fixtures/v2.1'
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
