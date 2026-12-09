from pathlib import Path
p=Path('emulator/serve.py');s=p.read_text().replace('import argparse, subprocess, threading, json, time, struct','import argparse, subprocess, threading, json, time, struct, socket');s=s.replace('    def do_GET(self):','    def setup(self):\n        super().setup()\n        self.connection.setsockopt(socket.IPPROTO_TCP,socket.TCP_NODELAY,1)\n    def do_GET(self):');p.write_text(s)
p=Path('emulator/index.html');s=p.read_text().replace('O/P or left/right: turn','O/P or left/right: bank and turn').replace('changes pitch','changes pitch').replace('Q/A or up/down: climb/dive','Q/A or up/down: pitch up/down and climb/dive');start=s.index('const canvas=');end=s.index('</script>',start);s=s[:start]+'''const canvas=document.querySelector('canvas'),ctx=canvas.getContext('2d'),stats=document.querySelector('#stats'),run=document.querySelector('#run');
let active=false,keys=0,last=performance.now(),inflight=false,generation=0,nextDue=0;
const out=ctx.createImageData(256,192),colors=new Uint8Array(64*3),times=[];
const controls={o:1,ArrowLeft:1,p:2,ArrowRight:2,q:4,ArrowUp:4,a:8,ArrowDown:8,' ':16};
function keyName(e){return e.key.length===1?e.key.toLowerCase():e.key;}
addEventListener('keydown',e=>{const bit=controls[keyName(e)];if(active&&bit){keys|=bit;e.preventDefault();}});
addEventListener('keyup',e=>{keys&=~(controls[keyName(e)]||0);});addEventListener('blur',()=>keys=0);
function draw(b){
 for(let c=0;c<64;c++){const v=b[c];colors[c*3]=((v>>2)&7)*255/7;colors[c*3+1]=(v>>5)*255/7;colors[c*3+2]=[0,3,5,7][v&3]*255/7;}
 for(let y=0;y<192;y++)for(let x=0;x<256;x++){
 const o=((y&192)<<5)|((y&7)<<8)|((y&56)<<2)|(x>>3),attr=b[64+6144+o],bit=(b[64+o]>>(7-(x&7)))&1;
 const reg=((attr>>6)*16+(bit?(attr&7):8+((attr>>3)&7)))*3,i=(y*256+x)*4;
 out.data[i]=colors[reg];out.data[i+1]=colors[reg+1];out.data[i+2]=colors[reg+2];out.data[i+3]=255;
 }ctx.putImageData(out,0,0);
}
async function requestFrame(start,epoch){
 inflight=true;const dt=Math.min(255,Math.max(10,start-last));last=start;nextDue=start+1000/30;
 try{
 const response=await fetch('/frame',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({keys,dt:Math.round(dt),quality:+document.querySelector('#quality').value})});
 if(!response.ok)throw Error(await response.text());const bytes=new Uint8Array(await response.arrayBuffer());
 if(active&&epoch===generation){
  draw(bytes);times.push(performance.now()-start);if(times.length>30)times.shift();
  const us=new DataView(bytes.buffer).getUint32(12352,true),average=times.reduce((a,b)=>a+b,0)/times.length;
  stats.textContent=`Render ${(us/1000).toFixed(1)} ms · round trip ${average.toFixed(1)} ms · target 30 fps`;
 }
 }catch(e){if(epoch===generation){stats.textContent=String(e);active=false;run.textContent='Start';}}
 finally{inflight=false;}
}
// One animation clock and at most one request, even across rapid Stop/Start.
function pump(now){if(active&&!inflight&&now>=nextDue)requestFrame(now,generation);requestAnimationFrame(pump);}
requestAnimationFrame(pump);
run.onclick=()=>{active=!active;generation++;run.textContent=active?'Stop':'Start';keys=0;times.length=0;if(active){last=performance.now();nextDue=0;}};
''' +s[end:];p.write_text(s)
