// Actual original cartridge + actual ARM runtime/APC + generated Z80 PUSH code.
import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {spawn} from 'node:child_process';
import {pathToFileURL} from 'node:url';
const root=path.resolve('.'),ts=path.resolve('..','TSRun');
const api=await import(pathToFileURL(path.join(ts,'machine.js')));
const footerCpu=await import(pathToFileURL(path.join(ts,'z80.js')));
const keys=new Uint8Array(8).fill(255),m=api.createMachine(keys,new Uint8Array([255,255]));
api.setHomeRom(m,new Uint8Array(fs.readFileSync(path.join(ts,'roms/ts2068-0.rom'))));
api.setExRom(m,new Uint8Array(fs.readFileSync(path.join(ts,'roms/ts2068-1.rom'))));
assert.equal(api.insertDock(m,new Uint8Array(fs.readFileSync('build/VU-3D-PicoCartAccel.dck'))),null);api.resetMachine(m);
const syms={};for(const x of fs.readFileSync('build/vu3d-bridge.sym','utf8').matchAll(/(\w+)\s+EQU\s+0?([0-9A-F]+)H/g))syms[x[1]]=parseInt(x[2],16);
const gs={};for(const x of fs.readFileSync('build/vu3d-gray.sym','utf8').matchAll(/(\w+)\s+EQU\s+0?([0-9A-F]+)H/g))gs[x[1]]=parseInt(x[2],16);
const graySource=fs.readFileSync('build/vu3d-gray.bin');
function verifyRotationArithmetic(){
 const ram=new Uint8Array(fs.readFileSync('build/vu3d-original-wire.ram'));
 ram.set(fs.readFileSync('build/vu3d-controls.bin'),0x6800);ram.set(graySource,0xc900);
 for(const delta of [20,-20,5,-5])for(const angle of [0,19,1008,1019])for(const local of [false,true]){
  const cpu=footerCpu.createZ80(),clock={tstates:0,stepAdded:0};cpu.pc=local?gs.angular_step:syms.rotation_fix;cpu.sp=0xaf80;ram[0xaf80]=0;ram[0xaf81]=0x7b;
  const applied=local?delta:Math.sign(delta)*(Math.abs(delta)===20?4:1);cpu.b=(applied>>8)&255;cpu.c=applied&255;const old=(angle+applied)&65535;cpu.h=old>>8;cpu.l=old&255;
  const bus={read:a=>ram[a],write:(a,v)=>{ram[a]=v;},ioRead:()=>255,ioWrite:()=>{}};
  while(cpu.pc!==0x7b00&&clock.tstates<10000)footerCpu.runZ80(cpu,bus,4,clock);
  assert.equal(cpu.pc,0x7b00);const step=Math.sign(delta)*(Math.abs(delta)===20?12:3);
  if(local)assert.equal((cpu.b<<8|cpu.c)<<16>>16,step);else assert.equal((cpu.h<<8|cpu.l)%1020,(angle+step+1020)%1020);
 }
}
verifyRotationArithmetic();
const headerSnapshots=new Map();
const hdmi=process.argv.includes('--hdmi-window')?2:process.argv.includes('--hdmi-ports')?1:0;const cpuFast=process.argv.includes('--cpu-fast');
const ula=process.argv.includes('--ula'),unknownMode=process.argv.includes('--no-ecm'),noEcm=unknownMode||process.argv.includes('--reject-ecm'),failGray=process.argv.includes('--gray-fail');let injectedGrayFailure=false;
const regs=Uint8Array.from({length:128},(_,i)=>(i*37+19)&255);regs[64]=process.argv.includes('--ula-disabled')?0:1;regs[65]=0;
const rejectHires=process.argv.includes('--reject-hires');
const rejectMode9=process.argv.includes('--reject-mode9'),rejectRaw=process.argv.includes('--reject-raw');
let plainFrames=0,nativeRegisterWrites=0;let colorFrames=0,aaFrames=0,smoothFrames=0,aaIntermediate=0,hiresTags=0;
if(hdmi){regs[0x43]=1;regs[0x50]=1;regs[0x51]=0;regs[0x52]=hdmi===2?2:255;regs[0x53]=hdmi===2?128:255;}
let lastDirectImage=Buffer.alloc(98304);const pages=[Buffer.alloc(98304,0x71),Buffer.alloc(98304,0x93)];let hdmiAddress=0,mode9Frames=0,expectedFrame=null;
const initialRegs=regs.slice();let selector=17,grayActive=false,grayFrames=0,grayExits=0,grayWorkspace=null,grayRegs=null,graySelector=0,grayColors=0,hiresFrames=0,entryZoom=0;
const linux='/mnt/'+root[0].toLowerCase()+root.slice(2).replaceAll('\\','/');
const desktop=process.argv.includes('--desktop'),stress=process.argv.includes('--stress');
const colour=process.argv.includes('--colour');
const printing=process.argv.includes('--print');
const allTints=process.argv.includes('--tints');
const profile=process.argv.includes('--profile');const grayTiming=[],profileModels=new Set();let grayBegin=0,grayIdle=0,grayArm=0,grayDraw=0,grayCached=false;
let printTrace=false;const printPorts=[],printCalls=[];
let formattingFooter=false,footerFormattingPasses=0;
let verifiedFooters=0;
let unsupportedVideoWrites=0;
function verifyFooter(){
 const ram=m.ram.slice(),cpu=footerCpu.createZ80(),clock={tstates:0,stepAdded:0};
 for(let row=0;row<8;row++)ram.set(m.ram.subarray(gs.footer_template+row*32,gs.footer_template+32+row*32),0x50e0+row*256);
 ram[0x8418]=0xc9;ram[0xa9b5]=0x35;ram[0xa9b6]=0xae;
 Object.assign(cpu,m.cpu,{pc:0x8385,sp:0xaf80,iff1:false,iff2:false,halted:false});ram[0xaf80]=0;ram[0xaf81]=0x7b;
 const bus={read:a=>a<0x4000?m.homeRom[a]:ram[a],write:(a,v)=>{ram[a]=v;},ioRead:()=>255,ioWrite:()=>{}};
 while(cpu.pc!==0x7b00&&clock.tstates<200000)footerCpu.runZ80(cpu,bus,4,clock);assert.equal(cpu.pc,0x7b00);
 for(let row=0;row<8;row++)for(let col=0;col<32;col++){
  const at=0x50e0+row*256+col,v=ram[at];
  const dest=m.ram[gs.text_wide]?0x50e0+row*256+(col>>1)+(col&1)*8192:at;
  assert.equal(m.ram[dest],v,'Native-width footer differs from original formatter');
 }verifiedFooters++;
}
const ql=linux+'/../AcceleratorDemos/QLEmu2068';
const worker=spawn('wsl',desktop?['--exec',linux+'/build/vu3d-desktop-worker'+(cpuFast?'-current':'')]:cpuFast?['--exec','env','QL_RUNTIME_FIRMWARE='+ql+'/build/cpu-fast-runtime/romemu',ql+'/runtime/arm_runner/target/release/ql-runtime-runner',ql,'--mailbox',linux+'/build/VU-3D-PicoCartAccel.apc']:['--exec',linux+'/emulator/rp2350_runner/target/release/terrain-cycle-runner',linux,'--mailbox',linux+'/build/VU-3D-PicoCartAccel.apc']);
const model=Buffer.alloc(3964),packet=Buffer.alloc(64),chrome=Buffer.alloc(2048);
let received=Buffer.alloc(0),wake,workerError='';
worker.stdout.on('data',b=>{received=Buffer.concat([received,b]);wake?.();});
worker.stderr.on('data',b=>{workerError+=b;process.stderr.write(b);});
worker.on('exit',code=>{workerError+='worker exited '+code;wake?.();});
async function response(){const size=desktop?65536+12288+98304:65544;while(received.length<size){if(workerError)throw Error(workerError);await new Promise((resolve,reject)=>{const t=setTimeout(()=>reject(Error('Native worker timeout')),60000);wake=()=>{clearTimeout(t);resolve();};});}const b=received.subarray(0,size);received=received.subarray(size);return b;}
const read=m.bus.read,write=m.bus.write;
const get=a=>m.dock[a>>13]?.[a&8191]??255;
const set=(a,v)=>{m.dock[a>>13][a&8191]=v;};
let pending=null,started=false,renders=0,packets=0,inBridge=false,idle=0,begin=0,arm=0,drawStart=0,drawCycles=0;
let preserve=null,packetStart=0,guardRotation=false,portReadbacks=0,pendingShot=null;const timing=[],settledModes=new Set();
const ioRead=m.bus.ioRead;
const ioWrite=m.bus.ioWrite;
m.bus.ioRead=p=>{
 if(printTrace&&![0xfe,0xff,0xf4].includes(p&255)&&printPorts.length<80)printPorts.push([m.cpu.pc,p]);
 if(ula&&p===0xbf3b)return selector;
 if(ula&&p===0xff3b)return selector===65&&unknownMode?255:regs[selector];
 if(inBridge&&[0xf4,0xff].includes(p&255)){portReadbacks++;return (portReadbacks*73+0x95)&255;}return ioRead(p);
};
m.bus.ioWrite=(p,v)=>{if(grayActive&&!ula&&(p===0xbf3b||p===0xff3b))nativeRegisterWrites++;if(started&&(!ula||noEcm)&&(p&255)===255&&[2,6].includes(v&7))unsupportedVideoWrites++;if(ula&&p===0xbf3b)selector=v&127;else if(ula&&p===0xff3b){if(!(selector===65&&(noEcm||(rejectHires&&v===6)||(rejectMode9&&v===9)))&&(selector<0x43||selector===0x43&&hdmi||hdmi&&(selector===0x50||selector===0x51)||hdmi===2&&(selector===0x52||selector===0x53)))regs[selector]=v;
  if(hdmi&&selector===0x50){mode9Frames++;if(desktop&&expectedFrame&&expectedFrame[0]===86){assert.deepEqual(pages[v&1],Buffer.from(lastDirectImage),'Mode 9 flipped an incomplete page');}}
 }else if(hdmi&&(p&255)===0xe1)hdmiAddress=(hdmiAddress&0x30000)|(hdmiAddress&0xff00)|v;
 else if(hdmi&&(p&255)===0xe2)hdmiAddress=(hdmiAddress&0x300ff)|(v<<8);
 else if(hdmi&&(p&255)===0xe3)hdmiAddress=(hdmiAddress&65535)|((v&3)<<16);
 else if(hdmi&&(p&255)===0xe0){pages[regs[0x51]&1][hdmiAddress]=v;hdmiAddress=(hdmiAddress+1)%98304;}
 ioWrite(p,v);};
