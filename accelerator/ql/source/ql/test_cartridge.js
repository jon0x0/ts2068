/* Full Z80 cartridge against the actual relocated ARM module and firmware. */
const fs=require('fs'),path=require('path'),vm=require('vm'),assert=require('assert'),{spawn}=require('child_process');
const root=path.resolve(__dirname,'..'),crypto=require('crypto');
const resident=process.env.QL_AJ_SERVICE==='1';
const residentVideo=process.env.QL_AJ_VIDEO==='7'?7:2;
const storage=process.env.QL_STORAGE_TEST==='1';
const modulePush=process.env.QL_MODULE_TEST==='1';
const unified=process.env.QL_UNIFIED_TEST==='1',autoProfile=process.env.QL_AUTO_PROFILE||'none';
const views=process.env.QL_VIEW_TEST==='1';
const general=process.env.QL_GENERAL_TEST==='1';
const push=process.env.QL_PUSH_TEST==='1';
const dirty=process.env.QL_DIRTY_TEST==='1';
let outputDir=resident?(storage?'build/ajtaji/storage-'+autoProfile+(process.env.QL_TEST_FAST==='1'?'-fast':''):modulePush?'build/ajtaji/module-'+autoProfile:unified?'build/ajtaji/unified-'+autoProfile:views?(residentVideo===7?'build/ajtaji/views7':'build/ajtaji/views'):general?(residentVideo===7?'build/ajtaji/general7':'build/ajtaji/general'):push?(residentVideo===7?'build/ajtaji/push7':'build/ajtaji/push'):dirty?(residentVideo===7?'build/ajtaji/dirty7':'build/ajtaji/dirty'):(residentVideo===7?'build/ajtaji/resident7':'build/ajtaji/resident')):'build/ql-boot',stem=resident?(storage?'QL2068':modulePush?'QLMP':unified?'QLALL':views?(residentVideo===7?'QLVW7':'QLVW'):general?(residentVideo===7?'QLGP7':'QLGP'):push?(residentVideo===7?'QLAP7':'QLAP'):dirty?(residentVideo===7?'QLAD7':'QLAD'):(residentVideo===7?'QLAJ7':'QLAJ')):'QL2068';
const firmwarePrefix=process.env.QL_TEST_FIRMWARE|| (modulePush?'build/io-push-runtime/romemu':general?'build/ajtaji/general-runtime/romemu':push?'build/ajtaji/push-runtime/romemu':resident?'build/ajtaji/runtime/romemu':'build/runtime/romemu');
const timed68008=process.env.QL_TEST_BUS8==='1'||/bus8|fast-io|cpu-fast/.test(firmwarePrefix);
if(process.env.QL_PROFILE==='1')outputDir+='-profile';
if(process.env.QL_TEST_OUTPUT)outputDir=process.env.QL_TEST_OUTPUT;
fs.mkdirSync(path.join(root,outputDir),{recursive:true});
const cartridgeDir=process.env.QL_TEST_CARTRIDGE_DIR||(storage?'build/ajtaji/storage':modulePush?'build/ajtaji/module-push':unified?'build/ajtaji/unified':outputDir);
const clientPrefix=process.env.QL_TEST_CLIENT_PREFIX||(storage?'build/ajtaji/storage/client':modulePush?'build/ajtaji/module-push/client':unified?'build/ajtaji/unified/client':resident?outputDir+'/client':'build/ql-client');
const artifacts=[`${cartridgeDir}/${stem}.DCK`,`${cartridgeDir}/${stem}.APC`,firmwarePrefix+'.elf',clientPrefix+'.bin'];
function hashes(){return Object.fromEntries(artifacts.map(n=>[n,crypto.createHash('sha256').update(fs.readFileSync(path.join(root,n))).digest('hex')]))}
const tested_artifacts=hashes();
const videoMode=resident?residentVideo:JSON.parse(fs.readFileSync(path.join(root,'build/ql-boot/manifest.json'),'utf8')).video_mode;
const context={};vm.runInNewContext(fs.readFileSync(path.join(root,'third_party/z80/z80.js'),'utf8').replace(/^export /gm,'')+'\nthis.api={createZ80,runZ80}',context);
const {createZ80,runZ80}=context.api;
const symbols={};for(const m of fs.readFileSync(path.join(root,clientPrefix+'.sym'),'utf8').matchAll(/(\w+)\s+EQU\s+0?([0-9A-F]+)H/g))symbols[m[1]]=parseInt(m[2],16);
function linux(p){return '/mnt/'+p[0].toLowerCase()+p.slice(2).replace(/\\/g,'/');}
async function main(){
 const cart=fs.readFileSync(path.join(root,cartridgeDir,stem+'.DCK'));assert.equal(cart.length,65545);
 const dock=Buffer.from(cart.subarray(9)),ram=new Uint8Array(65536);
 let exe=path.join(root,'runtime/arm_runner/target/release/ql-runtime-runner');
 let args=[root,'--mailbox',path.join(root,cartridgeDir,stem+'.APC')],command=exe;
 const targetFirmware=path.join(root,firmwarePrefix);
 if(process.platform==='win32'){command='wsl';args=['--exec','env','QL_RUNTIME_HANDSHAKE=1','QL_RUNTIME_FIRMWARE='+linux(targetFirmware),linux(exe),linux(root),'--mailbox',linux(args[2])];}
 const log=fs.openSync(path.join(root,outputDir,'arm.log'),'w');
 const child=spawn(command,args,{env:{...process.env,QL_RUNTIME_HANDSHAKE:'1',QL_RUNTIME_FIRMWARE:targetFirmware},stdio:['pipe','pipe',log]});
 let pending=Buffer.alloc(0),waiter=null,dead=null,exchanges=0,frames=0,hsr=0x30,ff=0,request=false,held=[],cycles=0n,screenWrites=0;
 let phase='startup';const profile={arm:{},z80:{},commands:{},push_tstates:0,push_pages:0,push_code_bytes:0,presentations:0};
 child.stdout.on('data',chunk=>{pending=Buffer.concat([pending,chunk]);if(waiter){const f=waiter;waiter=null;f();}});
 child.on('error',e=>{dead=e;if(waiter){const f=waiter;waiter=null;f();}});
 child.on('exit',code=>{dead=Error('ARM worker exited '+code);if(waiter){const f=waiter;waiter=null;f();}});
 async function exchange(){
  const cmd=dock[0xb110],op=dock[0xb181];child.stdin.write(dock);
  while(pending.length<65544){if(dead)throw dead;await new Promise(resolve=>{waiter=resolve;});}
  const cost=Number(pending.readBigUInt64LE(65536));profile.arm[phase]=(profile.arm[phase]||0)+cost;
  const key=cmd+':'+(cmd===13?op:'-');profile.commands[key]=(profile.commands[key]||0)+cost;
  pending.copy(dock,0,0,65536);if(cmd===26){profile.push_pages++;profile.push_code_bytes+=dock.readUInt16LE(0xb13a);}
  cycles+=pending.readBigUInt64LE(65536);pending=pending.subarray(65544);request=false;exchanges++;
  assert.equal(dock[0xb103],0,'mailbox error at command '+cmd);
  if(exchanges%250===0)console.log('exchanges',exchanges,'frames',frames,'mode',ff,'state',ram[symbols.state]);
 }
 function snapshot(name){fs.writeFileSync(path.join(root,outputDir,name+'.bin'),Buffer.from(ram.slice(0x4000,0x7b00)));}
 // TS matrix row/bit. Hold each press for two complete rendering rounds.
 const sequence=[[[0,0],[3,1]],[],[[5,0]],[],[[2,3]],[],[[5,2]],[],[[7,3]],[],[[2,4]],[],[[7,0]],[],[[3,1]],[],[[7,1],[6,2]],[],[[3,1]],[],[[6,0]],[]];
 const pvRegs=new Uint8Array(256).fill(255),pvPages=[new Uint8Array(98304),new Uint8Array(98304)];let pvIndex=0,pvAddress=0,pvWrites=0,pvFlips=0;
 if(views&&residentVideo===7)for(const r of [0x40,0x41,0x43,0x50,0x51])pvRegs[r]=0;
 if(unified){if(autoProfile==='legacy')pvRegs[0x50]=pvRegs[0x51]=255;pvRegs[0x7f]=autoProfile==='modern'?0x47:autoProfile==='legacy'?0x46:255;}
 const ay=new Uint8Array(16).fill(255);let ayIndex=0;
 const bus={read:a=>hsr&(1<<(a>>13))?dock[a]:ram[a],write:(a,v)=>{if(hsr&(1<<(a>>13))){dock[a]=v;if(a===0xb111||a===0xb1ff)request=true;}else {ram[a]=v;if(ff===videoMode&&((a>=0x4000&&a<0x5b00)||(a>=0x6000&&a<0x7b00)))screenWrites++;}},
 ioRead:p=>{if((p&255)===0xf6)return ayIndex===14?255:ay[ayIndex];if(unified&&p===0xbf3b)return autoProfile==='none'?255:pvIndex;if(views&&p===0xff3b)return pvRegs[pvIndex];let value=255;for(const [row,bit] of held)if(!(p&(1<<(8+row))))value&=~(1<<bit);return value;},
 ioWrite:(p,v)=>{
  if((p&255)===0xf5)ayIndex=v&15;if((p&255)===0xf6)ay[ayIndex]=v;
  if(views){
   if(p===0xbf3b)pvIndex=v;
   if(p===0xff3b){pvRegs[pvIndex]=v;if(pvIndex===0x50)pvFlips++;}
   const low=p&255;
   if(low===0xe1)pvAddress=(pvAddress&0x3ff00)|v;
   if(low===0xe2)pvAddress=(pvAddress&0x300ff)|(v<<8);
   if(low===0xe3)pvAddress=(pvAddress&65535)|((v&3)<<16);
   if(low===0xe0){assert(pvAddress<98304);pvPages[pvRegs[0x51]][pvAddress++]=v;pvWrites++;}
  }
  if((p&255)===0xf4)hsr=v;if((p&255)===0xff)ff=v;}};
 const cpu=createZ80();cpu.pc=0x8008;cpu.sp=0xdff0;const clock={tstates:0,stepAdded:0};let lastPc=0;
 try{
  while(frames<100 && exchanges<20000){
   if(cpu.pc===symbols.main_loop)phase='input';
   if(cpu.pc===symbols.run_loop)phase='cpu';
   if(cpu.pc===symbols.view_render)phase='display';
   if(cpu.pc===symbols.view_present)profile.presentations++;
   const before=clock.tstates,generated=phase==='display'&&cpu.pc<0x4000;
   runZ80(cpu,bus,4,clock);
   const spent=clock.tstates-before;profile.z80[phase]=(profile.z80[phase]||0)+spent;
   if(generated)profile.push_tstates+=spent;
   if(request)await exchange();
   assert.notEqual(ram[symbols.state],2,'client failure');
   if(cpu.pc===symbols.main_loop && lastPc!==cpu.pc){
    frames++;if(frames===1&&process.env.QL_TEST_FAST==='1')ram[symbols.view_fast]=1;if(frames===25)snapshot('ARM-start');
    let at=Math.floor((frames-25)/(timed68008?1:2));if(timed68008&&at>=1)at=at<10?1:at-8;held=at>=0&&at<sequence.length?sequence[at]:[];
    if(views&&residentVideo===7&&frames>=72&&(!unified||autoProfile==='modern')){
     const keys={72:[7,2],76:[7,2],80:[7,2],84:[7,2],88:[0,4],90:[4,4],92:[4,2],94:[4,3],96:[3,4],98:[0,4]};
     if(unified){for(const k of Object.keys(keys))delete keys[k];Object.assign(keys,{72:[7,2],76:[7,2],80:[7,2],84:[7,2],86:[7,2],88:[7,2],90:[0,4],92:[4,2],94:[4,3],96:[3,4],98:[0,4]});}
     held=keys[frames]?[[0,0],[7,1],keys[frames]]:[];
    }
    if(unified&&frames===1)assert.equal(ram[symbols.view_backend],autoProfile==='none'?2:autoProfile==='modern'?9:7,'auto startup');
    if(unified&&autoProfile==='modern'&&frames===2)held=[[0,0],[7,1],[7,2]];
    if(unified&&autoProfile==='modern'&&frames===3)held=[];
    if(unified&&autoProfile==='modern'&&frames===4)held=[[0,0],[7,1],[7,2]];
    if(unified&&autoProfile==='modern'&&frames===5)held=[];
    if(frames===100){snapshot('ARM-basic');console.log('saved BASIC screen');}
    if(frames===99)snapshot('ARM-print');
   }
   lastPc=cpu.pc;
  }
  assert.equal(ff,unified&&autoProfile==='modern'?6:videoMode);assert.equal(frames,100);
  if(modulePush)assert(exchanges>(process.env.QL_TEST_FAST==='1'?7000:8000),'expected module page publications');
  const profileSnapshot=JSON.parse(JSON.stringify(profile));
  const totals={arm_cycles:String(cycles),z80_tstates:clock.tstates};
  if(push){dock[0xb118]=3;dock[0xb110]=11;dock[0xb111]=(dock[0xb111]+1)&255;await exchange();}
  dock.fill(0,0xb180,0xb1c0);dock[0xb181]=12;dock[0xb114]=64;dock[0xb115]=0;
  for(const cmd of [12,3]){dock[0xb110]=cmd;dock[0xb111]=(dock[0xb111]+1)&255;await exchange();}
  const seconds=dock.readUInt32LE(0x8044)+dock.readUInt32LE(0x8048)/7500000;
  const serial_seconds=Number(totals.arm_cycles)/150000000+totals.z80_tstates/3528000;
  const timing={guest_seconds:seconds,modeled_serial_seconds:serial_seconds,clock_equivalent_ratio:seconds/serial_seconds,method:timed68008?'Guest clocks including 68008/QL RAM bus waits / 7.5MHz versus modeled ARM/150MHz + Z80/3.528MHz; excludes physical cartridge-bus waits; not cycle-exact':'68000 guest clocks / 7.5MHz versus modeled ARM/150MHz + Z80/3.528MHz; excludes physical bus waits and 68008 bus timing',...totals};
  assert.deepEqual(hashes(),tested_artifacts);
  const display={screen_bytes_written:screenWrites,full_copy_bytes:(frames-1)*(videoMode===7?13824:12288)};
  if((dirty||push)&&!views){const base=fs.readFileSync(path.join(root,residentVideo===7?'build/ajtaji/resident7':'build/ajtaji/resident','ARM-print.bin'));assert.deepEqual(fs.readFileSync(path.join(root,outputDir,'ARM-print.bin')),base,'dirty transfers changed pixels');assert(screenWrites<display.full_copy_bytes/2);}
  if(views&&residentVideo===7&&(!unified||autoProfile==='modern')){assert(pvWrites>=98304);assert.equal(ram[symbols.view_backend],unified?9:7);assert.equal(ram[symbols.view_fit],3);assert.equal(ram[symbols.view_top],0);fs.writeFileSync(path.join(root,outputDir,'mode9-page.bin'),pvPages[pvRegs[0x50]]);}
  fs.writeFileSync(path.join(root,outputDir,'arm-results.json'),JSON.stringify({frames,exchanges,mode:ff,timing,display,profile:profileSnapshot,views,module_push:modulePush,auto_profile:unified?autoProfile:null,mode9_pixel_writes:pvWrites,mode9_page_flips:pvFlips,tested_artifacts},null,2)+'\n');
  console.log('PASS',frames,'frames',exchanges,'mailbox exchanges');
 }finally{child.stdin.destroy();child.kill();fs.closeSync(log);}
}
main().catch(e=>{console.error(e);process.exitCode=1;});
