import json,struct,urllib.request
base='http://127.0.0.1:8068'
page=urllib.request.urlopen(base,timeout=15).read();assert b'Execution-cycle model' in page
for keys in [0,2]:
 req=urllib.request.Request(base+'/frame',json.dumps({'keys':keys,'dt':16,'quality':4,'timing':'cycles'}).encode(),{'Content-Type':'application/json'})
 response=urllib.request.urlopen(req,timeout=30);data=response.read();assert len(data)==12356
 assert response.headers['X-Timing-kind']=='cycles'
 r=float(response.headers['X-Timing-rp-render-cycles']);p=float(response.headers['X-Timing-rp-present-cycles']);z=float(response.headers['X-Timing-z80-tstates'])
 assert r>1_000_000 and p>0 and z>0
 print('ARM render cycles',r,'ARM compiler cycles',p,'Z80 Tstates',z,'pipeline ms',response.headers['X-Timing-frame-ms'])
print('Live HTTP: execution cycles default UI, actual framebuffer, both CPU cycle counters and no calibration: PASS')
