// Execute real Z80 PUSH pages against mapped MegaBank/HDMI memory.
const fs=require('fs'),path=require('path'),vm=require('vm'),assert=require('assert');
const root=path.resolve(__dirname,'..'),dir=path.resolve(process.argv[2]);
const ctx={};vm.runInNewContext(fs.readFileSync(path.join(root,'third_party/TSRun/z80.js'),'utf8').replace(/^export /gm,'')+'\nthis.api={createZ80,runZ80}',ctx);
const {createZ80,runZ80}=ctx.api,manifest=JSON.parse(fs.readFileSync(path.join(dir,'manifest.json'))),hdmi=manifest.mode==='hdmi';
const sy={};for(const m of fs.readFileSync(path.join(dir,'player.sym'),'utf8').matchAll(/(\w+)\s+EQU\s+0?([0-9A-F]+)H/g))sy[m[1]]=parseInt(m[2],16);
const raw=manifest.images.map((_,i)=>fs.readFileSync(path.join(dir,`image${String(i).padStart(3,'0')}.bin`)));
const palettes=manifest.images.map((_,i)=>fs.readFileSync(path.join(dir,`image${String(i).padStart(3,'0')}.pal`)));
const ram=new Uint8Array(65536),sram=new Uint8Array(4194304),mb=new Uint8Array(256),pv=new Uint8Array(256),pages=[new Uint8Array(98304),new Uint8Array(98304)];
ram.set(fs.readFileSync(path.join(dir,'player.bin')),0xc000);sram.set(fs.readFileSync(path.join(dir,'sram.bin')));
ram[101]=0x25;mb[0x12]=0xa5;mb[0x13]=0x5a;mb[0x14]=65;mb[0x15]=64;mb[0x16]=4;
for(let i=0;i<8;i++)mb[8+i]=i;
let selectedMB=0,selectedPV=0,hsr=0,displayed=0,pending=null,playing=false,presented=0,stopAfter=raw.length+2,stuck=false,control=1;
const clock={tstates:0,stepAdded:0},times=[];
function physical(a){const chunk=a>>13,o=mb[chunk];return o>=65&&o<129?((o-65)*8+mb[8+chunk])*8192+(a&8191):-1;}
function latch(){if(pending&&clock.tstates>=pending.time){displayed=pending.page;pending=null;}}
const bus={
 read(a){const p=physical(a);return p>=0?sram[p]:ram[a];},
 write(a,v){latch();const p=physical(a);if(p>=0)sram[p]=v;else if(a>=0x4000&&!(hsr&(1<<(a>>13))))ram[a]=v;
  if(hdmi&&a<0x4000&&pv[0x53]===0&&pv[0x52]>=1&&pv[0x52]<=6){
   if(playing)assert.notEqual(pv[0x51],displayed,'drawing into displayed page');
   pages[pv[0x51]][(pv[0x52]-1)*16384+a]=v;
  }
 },
 ioRead(p){if((p&255)===0xfc)return mb[selectedMB];if((p&255)===0xf4)return hsr;if(p===0xff3b)return pv[selectedPV];
  if((p&255)===0x20)return stuck?255:((clock.tstates%58800)<224?0:128);
  if((p&255)===0xfe){
   if(control===2&&p!==0x7ffe)return clock.tstates-times[0]>100000?254:255;
   return presented>=stopAfter?254:255;
  }return 255;
 },
 ioWrite(p,v){latch();if((p&255)===0xfd)selectedMB=v;
  else if((p&255)===0xfc){mb[selectedMB]=v;if(selectedMB<8)mb[8+selectedMB]=selectedMB;}
  else if((p&255)===0xf4)hsr=v;
  else if(p===0xbf3b)selectedPV=v;
  else if(p===0xff3b){pv[selectedPV]=v;if(playing&&hdmi&&pv[0x41]===9&&selectedPV===0x50){
   assert.deepEqual(Buffer.from(pages[v]),raw[presented%raw.length],'complete HDMI page before flip');presented++;times.push(clock.tstates);
   pending={page:v,time:(Math.floor(clock.tstates/58800)+1)*58800};
  }}
 }
};
function word(at,v){ram[at]=v;ram[at+1]=v>>8;}
function call(label,limit=200000000){const cpu=createZ80();cpu.pc=sy[label];cpu.sp=0x7f00;word(cpu.sp,0x7b00);const start=clock.tstates;
 while(cpu.pc!==0x7b00&&clock.tstates-start<limit){
  if(playing&&!hdmi&&cpu.pc===sy.frame_ready){
   const expected=raw[presented%raw.length];for(let y=0;y<192;y++){
    const at=((y&192)<<5)|((y&7)<<8)|((y&56)<<2);
    assert.deepEqual(Buffer.from(ram.subarray(0x4000+at,0x4020+at)),expected.subarray(y*64,y*64+32));
    assert.deepEqual(Buffer.from(ram.subarray(0x6000+at,0x6020+at)),expected.subarray(y*64+32,y*64+64));
   }
   if(manifest.mode==='ulaplus')assert.deepEqual(Buffer.from(pv.subarray(0,64)),palettes[presented%raw.length]);
   presented++;times.push(clock.tstates);
  }
  runZ80(cpu,bus,1,clock);
 }assert.equal(cpu.pc,0x7b00,`${label} did not return`);assert.equal(cpu.sp,0x7f02);return cpu.b*256+cpu.c;
}
assert.equal(call('probe'),0);
const savedPV=Buffer.from(pv),basic=Buffer.from(ram.subarray(0x6000,0x8000));
playing=true;ram[sy.control]=1;assert.equal(call('play'),0);playing=false;
assert.equal(presented,stopAfter);assert.equal(hsr,0);assert.equal(mb[5],0);
assert.deepEqual(Buffer.from(pv),savedPV);assert.deepEqual(Buffer.from(ram.subarray(0x6000,0x8000)),basic);
const intervals=times.slice(1).map((t,i)=>(t-times[i])/3528);
// Single/key mode must leave after one frame and preserve BASIC.
presented=0;times.length=0;control=2;ram[sy.control]=2;playing=true;assert.equal(call('play'),0);playing=false;assert.equal(presented,1);
assert.deepEqual(Buffer.from(ram.subarray(0x6000,0x8000)),basic);
const report={mode:manifest.mode,loop_verified:true,single_key_verified:true,fast_interval_ms:[Math.min(...intervals),Math.max(...intervals)],hardware_tested:false};
fs.writeFileSync(path.join(dir,'validation.json'),JSON.stringify(report,null,2)+'\n');console.log(JSON.stringify(report));
