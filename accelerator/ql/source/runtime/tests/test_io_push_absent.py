import os,struct,json
from mailbox_driver import Firmware,root
os.environ['QL_RUNTIME_FIRMWARE']=str(root/'build/ajtaji/general-runtime/romemu')
fw=Firmware(root/'build/io-push/IOPROBE.APC')
try:
 r=fw.packet(bytes([0,0]));assert r[:4]==b'IOP1' and struct.unpack_from('<i',r,4)[0]==-1
 fw.upload((root/'runtime/tests/fixtures/v2.1/pattern-v2.apc').read_bytes());assert fw.run()[0]==3
 (root/'build/io-push/absent-services.json').write_text(json.dumps({'passed':True,'missing_services_return_unsupported':True,'legacy_module_still_runs':True})+'\n')
 print('PASS: old runtime reports missing optional services; legacy module still runs')
finally:fw.close()
