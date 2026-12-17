"""Write reproducibility metadata; run inside the configured build shell."""
from pathlib import Path
import json,os,platform,subprocess
root=Path(__file__).resolve().parents[1]
commands={'arm_gcc':['arm-none-eabi-gcc','--version'],'host_gcc':['gcc','--version'],
          'cmake':[os.environ.get('CMAKE','cmake'),'--version'],
          'python':['python3','--version'],'cargo':['cargo','--version'],'rustc':['rustc','--version']}
result={'platform':platform.platform(),'tools':{}}
for name,command in commands.items():
    p=subprocess.run(command,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,check=True)
    result['tools'][name]=p.stdout.splitlines()[0]
result['pasmo_path']=os.environ.get('PASMO','pasmo')
(root/'build/toolchain.json').write_text(json.dumps(result,indent=2)+'\n')
print(json.dumps(result,indent=2))
