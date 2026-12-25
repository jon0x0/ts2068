/* Complete local game rules plus PicoVideo resident C or M33 instruction core. */
importScripts('vendor/pyodide/pyodide.js','picovideo.js?v=2.8.1-keys1','arm.js?v=2.8.1-keys1','split.js?v=2.8.1-keys1','native-push.js?v=2.8.1-keys1');
let python,game,fast,arm,json,mode='fast',split,video=0,renderer=2,hardwareTarget='dual',nativeMemory=null,nativeMemoryMode=-1;
const checked=async url=>{const r=await fetch(url);if(!r.ok)throw Error(`Missing game file: ${url}`);return r.text()};
const nativeTarget=(target,value)=>target==='cart-ecm'&&(value===12||value===13||value===17||value===18)?target:target==='cart-ula'&&value>=14&&value<=16?target:'dual';
async function boot(){
 postMessage({type:'loading',text:'Preparing the dungeon…'});
 const [py,renderer,source,data,roster]=await Promise.all([
  loadPyodide({indexURL:'vendor/pyodide/'}),createPicoVideo({locateFile:path=>path+'?v=2.8.1-keys1'}),checked('tools/crown_game.py?v=2.8.1-keys1'),checked('assets/crown/game-data.json'),checked('assets/crown/monsters/roster.json?v=1.1')]);
 python=py;fast=renderer;
 for(const path of ['/game/tools','/game/assets/crown/monsters'])python.FS.mkdirTree(path);
 python.FS.writeFile('/game/tools/crown_game.py',source);python.FS.writeFile('/game/assets/crown/game-data.json',data);python.FS.writeFile('/game/assets/crown/monsters/roster.json',roster);
 python.runPython("import sys,json\nsys.path.insert(0,'/game/tools')\nfrom crown_game import CrownGame\ngame=CrownGame()\n");
 game=python.globals.get('game');json=python.globals.get('json');if(fast._crown_init()||fast._crown_renderer_mode(2))throw Error('PicoVideo failed to initialize');
 postMessage({type:'ready'});
}
function jsonUI(){const value=game.ui();try{return JSON.parse(json.dumps(value))}finally{value.destroy()}}
async function frame(keys=0,commands='',look=0,pitch=0,stickTurn=0,stickWalk=0,tickCount=1,heldKeys=keys){
 game.tick(keys,commands,look,pitch,stickTurn,stickWalk);
 for(let i=1;i<Math.min(10,Math.max(1,tickCount|0));i++)game.tick(heldKeys,'',0,0,stickTurn,stickWalk);
 const g=game.render_grid(),s=game.render_state();let grid,state;
 try{grid=new Uint8Array(g.toJs());state=new Int32Array(s.toJs())}finally{g.destroy();s.destroy()}
 let pixels,cycles=0,link=null,drawCycles=0,scanoutCycles=0,nativeTransfer=null;
 const armMode=['arm','split-arm','arm-aot','split-aot'].includes(mode);
 if(mode.startsWith('split')){
  if(!split)split=new CrownSplit(async packet=>{
   if(armMode)return arm.packet(packet);
   fast.HEAPU8.set(packet,fast._crown_split_buffer());
   const pushBytes=fast._crown_split_push_bytes(packet.length);
   if(!pushBytes||fast._crown_split_submit(packet.length))throw Error('Split-link transfer failed');
   return {pushBytes,reply:fast.HEAPU8.subarray(fast._crown_split_reply(),fast._crown_split_reply()+fast._crown_split_reply_bytes()).slice()};
  });
  link=await split.update(grid,state);
  await new Promise(r=>setTimeout(r,link.linkMs));
 }
 if(armMode){
  pixels=mode.startsWith('split')?await arm.render():await arm.frame(grid,state);
  cycles=arm.cycles;drawCycles=arm.drawCycles;scanoutCycles=arm.scanoutCycles;
 }else{
  if(!mode.startsWith('split')){fast.HEAPU8.set(grid,fast._crown_grid());fast.HEAP32.set(state,fast._crown_state()>>>2);}
  const cartNative=hardwareTarget!=='dual'&&video>=12;
  const result=cartNative?fast._crown_draw():fast._crown_frame();if(result)throw Error(`Renderer frame failed (${result})`);
  if(cartNative){
   if(!nativeMemory||nativeMemoryMode!==video){nativeMemory=CrownNativePush.memory(video===16);nativeMemoryMode=video}
   let instructionBytes=0,z80Tstates=0;const parts=video===16?2:4;
   for(let part=0;part<parts;part++){
    const size=fast._crown_native_push(part);if(!size)throw Error('Native PUSH compilation failed');
    const at=fast._crown_native_push_buffer(),code=fast.HEAPU8.subarray(at,at+size);
    const stats=CrownNativePush.execute(code,nativeMemory);instructionBytes+=stats.bytes;z80Tstates+=stats.tstates;
   }
   const colors=fast.HEAPU32.subarray(fast._crown_native_palette()>>>2,(fast._crown_native_palette()>>>2)+64);
   pixels=CrownNativePush.preview(nativeMemory,colors);
   nativeTransfer={parts,instructionBytes,z80Tstates,payloadBytes:fast._crown_native_payload_bytes(),pushCompiled:true};
  }else pixels=new Uint8ClampedArray(fast.HEAPU8.buffer,fast._crown_pixels(),320*200*4).slice();
 }
 postMessage({type:'frame',pixels,state:jsonUI(),mode,video,renderer,cycles,drawCycles,scanoutCycles,link,nativeTransfer},[pixels.buffer]);
}
const ready=boot().catch(error=>{postMessage({type:'error',message:String(error)});throw error});
let queue=Promise.resolve();
onmessage=({data})=>{
 queue=queue.then(async()=>{
  await ready;
  if(data.type==='frame')await frame(data.keys,data.commands,data.look,data.pitch,data.stickTurn,data.stickWalk,data.tickCount,data.heldKeys);
  else if(data.type==='preset'){
   if(!['fast','split'].includes(data.mode)||!Number.isInteger(data.video)||data.video<0||data.video>18)throw Error('Unknown preset');
   if(fast._crown_video_mode(data.video)||fast._crown_renderer_mode(2))throw Error('Preset renderer failed');
   if(arm){arm.check(await arm.call('crown_video_mode',data.video),'Video mode');arm.check(await arm.call('crown_renderer_mode',2),'Renderer')}
   hardwareTarget=nativeTarget(data.architecture,data.video);nativeMemory=null;
   video=data.video;renderer=2;mode=data.mode;split=null;await frame();
  }
  else if(data.type==='target'){hardwareTarget=nativeTarget(data.architecture,video);nativeMemory=null;await frame()}
  else if(data.type==='save'){
   const saved=game.snapshot();try{postMessage({type:'save',json:json.dumps(saved),auto:data.auto,export:data.export})}finally{saved.destroy()}
  }else if(data.type==='load'){
   const saved=json.loads(data.json);try{game.restore(saved)}finally{saved.destroy()}
   await frame();
  }else if(data.type==='inspect'){game.inspect(data.item);await frame()}
  else if(data.type==='new'){game.reset();await frame()}
  else if(data.type==='mode'){
   if(!['fast','arm','split','split-arm','arm-aot','split-aot'].includes(data.mode))throw Error('Unknown execution mode');
   if(['arm','split-arm','arm-aot','split-aot'].includes(data.mode)){
    const compiled=data.mode.endsWith('aot');
    if(!arm){postMessage({type:'loading',text:compiled?'Starting compiled ARM instruction blocks…':'Starting RP2350 instruction emulation…'});arm=new CrownArm({compiled,cooperative:data.cooperative!==false});await arm.init();arm.check(await arm.call('crown_video_mode',video),'Video mode');arm.check(await arm.call('crown_renderer_mode',renderer),'Renderer')}
    else arm.setCompiled(compiled);
    arm.cooperative=data.cooperative!==false;
   }
   split=null;mode=data.mode;if(mode!=='fast')hardwareTarget='dual';await frame();
  }else if(data.type==='video'){
   if(!Number.isInteger(data.video)||data.video<0||data.video>18)throw Error('Unknown video mode');
   const result=fast._crown_video_mode(data.video);if(result)throw Error('Video mode failed ('+result+')');
   if(arm)arm.check(await arm.call('crown_video_mode',data.video),'Video mode');
   video=data.video;hardwareTarget=nativeTarget(hardwareTarget,video);split=null;await frame();
  }else if(data.type==='renderer'){
   if(!Number.isInteger(data.renderer)||data.renderer<0||data.renderer>2)throw Error('Unknown renderer');
   const result=fast._crown_renderer_mode(data.renderer);if(result)throw Error('Renderer failed ('+result+')');
   if(arm)arm.check(await arm.call('crown_renderer_mode',data.renderer),'Renderer');
   renderer=data.renderer;split=null;await frame();
  }else if(data.type==='render-config'){
   if(!Number.isInteger(data.video)||data.video<0||data.video>18||!Number.isInteger(data.renderer)||data.renderer<0||data.renderer>2)throw Error('Unknown render configuration');
   if(fast._crown_video_mode(data.video)||fast._crown_renderer_mode(data.renderer))throw Error('Render configuration failed');
   if(arm){arm.check(await arm.call('crown_video_mode',data.video),'Video mode');arm.check(await arm.call('crown_renderer_mode',data.renderer),'Renderer')}
   video=data.video;renderer=data.renderer;hardwareTarget=nativeTarget(hardwareTarget,video);split=null;await frame();
  }
 }).catch(error=>postMessage({type:'error',operation:data.type,auto:data.auto,message:String(error)}));
};
