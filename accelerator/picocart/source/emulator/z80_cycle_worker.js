// Persistent Z80 worker: executes the exact HOME copy routine and ARM-generated
// DOCK PUSH stream. Input: 64 KiB DOCK + expected 12 KiB ECM. Output: u64 Tstates.
const fs=require('fs'),vm=require('vm'),path=require('path'),assert=require('assert');
const root=path.resolve(__dirname,'..');
const tsrun=process.env.TSRUN_DIR||[path.join(root,'third_party/TSRun'),path.resolve(root,'..','TSRun')].find(p=>fs.existsSync(path.join(p,'z80.js')));
if(!tsrun)throw Error('TSRun missing: run python tools/setup_simulator.py');
const source=fs.readFileSync(path.join(tsrun,'z80.js'),'utf8').replace(/^export /gm,'');
const context={};vm.runInNewContext(source+'\nthis.api={createZ80,runZ80}',context);const {createZ80,runZ80}=context.api;
const symbols={};for(const m of fs.readFileSync(path.join(root,'build/picocart-client.sym'),'utf8').matchAll(/(\w+)\s+EQU\s+0?([0-9A-F]+)H/g))symbols[m[1]]=parseInt(m[2],16);
const ram=new Uint8Array(65536),dock=new Uint8Array(65536);ram.set(fs.readFileSync(path.join(root,'build/picocart-client.bin')),0xc000);let hsr=0x30;
const bus={read:a=>hsr&(1<<(a>>13))?dock[a]:ram[a],write:(a,v)=>{if(!(hsr&(1<<(a>>13))))ram[a]=v;},ioRead:()=>255,ioWrite:(p,v)=>{if((p&255)===0xf4)hsr=v;}};
let input=Buffer.alloc(0);process.stdin.on('data',chunk=>{
 input=Buffer.concat([input,chunk]);while(input.length>=77824){const packet=input.subarray(0,77824);input=input.subarray(77824);dock.set(packet.subarray(0,65536));dock[0xb107]=4;
  const cpu=createZ80();cpu.pc=symbols.copy_frame;cpu.sp=0xe800;ram[0xe800]=0;ram[0xe801]=0x7b;hsr=0x30;
  const clock={tstates:0,stepAdded:0};while(cpu.pc!==0x7b00&&clock.tstates<1000000)runZ80(cpu,bus,4,clock);
  assert.equal(cpu.pc,0x7b00,'Generated Z80 stream did not return');assert.equal(cpu.sp,0xe802);assert.equal(hsr,0x30);
  const expected=packet.subarray(65536);assert.deepEqual(Buffer.from(ram.slice(0x4000,0x5800)),expected.subarray(0,6144));assert.deepEqual(Buffer.from(ram.slice(0x6000,0x7800)),expected.subarray(6144));
  const result=Buffer.alloc(8);result.writeBigUInt64LE(BigInt(clock.tstates));process.stdout.write(result);
 }
});
