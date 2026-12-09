import urllib.request,json,struct,sys
base='http://127.0.0.1:'+ (sys.argv[1] if len(sys.argv)>1 else '8068')
assert b'Terrain Flight Demo' in urllib.request.urlopen(base).read()
frames=[]
for keys,quality in [(0,1),(6,1),(0,2)]:
 req=urllib.request.Request(base+'/frame',json.dumps(dict(keys=keys,dt=200,quality=quality,timing="desktop")).encode(),{'Content-Type':'application/json'})
 response=urllib.request.urlopen(req);data=response.read();assert len(data)==12356
 render=float(response.headers['X-Timing-render-ms']);transfer=float(response.headers['X-Timing-transfer-ms']);total=float(response.headers['X-Timing-frame-ms'])
 assert render>0 and transfer==0 and abs(total-render-transfer)<.01
 print('estimated hardware render/transfer ms:',render,transfer)
 frames.append(data);print('quality',quality,'desktop render us',struct.unpack_from('<I',data,12352)[0])
assert frames[0][64:12352]!=frames[1][64:12352]
assert frames[0][64:12352]!=frames[2][64:12352]
print('HTTP, exact ECM size, input motion, reduced-resolution output: PASS')

req=urllib.request.Request(base+'/frame',json.dumps(dict(keys=0,dt=16,quality=3,timing="desktop")).encode(),{'Content-Type':'application/json'})
response=urllib.request.urlopen(req);mesh=response.read();assert len(mesh)==12356
assert response.headers['X-Timing-kind']=='desktop'
assert mesh[64:12352]!=frames[0][64:12352]
print('Mesh HTTP frame and explicit uncalibrated hardware timing: PASS')

req=urllib.request.Request(base+'/frame',json.dumps(dict(keys=2,dt=33,quality=4,timing="desktop")).encode(),{'Content-Type':'application/json'})
response=urllib.request.urlopen(req);assert len(response.read())==12356
assert response.headers['X-Timing-kind']=='desktop'
print('Fast mesh preset HTTP and uncalibrated timing: PASS')
