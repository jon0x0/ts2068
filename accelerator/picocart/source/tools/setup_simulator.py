"""Fetch pinned emulator dependencies and apply the firmware-instruction patch."""
from pathlib import Path
import subprocess

ROOT=Path(__file__).resolve().parents[1]
def run(*args,cwd=ROOT):return subprocess.run(args,cwd=cwd,check=True,capture_output=True,text=True).stdout.strip()
def checkout(name,url,revision):
 dest=ROOT/'third_party'/name
 if not dest.exists():run('git','clone',url,str(dest))
 if run('git','rev-parse','HEAD',cwd=dest)!=revision:
  if run('git','status','--porcelain',cwd=dest):raise RuntimeError(f'{dest}: preserve local changes before changing revisions')
  run('git','fetch','origin',revision,cwd=dest);run('git','checkout','--detach',revision,cwd=dest)
 return dest

def main():
 pico=checkout('picoem','https://github.com/0x4D44/picoem.git',(ROOT/'emulator/picoem-revision.txt').read_text().strip())
 patch=str(ROOT/'emulator/picoem-firmware-support.patch')
 reverse=subprocess.run(['git','apply','--reverse','--check',patch],cwd=pico,capture_output=True)
 if reverse.returncode:run('git','apply','--check',patch,cwd=pico);run('git','apply',patch,cwd=pico)
 checkout('TSRun','https://github.com/josef-jelinek/TSRun.git','3cfca24b184ebe6106f8e88f9edd94a660dfc68d')
 print('Pinned picoem + firmware support patch and TSRun ready. Next: bash tools/build_cycle_runner.sh')

if __name__=='__main__':main()
