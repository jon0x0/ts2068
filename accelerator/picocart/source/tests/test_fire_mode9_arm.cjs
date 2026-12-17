// Replay the real ARM-generated packets on a Z80 and combine CPU/bus costs.
const fs=require('fs'),vm=require('vm'),assert=require('assert');
const context={};vm.runInNewContext(fs.readFileSync('../TSRun/z80.js','utf8').replace(/^export /gm,'')+'\nthis.api={createZ80,runZ80}',context);
const {createZ80,runZ80}=context.api,timings=JSON.parse(fs.readFileSync('build/fire9-arm-packets.json'));
const samples=[];
for(const mode of [1,2]){
 const file=fs.readFileSync(`build/fire9-arm-${mode}.packets`),ram=new Uint8Array(65536),dock=new Uint8Array(65536),image=Buffer.alloc(98304),frames=[];
 let selected=0,segment=0,address=0,at=0,frame=0,writes=0;
 const bus={read:a=>a>=0x8000&&a<0xc000?dock[a]:ram[a],write:(a,v)=>{
  if(segment&&a<16384){image[(segment-1)*16384+a]=v;writes++;}
  if(a>=0x4000&&!(a>=0x8000&&a<0xc000))ram[a]=v;
 },ioRead:()=>255,ioWrite:(p,v)=>{
  if(p===0xbf3b)selected=v;
  else if(p===0xff3b&&selected===0x52)segment=v;
  else if((p&255)===0xe1)address=(address&0x3ff00)|v;
  else if((p&255)===0xe2)address=(address&0x300ff)|(v<<8);
  else if((p&255)===0xe3)address=(address&65535)|((v&3)<<16);
  else if((p&255)===0xe0){assert(address<98304);image[address]=v;address=(address+1)%98304;writes++;}
 }};
 while(at<file.length){
  const count=file.readUInt16LE(at),arm=Number(file.readBigUInt64LE(at+2));at+=10;let z80=0,expected=0;const z=[];writes=0;
  for(let n=0;n<count;n++){
   const packet=file.subarray(at,at+12288);at+=12288;assert.equal(packet.subarray(0,3).toString(),'F9C');dock.set(packet,0x8000);
   const cpu=createZ80();cpu.pc=0x8020;cpu.sp=0xe800;ram[0xdf00]=0;ram[0xdf01]=0xe8;ram[0xdf02]=0xc9;ram[0xe800]=0;ram[0xe801]=0x7b;
   const clock={tstates:0,stepAdded:0};while(cpu.pc!==0x7b00&&clock.tstates<3000000)runZ80(cpu,bus,4,clock);
   assert.equal(cpu.pc,0x7b00);assert.equal(cpu.sp,0xe802);assert.equal(segment,0);assert.equal(packet[4],n===count-1?1:0);
   expected+=packet.readUInt16LE(12);z80+=clock.tstates;z.push(clock.tstates/3528);
  }
  assert.equal(writes,expected);frames.push(Buffer.from(image));
  const t=timings[`${mode}:${frame}`];assert.equal(t.length,count);
  let modeled=(t[0].stage+t[0].compute+t[0].publish)/150000;
  for(let n=0;n<count;n++)modeled+=n+1<count?t[n+1].stage/150000+Math.max(z[n],t[n+1].compute/150000)+t[n+1].publish/150000:z[n];
  if(frame>=20)samples.push({mode,frame,packets:count,pixelWrites:writes,armMs:arm/150000,z80Ms:z80/3528,pipelinedMs:modeled,modelFps:1000/modeled});
  frame++;
 }
 assert.equal(frame,26);console.log('Mode '+mode+' colours in final fire frame: '+new Set(image).size);assert(new Set(image).size>8,'Direct-colour flame ramp');
 assert(image.subarray(176*512).every(v=>v===0),'Hidden menu pixels remain');
 fs.writeFileSync(`build/fire9-arm-${mode}.frames`,Buffer.concat(frames));
 fs.writeFileSync(`build/fire9-mode${mode}.grb`,image);
}
fs.writeFileSync('build/fire-mode9-performance.json',JSON.stringify({notes:'Instruction model at 150 MHz ARM / 3.528 MHz Z80. Includes real ARM mailbox render/publish and generated bus code with intra-frame overlap. Excludes background setup, client polling/staging instructions, physical contention and scanout timing; not measured board fps.',samples},null,2));
console.log('Actual ARM output executed on real Z80 core: bounded code, bus pixel counts, SP/window restore, direct colours and menu hiding PASS');
for(const mode of [1,2]){const rows=samples.filter(x=>x.mode===mode);console.log(JSON.stringify({mode,meanModelFps:rows.reduce((a,b)=>a+b.modelFps,0)/rows.length,meanArmMs:rows.reduce((a,b)=>a+b.armMs,0)/rows.length,meanZ80Ms:rows.reduce((a,b)=>a+b.z80Ms,0)/rows.length}));}
