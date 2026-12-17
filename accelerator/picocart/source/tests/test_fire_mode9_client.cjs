// Actual mode detection, V selection, HOME photo cache, continuation protocol,
// background upload, generated drawing, and video-state restoration on a Z80.
const fs=require('fs'),vm=require('vm'),assert=require('assert');
const context={};vm.runInNewContext(fs.readFileSync('../TSRun/z80.js','utf8').replace(/^export /gm,'')+'\nthis.api={createZ80,runZ80}',context);
const {createZ80,runZ80}=context.api,sy={};
for(const m of fs.readFileSync('build/fire9-client.sym','utf8').matchAll(/(\w+)\s+EQU\s+0?([0-9A-F]+)H/g))sy[m[1]]=parseInt(m[2],16);
const asset=fs.readFileSync('modules/castle_photo.ecm'),client=fs.readFileSync('build/fire9-client.bin');
for(const cap of [0,1,2,3])for(const scene of cap?[0,1,2,3,4]:[0]){
 const mode=cap===3?1:cap,initial=cap===2?2:cap===3?1:0;
 const ram=new Uint8Array(65536),dock=new Uint8Array(65536),image=Buffer.alloc(98304,0x71),regs=new Uint8Array(256).fill(255);
 ram.set(client,0xc000);dock.set(fs.readFileSync('build/Fireplace Sim 256.dck').subarray(9),0);let hsr=0x30,selected=0,addr=0,vheld=false,next=0,pending=null;dock[0xb107]=2;
 regs[0x40]=0;regs[0x41]=0;
 if(cap){regs[0x50]=1;regs[0x51]=0;}
 if(cap===2){regs[0x52]=2;regs[0x53]=0x80;}
 if(cap===3)regs[0x54]=13;
 const saved=regs.slice();let packets=[],expected;
 if(cap){const fixture=fs.readFileSync(`build/fire9-${mode}-${scene}-0.bin`),count=fixture.readUInt16LE(4);let at=8;
  for(let n=0;n<count;n++){
   const p=Buffer.from(fixture.subarray(at,at+12288));at+=12288;const end=p.readUInt16LE(10);
   p.writeUInt16LE(sy.compiled_sp,end-5);p.writeUInt16LE(sy.compiled_sp+2,end-2);packets.push(p);
  }expected=fixture.subarray(at);dock.set(packets[0],0x8000);next=1;
 }
 const bus={read:a=>hsr&(1<<(a>>13))?dock[a]:ram[a],write:(a,value)=>{
  if(cap===2&&regs[0x52]&&regs[0x52]<7&&a>=(regs[0x53]<<8)&&a<(regs[0x53]<<8)+16384&&!(hsr&(1<<(a>>13))))image[(regs[0x52]-1)*16384+a-(regs[0x53]<<8)]=value;
  if(hsr&(1<<(a>>13))){dock[a]=value;if(a===0xb111){
   const command=dock[0xb110];
   if(command===12){assert.equal(dock[0xb181],0xf9);assert.equal(dock[0xb184],ram[sy.fire9_mode]);}
   if(command===3||command===9){assert.equal(dock[0xb185],1);assert(next<packets.length);if(command===9)pending=packets[next++];else dock.set(packets[next++],0x8000);}
   if(command===10){assert(pending);dock.set(pending,0x8000);pending=null;}
   // First SET_INPUT is acknowledged while the runtime is still IDLE.
   dock[0xb102]=command===12?0:2;dock[0xb103]=0;dock[0xb104]=value;
  }}else if(a>=0x4000)ram[a]=value;
 },ioRead:p=>p===0xff3b?regs[selected]:p===0xfefe?(vheld?0xef:0xff):255,ioWrite:(p,value)=>{
  if((p&255)===0xf4)hsr=value;
  else if(p===0xbf3b)selected=value;
  else if(p===0xff3b){if(selected<0x50||cap&&(selected<0x52||cap===2))regs[selected]=value;}
  else if((p&255)===0xe1)addr=(addr&0x3ff00)|value;
  else if((p&255)===0xe2)addr=(addr&0x300ff)|(value<<8);
  else if((p&255)===0xe3)addr=(addr&65535)|((value&3)<<16);
  else if((p&255)===0xe0){image[addr]=value;addr=(addr+1)%98304;}
 }};
 function run(label){const cpu=createZ80();cpu.pc=sy[label];cpu.sp=0xe800;ram[0xe800]=0;ram[0xe801]=0x7b;const clock={tstates:0,stepAdded:0};while(cpu.pc!==0x7b00&&clock.tstates<20000000)runZ80(cpu,bus,4,clock);assert.equal(cpu.pc,0x7b00,label+' returned');return clock.tstates;}
 run('fire9_init');run('fire_photo_load');assert.deepEqual(Buffer.from(ram.slice(0x8000,0xb000)),asset);
 run('fire_audio_init');assert.equal(ram[sy.fire9_cap],mode);assert.equal(ram[sy.fire9_mode],initial,'HDMI automatic default');assert(run('fire9_stage')<20000,'Startup SET_INPUT must accept IDLE without timeout');
 if(cap===2)assert.equal(regs[0x52],0,'Disabled previous window while owning video');
 run('fire9_inputs');if(!initial){vheld=true;run('fire9_inputs');}assert.equal(ram[sy.fire9_mode],mode);
 if(cap){
  for(const [i,v] of [[0,0],[6,0x6d],[7,0xb6],[8,0],[13,0x6d],[15,0xb6],[12,0xff]])ram[sy.palette+i]=v;
  run('fire9_copy');assert.equal(next,packets.length);assert.equal(hsr,0x30);assert.deepEqual(image,expected,`Client colour output cap=${cap} scene=${scene}`);
  assert.equal(regs[0x41],9);assert.equal(regs[0x40],1);assert.equal(regs[0x50],0);
 }
 if(initial){vheld=true;run('fire9_inputs');assert.equal(ram[sy.fire9_mode],0);vheld=false;run('fire9_inputs');vheld=true;run('fire9_inputs');assert.equal(ram[sy.fire9_mode],mode);}
 run('fire9_restore');for(const r of [0x40,0x41,0x50,0x51,...(cap===2?[0x52,0x53]:[])])assert.equal(regs[r],saved[r],'Restore '+r.toString(16));
}
console.log('Fire mode9 Z80 client: absent/VGA/HDMI-port/HDMI-window detection, automatic HDMI startup, V, photo cache, all scenes, chunk handshake, exact output and video restoration PASS');
