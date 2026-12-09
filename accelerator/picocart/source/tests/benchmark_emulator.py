import http.client,json,time,statistics
from pathlib import Path
c=http.client.HTTPConnection('127.0.0.1',8068,timeout=20);times=[];renders=[]
for i in range(35):
 start=time.perf_counter();c.request('POST','/frame',json.dumps(dict(keys=0 if i<20 else 2,dt=33,quality=1)),{'Content-Type':'application/json'})
 r=c.getresponse();data=r.read();assert r.status==200 and len(data)==12356
 times.append((time.perf_counter()-start)*1000);renders.append(int.from_bytes(data[-4:],'little')/1000)
 if i==1:Path('build/preview.ecm').write_bytes(data[:-4])
 if i==34:Path('build/banked-preview.ecm').write_bytes(data[:-4])
print('HTTP round trip median/p95 ms:',round(statistics.median(times[2:]),2),round(sorted(times[2:])[int(len(times[2:])*.95)],2))
print('C render median ms:',round(statistics.median(renders[2:]),2))

