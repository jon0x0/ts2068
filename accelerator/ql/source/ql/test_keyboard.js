const fs=require('fs'),path=require('path'),vm=require('vm'),assert=require('assert');
const root=path.resolve(__dirname,'..'),context={};
vm.runInNewContext(fs.readFileSync(path.join(root,'third_party/z80/z80.js'),'utf8').replace(/^export /gm,'')+'\nthis.api={createZ80,runZ80}',context);
const {createZ80,runZ80}=context.api,symbols={};
const prefix=process.env.QL_KEYBOARD_PREFIX||'build/ql-client';
for(const m of fs.readFileSync(path.join(root,prefix+'.sym'),'utf8').matchAll(/(\w+)\s+EQU\s+0?([0-9A-F]+)H/g))symbols[m[1]]=parseInt(m[2],16);
function scan(held,exiting=false){
 const ram=new Uint8Array(65536),dock=new Uint8Array(65536);ram.set(fs.readFileSync(path.join(root,prefix+'.bin')),0xc000);
 let hsr=0x30,ff=6,cmd=0;const bus={
 read:a=>hsr&(1<<(a>>13))?dock[a]:ram[a],
 write:(a,v)=>{if(hsr&(1<<(a>>13))){dock[a]=v;if(a===0xb111){cmd=dock[0xb110];dock[0xb104]=v;dock[0xb103]=0;}}else ram[a]=v;},
 ioRead:p=>{if((p&255)===0xf6)return 255;let a=255;for(const [row,bit] of held)if(!(p&(1<<(row+8))))a&=~(1<<bit);return a;},
 ioWrite:(p,v)=>{if((p&255)===0xf4)hsr=v;if((p&255)===0xff)ff=v;}};
 const cpu=createZ80();cpu.pc=symbols.keyboard;cpu.sp=0xdfee;ram[0xdfee]=0;ram[0xdfef]=0xe0;
 const clock={tstates:0,stepAdded:0};while(cpu.pc!==(exiting?0:0xe000)&&clock.tstates<100000)runZ80(cpu,bus,4,clock);
 assert.equal(cpu.pc,exiting?0:0xe000);
 if(exiting){assert.equal(cmd,8);assert.equal(hsr,0);assert.equal(ff,0);return;}
 return {rows:Buffer.from(dock.slice(0xb182,0xb18a)),mods:dock[0xb18a]};
}
for(const [held,code,mods] of [ [[[0,0],[4,0]],0x31,2], [[[7,1],[4,0]],0x15,4], [[[0,0],[4,1]],0x33,0], [[[5,0]],0x1d,0], [[[0,0],[3,1]],0x3b,0], [[[7,1],[6,2]],0x25,4], [[[6,0]],0x30,0], [[[0,0],[4,4]],0x37,0] ]){
 const result=scan(held),expected=Buffer.alloc(8);expected[7-(code>>3)]=1<<(code&7);assert.deepEqual(result.rows,expected);assert.equal(result.mods,mods);
}
assert.deepEqual(scan([]).rows,Buffer.alloc(8));if(!process.env.QL_KEYBOARD_PREFIX)scan([[0,0],[7,1],[7,0]],true);
console.log('PASS: assembled Z80 keyboard: Delete, underscore, Escape, F2, plus, Enter, Down and release');
