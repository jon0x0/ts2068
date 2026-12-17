"""Compile the actual bus helper against the previous timing formula (Linux/WSL)."""
from pathlib import Path
import subprocess
root = Path(__file__).resolve().parents[1]
source = (root/'ql/experimental/ajtaji_bridge.inc').read_text()
helper = source[source.index('static inline __attribute__((always_inline)) void AjBus('):source.index('static inline __attribute__((always_inline)) intptr_t AjPeekA(')]
prefix = "#include <stdint.h>\n#include <assert.h>\n#include <stdio.h>\nstatic uintptr_t AjRamBase=0x20000,AjRomBase=0x10000;\nstatic intptr_t M68kCycles,Budget,CLeft;\n"
reference = 'static void OriginalBus(uintptr_t p,unsigned bytes){\n int ram=p>=AjRamBase&&p<AjRamBase+131072;\n int rom=p>=AjRomBase&&p<AjRomBase+49152;if(!ram&&!rom)return;\n unsigned start=(unsigned)(M68kCycles+Budget-CLeft),clock=start;\n for(unsigned n=0;n<bytes;n++){\n  if(ram){clock=(clock+3)&~3u;unsigned slot=(clock/4)%120;if(slot<96)clock+=(2-slot%3)*4;}\n  clock+=4;\n }\n CLeft-=(intptr_t)(clock-start-4);\n}\n'
checks = 'int main(void){\n uintptr_t pointers[]={0,0xffff,0x10000,0x1bfff,0x1c000,0x1ffff,0x20000,0x3ffff,0x40000,UINTPTR_MAX};\n for(unsigned t=0;t<10000;t++)for(unsigned wrap=0;wrap<2;wrap++)for(unsigned i=0;i<10;i++)for(unsigned n=1;n<=2;n++){\n M68kCycles=wrap?UINT32_MAX-t:t;Budget=128;CLeft=128;\n OriginalBus(pointers[i],n);intptr_t expected=CLeft;CLeft=128;AjBus(pointers[i],n);assert(CLeft==expected);\n }\n puts("PASS: 400000 bus-wait comparisons, RAM/ROM/register boundaries and clock wrap");\n}\n'
out = root/'build/cpu-fast'
out.mkdir(parents=True, exist_ok=True)
(out/'test-waits.c').write_text(prefix+reference+helper+checks)
subprocess.run(['gcc','-O2','-fsanitize=undefined',str(out/'test-waits.c'),'-o',str(out/'test-waits')],check=True)
subprocess.run([str(out/'test-waits')],check=True)
