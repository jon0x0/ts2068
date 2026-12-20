/* Execute the assembled span client, including non-32-pixel tails and ACK. */
const fs=require('fs'),path=require('path'),vm=require('vm'),assert=require('assert');
const root=path.resolve(__dirname,'..'),dir='build/ql-spans/app',ctx={};
vm.runInNewContext(fs.readFileSync(path.join(root,'third_party/z80/z80.js'),'utf8').replace(/^export /gm,'')+'\nthis.api={createZ80,runZ80}',ctx);
const sym={};for(const m of fs.readFileSync(path.join(root,dir,'client.sym'),'utf8').matchAll(/(\w+)\s+EQU\s+0?([0-9A-F]+)H/g))sym[m[1]]=parseInt(m[2],16);
const ram=new Uint8Array(65536),dock=new Uint8Array(65536),regs=new Uint8Array(256),pages=[new Uint8Array(98304),new Uint8Array(98304)],expected=pages.map(p=>p.slice());
ram.set(fs.readFileSync(path.join(root,dir,'client.bin')),0xc000);
let index=0,address=0,writes=0,flips=0,acks=0,chunks=[],chunkIndex=0,version=0;
const bus={read:a=>a>=0x8000&&a<0xc000?dock[a]:ram[a],write:(a,v)=>{
 if(a>=0x8000&&a<0xc000){dock[a]=v;if(a===0xb111){
  const command=dock[0xb110],op=dock[0xb181];
  if(command===12&&op===32){assert.equal(chunkIndex,chunks.length);assert.equal(dock[0xb182],ram[sym.view_page]);acks++;}
  if(command===3){
   assert.equal(op,31);const first=dock[0xb184]|dock[0xb185]<<8,page=dock[0xb186];assert.equal(first,chunkIndex?chunks[chunkIndex-1].next:0);
   const chunk=chunks[chunkIndex++],next=chunk.next;dock.fill(0,0x8000,0xb000);
   dock.set([81,57,83,49,chunk.spans.length&255,chunk.spans.length>>8,next&255,next>>8,next===12288?1:0],0x8000);
   let at=0x8040;for(const [y,col,n,tile] of chunk.spans){dock[at++]=y;
    if(tile)dock[at++]=128|(col>>4)|((n/16-1)<<2);else{dock[at++]=col;dock[at++]=n;}
    for(let x=0;x<n*8;x++){const value=(y*17+col*8+x+version)&255;dock[at++]=value;expected[page][y*512+col*8+x]=value;}
   }assert(at<=0xb000);
  }
  dock[0xb104]=v;dock[0xb103]=0;
 }}else ram[a]=v;
},ioRead:()=>255,ioWrite:(p,v)=>{
 if(p===0xbf3b){index=v;return;}if(p===0xff3b){regs[index]=v;if(index===0x50){assert.equal(acks,flips+1,'ACK before page flip');flips++;}return;}
 switch(p&255){case 0xe1:address=(address&0x3ff00)|v;break;case 0xe2:address=(address&0x300ff)|(v<<8);break;case 0xe3:address=(address&65535)|((v&3)<<16);break;case 0xe0:assert(address<98304);pages[regs[0x51]][address++]=v;writes++;break;}
}};
function render(packets){
 chunks=packets;chunkIndex=0;version++;const before=writes,cpu=ctx.api.createZ80();cpu.pc=sym.view_render9;cpu.sp=0xdfee;ram[0xdfee]=0;ram[0xdfef]=0xe0;
 const clock={tstates:0,stepAdded:0};while(cpu.pc!==0xe000&&clock.tstates<5000000)ctx.api.runZ80(cpu,bus,4,clock);assert.equal(cpu.pc,0xe000);
 const page=ram[sym.view_page];assert.deepEqual(pages[page],expected[page]);assert.equal(regs[0x50],page);
 const bytes=packets.flatMap(p=>p.spans).reduce((s,p)=>s+p[2]*8,0);assert.equal(writes-before,bytes);return {bytes,tstates:clock.tstates};
}
const full=Array.from({length:9},(_,i)=>({next:i===8?12288:(i+1)*23*64,spans:Array.from({length:Math.min(23,192-i*23)},(_,k)=>[i*23+k,0,64,true])}));
const fullResult=render(full);render(full);
const sparse=render([{next:100*64,spans:[[0,0,1,false],[1,31,2,false],[70,32,3,false],[99,1,63,false]]},{next:12288,spans:[[128,16,16,true],[191,48,16,true]]}]);
/* More than 255 spans exercises the LE16 packet count. */
const many=Array.from({length:300},(_,i)=>[i%192,(i/192|0)*2,1,false]);render([{next:12288,spans:many}]);
const quiet=render([{next:12288,spans:[]}]);assert.equal(quiet.bytes,0);
console.log('PASS: real Z80 full/tail/word/tile spans, LE16 count, continuations, both pages, complete pixel equality, final ACK before flip');
fs.writeFileSync(path.join(root,'build/ql-spans/z80-results.json'),JSON.stringify({passed:true,full:fullResult,sparse,quiet},null,2)+'\n');
