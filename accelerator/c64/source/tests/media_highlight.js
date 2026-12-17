/* Run the assembled menu's keyboard scan and attribute updates. */
const fs=require('fs'),path=require('path'),vm=require('vm'),assert=require('assert');
const root=path.resolve(__dirname,'..'),context={};
vm.runInNewContext(fs.readFileSync(path.join(root,'../QLEmu2068/third_party/z80/z80.js'),'utf8').replace(/^export /gm,'')+'\nthis.api={createZ80,runZ80}',context);
const {createZ80,runZ80}=context.api,ram=new Uint8Array(65536),symbols={};
ram.set(fs.readFileSync(path.join(root,'build/ay/client.bin')),0xc000);
for(const m of fs.readFileSync(path.join(root,'build/ay/client.sym'),'utf8').matchAll(/(\w+)\s+EQU\s+0?([0-9A-F]+)H/g))symbols[m[1]]=parseInt(m[2],16);
let keys=[],readOverride=null;
const bus={read:a=>ram[a],write:(a,v)=>ram[a]=v,ioRead:p=>{if(readOverride)return readOverride(p);let v=255;for(const [row,bit] of keys)if(!(p&(1<<(row+8))))v&=~(1<<bit);return v;},ioWrite:()=>{}};
const get=n=>ram[symbols[n]],set=(n,v)=>ram[symbols[n]]=v;
function run(start,stop,pressed=[]){const cpu=createZ80(),clock={tstates:0,stepAdded:0};cpu.pc=symbols[start];cpu.sp=0xbff0;ram[cpu.sp]=ram[cpu.sp+1]=0;keys=pressed;let steps=0;
 do{if(cpu.pc===symbols.media_release)keys=[];context.api.runZ80(cpu,bus,4,clock);assert(++steps<100000,'stalled '+start);}while(cpu.pc!==(stop?symbols[stop]:0));return cpu;}
function colours(selected){for(let row=0;row<8;row++)for(let col=0;col<32;col++)assert.equal(ram[0x58a0+row*32+col],row===selected?0x70:71);}
set('media_count',3);set('media_cursor',0);run('media_highlight');colours(0);
run('media_wait','media_wait',[[0,0],[4,4]]);assert.equal(get('media_cursor'),1);colours(1);
const enter=run('media_wait','media_choose',[[6,0]]);assert.equal(enter.a,2,'Enter inserts highlighted item');
run('media_wait','media_wait',[[0,0],[4,3]]);assert.equal(get('media_cursor'),0);colours(0);
run('media_cursor_prev','media_wait');assert.equal(get('media_cursor'),2);colours(2);
run('media_cursor_next','media_wait');assert.equal(get('media_cursor'),0);colours(0);
for(const kind of [0,1]){
 set('media_kind',kind);set('media_cursor',0);
 run('media_wait','media_wait',[[4,4]]);assert.equal(get('media_cursor'),1);colours(1);
 run('media_wait','media_wait',[[4,3]]);assert.equal(get('media_cursor'),0);colours(0);
 run('media_wait','media_wait',[[3,0]]);assert.equal(get('media_cursor'),0,'number 1 must not insert');
 const selected=run('media_wait','media_choose',[[6,0]]);assert.equal(selected.a,1);
}
set('media_count',0);run('media_highlight');colours(-1);run('media_cursor_next','media_wait');colours(-1);
// A long press moves immediately once. A brief release and rebound must
// not rearm the menu; model hardware where an all-rows read is unreliable.
for(const bit of [4,3]){
 set('media_count',3);set('media_cursor',1);
 const cpu=createZ80(),clock={tstates:0,stepAdded:0};cpu.pc=symbols.media_wait;cpu.sp=0xbff0;
 let pressed=true,moves=0,previous=1;
 readOverride=p=>pressed&&(p>>8)!==0&&!(p&0x1000)?255&~(1<<bit):255;
 function advance(ticks){const end=clock.tstates+ticks;while(clock.tstates<end){runZ80(cpu,bus,4,clock);const now=get('media_cursor');if(now!==previous){moves++;previous=now;}}}
 advance(150000);assert.equal(moves,1,'move once while held');
 pressed=false;advance(6000);pressed=true;advance(150000);assert.equal(moves,1,'release bounce must not repeat');
 pressed=false;advance(150000);assert.equal(moves,1,'release does not move');
 pressed=true;advance(150000);assert.equal(moves,2,'next press moves once');
 readOverride=null;
}
console.log('PASS: disk/cartridge arrows with or without Caps, wrap, Enter, no direct insertion, empty list');
