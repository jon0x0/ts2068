// Real Z80 photo-ROM copy and all 256 bounded upload packets.
const fs=require('fs'),vm=require('vm'),assert=require('assert');
const ctx={};vm.runInNewContext(fs.readFileSync('../TSRun/z80.js','utf8').replace(/^export /gm,'')+'\nthis.api={createZ80,runZ80}',ctx);
const {createZ80,runZ80}=ctx.api,ram=new Uint8Array(65536),dock=new Uint8Array(65536),syms={};
for(const m of fs.readFileSync('build/fire-client.sym','utf8').matchAll(/(\w+)\s+EQU\s+0?([0-9A-F]+)H/g))syms[m[1]]=parseInt(m[2],16);
ram.set(fs.readFileSync('build/fire-client.bin'),0xc000);dock.set(fs.readFileSync('build/Fireplace Sim.dck').subarray(9),0x8000);
const asset=fs.readFileSync('modules/castle_photo.ecm'),uploaded=Buffer.alloc(12288);let hsr=0x30,packet=null,received=0,prepared=true,packets=0;
const bus={read:a=>hsr&(1<<(a>>13))?dock[a]:ram[a],write:(a,v)=>{
 if(hsr&(1<<(a>>13))){dock[a]=v;if(a===0xb111){
  const command=dock[0xb110];
  if(command===10){assert(prepared);prepared=false;}
  if(command===12)packet=Buffer.from(dock.slice(0xb180,0xb1c0));
  if(command===13){assert(!prepared);assert.equal(packet[1],0xf2);const off=packet.readUInt16LE(2);assert.equal(off,received);packet.copy(uploaded,off,8,56);received+=48;packets++;}
  if(command===3){assert.equal(received,12288);dock[0xb140+13]=0x6d;dock[0xb140+14]=0xb8;}
  if(command===9)prepared=true;
  dock[0xb102]=2;dock[0xb103]=0;dock[0xb104]=v;
 }}else ram[a]=v;
},ioRead:()=>255,ioWrite:(p,v)=>{if((p&255)===0xf4)hsr=v;}};
function run(name){const cpu=createZ80();cpu.pc=syms[name];cpu.sp=0xe800;ram[0xe800]=0;ram[0xe801]=0x7b;const clock={tstates:0,stepAdded:0};while(cpu.pc!==0x7b00&&clock.tstates<8000000)runZ80(cpu,bus,4,clock);assert.equal(cpu.pc,0x7b00,name+' return');}
run('fire_photo_load');assert.deepEqual(Buffer.from(ram.slice(0x8000,0xb000)),asset);
hsr=0x30;ram[syms.palette+13]=3;ram[syms.palette+14]=0xa5;dock[0xb107]=31;dock[0xb102]=2;dock[0xb112]=2;
run('fire_photo_sync');assert.equal(packets,256);assert.deepEqual(uploaded,asset);assert(prepared);assert.equal(hsr,0x30);assert.equal(packet[1],0);assert.equal(ram[syms.palette+13],0x6d);
assert.deepEqual(Buffer.from(ram.slice(0x8000,0xb000)),asset);
console.log('Full-resolution photo: exact DCK-to-HOME cache, 256 Z80 upload packets, palette refresh and pipeline restart PASS');
