from pathlib import Path
p=Path('emulator/serve.py');s=p.read_text();s=s.replace('"""Local protocol/renderer emulator; no RP2350 CPU or Z80 timing emulation."""','"""Local renderer with a measured-work timing model; not CPU cycle emulation."""');s=s.replace('ROOT=Path','from timing import TimingModel\nROOT=Path',1);s=s.replace('parser.add_argument(\'--runtime\'', 'parser.add_argument(\'--timing-profile\',default=None)\nparser.add_argument(\'--runtime\'',1)
s=s.replace('process=subprocess.Popen(cmd,','''probe=subprocess.run(cmd+['--protocol'],input=b'',stdout=subprocess.PIPE,timeout=15,check=True)
if probe.stdout.strip()!=b'MBEMU2':raise SystemExit('Rebuild the runtime: wsl bash tools/build_emulator.sh (MBEMU2 required)')
timing=TimingModel(args.timing_profile)
process=subprocess.Popen(cmd,''',1)
s=s.replace('data=read_exact(12356)','data=read_exact(12356);work=struct.unpack("<III",read_exact(12))',1)
s=s.replace("self.send_response(200);self.send_header('Content-Type','application/octet-stream');", """estimate=timing.estimate(work)
            self.send_response(200)
            for key,value in estimate.items():self.send_header('X-Timing-'+key.replace('_','-'),f'{value:.3f}')
            self.send_header('Content-Type','application/octet-stream');""",1)
s=s.replace('(desktop speed, no bus timing)','(hardware timing model by default; desktop mode available)');p.write_text(s)
p=Path('emulator/index.html');s=p.read_bytes().decode('utf-8',errors='replace');s=s.replace('Desktop execution speed does not predict hardware frame rate.','Hardware timing estimates are calibrated to the measured PicoCart frame: 1168 ms base rays + 474 ms ridge refinement + 60 ms color fitting. This is a workload model, not cycle-accurate emulation.')
s=s.replace('<span id="stats">', '<select id="timing"><option value="hardware">PicoCart hardware timing</option><option value="desktop">Desktop speed</option></select><span id="stats">',1)
a=s.index('<span id="stats">');b=s.index('</span>',a);s=s[:a]+'<span id="stats">Ready — hardware timing</span>'+s[b+7:]
s=s.replace('keys=0,last=performance.now(),inflight=false,generation=0,nextDue=0;', 'keys=0,last=null,inflight=false,generation=0,nextDue=0,pending=null;')
a=s.index('async function requestFrame(')
s=s[:a]+'''function timingMode(){return document.querySelector('#timing').value;}
function clientDt(start,hardware){
 if(last===null)return hardware?16:33;
 if(!hardware)return Math.min(255,Math.max(10,Math.round(start-last)));
 // Actual private 60 Hz tick calculation: one tick minimum, 240 ms cap.
 const ticks=Math.floor(start*60/1000)-Math.floor(last*60/1000);
 return Math.min(15,Math.max(1,ticks))*16;
}
async function requestFrame(start,epoch){
 const hardware=timingMode()==='hardware',dt=clientDt(start,hardware);
 inflight=true;last=start;nextDue=start+1000/30;
 try{
 const response=await fetch('/frame',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({keys:keys|gamepadKeys(),dt,quality:+document.querySelector('#quality').value})});
 if(!response.ok)throw Error(await response.text());const bytes=new Uint8Array(await response.arrayBuffer());
 if(bytes.length!==12356)throw Error('Incorrect frame size');
 if(active&&epoch===generation){
  const header=name=>Number(response.headers.get('X-Timing-'+name));
  const render=header('render-ms'),transfer=header('transfer-ms'),frame=header('frame-ms');
  if(hardware&&(!Number.isFinite(frame)||frame<=0))throw Error('Timing data missing; restart the updated emulator server');
  pending={bytes,epoch,hardware,render,transfer,frame,start,due:hardware?start+frame:performance.now()};
  presentFrame(performance.now());
 }
 }catch(e){if(epoch===generation){stats.textContent=String(e);active=false;run.textContent='Start';}}
 finally{inflight=false;}
}
function presentFrame(now){
 if(!pending||now<pending.due)return;
 const p=pending;pending=null;if(!active||p.epoch!==generation)return;
 draw(p.bytes);times.push(now-p.start);if(times.length>30)times.shift();
 const us=new DataView(p.bytes.buffer).getUint32(12352,true),average=times.reduce((a,b)=>a+b,0)/times.length;
 stats.textContent=p.hardware?`Hardware estimate: render ${p.render.toFixed(0)} ms + transfer ${p.transfer.toFixed(0)} ms · ${(1000/average).toFixed(2)} fps`:`Desktop render ${(us/1000).toFixed(1)} ms · ${(1000/average).toFixed(1)} fps`;
 // No overlapping renders, catch-up bursts, or hidden frames advancing flight.
 nextDue=p.hardware?now:Math.max(nextDue,now);
}
function pump(now){presentFrame(now);if(active&&!inflight&&!pending&&now>=nextDue)requestFrame(now,generation);requestAnimationFrame(pump);}
requestAnimationFrame(pump);
run.onclick=()=>{active=!active;generation++;pending=null;run.textContent=active?'Stop':'Start';keys=0;times.length=0;if(active){last=null;nextDue=0;}};
document.querySelector('#timing').onchange=()=>{generation++;pending=null;last=null;nextDue=0;times.length=0;};
</script>
'''
s=s.replace('<p>Each image contains', '<p>Hardware mode includes an estimated 85 ms transfer and uses the real client’s 60 Hz control timestep, capped at 240 ms per request. Desktop mode is for exploring the renderer without the hardware delay.</p>\n<p>Each image contains')
p.write_text(s,encoding='utf-8')
