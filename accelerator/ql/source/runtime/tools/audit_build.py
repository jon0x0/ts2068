"""Record linked SRAM bounds, artifact hashes and copied-source provenance."""
from pathlib import Path
import hashlib,json,struct
root=Path(__file__).resolve().parents[2]
upstream=root/'runtime/tests/fixtures/v2.1/source'
elf=root/'build/runtime/romemu.elf';b=elf.read_bytes()
h=struct.unpack_from('<16sHHIIIIIHHHHHH',b)
sections=[struct.unpack_from('<10I',b,h[6]+i*h[11]) for i in range(h[12])]
symbols={}
for section in sections:
    if section[1]!=2:continue
    strings=sections[section[6]];names=b[strings[4]:strings[4]+strings[5]]
    for at in range(section[4],section[4]+section[5],section[9]):
        name,value,_,_,_,index=struct.unpack_from('<IIIBBH',b,at)
        if index and name:
            symbols[names[name:].split(b'\0',1)[0].decode()]=value
result={
    'runtime':'2.3-experimental','native_abi':2,'max_module_file_bytes':32768,
    'module_arena_bytes':212992,
    'main_sram_bytes':524288,'main_sram_static_end':hex(symbols['__end__']),
    'main_heap_capacity_bytes':symbols['__HeapLimit']-symbols['__end__'],
    'core0_stack_reserved_bytes':symbols['__StackTop']-symbols['__StackBottom'],
    'core1_stack_reserved_bytes':symbols['__StackOneTop']-symbols['__StackOneBottom'],
    'physical_hardware_tested':False,
    'implemented_interfaces':['SYSTEM v1','MEMORY v1'],
    'unsupported_interfaces':['ASSETS','STORAGE','VIDEO','DRAW','AUDIO','INPUT','STATE'],
    'artifacts':{}
}
assert result['main_heap_capacity_bytes']>=2048
for name in ('runtime/romemu.elf','runtime/romemu.bin','picocart-runtime-v2.3-experimental.uf2',
             'ql-probe-v2.2.apc','resource-probe-v2.2.apc','memory-probe-v2.3.apc'):
    path=root/'build'/name
    if path.exists():result['artifacts'][name]={'bytes':path.stat().st_size,'sha256':hashlib.sha256(path.read_bytes()).hexdigest()}
(root/'build/runtime-build.json').write_text(json.dumps(result,indent=2)+'\n')
provenance={}
for path in (root/'runtime/firmware').rglob('*'):
    if not path.is_file():continue
    relative=path.relative_to(root/'runtime/firmware')
    original=upstream/'firmware'/relative
    if original.is_file():
        before=hashlib.sha256(original.read_bytes()).hexdigest();after=hashlib.sha256(path.read_bytes()).hexdigest()
        provenance[str(relative).replace('\\','/')]={'upstream_sha256':before,'local_sha256':after,'modified':before!=after}
    else:
        provenance[str(relative).replace('\\','/')]={'upstream_sha256':None,'local_sha256':hashlib.sha256(path.read_bytes()).hexdigest(),'added':True}
(root/'runtime/SOURCE.json').write_text(json.dumps({'source':'bundled runtime/tests/fixtures/v2.1/source/firmware','files':provenance},indent=2)+'\n')
print(json.dumps(result,indent=2))
