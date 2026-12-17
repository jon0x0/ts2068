/* Execute the assembled Z80 Auto policy and palette writes. */
const fs=require('fs'),path=require('path'),vm=require('vm'),assert=require('assert');
const root=path.resolve(__dirname,'..'),context={};
vm.runInNewContext(fs.readFileSync(path.join(root,'../QLEmu2068/third_party/z80/z80.js'),'utf8').replace(/^export /gm,'')+'\nthis.api={createZ80,runZ80}',context);
const {createZ80,runZ80}=context.api;
const ram=new Uint8Array(65536),symbols={};
ram.set(fs.readFileSync(path.join(root,'build/ay/client.bin')),0xc000);
for(const m of fs.readFileSync(path.join(root,'build/ay/client.sym'),'utf8').matchAll(/(\w+)\s+EQU\s+0?([0-9A-F]+)H/g))symbols[m[1]]=parseInt(m[2],16);
const regs=new Uint8Array(256),quad=new Uint8Array(4);let index=0,quadIndex=0,mode=7,border=0;
const bus={read:a=>ram[a],write:(a,v)=>ram[a]=v,ioRead:()=>255,ioWrite:(p,v)=>{
 if(p===0xbf3b)index=v;
 if(p===0xff3b){regs[index]=v;if(index===0x44)quadIndex=v;if(index===0x47)quad[quadIndex++&3]=v;}
 if((p&255)===255)mode=v;if((p&255)===254)border=v;
}};
function set(n,v){assert(symbols[n]!==undefined,n);ram[symbols[n]]=v;}
function get(n){return ram[symbols[n]];}
function invoke(n){const cpu=createZ80(),clock={tstates:0,stepAdded:0};cpu.pc=symbols[n];cpu.sp=0xbff0;ram[cpu.sp]=ram[cpu.sp+1]=0;let steps=0;while(cpu.pc&&steps++<100000)runZ80(cpu,bus,4,clock);assert.equal(cpu.pc,0,'stalled '+n);}
set('mode7_available',1);set('view_backend',7);set('view_automatic',1);ram[0x8009]=3;
for(let i=0;i<3;i++){invoke('view_follow_c64');assert.equal(get('view_backend'),7);}
invoke('view_follow_c64');assert.equal(get('view_backend'),3);assert.equal(mode,3);assert.equal(regs[0x40],1);
ram.set([0x10,0x80,0xfc,0x83],0xb140);invoke('quad_palette');assert.deepEqual([...quad],[0x10,0x80,0xfc,0x83]);
ram[0xb17c]=14;ram[0xb17d]=0x83;invoke('border_update');assert.equal(regs[8],0x83);assert.equal(border,0);
ram[0x8009]=7;invoke('view_follow_c64');assert.equal(get('view_backend'),7);assert.equal(mode,7);assert.equal(get('quad_stable'),0);
invoke('view_cycle');assert.equal(get('view_automatic'),0);const manual=get('view_backend');ram[0x8009]=3;
for(let i=0;i<6;i++)invoke('view_follow_c64');assert.equal(get('view_backend'),manual);
invoke('view_auto');assert.equal(get('view_automatic'),1);assert.equal(get('quad_stable'),0);assert.equal(get('view_backend'),7);
set('mode7_available',0);invoke('view_auto');assert.equal(get('view_backend'),2);
for(let i=0;i<6;i++)invoke('view_follow_c64');assert.equal(get('view_backend'),2);
console.log('PASS: assembled Z80 Auto debounce, 7/3 transitions, manual override, C64 quad/border palette and no-PicoVideo fallback');