m.bus.read=a=>{
 if(grayActive&&a===m.cpu.pc&&a===gs.format_footer_begin){formattingFooter=true;footerFormattingPasses++;}
 if(grayActive&&a===m.cpu.pc&&a===gs.format_footer_end)formattingFooter=false;
 if(formattingFooter&&a===m.cpu.pc&&a===gs.footer_address)assert.equal(m.cpu.b,23,'Unexpected row in staged footer formatter');
 if(grayActive&&a===m.cpu.pc&&a===gs.gray_render){grayBegin=m.tstates;grayIdle=idle;grayArm=arm;grayCached=m.ram[gs.chrome_dirty]===0;}
 if(grayActive&&a===m.cpu.pc&&a===0&&(m.portF4&3)===3)grayDraw=m.tstates;
 if(printTrace&&a===m.cpu.pc&&[syms.application_return,0x80d3,0x7805,0x7bb8,0x7bad,0x81ad,0x38].includes(a)&&printCalls.length<80)printCalls.push([a,m.cpu.sp,m.cpu.b*256+m.cpu.c]);
 if(a===m.cpu.pc&&a===gs.gray_start&&m.ram[syms.available]===1){grayActive=true;grayWorkspace=m.ram.slice(0x6000,0x7800);grayRegs=regs.slice();graySelector=selector;entryZoom=m.ram[0xdfdb]|m.ram[0xdfdc]<<8;}
 if(grayActive&&a===m.cpu.pc&&[2,6].includes(m.portFF&7)&&a>=0x6000&&a<0x7800)throw Error('Executed code inside live DF2');
 if(grayActive&&a===m.cpu.pc&&a===gs.compiled_return){
  assert.deepEqual(Buffer.from(m.dock[7].subarray(0x0c00,0x0c00+graySource.length)),graySource,'PUSH output or DF2 backup overwrote viewer re-entry source');
  grayFrames++;if(ula)assert.equal(regs[64],m.ram[gs.hires]===3||m.ram[gs.hires]===1||!m.ram[gs.ula_ecm_cap]?0:1);
  if(desktop&&expectedFrame)for(let plane=0;plane<2;plane++)for(let y=24;y<184;y++){
   const at=((y&192)<<5)+((y&7)<<8)+((y&56)<<2);
   assert.deepEqual(Buffer.from(m.ram.subarray(0x4000+plane*8192+at,0x4020+plane*8192+at)),expectedFrame.subarray(plane*6144+at,plane*6144+at+32),'Bitmap/attribute delta history left stale display bytes');
  }
  assert.equal(m.ram[0xa9b5]|m.ram[0xa9b6]<<8,0xae35);verifyFooter();
  const header=Buffer.concat(Array.from({length:16},(_,y)=>Buffer.from(m.ram.slice(0x4000+((y&7)<<8)+((y&56)<<2),0x4000+((y&7)<<8)+((y&56)<<2)+32))));
  const headerKey=m.ram[gs.hires];if(headerSnapshots.has(headerKey))assert.deepEqual(header,headerSnapshots.get(headerKey),'Cached controls changed during camera movement');else headerSnapshots.set(headerKey,header);
  const group=m.ram[gs.hires]===3?'plain':m.ram[gs.hires]===1?'hires':m.ram[gs.ramp]?'color8':'gray4';
  grayTiming.push({group,style:m.ram[gs.style],smooth:!!(m.ram[gs.options]&64),cached_controls:grayCached,arm_cycles:arm-grayArm,z80_tstates:m.tstates-grayBegin-(idle-grayIdle),push_tstates:m.tstates-grayDraw});
  if(profile&&m.ram[gs.style]>=2&&!profileModels.has(group)){
   const data=Buffer.alloc(3964);data.set(m.ram.subarray(0xafdb,0xb6fb));data.set(m.ram.subarray(0xc017,0xc833),1824);data.set(m.ram.subarray(gs.parameters,gs.parameters+17),3900);
   const filename=`build/vu3d-profile-${group}.model`;if(!fs.existsSync(filename))fs.writeFileSync(filename,data);profileModels.add(group);
  }
  if(m.ram[gs.options]&128)aaFrames++;
  if(m.ram[gs.options]&64)smoothFrames++;
  if(m.ram[gs.hires]===3){
   plainFrames++;assert.equal(m.portFF&7,2);const ramp=m.ram[gs.ramp],tint=ramp===0?7:ramp===1?4:ramp===2?2:m.ram[gs.tint];
   for(let y=24;y<184;y++)for(let x=0;x<32;x++){const at=((y&192)<<5)+((y&7)<<8)+((y&56)<<2)+x;assert.equal(m.ram[0x6000+at],tint,'Plain ECM must use native ink with black paper and no FLASH/BRIGHT');}
   if(!desktop){const palette=Buffer.alloc(64);for(let i=0;i<64;i++){const c=i&7;palette[i]=(c&4?224:0)|(c&2?28:0)|(c&1?3:0);}fs.writeFileSync('build/vu3d-plain.ecm',Buffer.concat([palette,Buffer.from(m.ram.slice(0x4000,0x5800)),Buffer.from(m.ram.slice(0x6000,0x7800))]));}
  }else if(m.ram[gs.text_wide]){
   hiresFrames++;assert.equal(m.portFF,0x3e);if(ula)assert.equal(regs[64],0);
   let lit=0;for(let y=24;y<184;y++)for(let x=0;x<512;x++){
    const at=((y&192)<<5)+((y&7)<<8)+((y&56)<<2)+((x>>4));
    if(m.ram[0x4000+((x>>3)&1)*8192+at]&(128>>(x&7)))lit++;
   }assert(lit>100);
   const lines=['M:MAG R:RED N:NEAR F:FAR','5-8:TURN W:WIRE S:SHADE Q:BACK',`A:AA${m.ram[gs.options]&128?1:0} B:GOU${m.ram[gs.options]&64?1:0} C:RAMP V:VID I:TINT`].map(s=>s.padEnd(64));
   for(const [row,col,label] of [[0,51,'HIRES 512X192'],[1,38,'SHIFT:FINE Y:HIDDEN'],[2,38,'B:FLAT/GOURAUD'],[23,32,' 512X192 | 64COL TEXT | Q:BACK']]){
    assert(col+label.length<=64,'Text extends beyond the 64-column display');
    if(row<3)lines[row]=lines[row].slice(0,col)+label.padEnd(64-col);
    else lines[row]=' '.repeat(32)+label.padEnd(32);
   }
   for(const row of [0,1,2,23])for(let col=row===23?32:0;col<64;col++)for(let y=0;y<8;y++){
    const at=0x4000+((row&24)<<8)+((row&7)<<5)+y*256+(col>>1)+(col&1)*8192;
    const font=m.ram[0x5c36]|m.ram[0x5c37]<<8,src=(font+lines[row].charCodeAt(col)*8+y)&65535;
    assert.equal(m.ram[at],src<0x4000?m.homeRom[src]:m.ram[src],'64-column text glyph mismatch');
   }
   hiresTags++;
   if(!desktop)fs.writeFileSync('build/vu3d-hires.bin',Buffer.concat([Buffer.from(m.ram.slice(0x4000,0x5800)),Buffer.from(m.ram.slice(0x6000,0x7800))]));
  }else{
  assert.equal(m.portFF&7,2);assert.equal(regs[65],2);
  const ramp=m.ram[gs.ramp],levels=ramp?8:4;
  if(ramp){colorFrames++;for(let i=0;i<64;i++){
   const l=i&7,t=m.ram[gs.tint],v=ramp===1?l*32:ramp===2?l*4:((t&4?l:0)<<5)|((t&2?l:0)<<2)|(t&1?Math.floor((l*3+3)/7):0);
   assert.equal(regs[i],i===55?255:v);
  }}
  let used=0;for(let y=24;y<184;y++)for(let x=0;x<256;x++){
   const at=((y&192)<<5)+((y&7)<<8)+((y&56)<<2)+(x>>3),attribute=m.ram[0x6000+at];assert(!(attribute&0xc0));
   const c=m.ram[0x4000+at]&(128>>(x&7))?attribute&7:(attribute>>3)&7;assert(c<levels);used|=1<<c;
   if(m.ram[gs.style]===0&&(m.ram[gs.options]&128)&&c>0&&c<levels-1)aaIntermediate++;
  }
  for(let y=0;y<192;y++)if(y<24||y>=184)for(let x=0;x<256;x++){
   const at=((y&192)<<5)+((y&7)<<8)+((y&56)<<2)+(x>>3),a=m.ram[0x6000+at];
   const c=m.ram[0x4000+at]&(128>>(x&7))?a&7:(a>>3)&7;used|=1<<(!ramp&&c===7?3:c);
  }
  if(!ramp){grayColors|=used;assert(!(grayColors&~15));}
  if(!desktop)fs.writeFileSync(`build/vu3d-${['gray','green','red','custom'][ramp]}.ecm`,Buffer.concat([Buffer.from(regs.slice(0,64)),Buffer.from(m.ram.slice(0x4000,0x5800)),Buffer.from(m.ram.slice(0x6000,0x7800))]));
  if(!desktop&&!ramp){const kind=m.ram[gs.style]===0&&(m.ram[gs.options]&128)?'wire-aa':m.ram[gs.style]>=2&&(m.ram[gs.options]&64)?'smooth':null;
   if(kind)fs.writeFileSync(`build/vu3d-${kind}.ecm`,Buffer.concat([Buffer.from(regs.slice(0,64)),Buffer.from(m.ram.slice(0x4000,0x5800)),Buffer.from(m.ram.slice(0x6000,0x7800))]));
  }
  }
 }
 if(grayActive&&a===m.cpu.pc&&a===syms.gray_returned){
  grayWorkspace[syms.quality-0x6000]=m.ram[gs.options];
  if(grayWorkspace[syms.view_mode-0x6000]===9&&!(m.ram[gs.options]&64))grayWorkspace[syms.view_mode-0x6000]=2;
  assert.deepEqual(m.ram.slice(0x6000,0x7800),grayWorkspace,'DF2 backup did not restore bridge/BASIC/scanner');
  assert.deepEqual(regs,grayRegs,'ULA+ palette/mode not restored');assert.equal(selector,graySelector);assert.equal(m.portF4,0);assert.equal(m.portFF,0);
  grayExits++;grayActive=false;
 }
 if(!desktop&&!ula&&pendingShot&&a===m.cpu.pc&&(a===syms.camera_keys||a===0x8161)){
  if(!settledModes.has(pendingShot.mode)){fs.writeFileSync(`build/vu3d-live-mode-${pendingShot.mode}.ram`,m.ram);settledModes.add(pendingShot.mode);}pendingShot=null;
 }
 if(a===m.cpu.pc&&a===syms.accelerate&&(m.ram[0x8419]|m.ram[0x841a]<<8)===syms.wire){inBridge=true;idle=arm=drawCycles=0;begin=m.tstates;preserve=m.ram.slice();packetStart=packets;}
 if(a===m.cpu.pc&&a===0&&started&&renders>0&&(m.portF4&3)!==3)throw Error('Unexpected machine restart');
 if(a===m.cpu.pc&&a===syms.application_return&&guardRotation)throw Error('Rotation unexpectedly exited VU-3D');
 if(a===m.cpu.pc&&a===0&&inBridge&&(m.portF4&3)===3)drawStart=m.tstates;
 if(a===m.cpu.pc&&a===syms.compiled_return&&inBridge){
  drawCycles=m.tstates-drawStart;renders++;
  for(let y=0;y<192;y++)if(y<24||y>=184){const at=0x4000+((y&192)<<5)+((y&7)<<8)+((y&56)<<2);assert.deepEqual(m.ram.slice(at,at+32),preserve.subarray(at,at+32),'screen chrome changed');}
  assert.deepEqual(m.ram.slice(0x5800,0x6200),preserve.subarray(0x5800,0x6200),'attributes or BASIC stack changed');
  assert.deepEqual(m.ram.slice(0x69c0,0x6a38),preserve.subarray(0x69c0,0x6a38),'keyboard scanner changed');
  assert.deepEqual(m.ram.slice(0x7800,0x8400),preserve.subarray(0x7800,0x8400),'application code changed');
  const z80=m.tstates-begin-idle,ms=z80/3528+arm/(cpuFast?300000:150000);
  timing.push({render:renders,mode:m.ram[syms.render_mode],arm_cycles:arm,z80_tstates:z80,push_tstates:drawCycles,input_calls:packets-packetStart,modeled_ms:ms});
  pendingShot={mode:m.ram[syms.render_mode]};
  if(!desktop&&!ula&&(renders<=5||!timing.slice(0,-1).some(t=>t.mode===m.ram[syms.render_mode])))fs.writeFileSync(`build/vu3d-accel-${renders}.ram`,m.ram);inBridge=false;
  if(!stress||renders<=5)console.log('Accelerated render',timing.at(-1));
 }
 return read(a);
};
m.bus.write=(a,v)=>{
 if(hdmi===2&&regs[0x52]>=1&&regs[0x52]<=6&&a>=(regs[0x53]<<8)&&a<(regs[0x53]<<8)+16384&&!(m.portF4&(1<<(a>>13))))pages[regs[0x51]&1][(regs[0x52]-1)*16384+a-(regs[0x53]<<8)]=v;
 if(formattingFooter&&a>=0x4000&&a<0x5800)throw Error('Footer formatter wrote an intermediate glyph to the visible bitmap');
 write(a,v);
 if((m.portF4&0x20)&&a===0xb1ff&&Buffer.from(m.dock[5].subarray(0x11f8,0x1200)).toString()==='MBSTART!'){
  started=true;set(0xb100,0xc7);set(0xb101,1);set(0xb102,0);set(0xb103,0);set(0xb104,0);set(0xb107,cpuFast?223:31);set(0xb111,0);
 }
 if(started&&(m.portF4&0x20)&&a===0xb111){
  const cmd=get(0xb110);
  if(desktop&&failGray&&grayActive&&cmd===3&&!injectedGrayFailure){injectedGrayFailure=true;set(0xb104,v);set(0xb103,6);set(0xb102,3);return;}
  if(desktop&&cmd!==3){
   if(cmd===12){for(let i=0;i<64;i++)packet[i]=get(0xb180+i);}
   if(cmd===11&&get(0xb118)===3){if(rejectRaw){set(0xb104,v);set(0xb103,6);set(0xb102,3);return;}set(0xb11b,1);}
   if(cmd===13){if(packet[1]===4){const at=packet[2]|packet[3]<<8,n=packet[4];assert(at+n<=chrome.length);chrome.set(packet.subarray(5,5+n),at);}if(packet[1]===1){const at=packet[2]|packet[3]<<8,n=packet[4];assert(at+n<=model.length&&n<=59);model.set(packet.subarray(5,5+n),at);}packets++;set(0xb105,1);}
   set(0xb104,v);set(0xb103,0);set(0xb102,cmd===13?2:0);
  }else{pending={cmd,at:m.tstates,request:v};m.cpu.halted=true;}
 }
};
async function frames(n){for(let i=0;i<n;i++){
 api.runFrame(m);
 if(pending){let p=pending;pending=null;idle+=m.tstates-p.at;m.cpu.halted=false;
  const image=Buffer.alloc(65536,255);for(let j=0;j<8;j++)if(m.dock[j])image.set(m.dock[j],j*8192);
  worker.stdin.write(desktop?Buffer.concat([model,packet,chrome,image]):image);let b=await response();if(!desktop)arm+=Number(b.readBigUInt64LE(65536));else {expectedFrame=Buffer.from(b.subarray(65536,65536+12288));lastDirectImage=Buffer.from(b.subarray(65536+12288));}
  for(let j=0;j<8;j++)if(m.dock[j])m.dock[j].set(b.subarray(j*8192,(j+1)*8192));
  if(desktop){set(0xb104,p.request);set(0xb103,0);set(0xb102,2);}
  assert.equal(get(0xb103),0,`command ${p.cmd} error ${get(0xb103)}`);
  if(p.cmd===13)packets++;
 }
}}
const matrix=[' ZXCV','ASDFG','QWERT','12345','09876','POIUY','\rLKJH','  MNB'];
async function key(k){let r=matrix.findIndex(s=>s.includes(k)),b=matrix[r].indexOf(k);keys[r]&=~(1<<b);await frames(12);keys.fill(255);await frames(380);}
async function verifyGouraudSelection(){
 const modelBefore=Buffer.concat([Buffer.from(m.ram.slice(0xafdb,0xb6fb)),Buffer.from(m.ram.slice(0xc017,0xc833))]);
 await key('V');assert.equal(m.ram[syms.view_mode],9);assert(m.ram[syms.quality]&64);
 const font=m.ram[0x5c36]|m.ram[0x5c37]<<8;
 for(let col=0;col<7;col++)for(let row=0;row<8;row++){
  const at=(font+'GOURAUD'.charCodeAt(col)*8+row)&65535;
  assert.equal(m.ram[0x4040+row*256+col],at<0x4000?m.homeRom[at]:m.ram[at],'Gouraud caption not visible');
 }
 const before=renders;await key('8');assert(renders>before);assert(timing.slice(before).every(x=>x.mode===9));
 if(colour)await originalColour();
 assert.deepEqual(Buffer.concat([Buffer.from(m.ram.slice(0xafdb,0xb6fb)),Buffer.from(m.ram.slice(0xc017,0xc833))]),modelBefore);
 await key('T');assert.equal(m.ram[syms.view_mode],2);assert.equal(m.ram[syms.quality]&64,0);
 const reason=!ula?'normal':unknownMode?'unknown':noEcm?'rejected':'ecm';
 fs.writeFileSync(`build/vu3d-gouraud-${reason}.json`,JSON.stringify({backend:desktop?'native C + real Z80':'actual ARM + real Z80',direct_v_selection:true,gouraud_caption:true,live_rotation:true,t_restores_flat:true,original_colour_preserved:colour,model_preserved:true},null,2));
}
async function verifyMonochromeFallback(){
 await verifyGouraudSelection();
 const geometry=Buffer.concat([Buffer.from(m.ram.slice(0xafdb,0xb6fb)),Buffer.from(m.ram.slice(0xc017,0xc833))]);
 for(const k of 'TTT')await key(k);assert.equal(m.ram[syms.view_mode],9);
 const before=renders;await key('G');assert(grayActive);assert.equal(m.ram[gs.hires],3);await key('8');await key('Q');
 assert(renders>before);assert.equal(m.ram[syms.view_mode],9);assert.equal(m.ram[syms.picture_active],1);
 assert.equal(m.portFF,0);assert.equal(m.portF4,0);if(!ula)assert.equal(nativeRegisterWrites,0);
 assert.deepEqual(Buffer.concat([Buffer.from(m.ram.slice(0xafdb,0xb6fb)),Buffer.from(m.ram.slice(0xc017,0xc833))]),geometry);
 assert(timing.slice(before).every(x=>x.mode===9),'Fallback lost Gouraud while rotating');
 const reason=!ula?'absent':unknownMode?'unknown':'rejected';
 fs.writeFileSync(`build/vu3d-fallback-${reason}.json`,JSON.stringify({backend:desktop?'native C + real Z80':'actual ARM + real Z80',reason,gouraud:true,normal_256_display:true,unsupported_video_writes:0,model_preserved:true,live_rotation:true},null,2));
 console.log('No compatible ULA+ ECM: normal-display Gouraud, unchanged model and live rotation: PASS');
 await key('S');await key('A');await key('L');if(grayActive)await key('Q');assert.equal(m.ram[syms.view_mode],2);
}
async function originalColour(){
  // Original Colour, not the separate ECM ramp shortcut. One held digit must
  // answer exactly one prompt, leaving the remaining settings unchanged.
  const selected=m.ram[syms.view_mode];await key('C');const previous=m.ram.slice(0xafc3,0xafc8);
  const modelBefore=m.ram.slice(0xafdb,0xc833);
  await key('2');assert.equal(m.ram[0xafc3],2);
  assert.deepEqual(m.ram.slice(0xafc4,0xafc8),previous.slice(1),'One border press answered later colour prompts');
  for(const k of '1706')await key(k);
  assert.deepEqual([...m.ram.slice(0xafc3,0xafc8)],[2,1,7,0,6]);
  assert.deepEqual(m.ram.slice(0xafdb,0xc833),modelBefore,'Colour changed the model');
  assert.equal(m.border,2);
  await key('8');assert.equal(m.ram[syms.view_mode],selected);assert.equal(m.ram[syms.picture_active],1);
  assert.equal(m.ram[0x5860]&63,6,'Screen ink/paper ignored the selected values');
  assert(m.ram.slice(0x4060,0x5800).some(v=>v),'Colour blanked the object');
  fs.writeFileSync('build/vu3d-colour.ram',m.ram);
  fs.writeFileSync('build/vu3d-colour-report.json',JSON.stringify({backend:desktop?'native C + real Z80':'actual ARM + real Z80',separate_prompts:true,settings:[...m.ram.slice(0xafc3,0xafc8)],model_preserved:true,shaded_rotation:true},null,2));
  console.log('Original Colour: separate border/banner/screen prompts, model and shaded rotation preserved: PASS');
 }
