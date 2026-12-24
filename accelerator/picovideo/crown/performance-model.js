/* Shared browser/offline model. Native transfer allowances are explicit
 * assumptions, not measured Crown bus timings or copied DOOM render costs. */
(function(root,factory){if(typeof module==='object'&&module.exports)module.exports=factory();else root.CrownPerformance=factory()})(typeof self!=='undefined'?self:this,function(){
 function valid(architecture,video){return Number.isInteger(video)&&video>=0&&video<=18&&(architecture==='dual'||(architecture==='cart-ecm'&&(video===12||video===13||video===17||video===18))||(architecture==='cart-ula'&&video>=14&&video<=16))}
 function project(config,settings,drawCycles,refreshCycles){
  const {architecture,video,mhz,reserve}=settings;
  if(!valid(architecture,video)||!(drawCycles>0)||!(mhz>0)||reserve<0||reserve>=100)throw Error('Invalid hardware configuration');
  const cpu=mhz*1e6*(1-reserve/100);
  if(architecture==='dual'){
   const available=Math.max(0,cpu-refreshCycles*60);
   return {fps:Math.min(30,available/drawCycles),renderMs:drawCycles/(mhz*1000),transferMs:0,architecture};
  }
  const model=config.nativeTransfer,measured=config.nativePush?.profiles.find(p=>p.video===video);
  if(!measured)throw Error('Native PUSH measurements unavailable');
  const bytes=measured.payloadBytes;
  const transferTstates=measured.worstZ80BaseTstates+measured.worstInstructionBytes*model.assumedWaitTstatesPerFetchByte+model.frameHandshakeTstates;
  const codegenCycles=measured.worstCodegenCycles;
  const transferMs=transferTstates/model.z80Hz*1000,renderMs=(drawCycles+codegenCycles)/cpu*1000;
  return {fps:Math.min(30,1000/(renderMs+transferMs)),renderMs,transferMs,transferTstates,codegenCycles,bytes,architecture};
 }
 return {valid,project};
});
