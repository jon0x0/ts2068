"""Run focused hardware-model checks for the two enlarged profiles."""
import json,os,subprocess,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
node=Path.home()/'.cache/codex-runtimes/codex-primary-runtime/dependencies/node/bin/node.exe'
reports=[]
for name in ['fullpel','full']:
 d=ROOT/'build/video-v03-bench'/name
 for scenario in (['normal','loop','eta','cancel-loading','cancel','bad-crc','wrong-order','no-extension','no-yield','sram-corrupt','decode-error','stuck-sync','space-stop','boundary-byte','busy-owner','already-in-directory'] if name=='fullpel' else ['loop','eta','space-stop']):
  r=subprocess.run([str(node),'tests/test_picocart_video.cjs',str(d),scenario],cwd=ROOT,check=True,capture_output=True,text=True)
  reports.append({'profile':name,'scenario':scenario,'result':r.stdout.strip()});print(name,scenario,'PASS',flush=True)
(ROOT/'build/video-v03-bench/z80-suite.json').write_text(json.dumps(reports,indent=2)+'\n')
