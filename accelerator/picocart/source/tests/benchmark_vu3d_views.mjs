// Replay identical captured models through the deployed ARM APC and real PUSH.
import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {spawn} from 'node:child_process';
import {pathToFileURL} from 'node:url';
const root=path.resolve('.'),linux='/mnt/'+root[0].toLowerCase()+root.slice(2).replaceAll('\\','/');
const apc=process.argv[2]||'build/VU-3D-PicoCartAccel.apc',tag=process.argv[3]||'current';
const worker=spawn('wsl',[linux+'/emulator/rp2350_runner/target/release/terrain-cycle-runner',linux,'--mailbox',linux+'/'+apc.replaceAll('\\','/')]);
let incoming=Buffer.alloc(0),wake,error='';
worker.stdout.on('data',b=>{incoming=Buffer.concat([incoming,b]);wake?.();});
worker.stderr.on('data',b=>error+=b);worker.on('exit',c=>{error+='worker exit '+c;wake?.();});
let image=Buffer.alloc(65536),request=0;
async function cmd(n){image[0xb110]=n;image[0xb111]=request=(request+1)&255;worker.stdin.write(image);
 while(incoming.length<65544){if(error)throw Error(error);await new Promise((resolve,reject)=>{const t=setTimeout(()=>reject(Error('ARM timeout')),60000);wake=()=>{clearTimeout(t);resolve();};});}
 image=Buffer.from(incoming.subarray(0,65536));const cycles=Number(incoming.readBigUInt64LE(65536));incoming=incoming.subarray(65544);
 assert.equal(image[0xb103],0,`command ${n}`);return cycles;
}
async function upload(data){for(let at=0;at<data.length;at+=59){const n=Math.min(59,data.length-at);image.fill(0,0xb180,0xb1c0);image[0xb181]=1;image.writeUInt16LE(at,0xb182);image[0xb184]=n;data.copy(image,0xb185,at,at+n);image.writeUInt16LE(64,0xb114);await cmd(12);await cmd(13);}}
const {createZ80,runZ80}=await import(pathToFileURL(path.resolve('..','TSRun','z80.js')));
function decode(){const ram=new Uint8Array(65536),cpu=createZ80(),clock={tstates:0,stepAdded:0};ram[0xd700]=0;ram[0xd701]=0xf0;cpu.pc=0;cpu.sp=0xf000;
 const bus={read:a=>(0x33&(1<<(a>>13)))?image[a]:ram[a],write:(a,v)=>{ram[a]=v;},ioRead:()=>255,ioWrite:()=>{}};
 while(cpu.pc!==0xd702&&clock.tstates<1000000)runZ80(cpu,bus,4,clock);assert.equal(cpu.pc,0xd702);
 return Buffer.concat([Buffer.from(ram.slice(0x4000,0x5800)),Buffer.from(ram.slice(0x6000,0x7800))]);
}
const results=[];
try{for(const group of ['gray4','color8','hires'])for(const smooth of [false,true]){
 const data=Buffer.from(fs.readFileSync(`build/vu3d-profile-${group}.model`));data[3916]=(data[3916]&~64)|(smooth?64:0);await upload(data);
 image.fill(0,0xb180,0xb1c0);image[0xb181]=2;await cmd(12);
 let native=0,total=0;for(let i=0;i<3;i++){
  native+=await cmd(13);image.writeUInt16LE(0xd700,0xb116);image[0xb118]=0;image[0xb119]=24;image[0xb11a]=184;await cmd(11);total+=await cmd(3);
 }
 const pixels=decode(),name=`${group}-${smooth?'smooth':'flat'}`;fs.writeFileSync(`build/vu3d-bench-${tag}-${name}.raw`,pixels);
 let changed_pixels=null;const baseline=`build/vu3d-bench-baseline-${name}.raw`;
 if(tag!=='baseline'&&fs.existsSync(baseline)){const old=fs.readFileSync(baseline);changed_pixels=0;for(let i=0;i<old.length;i++){let b=old[i]^pixels[i];while(b){changed_pixels++;b&=b-1;}}}
 results.push({name,native_cycles:native/3,render_compile_cycles:total/3,native_ms:native/450000,render_compile_ms:total/450000,changed_bits:changed_pixels});
 console.log(results.at(-1));
}fs.writeFileSync(`build/vu3d-benchmark-${tag}.json`,JSON.stringify(results,null,2));
}finally{worker.stdin.end();worker.kill();}
