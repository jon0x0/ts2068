// Execute every generated Z80 packet, through both actual prototype interfaces.
const fs=require('fs'),vm=require('vm'),assert=require('assert'),path=require('path');
const context={};vm.runInNewContext(fs.readFileSync(path.resolve('../TSRun/z80.js'),'utf8').replace(/^export /gm,'')+'\nthis.api={createZ80,runZ80}',context);
const {createZ80,runZ80}=context.api;
const photo=fs.readFileSync('build/castle-photo-mode9.grb');
function background(scene){const out=Buffer.alloc(98304);if(scene===1)for(let y=0;y<176;y++)for(let x=0;x<256;x++)out[y*512+x*2]=out[y*512+x*2+1]=photo[y*256+x];return out;}
const evidence=[];
for(let mode=1;mode<=2;mode++)for(let scene=0;scene<5;scene++){
 const image=background(scene),ram=new Uint8Array(65536),dock=new Uint8Array(65536);let reg=0,segment=0,window=0,address=0,writes=0;
 const bus={read:a=>a>=0x8000&&a<0xc000?dock[a]:ram[a],write:(a,v)=>{
  if(segment&&a>=window&&a<window+16384){image[(segment-1)*16384+a-window]=v;writes++;}
  if(a>=0x4000&&!(a>=0x8000&&a<0xc000))ram[a]=v;
 },ioRead:()=>255,ioWrite:(port,v)=>{
  if(port===0xbf3b)reg=v;
  else if(port===0xff3b){if(reg===0x52)segment=v;if(reg===0x53)window=v<<8;}
  else if((port&255)===0xe1)address=(address&0x30000)|(address&0xff00)|v;
  else if((port&255)===0xe2)address=(address&0x30000)|(v<<8)|(address&255);
  else if((port&255)===0xe3)address=((v&3)<<16)|(address&65535);
  else if((port&255)===0xe0){assert(address<98304);image[address]=v;address=(address+1)%98304;writes++;}
 }};
 for(let phase=0;phase<3;phase++){
  const file=fs.readFileSync(`build/fire9-${mode}-${scene}-${phase}.bin`),count=file.readUInt16LE(4);let at=8,total=0,expectedWrites=0;writes=0;
  for(let n=0;n<count;n++){
   const packet=file.subarray(at,at+12288);at+=12288;assert.equal(packet[9],mode);dock.set(packet,0x8000);
   const cpu=createZ80();cpu.pc=0x8020;cpu.sp=0xe800;ram[0xdf00]=0;ram[0xdf01]=0xe8;ram[0xdf02]=0xc9;ram[0xe800]=0;ram[0xe801]=0x7b;
   const clock={tstates:0,stepAdded:0};while(cpu.pc!==0x7b00&&clock.tstates<3000000)runZ80(cpu,bus,4,clock);
   assert.equal(cpu.pc,0x7b00,'Drawing stream return');assert.equal(cpu.sp,0xe802);assert.equal(segment,0,'Window disabled after packet');
   total+=clock.tstates;expectedWrites+=packet.readUInt16LE(12);
  }
  assert.equal(writes,expectedWrites);const expected=file.subarray(at);const bad=image.findIndex((v,i)=>v!==expected[i]);assert.equal(bad,-1,`Mode ${mode} scene ${scene} phase ${phase}: pixel ${bad%512},${Math.floor(bad/512)} actual ${image[bad]} expected ${expected[bad]}`);
  if(phase===1)assert(image.subarray(176*512).every(x=>x===0),'All menu pixels must disappear');
  evidence.push({mode,scene,phase,packets:count,pixelWrites:writes,z80Tstates:total,transferMs:total/3528});
 }
}
fs.writeFileSync('build/fire-mode9-transfer.json',JSON.stringify(evidence,null,2));
console.log('Mode9: real Z80 pixel ports and HDMI memory-window PUSH, all scenes, exact colour oracle, menu hide and restored SP/window PASS');
console.log(JSON.stringify(evidence.filter(x=>x.scene===0)));
