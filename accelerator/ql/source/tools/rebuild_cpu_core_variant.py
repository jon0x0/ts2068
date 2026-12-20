"""Rebuild only the generated CPU object, retaining the tested firmware objects.

Run after build_cpu_compiler_runtime.sh has completed. Records the exact compiler
command, then relinks and packages a separate 300 MHz candidate.
"""
from pathlib import Path
import argparse,json,re,shlex,shutil,subprocess
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('optimization',choices=['Os','O2','O3']);a=p.parse_args()
work=root/'build/cpu-next/compiler-runtime';stage=root/'build/cpu-next/clock-source'
subprocess.run(['python3',str(root/'tools/generate_ajtaji_c.py'),'--arm'],check=True)
for name in ['ajtaji-core-arm.c','ajtaji_state.h']:
 target=stage/'build'/name
 if target.read_bytes()!=(root/'build'/name).read_bytes():shutil.copy2(root/'build'/name,target)
entries=json.loads((work/'compile_commands.json').read_text())
entry=next(e for e in entries if e['file'].endswith('/ajtaji-core-arm.c'))
args=shlex.split(entry['command']);options=[i for i,v in enumerate(args) if re.fullmatch(r'-O(?:s|[0123g]|fast)',v)];assert options
args[options[-1]]='-'+a.optimization
subprocess.run(args,cwd=entry['directory'],check=True)
subprocess.run(['cmake','--build',str(work),'-j4'],check=True)
out=root/('build/cpu-next/'+a.optimization+'-countdown');out.mkdir(parents=True,exist_ok=True)
for name in ['romemu.elf','romemu.bin']:shutil.copy2(work/name,out/name)
(out/'cpu-compile-command.json').write_text(json.dumps({'args':args,'cwd':entry['directory'],'clock_profile_mhz':300,'source_sha256':__import__('hashlib').sha256((stage/'build/ajtaji-core-arm.c').read_bytes()).hexdigest()},indent=2)+'\n')
subprocess.run(['python3',str(root/'runtime/tools/uf2.py'),'--source',str(out/'romemu.bin'),'--output',str(out/('PicoCart_300MHz_QL_CPU_'+a.optimization+'_countdown.uf2')),'--limit','0x80000'],check=True)
print(out)
