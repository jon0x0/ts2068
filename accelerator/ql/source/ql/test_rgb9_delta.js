/* Run the assembled storage client against compact Mode 9 row packets. */
const fs=require('fs'),path=require('path'),vm=require('vm'),assert=require('assert');
const root=path.resolve(__dirname,'..'),dir='build/ajtaji/storage',ctx={};
vm.runInNewContext(fs.readFileSync(path.join(root,'third_party/z80/z80.js'),'utf8').replace(/^export /gm,'')+'\nthis.api={createZ80,runZ80}',ctx);
const sym={};for(const m of fs.readFileSync(path.join(root,dir,'client.sym'),'utf8').matchAll(/(\w+)\s+EQU\s+0?([0-9A-F]+)H/g))sym[m[1]]=parseInt(m[2],16);
const ram=new Uint8Array(65536),dock=new Uint8Array(65536),regs=new Uint8Array(256),pages=[new Uint8Array(98304),new Uint8Array(98304)],expected=[new Uint8Array(98304),new Uint8Array(98304)];
ram.set(fs.readFileSync(path.join(root,dir,'client.bin')),0xc000);
let index=0,address=0,writes=0,rows=[],generation=0,flips=0,calls=0;
const bus={read:a=>a>=0x8000&&a<0xc000?dock[a]:ram[a],write:(a,v)=>{
 if(a>=0x8000&&a<0xc000){dock[a]=v;if(a===0xb111){
  if(dock[0xb110]===3){
   assert.equal(dock[0xb181],30);calls++;let first=dock[0xb184]|dock[0xb185]<<8,page=dock[0xb186],pending=rows.filter(y=>y>=first),chunk=pending.slice(0,94),packets=[];
   for(let i=0;i<chunk.length;){let start=chunk[i],run=1;while(i+run<chunk.length&&run<4&&(start>>2)===(chunk[i+run]>>2)&&chunk[i+run]===start+run)run++;packets.push([start,run]);i+=run;}
   let next=pending.length>94?chunk.at(-1)+1:768;
   dock.fill(0,0x8000,0xb000);dock.set([81,57,84,49,packets.length,next&255,next>>8,next===768?1:0],0x8000);
   let at=0x8040;for(const [tile,run] of packets){let y=tile>>2,col=tile&3;dock[at++]=y;dock[at++]=col|((run-1)<<2);for(let x=0;x<run*128;x++){let value=(y*17+col*128+x+generation)&255;dock[at++]=value;expected[page][y*512+col*128+x]=value;}}

  }
  dock[0xb104]=v;dock[0xb103]=0;
 }}else ram[a]=v;
},ioRead:p=>255,ioWrite:(p,v)=>{
 if(p===0xbf3b){index=v;return;}if(p===0xff3b){regs[index]=v;if(index===0x50)flips++;return;}
 switch(p&255){case 0xe1:address=(address&0x3ff00)|v;break;case 0xe2:address=(address&0x300ff)|(v<<8);break;case 0xe3:address=(address&65535)|((v&3)<<16);break;case 0xe0:assert(address<98304);pages[regs[0x51]][address++]=v;writes++;break;}
}};
function render(changed,version){
 rows=changed;generation=version;let before=writes,beforeCalls=calls;
 const cpu=ctx.api.createZ80();cpu.pc=sym.view_render9;cpu.sp=0xdfee;ram[0xdfee]=0;ram[0xdfef]=0xe0;
 const clock={tstates:0,stepAdded:0};while(cpu.pc!==0xe000&&clock.tstates<4000000)ctx.api.runZ80(cpu,bus,4,clock);assert.equal(cpu.pc,0xe000);
 let page=ram[sym.view_page];assert.deepEqual(pages[page],expected[page]);assert.equal(regs[0x50],page);assert.equal(writes-before,changed.length*128);
 return {bytes:writes-before,calls:calls-beforeCalls,tstates:clock.tstates};
}
let full=render(Array.from({length:768},(_,i)=>i),0);assert.equal(full.calls,9);
render(Array.from({length:768},(_,i)=>i),0);
let small=render([20,21,22,683],1);assert.equal(small.calls,1);
render([20,21,22,683],1);
let unchanged=render([],1);assert.equal(unchanged.bytes,0);assert.equal(unchanged.calls,1);assert.equal(flips,5);
console.log('PASS: real Z80 coalesced 128-pixel tile packets, packet boundaries, page flips, sparse updates, unchanged frames and complete pixel equality');
console.log(JSON.stringify({full,sparse_four_tiles:small,unchanged},null,2));
fs.mkdirSync(path.join(root,'build/ql-tiles'),{recursive:true});fs.writeFileSync(path.join(root,'build/ql-tiles/z80-delta-results.json'),JSON.stringify({passed:true,full,sparse_four_tiles:small,unchanged},null,2));
