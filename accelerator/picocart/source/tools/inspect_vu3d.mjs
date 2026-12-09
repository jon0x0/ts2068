// Recover the unmodified cartridge's runtime image and render profiles.
import fs from 'node:fs';
import path from 'node:path';
import {pathToFileURL} from 'node:url';
const root=path.resolve('..','TSRun');
const api=await import(pathToFileURL(path.join(root,'machine.js')));
const keys=new Uint8Array(8).fill(255),m=api.createMachine(keys,new Uint8Array([255,255]));
api.setHomeRom(m,new Uint8Array(fs.readFileSync(path.join(root,'roms/ts2068-0.rom'))));
api.setExRom(m,new Uint8Array(fs.readFileSync(path.join(root,'roms/ts2068-1.rom'))));
api.insertDock(m,new Uint8Array(fs.readFileSync(process.argv[3]||'../cartridges/VU-3D.dck')));api.resetMachine(m);
fs.mkdirSync('build/vu3d-analysis',{recursive:true});
let counts=new Uint32Array(65536),calls=new Map();
const read=m.bus.read;
const write=m.bus.write;let changes=0;
m.bus.write=(a,v)=>{if(a>=0x6200&&a<0x6400&&m.cpu.pc>=0x7800&&changes++<12)console.log('bridge write',a.toString(16),v.toString(16),'PC',m.cpu.pc.toString(16));write(a,v);};
m.bus.read=a=>{if(a===m.cpu.pc){counts[a]++;if(read(a)===0xcd){let target=read((a+1)&65535)|read((a+2)&65535)<<8;calls.set(target,(calls.get(target)||0)+1);}}return read(a);};
function frames(n){for(let i=0;i<n;i++)api.runFrame(m);}
function save(name){fs.writeFileSync('build/vu3d-analysis/'+name+'.ram',m.ram);fs.writeFileSync('build/vu3d-analysis/'+name+'.json',JSON.stringify({cpu:m.cpu,f4:m.portF4,ff:m.portFF,calls:[...calls].sort((a,b)=>b[1]-a[1]).slice(0,100),hot:[...counts.entries()].filter(a=>a[1]).sort((a,b)=>b[1]-a[1]).slice(0,100)},null,2));console.log(name,'PC',m.cpu.pc.toString(16),'SP',m.cpu.sp.toString(16));counts.fill(0);calls.clear();}
const matrix=[' ZXCV','ASDFG','QWERT','12345','09876','POIUY','\rLKJH','  MNB'];
function key(k){let r=matrix.findIndex(s=>s.includes(k)),b=matrix[r].indexOf(k);keys[r]&=~(1<<b);frames(12);keys.fill(255);frames(360);}
frames(1000);save('boot');
for(const k of (process.argv[2]||'2X6PSALG')){key(k);save('key-'+k);}
frames(2000);save('render');


