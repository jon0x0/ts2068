"""Local browser front end for deployed ARM + exact Z80 display execution."""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import argparse, json, shutil, threading
from cycle_engine import CycleEngine

ROOT=Path(__file__).resolve().parents[1]

def main():
 parser=argparse.ArgumentParser(description=__doc__)
 parser.add_argument('--port',type=int,default=8069)
 parser.add_argument('--wsl',action='store_true')
 parser.add_argument('--node',default=shutil.which('node'))
 parser.add_argument('--module',type=Path,help='Unbound ABI-2 APC; default: Terrain Flight')
 parser.add_argument('--photo',type=Path,help='Optional Fireplace Sim original-photo ECM fixture')
 parser.add_argument('--fire',action='store_true',help='Use built Fireplace Sim module and photo fixture')
 args=parser.parse_args()
 if not args.node:parser.error('Node.js is required; put node on PATH or use --node')
 module=ROOT/'build/fire-v2.apc' if args.fire else args.module
 photo=ROOT/'modules/castle_photo.ecm' if args.fire else args.photo
 engine=CycleEngine(ROOT,args.wsl,args.node,module,photo);lock=threading.Lock()
 class Handler(BaseHTTPRequestHandler):
  def do_GET(self):
   if self.path not in ('/','/config'):self.send_error(404);return
   data=(json.dumps({'fire':args.fire,'module':module.name if module else 'Terrain Flight'}).encode()
         if self.path=='/config' else (ROOT/'emulator/simulator.html').read_bytes())
   self.send_response(200);self.send_header('Content-Type','application/json' if self.path=='/config' else 'text/html; charset=utf-8')
   self.send_header('Cache-Control','no-store');self.send_header('Content-Length',str(len(data)));self.end_headers();self.wfile.write(data)
  def do_POST(self):
   if self.path!='/frame':self.send_error(404);return
   try:
    size=int(self.headers.get('Content-Length','0'))
    if not 0<size<=1024:raise ValueError('Invalid request size')
    request=json.loads(self.rfile.read(size));keys=int(request.get('keys',0));quality=int(request.get('quality',4))
    if not 0<=keys<=255 or quality not in (1,2,3,4):raise ValueError('Invalid keys or module selector')
    with lock:data,timing=engine.frame(keys,quality)
    self.send_response(200);self.send_header('Content-Type','application/octet-stream');self.send_header('Content-Length',str(len(data)))
    self.send_header('X-Timing-kind','cycles')
    for key,value in timing.items():self.send_header('X-Timing-'+key.replace('_','-'),str(value))
    self.end_headers();self.wfile.write(data)
   except Exception as exc:self.send_error(500,str(exc))
  def log_message(self,*unused):pass
 try:
  server=ThreadingHTTPServer(('127.0.0.1',args.port),Handler)
  print(f'ARM+TS2068 AI in-browser development emulator: http://127.0.0.1:{args.port}',flush=True)
  server.serve_forever()
 finally:engine.close()

if __name__=='__main__':main()
