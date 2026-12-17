from pathlib import Path
import os,shutil,subprocess
import sys
r=Path(__file__).resolve().parents[1]
if '--resident' in sys.argv:os.environ['QL_AJ_SERVICE']='1'
if '--resident7' in sys.argv:os.environ.update(QL_AJ_SERVICE='1',QL_AJ_VIDEO='7')
if '--dirty' in sys.argv:os.environ.update(QL_AJ_SERVICE='1',QL_DIRTY_TEST='1')
if '--dirty7' in sys.argv:os.environ.update(QL_AJ_SERVICE='1',QL_DIRTY_TEST='1',QL_AJ_VIDEO='7')
if '--push' in sys.argv:os.environ.update(QL_AJ_SERVICE='1',QL_PUSH_TEST='1')
if '--push7' in sys.argv:os.environ.update(QL_AJ_SERVICE='1',QL_PUSH_TEST='1',QL_AJ_VIDEO='7')
if '--general' in sys.argv:os.environ.update(QL_AJ_SERVICE='1',QL_PUSH_TEST='1',QL_GENERAL_TEST='1')
if '--general7' in sys.argv:os.environ.update(QL_AJ_SERVICE='1',QL_PUSH_TEST='1',QL_GENERAL_TEST='1',QL_AJ_VIDEO='7')
if '--views' in sys.argv:os.environ.update(QL_AJ_SERVICE='1',QL_PUSH_TEST='1',QL_GENERAL_TEST='1',QL_VIEW_TEST='1')
if '--views7' in sys.argv:os.environ.update(QL_AJ_SERVICE='1',QL_PUSH_TEST='1',QL_GENERAL_TEST='1',QL_VIEW_TEST='1',QL_AJ_VIDEO='7')
if '--unified' in sys.argv:os.environ.update(QL_AJ_SERVICE='1',QL_PUSH_TEST='1',QL_GENERAL_TEST='1',QL_VIEW_TEST='1',QL_UNIFIED_TEST='1',QL_AUTO_PROFILE='none')
if '--unified7' in sys.argv:os.environ.update(QL_AJ_SERVICE='1',QL_PUSH_TEST='1',QL_GENERAL_TEST='1',QL_VIEW_TEST='1',QL_UNIFIED_TEST='1',QL_AUTO_PROFILE='legacy',QL_AJ_VIDEO='7')
if '--unified9' in sys.argv:os.environ.update(QL_AJ_SERVICE='1',QL_PUSH_TEST='1',QL_GENERAL_TEST='1',QL_VIEW_TEST='1',QL_UNIFIED_TEST='1',QL_AUTO_PROFILE='modern',QL_AJ_VIDEO='7')
if '--module' in sys.argv:os.environ.update(QL_AJ_SERVICE='1',QL_PUSH_TEST='1',QL_GENERAL_TEST='1',QL_VIEW_TEST='1',QL_UNIFIED_TEST='1',QL_MODULE_TEST='1',QL_AUTO_PROFILE='none')
if '--module7' in sys.argv:os.environ.update(QL_AJ_SERVICE='1',QL_PUSH_TEST='1',QL_GENERAL_TEST='1',QL_VIEW_TEST='1',QL_UNIFIED_TEST='1',QL_MODULE_TEST='1',QL_AUTO_PROFILE='legacy',QL_AJ_VIDEO='7')
if '--module9' in sys.argv:os.environ.update(QL_AJ_SERVICE='1',QL_PUSH_TEST='1',QL_GENERAL_TEST='1',QL_VIEW_TEST='1',QL_UNIFIED_TEST='1',QL_MODULE_TEST='1',QL_AUTO_PROFILE='modern',QL_AJ_VIDEO='7')
for flag,profile,video in [('--storage','none','2'),('--storage7','legacy','7'),('--storage9','modern','7')]:
 if flag in sys.argv:os.environ.update(QL_AJ_SERVICE='1',QL_PUSH_TEST='1',QL_GENERAL_TEST='1',QL_VIEW_TEST='1',QL_UNIFIED_TEST='1',QL_MODULE_TEST='1',QL_STORAGE_TEST='1',QL_AUTO_PROFILE=profile,QL_AJ_VIDEO=video)
node=os.environ.get('NODE')
if not node:
 p=Path.home()/'.cache/codex-runtimes/codex-primary-runtime/dependencies/node/bin/node.exe'
 node=str(p) if p.exists() else shutil.which('node')
if os.environ.get('QL_AJ_SERVICE')!='1':subprocess.run([node,str(r/'ql/test_keyboard.js')],check=True)
subprocess.run([node,str(r/'ql/test_cartridge.js')],check=True)
subprocess.run([sys.executable,str(r/'tools/verify_ql_boot.py')],check=True)
