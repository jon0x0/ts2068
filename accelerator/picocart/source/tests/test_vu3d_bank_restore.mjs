// Isolate the original bridge fault: untrustworthy F4 readback must not become
// the mapping restored while code/stack are executing in HOME chunk 3.
import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {pathToFileURL} from 'node:url';
const {createZ80,runZ80}=await import(pathToFileURL(path.resolve('..','TSRun','z80.js')));
function check(prefix){
 const sym={};for(const x of fs.readFileSync(prefix+'.sym','utf8').matchAll(/(\w+)\s+EQU\s+0?([0-9A-F]+)H/g))sym[x[1]]=parseInt(x[2],16);
 const ram=new Uint8Array(fs.readFileSync('build/vu3d-original-wire.ram')),dock=new Uint8Array(65536).fill(255);
 ram.set(fs.readFileSync(prefix+'.bin'),0x6200);ram[sym.available]=1;
 if(sym.geometry_valid){ram[sym.geometry_valid]=1;ram[sym.cached_generation]=1;}
 dock[0xb105]=1;dock[0xb107]=31;
 const cpu=createZ80();cpu.pc=sym.accelerate;cpu.sp=0xaf80;ram[0xaf80]=0;ram[0xaf81]=0x7b;
 const clock={tstates:0,stepAdded:0};let f4=0,ff=0,bad=null,reads=0;
 const bus={read:a=>(f4&(1<<(a>>13)))?dock[a]:ram[a],write:(a,v)=>{
  if(f4&(1<<(a>>13))){dock[a]=v;if(a===0xb111){
   const cmd=dock[0xb110];if(cmd===3){dock.set([0xed,0x7b,sym.compiled_sp&255,sym.compiled_sp>>8,0xc3,(sym.compiled_sp+2)&255,(sym.compiled_sp+2)>>8],0);}
   dock[0xb102]=(cmd===3||cmd===13)?2:0;dock[0xb103]=0;dock[0xb104]=v;
  }}else ram[a]=v;
 },ioRead:p=>{if((p&255)===0xf4){reads++;return 8;}if((p&255)===0xff){reads++;return 0;}return 255;},
 ioWrite:(p,v)=>{if((p&255)===0xf4){f4=v;if(v&8)bad=v;}if((p&255)===0xff)ff=v;}};
 for(let i=0;i<300000&&cpu.pc!==0x7b00&&bad===null;i++)runZ80(cpu,bus,4,clock);
 return {bad,reads,pc:cpu.pc,sp:cpu.sp,f4,ff};
}
const old=check('build/vu3d-v01/bridge');assert.equal(old.bad,8,'Old banking fault was not reproduced');
const now=check('build/vu3d-bridge');assert.equal(now.bad,null);assert.equal(now.pc,0x7b00);assert.equal(now.sp,0xaf82);assert.equal(now.f4,0);assert.equal(now.ff,0);assert.equal(now.reads,0);
console.log('v0.1 bad bank restore reproduced; revised bridge ignores floating readback and returns with exact SP/HOME mapping: PASS');
