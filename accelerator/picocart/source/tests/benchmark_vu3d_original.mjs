import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {pathToFileURL} from 'node:url';
const root=path.resolve('..','TSRun'),api=await import(pathToFileURL(path.join(root,'machine.js')));
const keys=new Uint8Array(8).fill(255),m=api.createMachine(keys,new Uint8Array([255,255]));
api.setHomeRom(m,new Uint8Array(fs.readFileSync(path.join(root,'roms/ts2068-0.rom'))));
api.setExRom(m,new Uint8Array(fs.readFileSync(path.join(root,'roms/ts2068-1.rom'))));
api.insertDock(m,new Uint8Array(fs.readFileSync('../cartridges/VU-3D.dck')));api.resetMachine(m);
let begin=null,kind=null,results=[];const read=m.bus.read;
m.bus.read=a=>{
 if(a===m.cpu.pc&&!(m.portF4&16)){
  if(a===0x8418){begin=m.tstates;kind='wire';}
  if(a===0x9b36){begin=m.tstates;kind='picture';}
  if(begin!==null&&(kind==='wire'&&a===0x8431||kind==='picture'&&(a===0x81f6||a===0x828b))){
   const tstates=m.tstates-begin;results.push({kind,tstates,ms:tstates/3528});
   fs.writeFileSync(`build/vu3d-original-${kind}.ram`,m.ram);console.log(results.at(-1));begin=null;
  }
 }
 return read(a);
};
const frames=n=>{for(let i=0;i<n;i++)api.runFrame(m);};
const matrix=[' ZXCV','ASDFG','QWERT','12345','09876','POIUY','\rLKJH','  MNB'];
function key(k){let r=matrix.findIndex(s=>s.includes(k)),b=matrix[r].indexOf(k);keys[r]&=~(1<<b);frames(12);keys.fill(255);frames(380);}
frames(1000);for(const k of '2X6PSALG')key(k);
for(let i=0;i<20000&&!results.some(x=>x.kind==='picture');i++)frames(1);
assert(results.some(x=>x.kind==='wire'));assert(results.some(x=>x.kind==='picture'));
fs.writeFileSync('build/vu3d-original-timing.json',JSON.stringify(results,null,2));
console.log('Original cartridge render checkpoints measured with the real TS2068 ROM: PASS');
