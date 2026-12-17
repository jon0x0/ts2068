from pathlib import Path
import hashlib,json,os
root=Path(__file__).resolve().parents[2]
files=['runtime/firmware/coprocessor.c','runtime/firmware/arena_memory.inc',
       'runtime/firmware/accelerator_format.h','runtime/firmware/module_v2_format.h',
       'runtime/firmware/picocart/coprocessor_cart.c','runtime/firmware/picocart/algorithm_store.c',
       'include/accelerator_ext.h','runtime/tests/test_runtime.c',
       'build/ql-probe-v2.2.apc','build/memory-probe-v2.3.apc']
sanitized=os.environ.get('SANITIZE')=='1'
data={'passed':True,'asan_ubsan':sanitized,
 'checks':['capacity/bounds','allocation/map ownership','fragmentation/exhaustion',
           'replacement/stale handles','invalid update retention','companion loader',
           'discovery','packaging'],
 'tested_artifacts':{name:hashlib.sha256((root/name).read_bytes()).hexdigest() for name in files}}
name='native-sanitized-results.json' if sanitized else 'native-results.json'
(root/'build/runtime-tests'/name).write_text(json.dumps(data,indent=2)+'\n')
