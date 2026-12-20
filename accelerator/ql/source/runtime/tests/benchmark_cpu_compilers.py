"""Measure real ARM core variants with identical clock/profile semantics."""
from pathlib import Path
import hashlib,json,sys
from benchmark_ql_animation import bench,root
variants=dict(arg.split('=',1) for arg in sys.argv[1:]) if len(sys.argv)>1 else {
 'baseline':'../../megabank/build/picocart-clock-profiles/300/romemu',
 'O2':'build/cpu-next/O2/romemu',
}
module='build/ajtaji/storage/QL2068.APC'
report={}
for label,firmware in variants.items():
 report[label]={}
 for location,ram in [('rom',False),('ram',True)]:
  report[label][location]=bench(module,ram,firmware)
  print(label,location,report[label][location],flush=True)
 report[label]['firmware_sha256']=hashlib.sha256((root/(firmware+'.elf')).read_bytes()).hexdigest()
base=report[next(iter(variants))]
for label in list(variants)[1:]:
 report[label]['cpu_cost_reduction_percent']={}
 for location in ['rom','ram']:
  assert report[label][location]['guest']==base[location]['guest']
  report[label]['cpu_cost_reduction_percent'][location]=100*(1-report[label][location]['cpu_arm_cycles']/base[location]['cpu_arm_cycles'])
report['method']='Actual ARM instruction model; same 300 MHz clock-profile configuration, contention disabled as installed. 409600 guest instructions per loop; PC, D0, count and guest clocks must agree. Excludes flash-cache/bus timing and hardware FPS.'
(root/'build/cpu-next/compiler-benchmark.json').write_text(json.dumps(report,indent=2)+'\n')
print('PASS: all variants preserve guest execution state',flush=True)
