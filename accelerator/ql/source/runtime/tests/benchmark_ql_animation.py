"""Compare actual ARM execution of paired modules; no physical FPS claim."""
import hashlib,json,os,struct
from mailbox_driver import Firmware,root
os.environ['QL_RUNTIME_FIRMWARE']=str(root/'build/cpu-fast-runtime/romemu')

def bench(module,ram_loop,firmware=None):
    if firmware is not None:os.environ["QL_RUNTIME_FIRMWARE"]=str(root/firmware)
    fw=Firmware(root/module)
    def packet(op,data=b'',publish=True):return fw.packet(bytes([0,op])+data,publish)
    try:
        rom=bytearray(49152);struct.pack_into('>II',rom,0,0x3fff0,0x1000)
        loop=bytes.fromhex('528060fc')
        code=(bytes.fromhex('33fc52800003000033fc60fc000300024ef900030000') if ram_loop else loop)
        rom[0x1000:0x1000+len(code)]=code
        packet(1,publish=False)
        for at in range(0,len(rom),56):
            part=rom[at:at+56];packet(2,struct.pack('<HB',at,len(part))+bytes(3)+part,False)
        packet(3,publish=False)
        before=fw.cycles
        for _ in range(100):packet(4,bytes([0,16]),False)
        cpu_cycles=fw.cycles-before
        state=packet(0);timing=packet(12)
        guest=dict(pc=struct.unpack_from('<I',state,8)[0],d0=struct.unpack_from('<I',state,12)[0],steps=struct.unpack_from('<I',state,16)[0],clocks=struct.unpack_from('<I',timing,64)[0])
        samples=[]
        for page in [1,0,1]:
            pixels=bytearray(98304);before=fw.cycles;transferred=0;calls=0
            if 'baseline' in module:
                for y in range(0,192,16):pixels[y*512:(y+16)*512]=packet(18,bytes([0,2,y,16]))[:8192];transferred+=8192;calls+=1
            else:
                first=0
                while first<192:
                    result=packet(29,bytes([0,2,first,page,0]));calls+=1
                    assert result[:4]==b'Q9D1'
                    for k in range(result[4]):
                        at=64+k*513;y=result[at];pixels[y*512:(y+1)*512]=result[at+1:at+513];transferred+=512
                    first=result[5]
            samples.append(dict(arm_cycles=fw.cycles-before,pixel_bytes=transferred,commands=calls))
        return dict(cpu_arm_cycles=cpu_cycles,guest=guest,display=samples,module_sha256=hashlib.sha256((root/module).read_bytes()).hexdigest())
    finally:fw.close()

if __name__ == '__main__':
    report={}
    for name,module in [('baseline','build/ql-animation/baseline/QL2068.APC'),('candidate','build/ajtaji/storage/QL2068.APC')]:
        report[name]={}
        for location,ram_loop in [('rom',False),('ram',True)]:
            report[name][location]=bench(module,ram_loop);print(name,location,report[name][location],flush=True)
    for location in ['rom','ram']:
        a=report['baseline'][location];b=report['candidate'][location]
        assert a['guest']==b['guest'],(location,a['guest'],b['guest'])
        report[location+'_cpu_cost_reduction_percent']=100*(1-b['cpu_arm_cycles']/a['cpu_arm_cycles'])
    report['method']='Actual ARM firmware/module model, 409600 guest instructions per ROM/RAM loop; identical PC, D0, steps and guest clocks required. No physical bus waits or hardware FPS.'
    (root/'build/ql-animation/arm-benchmark.json').write_text(json.dumps(report,indent=2)+'\n')
    print('PASS: identical guest execution state',flush=True)
