import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {pathToFileURL} from 'node:url';
const base=path.resolve('..','TSRun');
const api=await import(pathToFileURL(path.join(base,'machine.js')));
const keys=new Uint8Array(8).fill(255),joy=new Uint8Array([255,255]);
const m=api.createMachine(keys,joy);
assert.equal(api.setHomeRom(m,new Uint8Array(fs.readFileSync(path.join(base,'roms/ts2068-0.rom')))),null);
assert.equal(api.setExRom(m,new Uint8Array(fs.readFileSync(path.join(base,'roms/ts2068-1.rom')))),null);
assert.equal(api.insertDock(m,new Uint8Array(fs.readFileSync(process.argv[2]||'build/Terrain Flight Demo.dck'))),null);api.resetMachine(m);
const symbols={};for(const match of fs.readFileSync(process.argv.includes('--fire')?'build/fire-client.sym':'build/picocart-client.sym','utf8').matchAll(/(\w+)\s+EQU\s+0?([0-9A-F]+)H/g))symbols[match[1]]=parseInt(match[2],16);
const compiled=process.argv.includes('--compiled');
if(compiled){for(let i=0;i<2;i++)m.dock[i]=new Uint8Array(8192);}
const program=compiled?fs.readFileSync('build/compiled-full.bin'):null;
const source=fs.readFileSync('build/preview.ecm'),frame=source.subarray(64),palette=source.subarray(0,64);
const get=a=>m.dock[a>>13][a&8191],set=(a,v)=>m.dock[a>>13][a&8191]=v;
let started=false,matched=false,standby=false,rebooted=false,entered=0,prepareCalls=0,ticks=0,frames=0,checkedFrame=0;
let paletteGeneration=0,paletteIndex=0;
const observedPalette=new Uint8Array(64);
const originalOut=m.bus.ioWrite;
m.bus.ioWrite=(port,value)=>{if(port===0xbf3b)paletteIndex=value;if(port===0xff3b&&paletteIndex<64)observedPalette[paletteIndex]=value;originalOut(port,value);};
const read=m.bus.read,write=m.bus.write;
m.bus.read=a=>{
 if(m.cpu.pc===a){
  if(a===symbols.prepare)prepareCalls++;
  if(a===symbols.start)entered++;
  if(a===symbols.frame_loop)frames++;
  if(a===symbols.read_time&&frames!==checkedFrame){
   checkedFrame=frames;
   assert.equal(observedPalette[0],paletteGeneration,"Changed module palette was not uploaded");
   assert.deepEqual(Buffer.from(m.ram.slice(0x4000,0x5800)),frame.subarray(0,6144));
   assert.deepEqual(Buffer.from(m.ram.slice(0x6000,0x7800)),frame.subarray(6144));
   ticks=m.ram[symbols.private_ticks]|m.ram[symbols.private_ticks+1]<<8;if(!compiled)assert(ticks>0);
   matched=true;if(frames>=3)keys[6]&=~16; // H, using the real ROM machine keyboard interface
  }
  if(a===0&&standby){rebooted=true;keys[6]=255;}
 }
 return read(a);
};
m.bus.write=(a,v)=>{
 write(a,v);
 if((m.portF4&0x20)&&!(m.portFF&128)&&a===0xb1ff&&Buffer.from(m.dock[5].slice(0x11f8,0x1200)).toString()==='MBSTART!'){
  started=true;m.dockRam[4]=true;for(let i=0;i<128;i++)set(0xb100+i,0);set(0xb100,0xc7);set(0xb101,1);set(0xb107,compiled?15:0);
 }
 if(started&&(m.portF4&0x20)&&!(m.portFF&128)&&a===0xb111){
  const cmd=get(0xb110);
  if(cmd===3||cmd===10){if(compiled){for(let i=0;i<0x4000;i++)set(i,program[i]);for(let i=0x8000;i<0xb000;i++)set(i,program[i]);}else{for(let i=0;i<12288;i++)set(0x8000+i,frame[i]);}for(let i=0;i<64;i++)set(0xb140+i,palette[i]);paletteGeneration++;set(0xb140,paletteGeneration);set(0xb10f,paletteGeneration);set(0xb102,2);set(0xb103,0);}
  else if(cmd===9){set(0xb102,2);}
  else if(cmd===8){standby=true;started=false;for(let i=0;i<8;i++){set(0x8000+i,0);set(0xb1f8+i,0);}set(0xb100,0);}
  else set(0xb102,0);
  set(0xb104,v);
 }
};
let rebootFrame=-1;
for(let f=0;f<700;f++){
 api.runFrame(m);if(rebooted&&rebootFrame<0)rebootFrame=f;
 if(rebootFrame>=0&&f-rebootFrame>150)break;
}
assert(matched);assert(frames>=3);assert(standby);assert(rebooted);assert.equal(entered,1);assert.equal(prepareCalls,0);assert.equal(m.cpu.im,1);assert.equal(m.cpu.i,63);assert.equal(m.portFF&7,0);
console.log('Real TS2068 ROM: AROS boot, exact ECM frame copy, private clock, H exit and normal-mode BASIC restart: PASS');

