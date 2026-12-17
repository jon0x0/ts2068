import importlib.util
from pathlib import Path
import struct
import sys
root=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(root/'runtime/tools'))
from package import validate,wrap
from module_v2 import validate as native_validate
data=(root/'build/ql-probe-v2.2.apc').read_bytes()
assert len(data)>16384 and validate(data)==data
assert wrap(data[32:],True)[8:12]==struct.pack('<I',385)
memory=(root/'build/memory-probe-v2.3.apc').read_bytes()
assert validate(memory)==memory and struct.unpack_from('<I',memory,8)[0]==897
assert struct.unpack_from('<I',memory,8)[0]&~453 # v2.2 capability mask rejects it
assert wrap(memory[32:],memory=True)==memory
for offset,value in [(4,2),(6,0),(8,0x80000000),(12,len(data)),(16,0),(24,1),(28,1)]:
    bad=bytearray(data)
    struct.pack_into('<H' if offset<8 else '<I',bad,offset,value)
    try: validate(bad)
    except ValueError: pass
    else: raise AssertionError(offset)
for n in (0,31,71,len(data)-1):
    try: validate(data[:n])
    except ValueError: pass
    else: raise AssertionError(n)
try:validate(data+bytes(32769-len(data)))
except ValueError:pass
else:raise AssertionError('oversize')
spec=importlib.util.spec_from_file_location('old_validator',root/'tools/module_v2.py')
old=importlib.util.module_from_spec(spec);spec.loader.exec_module(old)
try:old.validate(data[32:])
except ValueError:pass
else:raise AssertionError('legacy validator unexpectedly accepted >16KiB')
for name in ('pattern-v2','terrain-v2','terrain-detail-v2','fire-v2','vu3d-native'):
    fixture=root/'runtime/tests/fixtures/v2.1'/f'{name}.apc'
    assert validate(fixture.read_bytes())==fixture.read_bytes()
print('PASS: v2.2 package bounds, malformed headers, legacy rejection and existing module fixtures')