try{
 await frames(1000);
 assert.equal(m.ram[0x8418],0xcd);assert.equal(m.ram[0x8419]|m.ram[0x841a]<<8,syms.wire);
 assert.equal(m.ram[0x818e],4);assert.equal(m.ram[0x8189],1);
 if(process.argv.includes('--modes-only')){
  for(const k of '2X6PSAR')await key(k);
  assert(grayActive);const initial=ula&&!noEcm?0:3;assert.equal(m.ram[gs.hires],initial);
  const cycle=initial===0?(hdmi?[1,2,3,0]:[1,3,0]):[1,3];
  const visited=[initial];for(const mode of cycle){await key('V');assert.equal(m.ram[gs.hires],mode);visited.push(mode);}
  for(let i=0;m.ram[gs.hires]!==3&&i<4;i++)await key('V');assert.equal(m.ram[gs.hires],3);
  await key('C');await key('C');assert.equal(m.ram[gs.ramp],2);assert.equal(m.ram[gs.hires],3);
  await key('B');const before=grayFrames,angle=()=>m.ram[0xdfe4]|m.ram[0xdfe7]<<8,start=angle();
  keys[4]&=~4;await frames(120);keys.fill(255);await frames(380);assert(grayFrames>before+2);assert.equal((angle()-start+1020)%1020,(grayFrames-before)*12%1020);
  const zoom=m.ram[0xdfdb]|m.ram[0xdfdc]<<8;keys[7]&=~4;await frames(120);keys.fill(255);await frames(380);assert.equal(m.ram[0xdfdb]|m.ram[0xdfdc]<<8,zoom+4);
  await key('Q');assert(!grayActive);assert.deepEqual(regs,initialRegs);if(!ula)assert.equal(nativeRegisterWrites,0);
  await key('G');assert(grayActive);await key('Q');assert(!grayActive);
  const name=ula?(hdmi?'hdmi':'ula'):'native';const report={backend:desktop?'native C + real Z80':'actual ARM + real Z80',visited,plainFrames,plain_ecm_red_ink:true,continuous_rotation:true,debounced_camera:true,exact_restoration:true,nativeRegisterWrites};
  fs.writeFileSync('build/vu3d-v14-'+name+'.json',JSON.stringify(report,null,2));console.log('Plain ECM / ECM ULA+ / highres / Mode 9 cycle, camera controls and restoration: PASS',report);worker.stdin.end();process.exit(0);
 }
 if(ula){
  assert.equal(m.ram[syms.gray_supported],1);assert.deepEqual(regs,initialRegs,'Detection changed ULA+ registers');assert.equal(selector,17);
  for(const k of (failGray||noEcm?'2X6PSAL':'2X6PSAR'))await key(k);
  if(noEcm||failGray){
   if(noEcm){assert(grayActive);assert.equal(m.ram[gs.hires],3);await key('8');await key('Q');await verifyMonochromeFallback();}
   else {assert.equal(grayFrames,0);assert(grayExits>0);assert.equal(m.portFF,0);}
   if(failGray){assert(injectedGrayFailure);await key('G');assert(grayActive);await key('8');await key('Q');assert(!grayActive);assert(grayExits>=2);}
  }
  else{
   if(rejectMode9||rejectRaw){
    await key('H');await key('V');assert(grayActive);assert.equal(m.ram[gs.hires],0);assert.equal(regs[65],2);assert.equal(m.ram[gs.m9_cap],0);
    await key('8');assert(grayActive);await key('Q');assert(!grayActive);assert.deepEqual(regs,initialRegs);assert.equal(selector,17);
    fs.writeFileSync('build/vu3d-mode9-fallback-'+(rejectRaw?'runtime':'video')+'.json',JSON.stringify({backend:'native C + real Z80',unsupported_mode9_falls_back_to_ecm:true,live_rotation:true,workspace_restored:true,video_registers_restored:true},null,2));
    console.log('Unsupported Mode 9/runtime: ECM fallback, rotation and exact restoration PASS');worker.stdin.end();process.exit(0);
   }
   // Held Right selected lighting, but must not reduce zoom or delay drawing.
   assert.equal(m.ram[0xdfdb]|m.ram[0xdfdc]<<8,entryZoom);
   assert(grayActive&&grayFrames>0);let before=grayFrames;await key('8');assert(grayFrames>before);assert(grayActive);
   const angle=()=>m.ram[0xdfe4]|m.ram[0xdfe7]<<8;
   let angleBefore=angle(),framesBefore=grayFrames;await key('8');assert.equal((angle()-angleBefore+1020)%1020,(grayFrames-framesBefore)*12%1020);
   keys[0]&=~1;await frames(3);angleBefore=angle();framesBefore=grayFrames;await key('8');assert.equal((angle()-angleBefore+1020)%1020,(grayFrames-framesBefore)*3%1020);
   await key('W');assert.equal(m.ram[gs.style],0);await key('A');assert(m.ram[gs.options]&128);await key('8');assert(aaIntermediate>10);
   await key('Y');assert.equal(m.ram[gs.style],1);await key('S');assert.equal(m.ram[gs.style],2);
   await key('B');assert(m.ram[gs.options]&64);await key('8');assert(smoothFrames>0);
   const word=a=>m.ram[a]|m.ram[a+1]<<8;
   let zoom=word(0xdfdb);await key('M');assert.equal(word(0xdfdb),zoom+4);zoom=word(0xdfdb);await key('R');assert.equal(word(0xdfdb),zoom-4);
   const heldZoom=word(0xdfdb);keys[7]&=~4;await frames(180);keys.fill(255);await frames(380);assert.equal(word(0xdfdb),heldZoom+4,'Held magnify must produce one fixed step');
   let distance=word(0xdfd6);await key('F');assert.equal(word(0xdfd6),distance+4);distance=word(0xdfd6);await key('N');assert.equal(word(0xdfd6),distance-4);
   await key('C');assert.equal(m.ram[gs.ramp],1);await key('8');
   if(stress){const count=grayFrames;keys[4]&=~4;guardRotation=true;await frames(120);keys.fill(255);guardRotation=false;await frames(12);assert(grayActive&&grayFrames>count+10);}
   await key('C');assert.equal(m.ram[gs.ramp],2);await key('5');
   await key('I');await key('Q');assert(grayActive);assert.equal(m.ram[gs.ramp],2);
   if(allTints){for(let tint=0;tint<8;tint++){await key('I');await key(String(tint));assert.equal(m.ram[gs.ramp],3);assert.equal(m.ram[gs.tint],tint);}assert(grayActive);}
   await key('I');await key('5');assert.equal(m.ram[gs.ramp],3);assert.equal(m.ram[gs.tint],5);await key('8');
   await key('H');assert.equal(m.portFF,0x3e);if(ula)assert.equal(regs[64],0);
   if(stress&&!rejectHires){const count=grayFrames;keys[4]&=~4;guardRotation=true;await frames(120);keys.fill(255);guardRotation=false;await frames(12);assert(grayActive&&grayFrames>count+10);}
   if(!rejectHires){assert(hiresFrames>0);await key('8');await key('M');await key('H');assert.equal(regs[65],2);await key('H');}
   if(hdmi&&!rejectHires){
    // H left us in native highres. V advances to Mode 9, B still shades.
    assert.equal(m.ram[gs.hires],1);await key('V');assert.equal(m.ram[gs.hires],2);assert.equal(regs[65],9);
    assert(mode9Frames>0);const old=mode9Frames,angleStart=angle();keys[4]&=~4;await frames(120);keys.fill(255);await frames(380);
    assert(mode9Frames>old+2,'Held rotation must update Mode 9 continuously');
    assert.equal((angle()-angleStart+1020)%1020,(mode9Frames-old)*12%1020);
    await key('C');await key('C');await key('C');assert.equal(m.ram[gs.ramp],2);assert.equal(m.ram[gs.hires],2,'Colour selection must stay in Mode 9');
    await key('I');await key('Q');assert.equal(m.ram[gs.hires],2);
    await key('B');await key('B');await key('5');
    fs.writeFileSync('build/vu3d-mode9-'+(hdmi===2?'window':'ports')+'.grb',pages[regs[0x50]&1]);
    await key('V');assert.equal(m.ram[gs.hires],3);assert.equal(regs[64],0);await key('V');assert.equal(m.ram[gs.hires],0);assert.equal(regs[65],2);await key('H');
   }
   await key('C');assert.equal(m.ram[gs.ramp],0);assert.equal(m.portFF&7,2);
   if(!rejectHires)await key('H');
   await key('Q');assert(!grayActive);assert(grayExits>0);assert.equal(m.ram[syms.picture_active],1);
   await key('G');assert(grayActive);await key('5');await key('Q');assert(!grayActive);assert(grayExits>=2);assert.equal(grayColors,15);
   await verifyGouraudSelection();await key('V');await key('G');assert(grayActive);assert(m.ram[gs.options]&64);
   await key('B');assert.equal(m.ram[gs.options]&64,0);await key('Q');assert.equal(m.ram[syms.view_mode],2);assert.equal(m.ram[syms.quality]&64,0);
   if(colour){await originalColour();await key('G');assert(grayActive);await key('Q');assert(!grayActive);}
  }
  assert.deepEqual(regs,initialRegs);assert.equal(m.ram[syms.available],1);
  if(profile)fs.writeFileSync('build/vu3d-view-profile.json',JSON.stringify(grayTiming,null,2));
  const report={backend:desktop?'native C + real Z80':'actual ARM + real Z80',initialEnable:initialRegs[64],grayFrames,hiresFrames,hiresTags,colorFrames,aaFrames,smoothFrames,aaIntermediate,grayExits,grayColors,allTints,noEcm,failGray,rejectHires,mode9Frames,cpuFast,hdmi,footerFormattingPasses,verifiedFooters,visible_intermediate_glyph_writes:0,right_light_preserves_zoom:true,workspace_restored_except_quality_preference:true,palette_restored:true,selector_restored:true};
  fs.writeFileSync(hdmi?'build/vu3d-mode9-'+(hdmi===2?'window':'ports')+'.json':cpuFast?'build/vu3d-current-runtime.json':allTints?'build/vu3d-all-tints.json':rejectHires?'build/vu3d-hires-rejected.json':unknownMode?'build/vu3d-gray-unknown-mode.json':noEcm?'build/vu3d-gray-rejected-mode.json':failGray?'build/vu3d-gray-failed-request.json':desktop?'build/vu3d-gray-desktop.json':'build/vu3d-gray-report.json',JSON.stringify(report,null,2));
  console.log('Detected ULA+, live ECM four grays, rotation/re-entry and exact workspace/palette/mode restore: PASS');
 }else{
 assert.equal(m.ram[syms.gray_supported],0);
 for(const k of '2X6PSALG')await key(k);
 if(grayActive){assert.equal(m.ram[gs.hires],3);await key('Q');}
 // The requested workflow: choose shaded mode, then rotate immediately in
 // Picture, without Q/back or a subsequent style switch.
 assert.equal(m.ram[syms.view_mode],2);assert.equal(m.ram[syms.picture_active],1);
 let directStart=renders;await key('8');
 assert(renders>directStart);assert(timing.slice(directStart).every(t=>t.mode===2));
 assert.equal(m.ram[syms.picture_active],1,'Immediate shaded rotation left Picture');
 console.log('Select shading -> rotate directly -> remain shaded in Picture: PASS');
 await key('A');assert.equal(m.ram[syms.quality],128);await key('A');assert.equal(m.ram[syms.quality],0);
 await verifyMonochromeFallback();
 if(colour)await originalColour();
 if(printing){
  const before=m.ram.slice(0xafdb,0xc833);printTrace=true;await key('P');
  fs.writeFileSync('build/vu3d-print-debug.json',JSON.stringify({f4:m.portF4,ff:m.portFF,rom38:m.homeRom[56],cpu:m.cpu,picture:m.ram[syms.picture_active],available:m.ram[syms.available],printPorts,printCalls},null,2));
  fs.writeFileSync('build/vu3d-print-debug.ram',m.ram);
  assert.equal(m.ram[syms.picture_active],1,'Print left Picture');
  assert.deepEqual(m.ram.slice(0xafdb,0xc833),before,'Print changed the model');
  const count=renders;await key('8');assert(renders>count,'Print did not return to live view');
  assert(printPorts.some(([,p])=>(p&255)===0xfb));assert(!printCalls.some(([pc])=>pc===syms.application_return));
  printTrace=false;
  fs.writeFileSync('build/vu3d-print-report.json',JSON.stringify({backend:desktop?'native C + real Z80':'actual ARM + real Z80',printer_absent:true,picture_return:true,model_preserved:true,live_rotation:true,basic_exit:false},null,2));
 }
 for(const k of 'Q5PH')await key(k);
 if(!stress){for(const k of 'T5T8T7T8W6')await key(k);}
 if(stress){
  async function hold(k,n){let r=matrix.findIndex(s=>s.includes(k)),b=matrix[r].indexOf(k);keys[r]&=~(1<<b);guardRotation=true;await frames(n);keys.fill(255);guardRotation=false;await frames(12);}
  for(const modeKey of 'TTTTWHT'){
   await key(modeKey);const selected=m.ram[syms.view_mode],before=renders;
   for(const k of '5867')await hold(k,45);
   assert(renders>before+4,'Held rotation did not redraw repeatedly');
   assert.equal(m.ram[syms.view_mode],selected,'Rotation lost selected rendering mode');
   assert.equal(m.ram[syms.picture_active],1,'Rotation left Picture mode');
   assert(timing.slice(before).every(t=>t.input_calls<=3),'Held rotation re-uploaded unchanged geometry');
  }
  const angle=()=>m.ram[0xdfe4]|m.ram[0xdfe7]<<8;
  let startAngle=angle(),startRender=renders;keys[0]&=~1;
  await hold('5',24);
  assert.equal((startAngle-angle()+1020)%1020,((renders-startRender)*3)%1020,'CAPS SHIFT fine rotation step');
  startAngle=angle();startRender=renders;
  await hold('8',24);
  assert.equal((angle()-startAngle+1020)%1020,((renders-startRender)*12)%1020,'Normal rotation step');
  console.log('Sustained rotation/texture switching renders:',renders);
 }
 await frames(600);
 }
 assert(renders>=3,`Only ${renders} native renders`);assert(packets>=2*renders);
 assert(timing.slice(1).some(t=>t.input_calls===2),'Camera did not use the model cache');
 assert.equal(portReadbacks,0,'Bridge depended on SCLD port readback');
 if(!ula)assert(timing.some(t=>t.mode===1),'hidden-line path was not exercised');
 assert.equal(m.ram[syms.available],1);assert.equal(m.portF4,0);assert.equal(m.portFF,0);
 assert(m.cpu.pc>=0x7800||m.cpu.pc>=0x69c0&&m.cpu.pc<0x6a40||m.cpu.pc>=0x6200&&m.cpu.pc<0x67c0||m.cpu.pc>=0x6800&&m.cpu.pc<0x68f0);
 if(!ula)fs.writeFileSync(desktop?'build/vu3d-desktop-stress.json':'build/vu3d-accel-timing.json',JSON.stringify(timing,null,2));
 if(!desktop&&!ula)fs.writeFileSync('build/vu3d-accel-settled.ram',m.ram);
 // Isolate the BASIC USR gateway boundary: stock bytes must be restored
 // before SAVE and installed again before resuming a freshly loaded file.
 const {runZ80}=await import(pathToFileURL(path.join(ts,'z80.js')));
 const savedCpu={...m.cpu};m.cpu.pc=syms.application_return;m.cpu.sp=0x67e0;m.cpu.b=0x12;m.cpu.c=0x34;
 m.ram[0x67e0]=0;m.ram[0x67e1]=0x7b;
 for(let i=0;i<3000&&m.cpu.pc!==0x7b00;i++)runZ80(m.cpu,m.bus,4,m);
 assert.equal(m.cpu.pc,0x7b00);assert.equal(m.cpu.b<<8|m.cpu.c,0x1234);
 assert.equal(Buffer.from(m.ram.slice(0x8418,0x841e)).toString('hex'),'cdc386cdab87');
 assert.equal(Buffer.from(m.ram.slice(0x9b36,0x9b39)).toString('hex'),'cd6c9b');
 assert.equal(Buffer.from(m.ram.slice(0x812a,0x812d)).toString('hex'),'2a17c0');
 assert.equal(Buffer.from(m.ram.slice(0x81ad,0x81b0)).toString('hex'),'3ae1df');
 assert.equal(Buffer.from(m.ram.slice(0x7fc4,0x7fc7)).toString('hex'),'cd6180');
 assert.equal(m.ram[0x818e],20);
 assert.equal(m.ram[0x8189],1);
 assert.equal(m.ram[0x837d]|m.ram[0x837e]<<8,0xade9);
 assert.equal(m.ram[0xa9b5]|m.ram[0xa9b6]<<8,0xae35);
 assert.equal(m.ram[0x7bb6]|m.ram[0x7bb7]<<8,0x80d3);
 assert.equal(m.ram[0x7bb9]|m.ram[0x7bba]<<8,0x7a0a);
 assert.equal(m.ram[0x8220]|m.ram[0x8221]<<8,0x81ad);
 m.cpu.pc=syms.application_entry;m.cpu.sp=0x67e0;
 for(let i=0;i<3000&&m.cpu.pc!==0x7805;i++)runZ80(m.cpu,m.bus,4,m);
 assert.equal(m.cpu.pc,0x7805);assert.equal(m.ram[0x8419]|m.ram[0x841a]<<8,syms.wire);
 assert.equal(m.ram[0x7fc5]|m.ram[0x7fc6]<<8,syms.number_key);
 assert.equal(m.ram[0x837d]|m.ram[0x837e]<<8,syms.rotation_fix);
 Object.assign(m.cpu,savedCpu);
 console.log('Original AROS boot, native model packets, actual ARM render, clipped PUSH, scanner/chrome/code and HOME mappings: PASS');
 console.log('BASIC file gateway removes hooks before SAVE, preserves result BC and reinstalls hooks before loaded-code entry: PASS');
}finally{worker.stdin.end();worker.kill();}
