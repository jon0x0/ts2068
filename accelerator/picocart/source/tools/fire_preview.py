"""Interactive desktop execution of the exact native fire source (not board timing)."""
from pathlib import Path
import subprocess, threading, json, argparse, time
from http.server import ThreadingHTTPServer, BaseHTTPRequestHandler
ROOT=Path(__file__).resolve().parents[1]
HTML='''<!doctype html><html><meta charset="utf-8"><title>Fireplace Sim</title>
<style>body{background:#10131a;color:#e9e0d2;font:16px system-ui;margin:32px auto;max-width:1000px}h1{font-size:27px}main{display:flex;gap:32px;flex-wrap:wrap}canvas{width:640px;max-width:100%;image-rendering:pixelated;background:black}aside{width:270px}label{display:block;margin:18px 0}input[type=range]{width:200px}button{padding:10px;margin:6px;background:#3d3025;color:white;border:1px solid #8b623c;border-radius:5px}small{color:#b5b2ad}output{float:right}</style>
<h1>Fireplace Sim</h1><p>Advected heat and fuel · buoyancy · swirling flow · TS2068 ECM pixels</p>
<main><section><canvas id="screen" width="256" height="192"></canvas><p id="stats"></p><small>Desktop C preview. Performance here does not predict RP2350 speed.<br>Each 8×1 cell uses two actual ULA+ palette colours.</small></section><aside>
<label>Draft <output id="dv"></output><input id="d" type="range" min="0" max="200" value="125"></label>
<label>Fuel <output id="fv"></output><input id="f" type="range" min="0" max="200" value="100"></label>
<label>Air / burn rate <output id="av"></output><input id="a" type="range" min="0" max="200" value="100"></label>
<label>Turbulence <output id="vv"></output><input id="v" type="range" min="0" max="200" value="100"></label>
<label>Dynamics speed <output id="speedv">1.00×</output><input id="speed" type="range" min="50" max="400" value="200"></label>
<button id="scene">Scene: Standard</button><button id="stoke">Stoke / Space</button><button id="pause">Pause</button><button id="sound">Sound off / S</button>
<p>Try reducing fuel, then increasing draft. Let each change settle as existing heat rises out of the hearth.</p></aside></main>
<script>
const canvas=document.getElementById('screen'),stats=document.getElementById('stats'),ctx=canvas.getContext('2d'),im=ctx.createImageData(256,192);let paused=0,keys=0,count=0,start=performance.now(),scene=0;
canvas.style.border='8px solid black';let audio=null,lastPop=0,simSeconds=0,crackle=null;
function toggleSound(){keys|=32;if(!audio){audio=new AudioContext();const buffer=audio.createBuffer(1,audio.sampleRate*2,audio.sampleRate),out=buffer.getChannelData(0);let seed=17713;for(let i=0;i<out.length;i++){seed^=seed<<13;seed^=seed>>>17;seed^=seed<<5;out[i]=(seed&65535)/32768-1;}const source=audio.createBufferSource(),filter=audio.createBiquadFilter();crackle=audio.createGain();filter.type='lowpass';filter.frequency.value=1700;crackle.gain.value=0;source.buffer=buffer;source.loop=true;source.connect(filter).connect(crackle).connect(audio.destination);source.start();}audio.resume();}
function emberPop(sequence){if(!audio||audio.state!=='running')return;const length=.035,rate=audio.sampleRate,buffer=audio.createBuffer(1,Math.ceil(rate*length),rate),out=buffer.getChannelData(0);let state=12345+sequence,hold=0,value=0;const period=(3+(sequence&15))*16/1764000*rate;for(let i=0;i<out.length;i++){if(--hold<=0){state^=state<<13;state^=state>>>17;state^=state<<5;value=(state&1)?1:-1;hold=Math.max(1,period);}out[i]=value*Math.exp(-i/(rate*.005));}const source=audio.createBufferSource(),gain=audio.createGain();gain.gain.value=.12;source.buffer=buffer;source.connect(gain).connect(audio.destination);source.start();}
document.getElementById('stoke').onclick=()=>keys=16;document.getElementById('pause').onclick=e=>{paused^=1;e.target.textContent=paused?'Resume':'Pause'};
document.getElementById('sound').onclick=toggleSound;
document.getElementById('scene').onclick=()=>{scene=(scene+1)%5;document.getElementById('scene').textContent=['Scene: Standard','Scene: Original castle','Scene: Generated castle','Scene: Stone + snow','Scene: Festive'][scene];};
document.onkeydown=e=>{if(e.code==='Space'){e.preventDefault();keys|=16}if(e.code==='KeyS'&&!e.repeat){e.preventDefault();toggleSound()}};
async function tick(){const frameStart=performance.now();try{let ids=['d','f','a','v'],v=ids.map(id=>{let e=document.getElementById(id);document.getElementById(id+'v').textContent=id==='d'?((+e.value-100)*.02).toFixed(2):(+e.value*(id==='v'?.04:.01)).toFixed(2);return +e.value});
let speed=+document.getElementById('speed').value;document.getElementById('speedv').textContent=(speed*.01).toFixed(2)+'×';
let r=await fetch('/frame',{method:'POST',body:JSON.stringify([keys,33,...v,paused,scene,speed])});keys=0;if(!r.ok)throw Error(await r.text());let b=new Uint8Array(await r.arrayBuffer());let on=b[6142],pop=b[6143];document.getElementById('sound').textContent=['Sound off / S','Ember pops / S','Crackle + pops / S'][on]||'Sound off / S';if(crackle)crackle.gain.setTargetAtTime(on===2?.012+((count*37)%17)*.001:0,audio.currentTime,.025);if(pop!==lastPop&&on)emberPop(pop);lastPop=pop;if(!paused)simSeconds+=.033*speed*.01;
for(let y=0;y<192;y++)for(let x=0;x<256;x++){let o=((y&192)<<5)|((y&7)<<8)|((y&56)<<2)|(x>>3),at=b[6144+o],idx=((at>>6)*16)+((b[o]&(128>>(x&7)))?(at&7):8+((at>>3)&7)),c=b[12288+idx],p=(y*256+x)*4;im.data[p]=Math.round(((c>>2)&7)*255/7);im.data[p+1]=Math.round((c>>5)*255/7);im.data[p+2]=[0,109,182,255][c&3];im.data[p+3]=255;}ctx.putImageData(im,0,0);count++;stats.textContent=`Simulation ${simSeconds.toFixed(1)} s · desktop ${(count*1000/(performance.now()-start)).toFixed(1)} updates/s`;
}catch(e){stats.textContent=e;return}setTimeout(tick,Math.max(1,33-(performance.now()-frameStart)))}tick();</script></html>'''
def decode(b):
 from PIL import Image
 im=Image.new('RGB',(256,192));px=im.load()
 for y in range(192):
  for x in range(256):
   o=((y&192)<<5)|((y&7)<<8)|((y&56)<<2)|(x>>3);a=b[6144+o]
   idx=(a>>6)*16+((a&7) if b[o]&(128>>(x&7)) else 8+((a>>3)&7));c=b[12288+idx]
   px[x,y]=(((c>>2)&7)*255//7,(c>>5)*255//7,(0,109,182,255)[c&3])
 return im
def worker():
 native=ROOT/'build/fire-preview.exe'
 if native.exists():
  return subprocess.Popen([str(native)],stdin=subprocess.PIPE,stdout=subprocess.PIPE,creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0))
 linux='/mnt/'+str(ROOT)[0].lower()+str(ROOT)[2:].replace('\\','/')+'/build/fire-preview'
 return subprocess.Popen(['wsl',linux],stdin=subprocess.PIPE,stdout=subprocess.PIPE)
