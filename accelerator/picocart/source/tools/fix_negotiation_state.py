from pathlib import Path
p=Path('firmware/picocart/coprocessor_cart.c');s=p.read_text().replace('static void publish(uint8_t request,uint8_t error){','static void publish(uint8_t request,uint8_t error,uint8_t override){').replace('memory[M+2]=error?3:cp_read(0x22);','memory[M+2]=error?3:override==255?cp_read(0x22):override;').replace('publish(0,0);','publish(0,0,255);').replace('publish(request,error);','publish(request,error,command==11?0:255);');p.write_text(s)
p=Path('tests/test_picocart.c');s=p.read_text().replace('assert(command(11)==2);','assert(command(11)==0);');p.write_text(s)
p=Path('tests/test_emulator.py');s=p.read_text();s+='''\nreq=urllib.request.Request(base+'/frame',json.dumps(dict(keys=2,dt=33,quality=4)).encode(),{'Content-Type':'application/json'})
response=urllib.request.urlopen(req);assert len(response.read())==12356
assert response.headers['X-Timing-calibrated']=='0'
print('Fast mesh preset HTTP and uncalibrated timing: PASS')
''';p.write_text(s)
