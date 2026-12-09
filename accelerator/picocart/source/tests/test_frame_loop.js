const fs=require('fs'),vm=require('vm'),assert=require('assert');
const script=fs.readFileSync('emulator/index.html','utf8').split('<script>')[1].split('</script>')[0];
const handlers={};let animation,now=100,resolveFetch,requests=0,draws=0,payload;
const button={},stats={},quality={value:'1'},timing={value:'cycles'},ctx={createImageData:()=>({data:new Uint8Array(256*192*4)}),putImageData:()=>draws++};
const canvas={getContext:()=>ctx};let pads=[];
const context={document:{querySelector:s=>s==='canvas'?canvas:s==='#run'?button:s==='#stats'?stats:s==='#timing'?timing:quality},performance:{now:()=>now},requestAnimationFrame:fn=>animation=fn,addEventListener:(event,fn)=>handlers[event]=fn,Uint8Array,DataView,Math,Number,Error,navigator:{getGamepads:()=>pads},fetch:(_url,options)=>{payload=JSON.parse(options.body);requests++;return new Promise(resolve=>resolveFetch=()=>resolve({ok:true,headers:{get:name=>name==='X-Timing-kind'?'cycles':({'X-Timing-present-ms':'0','X-Timing-render-ms':'1702','X-Timing-transfer-ms':'85','X-Timing-frame-ms':'1787'})[name]},arrayBuffer:async()=>new ArrayBuffer(12356)}));}};
vm.runInNewContext(script,context);const settle=()=>new Promise(setImmediate);
(async()=>{
 button.onclick();handlers.keydown({key:'ArrowUp',preventDefault(){}});animation(now);
 assert.equal(requests,1);assert.equal(payload.keys,8);assert.equal(payload.dt,16);handlers.keyup({key:'ArrowUp'});
 resolveFetch();await settle();assert.equal(draws,0,'Hardware frame must wait for render AND transfer');
 now=1886;animation(now);assert.equal(draws,0);assert.equal(requests,1,'No hidden requests while a frame is pending');
 handlers.keydown({key:'ArrowDown',preventDefault(){}});now=1887;animation(now);
 assert.equal(draws,1);assert.equal(requests,2);assert.equal(payload.dt,240,'Match real client cap, rather than moving flight by 1.8 seconds');assert.equal(payload.keys,4);
 button.onclick();button.onclick();now+=40;animation(now);assert.equal(requests,2,'Restart cannot overlap outstanding request');
 resolveFetch();await settle();assert.equal(draws,1,'Stale response rejected');animation(now);assert.equal(requests,3);
 resolveFetch();await settle();button.onclick();now+=2000;animation(now);assert.equal(draws,1,'Stop cancels delayed presentation');assert.equal(requests,3);
 timing.value='desktop';timing.onchange();button.onclick();animation(now);assert.equal(requests,4);assert.equal(payload.dt,33);
 resolveFetch();await settle();assert.equal(draws,2,'Desktop mode presents immediately');
 button.onclick();button.onclick();timing.value='cycles';timing.onchange();now+=40;animation(now);assert.equal(requests,5);
 // Browser suspension must produce one frame and one request, not catch-up bursts.
 resolveFetch();await settle();now+=10000;animation(now);assert.equal(draws,3);assert.equal(requests,6);assert.equal(payload.dt,240);
 quality.value='3';quality.onchange();resolveFetch();await settle();now+=40;animation(now);assert.equal(requests,7);resolveFetch();await settle();assert.equal(draws,3,'Cycle mesh frame must wait for its actual modeled deadline');now+=1787;animation(now);assert.equal(draws,4);assert(stats.textContent.includes('Cycle model'));
 assert.equal(context.gamepadKeys(),0);pads=[{connected:true,axes:[-1,-1],buttons:[{pressed:true}]}];assert.equal(context.gamepadKeys(),25);
 pads=[{connected:true,axes:[0,1],buttons:[]}];assert.equal(context.gamepadKeys(),4);
 pads=[{connected:true,axes:[.1,-.1],buttons:[]}];assert.equal(context.gamepadKeys(),0);
 console.log('Hardware render+copy deadline, control timestep, desktop mode, no overlap/catch-up, stop/restart, stale rejection and joystick: PASS');
})().catch(e=>{console.error(e);process.exitCode=1;});