def frame(p,values):
 p.stdin.write((' '.join(map(str,values))+'\n').encode());p.stdin.flush()
 data=p.stdout.read(12352)
 if len(data)!=12352:raise RuntimeError('Native preview terminated')
 return data
if __name__=='__main__':
 ap=argparse.ArgumentParser();ap.add_argument('--capture',action='store_true');ap.add_argument('--port',type=int,default=8070);args=ap.parse_args();proc=worker();lock=threading.Lock()
 if args.capture:
  images=[]
  try:
   for i in range(240):
    b=frame(proc,[0,33,125,100,100,100,0,0,200])
    if i>=120 and i%3==0:images.append(decode(b).resize((768,576)))
   images[-1].save(ROOT/'build/fire-preview.png');images[0].save(ROOT/'build/fire-preview.gif',save_all=True,append_images=images[1:],duration=99,loop=0)
   print('Captured build/fire-preview.png and .gif')
  finally:proc.terminate()
 else:
  class Handler(BaseHTTPRequestHandler):
   def log_message(self,*args):pass
   def do_GET(self):
    data=HTML.encode();self.send_response(200);self.send_header('Content-Type','text/html; charset=utf-8');self.end_headers();self.wfile.write(data)
   def do_POST(self):
    try:
     values=json.loads(self.rfile.read(int(self.headers['Content-Length'])))
     if len(values)!=9 or any(type(v)!=int or not 0<=v<=(400 if i==8 else 255) for i,v in enumerate(values)):raise ValueError('Expected nine bounded integers')
     with lock:data=frame(proc,values)
     self.send_response(200);self.send_header('Content-Type','application/octet-stream');self.end_headers();self.wfile.write(data)
    except Exception as e:self.send_error(400,str(e))
  print(f'Fire preview: http://127.0.0.1:{args.port}',flush=True)
  try:ThreadingHTTPServer(('127.0.0.1',args.port),Handler).serve_forever()
  finally:proc.terminate()
