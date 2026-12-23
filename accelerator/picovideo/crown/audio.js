/* Original Crown BEEP pitches and timings, synthesized as quiet square waves.
 * Only a user gesture unlocks audio; passive viewers consume cues silently. */
window.CrownAudio=(()=>{
 let context=null,muted=false,epoch=null,seen=0,voices=[];
 try{muted=localStorage.getItem('crown-sound-muted')==='1';}catch{}
 const soundURL=new URL(document.currentScript?.dataset.sounds||'/crown/sounds.json?v=1',document.baseURI);
 const bank=fetch(soundURL.href,{cache:'force-cache'}).then(r=>{if(!r.ok)throw Error('Sound data unavailable');return r.json()}).catch(()=>null);
 function stop(){for(const voice of voices){try{voice.stop()}catch{}}voices=[];}
 function unlock(){
  if(muted)return;
  const Audio=window.AudioContext||window.webkitAudioContext;if(!Audio)return;
  if(!context)context=new Audio();
  if(context.state==='suspended')context.resume().catch(()=>{});
 }
 async function play(name){
  const sounds=await bank;if(!sounds||!context||muted)return;
  const notes=sounds.cues[name];if(!notes)return;
  stop();let time=context.currentTime+.012;
  for(const [duration,pitch] of notes){
   if(pitch>-48){
    const oscillator=context.createOscillator(),gain=context.createGain();
    oscillator.type='square';oscillator.frequency.setValueAtTime(sounds.middle_c_hz*Math.pow(2,pitch/12),time);
    gain.gain.setValueAtTime(0,time);gain.gain.linearRampToValueAtTime(.035,time+.002);
    gain.gain.setValueAtTime(.035,time+Math.max(.003,duration-.004));gain.gain.linearRampToValueAtTime(0,time+duration);
    oscillator.connect(gain);gain.connect(context.destination);oscillator.start(time);oscillator.stop(time+duration);
    voices.push(oscillator);
   }
   time+=duration;
  }
 }
 function consume(state,audible=true){
  const data=state.audio;if(!data)return;
  if(epoch!==data.epoch){epoch=data.epoch;seen=data.sequence;return;}
  const events=data.events.filter(event=>event.id>seen);seen=Math.max(seen,data.sequence);
  if(!audible||!context||muted||!events.length)return;
  const priority={victory:5,level:4,kill:3,treasure:2,discovery:2,encounter:1};
  events.sort((a,b)=>(priority[b.cue]||0)-(priority[a.cue]||0));play(events[0].cue);
 }
 function toggle(){muted=!muted;try{localStorage.setItem('crown-sound-muted',muted?'1':'0')}catch{}if(muted)stop();else unlock();return muted;}
 return {unlock,consume,toggle,muted:()=>muted};
})();
