from pathlib import Path
import json,re,struct
r=Path(__file__).resolve().parents[1]
def memory_end(path):
 b=path.read_bytes();h=struct.unpack_from('<16sHHIIIIIHHHHHH',b)
 ss=[struct.unpack_from('<10I',b,h[6]+i*h[11]) for i in range(h[12])]
 return (max(s[3]+s[5] for s in ss if s[2]&2 and s[5])+15)&~15
def used(path):
 s=path.read_text();return int(re.search(r'0x([0-9a-f]+)\s+__bss_end__ =',s).group(1),16)-0x20000000
old=used(r/'build/runtime/romemu.elf.map');new=used(r/'build/ajtaji/runtime/romemu.elf.map')
app=memory_end(r/'build/ajtaji/resident/ql.elf')
value={'physical_sram_bytes':520*1024,'main_sram_bytes':512*1024,'scratch_sram_bytes':8*1024,
 'baseline_main_static_bytes':old,'resident_main_static_bytes':new,'additional_main_static_bytes':new-old,
 'remaining_main_heap_region_bytes':512*1024-new,'module_arena_bytes':212992,'ql_module_bytes':app,'unused_module_arena_bytes':212992-app,
 'firmware_flash_bytes':(r/'build/ajtaji/runtime/romemu.bin').stat().st_size,'firmware_flash_limit_bytes':524288,
 'module_apc_bytes':(r/'build/ajtaji/resident/QLAJ.APC').stat().st_size,
 'note':'The module lives inside the already-reserved arena, not in addition to static SRAM. Heap region is not free module RAM. SDK scratch stack reservations are unchanged.'}
(r/'build/ajtaji/resident/memory-results.json').write_text(json.dumps(value,indent=2)+'\n');print(json.dumps(value,indent=2))
