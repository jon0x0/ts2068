"""ARM firmware + Z80 execution-cycle model, with separate desktop preview."""
from http.server import ThreadingHTTPServer, BaseHTTPRequestHandler
from pathlib import Path
import argparse, subprocess, threading, json, time, struct, socket, shutil
from cycle_engine import CycleEngine
ROOT=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser();parser.add_argument('--port',type=int,default=8068)
node_candidate=Path.home()/'.cache/codex-runtimes/codex-primary-runtime/dependencies/node/bin/node.exe'
parser.add_argument('--node',default=str(node_candidate) if node_candidate.exists() else shutil.which('node'))
parser.add_argument('--runtime',default='build/mbemu');parser.add_argument('--wsl',action='store_true');args=parser.parse_args()
cmd=[args.runtime]
if args.wsl:
    drive=str(ROOT)[0].lower();path='/mnt/'+drive+str(ROOT)[2:].replace('\\','/')+'/'+args.runtime
    cmd=['wsl',path]
probe=subprocess.run(cmd+['--protocol'],input=b'',stdout=subprocess.PIPE,timeout=15,check=True)
if probe.stdout.strip()!=b'MBEMU2':raise SystemExit('Rebuild the runtime: wsl bash tools/build_emulator.sh (MBEMU2 required)')
cycle_engine=None
process=subprocess.Popen(cmd,stdin=subprocess.PIPE,stdout=subprocess.PIPE,bufsize=0,cwd=ROOT)
lock=threading.Lock()
def read_exact(count):
    out=bytearray()
    while len(out)<count:
        chunk=process.stdout.read(count-len(out))
        if not chunk: raise RuntimeError('Emulator runtime exited')
        out.extend(chunk)
    return bytes(out)
class Handler(BaseHTTPRequestHandler):
    protocol_version="HTTP/1.1"
    def setup(self):
        super().setup()
        self.connection.setsockopt(socket.IPPROTO_TCP,socket.TCP_NODELAY,1)
    def do_GET(self):
        if self.path!='/':self.send_error(404);return
        data=(ROOT/'emulator/index.html').read_bytes();self.send_response(200)
        self.send_header('Cache-Control','no-store');self.send_header('Content-Type','text/html');self.send_header('Content-Length',str(len(data)));self.end_headers();self.wfile.write(data)
    def do_POST(self):
        if self.path!='/frame':self.send_error(404);return
        try:
            n=int(self.headers.get('Content-Length','0'))
            if n>1024:raise ValueError('request too large')
            req=json.loads(self.rfile.read(n));keys=int(req.get('keys',0))&31
            dt=max(10,min(255,int(req.get('dt',100))));quality=int(req.get('quality',1))
            if quality not in (1,2,3,4):raise ValueError("Invalid renderer quality")
            mode=req.get('timing','cycles')
            with lock:
                if mode=='cycles':
                    global cycle_engine
                    if cycle_engine is None:cycle_engine=CycleEngine(ROOT,args.wsl,args.node)
                    data,estimate=cycle_engine.frame(keys,quality)
                elif mode=='desktop':
                    process.stdin.write(f'{keys} {dt} {quality}\n'.encode());process.stdin.flush();data=read_exact(12356);read_exact(12)
                    render=struct.unpack_from('<I',data,12352)[0]/1000
                    estimate={'render_ms':render,'transfer_ms':0,'frame_ms':max(1,render),'present_ms':0}
                else:raise ValueError('Unknown timing mode')
            self.send_response(200)
            self.send_header('X-Timing-kind',mode)
            for key,value in estimate.items():self.send_header('X-Timing-'+key.replace('_','-'),f'{value:.3f}')
            self.send_header('Content-Type','application/octet-stream');self.send_header('Content-Length',str(len(data)));self.end_headers();self.wfile.write(data)
        except Exception as exc:self.send_error(500,str(exc))
    def log_message(self,*unused):pass
try:
    print(f'Open http://127.0.0.1:{args.port} (execution-cycle timing by default; desktop preview available)')
    ThreadingHTTPServer(('127.0.0.1',args.port),Handler).serve_forever()
finally:
    process.terminate()
    if cycle_engine is not None:cycle_engine.close()
