from pathlib import Path
p=Path('tools/build.sh');s=p.read_text().replace('gcc -DCP_DESKTOP -Ifirmware -O3 -Wall -Wextra -Werror firmware/coprocessor.c firmware/terrain.c emulator/runtime.c','gcc -DCP_DESKTOP -DCP_TIMING_WORK -Ifirmware -O3 -Wall -Wextra -Werror firmware/coprocessor.c firmware/terrain.c emulator/runtime.c');p.write_bytes(s.replace('\r\n','\n').encode())
p=Path('tests/test_emulator.py');s=p.read_text().replace('import urllib.request,json,struct','import urllib.request,json,struct,sys').replace("base='http://127.0.0.1:8068'","base='http://127.0.0.1:'+ (sys.argv[1] if len(sys.argv)>1 else '8068')");s=s.replace('data=urllib.request.urlopen(req).read();assert len(data)==12356','''response=urllib.request.urlopen(req);data=response.read();assert len(data)==12356
 render=float(response.headers['X-Timing-render-ms']);transfer=float(response.headers['X-Timing-transfer-ms']);total=float(response.headers['X-Timing-frame-ms'])
 assert render>0 and transfer==85 and abs(total-render-transfer)<.01
 print('estimated hardware render/transfer ms:',render,transfer)''');p.write_text(s)
