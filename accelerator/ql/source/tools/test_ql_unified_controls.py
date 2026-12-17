from pathlib import Path
import subprocess
r=Path(__file__).resolve().parents[1]
node=Path.home()/'.cache/codex-runtimes/codex-primary-runtime/dependencies/node/bin/node.exe'
subprocess.run([str(node),str(r/'ql/test_unified_views.js')],check=True)
