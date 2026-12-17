from pathlib import Path
import json,struct
r=Path(__file__).resolve().parents[1]
results={}
for old,new,name in [('resident','dirty','ECM'),('resident7','dirty7','mode7')]:
 a=json.loads((r/f'build/ajtaji/{old}/arm-results.json').read_text());b=json.loads((r/f'build/ajtaji/{new}/arm-results.json').read_text())
 assert (r/f'build/ajtaji/{old}/ARM-print.bin').read_bytes()==(r/f'build/ajtaji/{new}/ARM-print.bin').read_bytes()
 results[name]={'baseline_model_seconds':a['timing']['modeled_serial_seconds'],'new_model_seconds':b['timing']['modeled_serial_seconds'],
  'throughput_speedup':a['timing']['modeled_serial_seconds']/b['timing']['modeled_serial_seconds'],
  'clock_equivalent_ratio':b['timing']['clock_equivalent_ratio'],
  'screen_bytes_written':b['display']['screen_bytes_written'],'full_copy_bytes':b['display']['full_copy_bytes'],
  'screen_write_reduction':1-b['display']['screen_bytes_written']/b['display']['full_copy_bytes'],'identical_screen':True}
b=(r/'build/ajtaji/dirty/ql.elf').read_bytes();h=struct.unpack_from('<16sHHIIIIIHHHHHH',b)
ss=[struct.unpack_from('<10I',b,h[6]+i*h[11]) for i in range(h[12])]
mem=(max(s[3]+s[5] for s in ss if s[2]&2 and s[5])+15)&~15
results['module_memory_bytes']=mem;results['arena_bytes']=212992;results['remaining_arena_bytes']=212992-mem
results['firmware_changed']=False
(r/'build/ajtaji/dirty/comparison.json').write_text(json.dumps(results,indent=2)+'\n');print(json.dumps(results,indent=2))
