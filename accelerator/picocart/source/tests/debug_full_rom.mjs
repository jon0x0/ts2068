import fs from 'node:fs';
import path from 'node:path';
import {pathToFileURL} from 'node:url';
const base=path.resolve('..','TSRun');
const api=await import(pathToFileURL(path.join(base,'machine.js')));
const keys=new Uint8Array(8).fill(255),joy=new Uint8Array([255,255]);
const m=api.createMachine(keys,joy);
api.setHomeRom(m,new Uint8Array(fs.readFileSync(path.join(base,'roms/ts2068-0.rom'))));
api.setExRom(m,new Uint8Array(fs.readFileSync(path.join(base,'roms/ts2068-1.rom'))));
api.insertDock(m,new Uint8Array(fs.readFileSync('build/Terrain Flight Demo.dck')));api.resetMachine(m);
const symbols={};for(const match of fs.readFileSync('build/picocart-client.sym','utf8').matchAll(/(\w+)\s+EQU\s+0?([0-9A-F]+)H/g))symbols[match[1]]=parseInt(match[2],16);
const captured=fs.readFileSync('build/preview.ecm');
const frame=captured.subarray(64),palette=captured.subarray(0,64);
const get=a=>m.dock[a>>13][a&8191],set=(a,v)=>m.dock[a>>13][a&8191]=v;
let requests=0,complete=false,started=false;const seen=new Set();
const read=m.bus.read,write=m.bus.write;
m.bus.read=a=>{
 for(const label of ['cart_entry','prepare','start','module_loaded','frame_loop','read_time','failed','cart_error_wait'])if(a===symbols[label]&&m.cpu.pc===a&&!seen.has(label)){
  seen.add(label);console.log(label,'SP',m.cpu.sp.toString(16),'IY',((m.cpu.yh<<8)|m.cpu.yl).toString(16),'F4',m.portF4.toString(16),'FF',m.portFF.toString(16));
  if(label==='read_time'){
   const a=Buffer.from(m.ram.slice(0x4000,0x5800)),b=Buffer.from(m.ram.slice(0x6000,0x7800));
   console.log('DISPLAY MATCH',a.equals(frame.subarray(0,6144)),b.equals(frame.subarray(6144)),'requests',requests);complete=true;
   fs.writeFileSync('build/fullrom-screen.bin',Buffer.concat([a,b]));
  }
 }
 return read(a);
};
m.bus.write=(a,v)=>{
 write(a,v);
 if((m.portF4&0x20)&&!(m.portFF&128)&&a===0xb1ff&&Buffer.from(m.dock[5].slice(0x11f8,0x1200)).toString()==='MBSTART!'){
  started=true;m.dockRam[4]=true;for(let i=0;i<128;i++)set(0xb100+i,0);set(0xb100,0xc7);set(0xb101,1);
 }
 if(started&&(m.portF4&0x20)&&!(m.portFF&128)&&a===0xb111){
  const cmd=get(0xb110);requests++;
  if(cmd===3){for(let i=0;i<12288;i++)set(0x8000+i,frame[i]);for(let i=0;i<64;i++)set(0xb140+i,palette[i]);set(0xb102,2);set(0xb103,0);}else set(0xb102,0);
  set(0xb104,v);
 }
};
for(let i=0;i<600&&!complete;i++)api.runFrame(m);
console.log('END PC',m.cpu.pc.toString(16),'frames',m.frameStart/58688,'seen',Array.from(seen));
console.log('CPU',m.cpu,'F4/FF',m.portF4,m.portFF,'IY',[m.ram[0x5c3a],m.ram[0x5c3b]]);
