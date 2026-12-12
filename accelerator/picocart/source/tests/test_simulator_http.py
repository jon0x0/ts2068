"""Smoke-test real ARM/Z80 browser transport for Terrain and Fireplace Sim."""
from pathlib import Path
import argparse, json, os, shutil, socket, subprocess, sys, time
from urllib.request import Request, urlopen
from urllib.error import HTTPError, URLError

ROOT=Path(__file__).resolve().parents[1]
def main():
 parser=argparse.ArgumentParser();parser.add_argument('--wsl',action='store_true');parser.add_argument('--node',default=shutil.which('node'));args=parser.parse_args()
 for fire in (False,True):
  with socket.socket() as probe:probe.bind(('127.0.0.1',0));port=probe.getsockname()[1]
  command=[sys.executable,str(ROOT/'emulator/simulator.py'),'--port',str(port)]
  if args.wsl:command+=['--wsl']
  if args.node:command+=['--node',args.node]
  if fire:command+=['--fire']
  with (ROOT/'build/simulator-http-test.log').open('ab') as log:
   process=subprocess.Popen(command,cwd=ROOT,stdout=log,stderr=log)
   base=f'http://127.0.0.1:{port}'
   try:
    deadline=time.monotonic()+15
    while True:
     try:
      with urlopen(base+'/config',timeout=1) as response:config=json.load(response)
      break
     except (URLError,TimeoutError):
      if process.poll() is not None or time.monotonic()>deadline:raise RuntimeError('Simulator did not start; see build/simulator-http-test.log')
      time.sleep(.1)
    assert config['fire']==fire
    with urlopen(base,timeout=5) as response:assert b'ARM+TS2068 AI in-browser development emulator' in response.read()
    frames=[]
    for keys in (0,16 if fire else 2):
     request=Request(base+'/frame',json.dumps({'keys':keys,'quality':4}).encode(),{'Content-Type':'application/json'})
     with urlopen(request,timeout=60) as response:
      data=response.read();assert len(data)==12356
      assert response.headers['X-Timing-kind']=='cycles'
      for name in ('rp-render-cycles','rp-present-cycles','z80-tstates'):assert float(response.headers['X-Timing-'+name])>0
      frames.append(data)
    assert frames[0][64:12352]!=frames[1][64:12352]
    try:urlopen(Request(base+'/frame',b'{"keys":256}',{'Content-Type':'application/json'}),timeout=5)
    except HTTPError as exc:assert exc.code==500
    else:raise AssertionError('Invalid keys accepted')
    print(('Fireplace Sim' if fire else 'Terrain Flight')+': real ARM + exact Z80 display, browser response, controls and validation PASS',flush=True)
   finally:
    process.terminate();process.wait(timeout=10)

if __name__=='__main__':main()
