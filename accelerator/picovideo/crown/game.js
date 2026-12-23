/* Static Pages player: input and audio on the main thread, game/graphics in a worker. */
(()=>{
 const $=id=>document.getElementById(id),canvas=$('view'),ctx=canvas.getContext('2d',{alpha:false}),worker=new Worker('game-worker.js?v=1.1');
 const bits={ArrowLeft:1,ArrowRight:2,ArrowUp:4,ArrowDown:8},SAVE='crown-3d-save-v1';
 let ready=false,started=false,paused=false,busy=true,keys=0,pressed=0,commands='',state=null,last=0,lastAuto=performance.now(),operations=[],lastUI='';
 let mode='fast',failures=0;
 function status(text){$('status').textContent=text}
 function pause(value,reason='Your quest is safe here.'){
  if(!started)return;paused=value;keys=pressed=0;commands='';$('pause-panel').hidden=!value;
  $('pause-reason').textContent=reason;$('pause').textContent=value?'Continue':'Pause';
  if(!value)canvas.focus();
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
  const text=JSON.stringify(s);if(text===lastUI)return;lastUI=text;
  $('room-title').textContent=s.name;$('room').textContent=`Level ${s.level} · Room ${s.room} · ${s.facing}`;
  $('stats').replaceChildren(...[`Life ${s.hp}/${s.max_hp}`,`Rank ${s.rank}`,`Arrows ${s.arrows}`,`Potions ${s.potions}`].map(t=>{const span=document.createElement('span');span.textContent=t;return span}));
  $('life').style.width=`${100*s.hp/s.max_hp}%`;
  $('enemy').textContent=s.enemy?`${s.enemy.name} · ${s.enemy.hp} life · ${s.enemy.bearing}`:'No creature nearby.';
  $('loot').textContent=s.loot?`${s.loot.name} · ${s.loot.quantity}`:'';$('message').textContent=s.message;
  const choices=s.prompt==='use'?[['k','Key'],['j','Jump'],['f','Flame'],['t','Teleport']]:s.prompt?[['y','Yes'],['n','No']]:[];
  $('choices').replaceChildren(...choices.map(([key,label])=>{const button=document.createElement('button');button.textContent=`${key.toUpperCase()} · ${label}`;button.onclick=()=>command(key);return button}));
  const sheet=$('sheet');sheet.hidden=!['inventory','help','wait'].includes(s.modal);sheet.replaceChildren();
  if(!sheet.hidden){
   const title=document.createElement('strong');title.textContent=s.modal==='inventory'?`Inventory · ${s.experience} XP` : s.modal==='help'?'Crown keyboard commands':'Waiting. Press any key to continue.';sheet.append(title);
   const ul=document.createElement('ul'),items=s.modal==='inventory'?s.inventory.map(i=>i.description):s.modal==='help'?s.help.map(i=>`${i[0]}: ${i[1]}`):[];
   for(const text of items){const li=document.createElement('li');li.textContent=text;ul.append(li)}sheet.append(ul);
  }
 }
 worker.onmessage=({data})=>{
  if(data.type==='loading'){status(data.text);return}
  if(data.type==='ready'){
   ready=true;busy=false;$('start').disabled=false;$('start').textContent='Enter the dungeon';
   status('Ready. Enter the dungeon to begin.');operation({type:'frame'});return;
  }
  busy=false;
  if(data.type==='frame'){
   state=data.state;mode=data.mode;ctx.putImageData(new ImageData(data.pixels,320,200),0,0);renderUI(state);
   window.CrownAudio.consume(state,started&&!paused);
   if(started)status(mode==='arm'?`RP2350 instruction emulation · ${Math.round(data.cycles).toLocaleString()} modeled cycles/frame`:`${state.visited} rooms explored · ${state.experience} XP · Space opens doors`);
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
  if(ready&&started&&!paused&&!busy&&time-last>=1000/30){
   if(time-lastAuto>30000&&!state?.finished&&!state?.modal){lastAuto=time;operation({type:'save',auto:true})}
   else{last=time;busy=true;worker.postMessage({type:'frame',keys:keys|pressed,commands});pressed=0;commands=''}
  }
  requestAnimationFrame(loop);
 }
 $('start').onclick=()=>{window.CrownAudio.unlock();begin()};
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
 $('fullscreen').onclick=async()=>{try{if(document.fullscreenElement)await document.exitFullscreen();else await $('screen').requestFullscreen()}catch{status('Full screen is unavailable in this browser.')}};
 $('engine').onchange=()=>{keys=pressed=0;commands='';operation({type:'mode',mode:$('engine').value});status('Switching graphics execution…')};
 document.querySelectorAll('[data-command]').forEach(b=>b.onclick=()=>command(b.dataset.command));
 document.querySelectorAll('[data-held]').forEach(b=>{
  b.onpointerdown=e=>{if(!started||paused)return;b.setPointerCapture(e.pointerId);keys|=+b.dataset.held;pressed|=+b.dataset.held;window.CrownAudio.unlock()};
  b.onpointerup=b.onpointercancel=()=>{keys&=~+b.dataset.held};
 });
 addEventListener('keydown',e=>{
  if(['INPUT','SELECT','TEXTAREA'].includes(e.target.tagName)||e.ctrlKey||e.metaKey||e.altKey)return;
  if(!started){if(ready&&e.key==='Enter'){e.preventDefault();begin()}return}
  if(e.key==='Escape'){e.preventDefault();if(!e.repeat)pause(!paused);return}
  if(paused)return;
  if(bits[e.key]){e.preventDefault();keys|=bits[e.key];pressed|=bits[e.key];window.CrownAudio.unlock()}
  else if(e.key.length===1){e.preventDefault();if(!e.repeat||'qzop'.includes(e.key.toLowerCase()))command(e.key.toLowerCase())}
  else if(e.key==='Enter'){e.preventDefault();command('~')}
 });
 addEventListener('keyup',e=>{if(bits[e.key]){e.preventDefault();keys&=~bits[e.key]}});
 addEventListener('blur',()=>{keys=pressed=0});
 document.addEventListener('visibilitychange',()=>{if(document.hidden)pause(true,'Paused while this tab is hidden.')});
 requestAnimationFrame(loop);
})();
