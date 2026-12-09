from pathlib import Path
import re,struct,json
ROOT=Path(__file__).resolve().parents[1];build=ROOT/'build'
symbols={m[1]:int(m[2],16) for m in re.finditer(r'(\w+)\s+EQU\s+0?([0-9A-F]+)H',(build/'flight.sym').read_text())}
def block(flag,data):
    data=bytes([flag])+data;c=0
    for v in data:c^=v
    data+=bytes([c]);return struct.pack('<H',len(data))+data
def tape(name,data,typ=3,start=0):
    params=struct.pack('<HH',start,32768 if typ==3 else len(data))
    header=bytes([typ])+name.encode().ljust(10)[:10]+struct.pack('<H',len(data))+params
    return block(0,header)+block(255,data)
def num(n):return str(n).encode()+b'\x0e\x00\x00'+struct.pack('<H',n)+b'\x00'
def line(n,text):return struct.pack('>H',n)+struct.pack('<H',len(text)+1)+text+b'\x0d'
# Sinclair/Timex tokens. No external BASIC tokenizer is required.
basic=b''.join([
 line(10,b'\xfd '+num(49151)),
 line(20,b'\xe7 '+num(0)+b':\xda '+num(0)+b':\xd9 '+num(7)+b':\xfb'),
 line(30,b'\xef ""\xaf'),line(40,b'\xef ""\xaf'),
 line(50,b'\xf9 \xc0 '+num(symbols['prepare'])),
 line(60,b'\xf1 r=\xc0 '+num(49152)),
 line(70,b'\xf9 \xc0 '+num(symbols['cleanup'])),
 line(80,b'\xfb:\xf5 "FLIGHT RESULT ";r'),
 line(90,b'\xf5 "0=OK 1=NO FIRMWARE 2=TIMEOUT"'),
])
code=bytearray((build/'flight.bin').read_bytes());raw=(build/'flight_module.bin').read_bytes()
h=2166136261
for v in raw:h=((h^v)*16777619)&0xffffffff
native=b'MBNA'+bytes([1,1])+struct.pack('<HI',len(raw),h)+bytes(4)+raw
for name,module in [('flight',native),('flight-low',b'MBP1\x10\x20\x02\x30\xff'),('flight-reference',b'MBP1\x10\x20\x01\x30\xff')]:
    assert symbols['module']+len(module)<0xd000, 'Module overlaps client workspace/stack'
    patched=bytearray(code);i=symbols['module_size']-49152;patched[i:i+2]=struct.pack('<H',len(module))
    (build/(name+'.mbp')).write_bytes(module)
    (build/(name+'.tap')).write_bytes(tape('MB FLIGHT',basic,0,10)+tape('mb-client',patched,start=49152)+tape('mb-module',module,start=symbols['module']))
(build/'addresses.json').write_text(json.dumps(symbols,indent=2)+'\n')
print('Built native/reference/low-resolution TAPs and modules; module bytes:',len(native))
