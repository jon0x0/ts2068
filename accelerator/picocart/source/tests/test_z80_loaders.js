const fs=require('fs'),vm=require('vm'),assert=require('assert'),path=require('path');
const source=fs.readFileSync(path.resolve('..','TSRun','z80.js'),'utf8').replace(/^export /gm,'');
const context={};vm.runInNewContext(source+'\nthis.api={createZ80,runZ80};',context);const api=context.api;
function symbols(file){const s={};for(const m of fs.readFileSync(file,'utf8').matchAll(/(\w+)\s+EQU\s+0?([0-9A-F]+)H/g))s[m[1]]=parseInt(m[2],16);return s;}
function execute(cpu,bus,until,budget=12000000){const clock={tstates:0,stepAdded:0};while(!until(cpu)&&clock.tstates<budget)api.runZ80(cpu,bus,4,clock);assert(until(cpu),'Z80 timeout at '+cpu.pc.toString(16));}
function uploader(target,length,absent=false,reject=false){
 const ram=new Uint8Array(65536),dock=new Uint8Array(65536);let hsr=2,ff=0,selected=0,state=0,enabled=false,staged=[],activation=0;
 const code=fs.readFileSync('build/upload-'+target+'.bin'),s=symbols('build/upload-'+target+'.sym');ram.set(code,0xc000);ram[s.module_length]=length&255;ram[s.module_length+1]=length>>8;
 const expected=Buffer.alloc(Math.min(length,16384));for(let i=0;i<expected.length;i++)expected[i]=(i*37+19)&255;ram.set(expected,0x8000);
 function command(c){if(c===1)staged=[];if(c===5){const n=dock[0xb114]|dock[0xb115]<<8;staged.push(...dock.slice(0x8000,0x8000+n));}if(c===2){activation++;state=reject?3:0;}else state=0;}
 const bus={read(a){return hsr&(1<<(a>>13))?dock[a]:ram[a];},write(a,v){
  if(!(hsr&(1<<(a>>13)))){ram[a]=v;return;}
  if(a<0xa000&&!enabled)return;dock[a]=v;
  if(a===0xb1ff&&!absent&&Buffer.from(dock.slice(0xb1f8,0xb200)).toString()==='MBSTART!'){enabled=true;dock[0xb100]=0xc7;dock[0xb101]=1;dock[0xb104]=dock[0xb111]=0;}
  if(a===0xb111&&enabled){command(dock[0xb110]);dock[0xb102]=state;dock[0xb104]=v;}
 },ioRead(p){if((p&255)===0xf4)return hsr;if((p&255)===0xff)return ff;if((p&255)===0xfc){if(absent)return 255;return selected===0x20?0xc7:selected===0x21?1:state;}return 255;},ioWrite(p,v){
  switch(p&255){case 0xf4:hsr=v;break;case 0xff:ff=v;break;case 0xfd:selected=v;break;case 0xfc:if(selected===0x22)command(v);else if(selected===0x24)staged.push(v);break;}
 }};
 const cpu=api.createZ80();cpu.pc=0xc000;cpu.sp=0xe800;ram[0xe800]=0;ram[0xe801]=0x70;
 execute(cpu,bus,c=>c.pc===0x7000);
 const result=cpu.b*256+cpu.c;
 assert.equal(result,length<1||length>16384?2:absent?1:reject?4:0);
 assert.equal(hsr,2);assert.equal(ff,0);assert.equal(cpu.sp,0xe802);
 if(result===0){assert.deepEqual(Buffer.from(staged),expected);assert.equal(activation,1);}
}
for(const target of ['megabank','picocart']){
 for(const n of [9,41,186,2048,2049,12288,16384])uploader(target,n);
 uploader(target,0);uploader(target,16385);uploader(target,41,true);uploader(target,41,false,true);
}
console.log('Actual Z80 uploaders: both transports, 16 KB payloads, page switching, errors and register restoration: PASS');
for(const stem of ['flight','picocart-client']){
 const ram=new Uint8Array(65536);ram.set(fs.readFileSync('build/'+stem+'.bin'),0xc000);const s=symbols('build/'+stem+'.sym');
 let latch=0,joy1=255,joy2=255,kempston=0;const regs=new Uint8Array(16).fill(0x55);regs[7]=255;
 const bus={read:a=>ram[a],write:(a,v)=>ram[a]=v,ioRead:p=>{
  if((p&255)===0xfe)return 255;if((p&255)===0x1f)return kempston;if((p&255)===0xf6){if(latch!==14)return regs[latch];assert.equal(regs[7]&64,0);return ((p&256)?joy1:255)&((p&512)?joy2:255);}return 255;
 },ioWrite:(p,v)=>{if((p&255)===0xf5)latch=v&15;else if((p&255)===0xf6)regs[latch]=v;}};
 function call(label){const cpu=api.createZ80();cpu.pc=s[label];cpu.sp=0xe800;ram[0xe800]=0;ram[0xe801]=0x70;execute(cpu,bus,c=>c.pc===0x7000);return cpu;}
 call('joystick_init');assert.equal(regs[7],191);
 for(const [contacts,expected] of [[255,0],[254,8],[253,4],[251,1],[247,2],[127,16],[122,25]]){
  joy1=contacts;joy2=255;assert.equal(call('controls').e,expected);
  joy1=255;joy2=contacts;assert.equal(call('controls').e,expected);
 }
 ram[s.joy_select]=1;joy1=255;joy2=254;assert.equal(call('controls').e,0);
 joy1=joy2=255;ram[s.use_kempston]=1;kempston=8;assert.equal(call('controls').e,8);kempston=4;assert.equal(call('controls').e,4);
 call('joystick_restore');assert.equal(regs[7],255);for(let i=0;i<16;i++)if(i!==7)assert.equal(regs[i],0x55);
}
console.log('Actual Z80 joystick routines: both native ports, aircraft pitch, fire, idle, selection and AY preservation: PASS');
const dck=fs.readFileSync('build/COPROC.DCK'),ram=new Uint8Array(65536),dock=new Uint8Array(65536);dock.set(dck.subarray(9),0x8000);let hsr=0x30,ff=0;
const bus={read:a=>hsr&(1<<(a>>13))?dock[a]:ram[a],write:(a,v)=>{if(!(hsr&(1<<(a>>13))))ram[a]=v;},ioRead:()=>255,ioWrite:(p,v)=>{if((p&255)===0xf4)hsr=v;if((p&255)===0xff)ff=v;}};
const cpu=api.createZ80();cpu.pc=dock[0x8002]|dock[0x8003]<<8;
const s=symbols('build/picocart-client.sym');execute(cpu,bus,c=>c.pc===s.cart_entry);
const resident=fs.readFileSync('build/picocart-client.bin');assert.deepEqual(Buffer.from(ram.slice(0xc000,0xc000+resident.length)),resident);
console.log('Menu cartridge Z80 bootstrap copies resident client to HOME and enters cart routine: PASS');
