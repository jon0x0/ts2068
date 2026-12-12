// Execute the actual Fire client AY and keyboard routines on the Z80 core.
const fs=require('fs'),vm=require('vm'),assert=require('assert'),path=require('path');
const source=fs.readFileSync(path.resolve('../TSRun/z80.js'),'utf8').replace(/^export /gm,'');
const context={};vm.runInNewContext(source+'\nthis.api={createZ80,runZ80}',context);
const {createZ80,runZ80}=context.api,ram=new Uint8Array(65536),regs=Uint8Array.from({length:16},(_,i)=>(i*7+3)&255);
regs[7]=0x83;const initial=regs.slice();let selected=0,heldS=false,writes=[];
ram.set(fs.readFileSync('build/fire-client.bin'),0xc000);const syms={};
for(const m of fs.readFileSync('build/fire-client.sym','utf8').matchAll(/(\w+)\s+EQU\s+0?([0-9A-F]+)H/g))syms[m[1]]=parseInt(m[2],16);
assert(0xc000+fs.statSync('build/fire-client.bin').size<0xd1d1,'Client overlaps IM2 trampoline');
const bus={read:a=>ram[a],write:(a,v)=>ram[a]=v,ioRead:p=>(p&255)===0xf6?(selected===14?255:regs[selected]):(p===0xfdfe&&heldS?253:255),ioWrite:(p,v)=>{if((p&255)===0xf5)selected=v&15;if((p&255)===0xf6){regs[selected]=v;writes.push([selected,v]);}}};
function run(name){const cpu=createZ80();cpu.pc=syms[name];cpu.sp=0xe800;ram[0xe800]=0;ram[0xe801]=0x7b;const clock={tstates:0,stepAdded:0};while(cpu.pc!==0x7b00&&clock.tstates<100000)runZ80(cpu,bus,4,clock);assert.equal(cpu.pc,0x7b00,name+' return');return cpu;}
run('fire_audio_init');assert.equal(writes.length,0,'Off by default must not start an envelope');
ram[0x57fe]=0;ram[0x57ff]=1;run('fire_audio_frame');assert.equal(regs[10],0);assert(!writes.some(x=>x[0]===13));
ram[0x57fe]=1;run('fire_audio_frame');assert(!writes.some(x=>x[0]===13),'No replay of muted pops');
ram[0x57ff]=2;run('fire_audio_frame');assert.equal(regs[10],16);assert.equal(regs[13],0);assert.equal(regs[7]&0xc0,initial[7]&0xc0);assert.equal(regs[7]&0x24,4);
// Feed the actual programmed registers into the existing AY model. A pop must
// contain noise and then become silent without any Z80 timer or follow-up write.
const ayContext={};vm.runInNewContext(fs.readFileSync('../TSRun/ay.js','utf8').replace(/^export /gm,'')+'\nthis.api={createAy,ayWriteReg,ayRunTo}',ayContext);
const ay=ayContext.api.createAy(16,20);for(let r=0;r<14;r++)ayContext.api.ayWriteReg(ay,r,regs[r]);
ayContext.api.ayRunTo(ay,10000);assert(ay.areaC>0,'AY pop must produce sound');
ayContext.api.ayRunTo(ay,352800);assert(ay.env.holding&&ay.env.level===0,'AY envelope must expire independently');
const triggers=writes.filter(x=>x[0]===13).length;run('fire_audio_frame');assert.equal(writes.filter(x=>x[0]===13).length,triggers,'No repeated pop on unchanged frame');
ram[0x57fe]=2;let crackle=false;for(let i=0;i<12;i++){run('fire_audio_frame');if(regs[9]>0)crackle=true;assert.equal(regs[7]&0x36,6);assert.equal(regs[7]&0xc0,initial[7]&0xc0);}assert(crackle,'Crackle mode must drive channel B');
ram[0x57fe]=1;run('fire_audio_frame');assert.equal(regs[9],0,'Pops-only mode must silence the noise bed');
ram[0x57fe]=0;run('fire_audio_frame');assert.equal(regs[10],0);
assert.equal(regs[9],0);
run('fire_audio_restore');assert.deepEqual(Array.from(regs.slice(6,14)),Array.from(initial.slice(6,14)));
heldS=true;assert.equal(run('controls').e&32,32);heldS=false;assert.equal(run('controls').e&32,0);
console.log('Fire Z80 client: S key, silent default, synchronized one-shot pops, no replay, sound-off mute, AY/I/O restore and memory layout PASS');

// Hidden overlay erases both planes across the full width, including column 31.
ram[0x57fd]=1;run('fire_ui_frame');
const screenOffset=(x,y)=>((y&192)<<5)|((y&7)<<8)|((y&56)<<2)|x;
for(let y=175;y<192;y++)for(let x=0;x<32;x++)for(const base of [0x4000,0x6000])ram[base+screenOffset(x,y)]=0x55;
ram[0x57fd]=0;run('fire_ui_frame');
for(let y=175;y<192;y++)for(let x=0;x<32;x++)for(const base of [0x4000,0x6000])assert.equal(ram[base+screenOffset(x,y)],y>=176&&y<191?0:(base===0x4000&&y===191&&x===29?0:0x55),'Overlay bounds');
ram[0x4000+screenOffset(31,182)]=0x42;run('fire_ui_frame');assert.equal(ram[0x4000+screenOffset(31,182)],0x42,'No repeated clear on steady hidden frames');
console.log('Fire Z80 overlay: full-width bitmap/colour erase on hide, adjacent rows preserved, no steady-frame clearing PASS');
