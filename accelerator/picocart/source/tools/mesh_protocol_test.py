from pathlib import Path
p=Path('tests/test_runtime.c');s=p.read_text();anchor=' puts("Megabank target envelopes';i=s.index(anchor);s=s[:i]+''' memcpy(envelope,"AMB1",4);envelope[8]=ACC_ECM|ACC_FLIGHT|ACC_TERRAIN_MESH;envelope[38]=3;
 h=acc_fnv(envelope+32,9);for(unsigned i=0;i<4;i++)envelope[16+i]=h>>(i*8);
 unsigned payload;uint32_t checksum;
 assert(acc_header(envelope,ACC_MEGABANK,ACC_MEGABANK_CAPS,&payload,&checksum));
 assert(!acc_header(envelope,ACC_MEGABANK,11,&payload,&checksum)); // pre-mesh firmware rejects
 cp_write(0x22,1);cp_poll();for(unsigned i=0;i<41;i++)cp_write(0x24,envelope[i]);
 cp_write(0x22,2);cp_poll();assert(cp_read(0x22)==0);
 cp_write(0x22,3);cp_poll();assert(cp_read(0x22)==2);
 puts("Mesh reference service execution and old-firmware capability rejection: PASS");
''' +s[i:];p.write_text(s)
p=Path('tests/test_emulator.py');s=p.read_text();s+='''\nreq=urllib.request.Request(base+'/frame',json.dumps(dict(keys=0,dt=16,quality=3)).encode(),{'Content-Type':'application/json'})
response=urllib.request.urlopen(req);mesh=response.read();assert len(mesh)==12356
assert response.headers['X-Timing-calibrated']=='0'
assert mesh[64:12352]!=frames[0][64:12352]
print('Mesh HTTP frame and explicit uncalibrated hardware timing: PASS')
''';p.write_text(s)
