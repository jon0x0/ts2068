from pathlib import Path
import subprocess
r=Path(__file__).resolve().parents[1]
subprocess.run(['wsl','--exec','python3','runtime/tests/test_legacy_push.py'],cwd=r,check=True)
node=Path.home()/'.cache/codex-runtimes/codex-primary-runtime/dependencies/node/bin/node.exe'
subprocess.run([str(node),str(r/'runtime/tests/test_legacy_push.js')],check=True)
