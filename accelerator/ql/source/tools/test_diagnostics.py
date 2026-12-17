from pathlib import Path
import os,shutil,subprocess
import argparse
args=argparse.ArgumentParser();args.add_argument('--firmware');args.add_argument('--output');options=args.parse_args()
if options.firmware:os.environ['QL_RUNTIME_FIRMWARE']=str(Path(options.firmware).resolve())
if options.output:os.environ['QL_DIAGNOSTIC_OUTPUT']=options.output
root=Path(__file__).resolve().parents[1]
node=os.environ.get('NODE')
if not node:
    cached=Path.home()/'.cache/codex-runtimes/codex-primary-runtime/dependencies/node/bin/node.exe'
    node=str(cached) if cached.exists() else shutil.which('node')
if not node:raise SystemExit('Node.js 18+ required; set NODE or add node to PATH')
subprocess.run([node,str(root/'runtime/tests/test_diagnostics.js')],check=True)
