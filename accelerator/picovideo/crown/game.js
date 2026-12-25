/* Static Pages player: input and audio on the main thread, game/graphics in a worker. */
(()=>{
 const $=id=>document.getElementById(id),canvas=$('view'),ctx=canvas.getContext('2d',{alpha:false}),worker=new Worker('game-worker.js?v=2.8.2'),touch=new CrownTouch();
 const bits={ArrowLeft:1,ArrowRight:2,ArrowUp:4,ArrowDown:8},SAVE='crown-3d-save-v1';
 let ready=false,started=false,paused=false,busy=true,keys=0,pressed=0,commands='',state=null,last=0,lastAuto=performance.now(),operations=[],lastUI='';
 let mode='fast',failures=0,inspecting=false,projectionMHz=252,lastChoiceKey='';
 let fpsTimes=[],fpsKey='',benchmarks=null,movingBenchmarks=null,hardwarePresets=null,presetId='browser',initialPresetApplied=false,projectedTarget=30,lastSimTick=performance.now();
 const rendererNames=['Grid raycaster','BSP sectors only','Sector 2.5D fast'];
 function resetFPS(){fpsTimes=[];lastSimTick=performance.now();$('fps-live').textContent='Browser actual: measuring…'}
 function enablePresets(){
  document.querySelectorAll('[data-preset]').forEach(b=>b.disabled=!(ready&&hardwarePresets));
  if(ready&&hardwarePresets&&!initialPresetApplied){
   initialPresetApplied=true;const query=new URLSearchParams(location.search),requested=query.get('preset');
   applyPreset(hardwarePresets.presets.some(p=>p.id===requested)?requested:hardwarePresets.defaultPreset||'browser');
   const video=query.get('video');
   if(video!==null&&Array.from($('video').options).some(option=>option.value===video)){
    $('video').value=video;$('video').onchange();
   }
   const engine=query.get('engine');
   if(['arm-aot','split-aot','arm','split-arm'].includes(engine)){
    customSettings();$('engine').value=engine;$('architecture').value='dual';operation({type:'mode',mode:engine});
   }
   if(query.get('pace')==='0'){$('pace').checked=false;benchmarkTable();$('preset-status').textContent+=' Hardware pacing off; estimates remain visible.'}
  }
 }
 function customSettings(){presetId='custom';document.querySelectorAll('[data-preset]').forEach(b=>b.setAttribute('aria-pressed','false'));$('preset-status').textContent='Custom settings. The estimates and pacing use the selected hardware target.'}
 function hardwareSettings(video){return {architecture:$('architecture').value,video,mhz:projectionMHz,reserve:Number($('reserve').value)}}
 function countFPS(data){
  const key=data.mode+'/'+data.video+'/'+data.renderer;
  if(key!==fpsKey){fpsKey=key;resetFPS()}
  if(!started||paused)return;
  const now=performance.now();fpsTimes.push(now);while(fpsTimes.length>2&&fpsTimes[0]<now-2500)fpsTimes.shift();
  if(fpsTimes.length>1&&now-fpsTimes[0]>=500){const fps=(fpsTimes.length-1)*1000/(now-fpsTimes[0]);$('fps-live').textContent=`Browser actual: ${fps.toFixed(1)} fps`}
 }
 function benchmarkTable(){
  const body=$('bench-rows');if(!benchmarks||!movingBenchmarks)return;
  const video=Number($('video').value),refresh=benchmarks.refresh[video];body.replaceChildren();
  $('scanout').disabled=$('architecture').value!=='dual';
  if($('scanout').disabled)$('scanout').value='native';else if($('scanout').value==='native')$('scanout').value='optimized';
  for(let renderer=0;renderer<3;renderer++){
   const rows=benchmarks.records.filter(r=>r.video===video&&r.renderer===renderer);if(!rows.length)continue;
   const cold=Math.max(...rows.map(r=>r.samples[0].drawCycles)),warm=Math.max(...rows.map(r=>r.samples[1].drawCycles));
   const motion=movingBenchmarks.records.filter(r=>r.video===video&&r.renderer===renderer).flatMap(r=>r.samples.map(s=>s.drawCycles));if(!motion.length)continue;
   const moving=Math.max(...motion),settings=hardwareSettings(video),reserve=settings.reserve/100,scanout=refresh?refresh[$('scanout').value]:0;
   if(!hardwarePresets||!CrownPerformance.valid(settings.architecture,video))continue;
   const movingModel=CrownPerformance.project(hardwarePresets,settings,moving,scanout),warmModel=CrownPerformance.project(hardwarePresets,settings,warm,scanout),budget=movingModel.fps,warmBudget=warmModel.fps;
   const rate=n=>n>=30?'30+':Math.max(0,n).toFixed(1);
   if(renderer===Number($('renderer').value)){
    projectedTarget=Math.max(.5,budget);
    const target=settings.architecture==='dual'?'PicoCart + PicoVideo':settings.architecture==='cart-ula'?'PicoCart + ULA+':'PicoCart + native ECM';
    $('fps-projection').textContent=`${presetId==='browser'?'Reference ':''}${target} moving estimate: ${rate(budget)} fps · ${projectionMHz} MHz · ${reserve*100}% reserve`;
    $('hardware-model-note').textContent=settings.architecture==='dual'?'Rendering and 60 Hz HDMI scanout share PicoVideo CPU time; compact scene updates come from PicoCart.':`PicoCart renders, packs and PUSH-compiles native output; the native display handles scanout. Serialized TS transfer estimate: ${movingModel.transferMs.toFixed(1)} ms/frame. Uses measured M33 PUSH generation and Z80 instruction counts, plus assumed bus waits/handshake. No overlap credit.`;
   }
   const tr=document.createElement('tr');
   for(const value of [rendererNames[renderer],(moving/(projectionMHz*1000)).toFixed(1),rate(budget),rate(warmBudget),(cold/(projectionMHz*1000)).toFixed(1)]){const td=document.createElement('td');td.textContent=value;tr.append(td)}body.append(tr);
  }
 }
 Promise.all(['renderer-benchmarks.json?v=2.8.2','moving-benchmarks.json?v=2.8.2','hardware-presets.json?v=2.8.2','native-push-benchmarks.json?v=2.8.2'].map(url=>fetch(url).then(r=>{if(!r.ok)throw Error('unavailable');return r.json()}))).then(([setup,moving,presets,push])=>{benchmarks=setup;movingBenchmarks=moving;hardwarePresets={...presets,nativePush:push};benchmarkTable();enablePresets()}).catch(()=>{$('bench-note').textContent='Controlled comparison is unavailable. Live browser FPS remains available.'});
 function clearMotion(){keys=pressed=0;touch.clear();$('pad-knob').style.transform='translate(0,0)'}
 function status(text){$('status').textContent=text}
 function pause(value,reason='Your quest is safe here.'){
  if(!started)return;paused=value;clearMotion();commands='';$('pause-panel').hidden=!value;
  $('pause-reason').textContent=reason;$('pause').textContent=value?'Continue':'Pause';
  if(!value){resetFPS();canvas.focus()}
 }
 function operation(data){if(!ready)return;operations.push(data);pump()}
 function pump(){
  if(!ready||busy)return;
  const op=operations.shift();if(op){busy=true;worker.postMessage(op)}
 }
 function begin(){
  if(!ready)return;started=true;$('title').hidden=true;pause(false);last=performance.now();canvas.focus();
 }
 function command(key){if(!started||paused)return;window.CrownAudio.unlock();commands+=key;canvas.focus()}
 function renderUI(s){
  if(s.treasure&&!inspecting&&!$('player').classList.contains('is-full'))$('screen').scrollIntoView({block:'center'});
  inspecting=!!s.treasure;
  if(s.treasure)clearMotion();
  const text=JSON.stringify(s);if(text===lastUI)return;lastUI=text;
  $('room-title').textContent=s.name;$('room').textContent=`Level ${s.level} · Room ${s.room} · ${s.facing}`;
  $('stats').replaceChildren(...[`Life ${s.hp}/${s.max_hp}`,`Rank ${s.rank}`,`Arrows ${s.arrows}`,`Potions ${s.potions}`,s.gloves||'Leather gloves'].map(t=>{const span=document.createElement('span');span.textContent=t;return span}));
  $('life').style.width=`${100*s.hp/s.max_hp}%`;
  $('enemy').textContent=s.enemy?`${s.enemy.name} · ${s.enemy.hp} life · ${s.enemy.bearing}`:'No creature nearby.';
  $('loot').textContent=s.loot?s.loot.name+(s.loot.quantity==null?'':` · ${s.loot.quantity}`):'';$('message').textContent=s.message;
  const choosingEquipment=s.treasure&&s.prompt==='swap'&&s.treasure.age>=75&&s.treasure.age<130;
  const choices=choosingEquipment?[['y','Equip'],['n','Leave']]:s.treasure?[['g',s.treasure.age<100?'Skip / put away':'Put away']]:s.prompt==='use'?[['k','Key'],['j','Jump'],['f','Flame'],['t','Teleport']]:s.prompt?[['y','Yes'],['n','No']]:[];
  const choiceKey=choices.map(([key,label])=>key+':'+label).join('|');
  if(choiceKey!==lastChoiceKey){
   $('choices').replaceChildren(...choices.map(([key,label])=>{const button=document.createElement('button');button.textContent=`${key.toUpperCase()} · ${label}`;button.onclick=()=>command(key);return button}));
   if(choices.length&&$('player').classList.contains('is-full'))requestAnimationFrame(()=>{document.querySelector('.control-rail').scrollTop=0;alignFullscreenPad()});
   lastChoiceKey=choiceKey;
  }
  const sheet=$('sheet');sheet.hidden=!['inventory','help','wait'].includes(s.modal);sheet.replaceChildren();
  if(!sheet.hidden){
   const title=document.createElement('strong');title.textContent=s.modal==='inventory'?`Inventory · ${s.experience} XP` : s.modal==='help'?'Crown keyboard commands':'Waiting. Press any key to continue.';sheet.append(title);
   const ul=document.createElement('ul'),items=s.modal==='inventory'?s.inventory.map(i=>i.description):s.modal==='help'?s.help.map(i=>`${i[0]}: ${i[1]}`):[];
   for(const [index,text] of items.entries()){
    const li=document.createElement('li');li.textContent=text+' ';
    if(s.modal==='inventory'){
     const item=s.inventory[index],button=document.createElement('button');button.textContent='Examine';button.setAttribute('aria-label','Examine '+item.name);
     button.onclick=()=>{clearMotion();operation({type:'inspect',item:item.id})};li.append(button);
     if(index===s.inventory_cursor%s.inventory.length)li.prepend('▸ ');
    }
    ul.append(li)
   }sheet.append(ul);
   if(s.modal==='inventory'){const hint=document.createElement('p');hint.textContent='[ / ] select · G examine · I return';sheet.append(hint)}
   const close=document.createElement('button');close.textContent='Return to game';close.onclick=()=>command('~');sheet.append(close);
  }
 }
 worker.onmessage=({data})=>{
  if(data.type==='loading'){status(data.text);return}
  if(data.type==='ready'){
   ready=true;busy=false;$('start').disabled=false;$('start').textContent='Enter the dungeon';enablePresets();
   status('Ready. Enter the dungeon to begin.');operation({type:'frame'});return;
  }
  busy=false;
  if(data.type==='frame'){
   state=data.state;mode=data.mode;$('video').value=String(data.video);$('renderer').value=String(data.renderer);ctx.putImageData(new ImageData(data.pixels,320,200),0,0);renderUI(state);countFPS(data);
   $('fps-explanation').textContent=(mode==='arm-aot'||mode==='split-aot')?
    'Actual ARM Thumb instruction blocks are compiled to WebAssembly from the current ARM binary. Guest registers, memory and modeled cycle costs are retained; remaining instructions use the interpreter. Browser FPS measures this computer; the hardware FPS estimate remains separate.':(mode==='arm'||mode==='split-arm')?
    'ARM instructions are emulated, including browser image readback. Browser FPS can be much lower than the hardware estimate. For smoother play choose the fast execution mode with the same graphics settings. Hardware FPS is a cycle-budget projection, not a board measurement.':
    `Compiled WebAssembly runs the same checked C graphics code. ${$('pace').checked?'Browser pacing targets the moving hardware estimate; game logic retains its 30 Hz tick rate.':'No hardware pacing: browser play runs as fast as this computer permits, up to 30 updates/s.'} The hardware estimate is separate from browser execution speed.`;
   window.CrownAudio.consume(state,started&&!paused);
   status(!started?'Ready. Enter the dungeon to begin.':data.nativeTransfer?
    `PicoCart native PUSH · ${data.nativeTransfer.parts} compiled bands · ${data.nativeTransfer.payloadBytes} native bytes · ${data.nativeTransfer.z80Tstates.toLocaleString()} base Z80 T-states + modeled waits`:data.link?
    `Split link · ${data.link.wireBytes} B/frame · ${data.link.linkMs.toFixed(2)} ms at assumed 100 kB/s${data.drawCycles?' · video draw '+(data.drawCycles/(projectionMHz*1000)).toFixed(1)+` ms at projected ${projectionMHz} MHz`:''}`:
    mode==='arm'?`Renderer ARM CPU · draw ${(data.drawCycles/(projectionMHz*1000)).toFixed(1)} ms + browser readback ${(data.scanoutCycles/(projectionMHz*1000)).toFixed(1)} ms at projected ${projectionMHz} MHz`:`${state.visited} rooms explored · ${state.experience} XP · Drag the view; D-pad moves`);
   failures=0;
  }else if(data.type==='save'){
   try{
    if(data.export){const blob=new Blob([data.json],{type:'application/json'}),url=URL.createObjectURL(blob),a=document.createElement('a');a.href=url;a.download='the-crown-save.json';a.click();setTimeout(()=>URL.revokeObjectURL(url),1000);status('Save exported.')}
    else{localStorage.setItem(data.auto?SAVE+'-auto':SAVE,data.json);if(!data.auto)status('Game saved in this browser.')}
   }catch(error){status(`Could not store save: ${error.message}. Try Export save.`)}
  }else if(data.type==='error'){
   if(data.auto){pump();return}
   status(data.message);
   if(['save','load'].includes(data.operation)){pump();return}
   failures++;if(started)pause(true,'The game stopped: '+data.message);
   else{$('start').textContent='Load failed — refresh to retry';$('start').disabled=true}
   $('engine').value=mode;
  }
  pump();
 };
 worker.onerror=event=>{busy=false;status(event.message||'Game worker failed. Refresh to retry.');if(started)pause(true,'The game worker stopped. Your exported and browser saves are preserved.')};
 function loop(time){
  pump();
  const interval=1000/($('pace').checked?Math.min(30,projectedTarget):30);
  if(ready&&started&&!paused&&!busy&&time-last>=interval){
   if(time-lastAuto>30000&&!state?.finished&&!state?.modal){lastAuto=time;operation({type:'save',auto:true})}
   else{const view=touch.consumeLook();last=time-(time-last)%interval;
    const tickCount=$('pace').checked?Math.min(10,Math.max(1,Math.floor((time-lastSimTick)/(1000/30)))):1;
    lastSimTick=$('pace').checked?lastSimTick+tickCount*(1000/30):time;if(time-lastSimTick>1000)lastSimTick=time;
    busy=true;worker.postMessage({type:'frame',keys:keys|pressed|touch.bits,heldKeys:keys|touch.bits,commands,...view,stickTurn:touch.turn,stickWalk:touch.walk,tickCount});pressed=0;commands=''}
  }
  requestAnimationFrame(loop);
 }
 $('start').onclick=()=>{window.CrownAudio.unlock();begin()};
 $('clock').onchange=()=>{customSettings();projectionMHz=Number($('clock').value);benchmarkTable();status(`Renderer CPU projection: ${projectionMHz} MHz. Browser execution speed is independent.`)};
 $('video').onchange=()=>{customSettings();clearMotion();resetFPS();if(!CrownPerformance.valid($('architecture').value,Number($('video').value)))$('architecture').value='dual';benchmarkTable();operation({type:'video',video:Number($('video').value)})};
 $('renderer').onchange=()=>{customSettings();clearMotion();resetFPS();benchmarkTable();operation({type:'renderer',renderer:Number($('renderer').value)})};
 $('scanout').onchange=()=>{customSettings();benchmarkTable()};
 $('reserve').onchange=()=>{customSettings();benchmarkTable()};
 function applyPreset(id){
  if(!ready||!hardwarePresets)return;
  const p=hardwarePresets.presets.find(p=>p.id===id);if(!p)return;
  presetId=id;clearMotion();resetFPS();projectionMHz=p.mhz;$('clock').value=String(p.mhz);$('scanout').value='optimized';$('reserve').value=String(p.reserve);$('video').value=String(p.video);$('renderer').value=String(p.renderer);$('engine').value=p.engine;$('architecture').value=p.architecture;$('pace').checked=p.pace;
  $('preset-status').textContent=p.description;document.querySelectorAll('[data-preset]').forEach(b=>b.setAttribute('aria-pressed',String(b.dataset.preset===id)));
  benchmarkTable();operation({type:'preset',video:p.video,mode:p.engine,architecture:p.architecture});
  if(started&&!paused)canvas.focus();
 }
 document.querySelectorAll('[data-preset]').forEach(b=>b.onclick=()=>applyPreset(b.dataset.preset));
 $('pace').onchange=()=>{customSettings();resetFPS();benchmarkTable()};
 $('architecture').onchange=()=>{customSettings();
  clearMotion();resetFPS();const a=$('architecture').value;
  if(!CrownPerformance.valid(a,Number($('video').value))){const video=a==='cart-ecm'?13:a==='cart-ula'?15:11;$('video').value=String(video);operation({type:'video',video})}
  if(a!=='dual'&&$('engine').value!=='fast'){$('engine').value='fast';operation({type:'mode',mode:'fast'})}
  operation({type:'target',architecture:a});
  benchmarkTable();
 };
 $('pause').onclick=()=>pause(!paused);$('continue').onclick=()=>pause(false);
 $('save').onclick=()=>operation({type:'save'});$('export').onclick=()=>operation({type:'save',export:true});
 $('load').onclick=()=>{
  let json;try{json=localStorage.getItem(SAVE)||localStorage.getItem(SAVE+'-auto')}catch{}
  if(!json){status('No browser save yet. Use Save game or Import save.');return}
  begin();operation({type:'load',json});
 };
 $('import').onclick=()=>$('save-file').click();$('save-file').onchange=async()=>{
  const file=$('save-file').files[0];if(!file)return;
  if(file.size>1000000){status('Save file is too large.');return}
  begin();operation({type:'load',json:await file.text()});$('save-file').value='';
 };
 $('restart').onclick=()=>{if(!started||confirm('Start a new quest? Your browser save will remain available.')){begin();operation({type:'new'})}};
 $('sound').textContent=window.CrownAudio.muted()?'Sound: off':'Sound: on';$('sound').onclick=()=>{$('sound').textContent=window.CrownAudio.toggle()?'Sound: off':'Sound: on'};
 let guideWasPaused=false;
 $('keyboard-guide').onclick=()=>{
  guideWasPaused=paused;clearMotion();if(started&&!paused)pause(true,'Keyboard guide is open.');
  $('keyboard-guide-panel').showModal();$('keyboard-guide-close').focus();
 };
 $('keyboard-guide-close').onclick=()=>$('keyboard-guide-panel').close();
 $('keyboard-guide-panel').addEventListener('keydown',e=>e.stopPropagation());
 $('keyboard-guide-panel').addEventListener('close',()=>{if(started&&!guideWasPaused)pause(false);else if(started)canvas.focus()});
 function alignFullscreenPad(){
  if(!$('player').classList.contains('is-full'))return;
  const player=$('player').getBoundingClientRect(),attack=document.querySelector('#actions [data-command="a"]').getBoundingClientRect(),half=$('dpad').offsetHeight/2;
  const center=Math.max(half+8,Math.min(player.height-half-8,attack.top+attack.height/2-player.top));
  $('player').style.setProperty('--attack-row',center+'px');
 }
 if(typeof ResizeObserver!=='undefined'){
  const layoutObserver=new ResizeObserver(()=>requestAnimationFrame(alignFullscreenPad));
  for(const id of ['player','system-controls','actions','choices'])layoutObserver.observe($(id));
 }
 document.querySelector('.control-rail').addEventListener('scroll',alignFullscreenPad,{passive:true});
 addEventListener('resize',alignFullscreenPad);
 let wasFullscreen=false,utilitiesWereOpen=true;
 function syncFullscreen(){
  const full=document.fullscreenElement===$('player')||$('player').classList.contains('immersive');
  if(full!==wasFullscreen){
   if(full){utilitiesWereOpen=$('system-controls').open;if(innerHeight<600)$('system-controls').open=false}
   else $('system-controls').open=utilitiesWereOpen;
   wasFullscreen=full;
  }
  $('player').classList.toggle('is-full',full);document.body.classList.toggle('game-full',full);
  $('fullscreen').textContent=full?'Exit full screen':'Full screen';$('fullscreen').setAttribute('aria-pressed',String(full));clearMotion();
 }
 async function exitFullscreen(){
  if(document.fullscreenElement)await document.exitFullscreen();
  $('player').classList.remove('immersive');syncFullscreen();
 }
 $('fullscreen').onclick=async()=>{
  clearMotion();
  if($('player').classList.contains('is-full')){await exitFullscreen();return}
  try{
   if(!$('player').requestFullscreen)throw Error('Use full-window mode');
   await $('player').requestFullscreen();
  }catch{$('player').classList.add('immersive')}
  syncFullscreen();requestAnimationFrame(alignFullscreenPad);canvas.focus();
 };
 document.addEventListener('fullscreenchange',syncFullscreen);
 let padEnabled=true;try{padEnabled=localStorage.getItem('crown-dpad-off')!=='1'}catch{}
 function showPad(){
  $('dpad').hidden=!padEnabled;$('player').classList.toggle('pad-off',!padEnabled);$('dpad-toggle').textContent=padEnabled?'D-pad: on':'D-pad: off';
  $('dpad-toggle').setAttribute('aria-pressed',String(padEnabled));
 }
 $('dpad-toggle').onclick=()=>{padEnabled=!padEnabled;clearMotion();showPad();try{localStorage.setItem('crown-dpad-off',padEnabled?'0':'1')}catch{}};showPad();
 $('engine').onchange=()=>{customSettings();clearMotion();commands='';if($('engine').value!=='fast')$('architecture').value='dual';resetFPS();benchmarkTable();operation({type:'mode',mode:$('engine').value});status('Switching graphics execution…')};
 document.querySelectorAll('[data-command]').forEach(b=>b.onclick=()=>command(b.dataset.command));
 document.querySelectorAll('[data-held]').forEach(b=>{
  b.onclick=e=>{if(e.detail===0&&started&&!paused)pressed|=+b.dataset.held};
 });
 const pad=$('dpad');
 function movePad(e){
  touch.movePad(e.pointerId,e.clientX,e.clientY);const p=touch.pad;if(!p)return;
  $('pad-knob').style.transform=`translate(${p.turn*26}px,${-p.walk*26}px)`;
 }
 pad.addEventListener('pointerdown',e=>{
  if(!padEnabled||!started||paused||e.button!==0)return;e.preventDefault();e.stopPropagation();
  const r=pad.getBoundingClientRect();
  if(!touch.beginPad(e.pointerId,r.left+r.width/2,r.top+r.height/2,r.width*.43))return;
  pad.setPointerCapture(e.pointerId);window.CrownAudio.unlock();movePad(e);
 },true);
 pad.addEventListener('pointermove',e=>{if(touch.pad?.id===e.pointerId){e.preventDefault();movePad(e)}});
 for(const event of ['pointerup','pointercancel','lostpointercapture'])pad.addEventListener(event,e=>{
  if(touch.pad?.id===e.pointerId){touch.end(e.pointerId);$('pad-knob').style.transform='translate(0,0)'}
 });
 canvas.addEventListener('pointerdown',e=>{
  if(!started||paused||e.button!==0)return;
  const rect=canvas.getBoundingClientRect();
  if(!touch.begin(e.pointerId,e.clientX,e.clientY,Math.min(rect.width,rect.height*1.7)))return;
  e.preventDefault();canvas.setPointerCapture(e.pointerId);canvas.focus();window.CrownAudio.unlock();
 });
 canvas.addEventListener('pointermove',e=>{
  if(touch.drag?.id!==e.pointerId)return;e.preventDefault();touch.move(e.pointerId,e.clientX,e.clientY);
 });
 for(const event of ['pointerup','pointercancel','lostpointercapture'])canvas.addEventListener(event,e=>{
  touch.end(e.pointerId);
 });
 canvas.addEventListener('contextmenu',e=>e.preventDefault());
 addEventListener('keydown',e=>{
  if(['INPUT','SELECT','TEXTAREA'].includes(e.target.tagName)||e.ctrlKey||e.metaKey||e.altKey)return;
  if(['BUTTON','SUMMARY'].includes(e.target.tagName)&&(e.key==='Enter'||e.key===' '))return;
  if(e.key==='Escape'){
   if(state?.treasure){e.preventDefault();command('~');return}
   if($('player').classList.contains('immersive')){e.preventDefault();exitFullscreen();return}
   if(document.fullscreenElement)return;
   e.preventDefault();if(!e.repeat)pause(!paused);return;
  }
  if(!started){if(ready&&e.key==='Enter'){e.preventDefault();begin()}return}
  if(paused)return;
  if(bits[e.key]){e.preventDefault();keys|=bits[e.key];pressed|=bits[e.key];window.CrownAudio.unlock();canvas.focus()}
  else if(e.key.length===1){e.preventDefault();if(!e.repeat||'qzop'.includes(e.key.toLowerCase()))command(e.key.toLowerCase())}
  else if(e.key==='Enter'){e.preventDefault();command('~')}
 });
 addEventListener('keyup',e=>{if(bits[e.key]){e.preventDefault();keys&=~bits[e.key]}});
 for(const control of document.querySelectorAll('.toolbar button,.session-controls>summary'))control.addEventListener('click',e=>{
  if(e.detail>0&&started&&!paused&&!$('keyboard-guide-panel').open)canvas.focus();
 });
 addEventListener('blur',clearMotion);
 document.addEventListener('visibilitychange',()=>{if(document.hidden)pause(true,'Paused while this tab is hidden.')});
 requestAnimationFrame(loop);
})();
