/* Actual assembled local controls and Mode 9 OTIR route; no guest CPU shim. */
const fs=require('fs'),path=require('path'),vm=require('vm'),assert=require('assert'),crypto=require('crypto');
const root=path.resolve(__dirname,'..'),dir='build/ajtaji/storage';
const context={};vm.runInNewContext(fs.readFileSync(path.join(root,'third_party/z80/z80.js'),'utf8').replace(/^export /gm,'')+'\nthis.api={createZ80,runZ80}',context);
const {createZ80,runZ80}=context.api,sym={};
for(const m of fs.readFileSync(path.join(root,dir,'client.sym'),'utf8').matchAll(/(\w+)\s+EQU\s+0?([0-9A-F]+)H/g))sym[m[1]]=parseInt(m[2],16);
function machine(present){
 const ram=new Uint8Array(65536),dock=new Uint8Array(65536),regs=new Uint8Array(256).fill(255),pages=[new Uint8Array(98304),new Uint8Array(98304)];
 ram.set(fs.readFileSync(path.join(root,dir,'client.bin')),0xc000);
 if(present){regs[0x7f]=0x47;regs[0x40]=0;regs[0x41]=0;regs[0x43]=0;regs[0x50]=0;regs[0x51]=0;}
 if(present==='legacy'){regs[0x7f]=0x46;regs[0x50]=regs[0x51]=255;}
 if(present==='unknown'){regs[0x7f]=0x40;regs[0x50]=regs[0x51]=255;}
 let hsr=0x30,ff=2,selected=0,held=[],address=0,writes=0,flipAt=-1,commands=[],rendering=false;
 const bus={read:a=>hsr&(1<<(a>>13))?dock[a]:ram[a],write:(a,v)=>{
  if(hsr&(1<<(a>>13))){dock[a]=v;if(a===0xb111){const cmd=dock[0xb110];commands.push(cmd);
   if(rendering&&cmd===3){assert.equal(dock[0xb181],18);const y=dock[0xb184];for(let i=0;i<8192;i++)dock[0x8000+i]=(y*512+i+(i>>9))&255;}
   dock[0xb104]=v;dock[0xb103]=0;
  }}else ram[a]=v;
 },ioRead:p=>{if(p===0xbf3b)return present?selected:255;if(p===0xff3b)return regs[selected];let a=255;for(const [row,bit] of held)if(!(p&(1<<(8+row))))a&=~(1<<bit);return a;},
 ioWrite:(p,v)=>{
  if(p===0xbf3b){selected=v;return;}if(p===0xff3b){regs[selected]=v;if(selected===0x50)flipAt=writes;return;}
  const lo=p&255;if(lo===0xf4)hsr=v;if(lo===0xff)ff=v;
  if(lo===0xe1)address=(address&0x30000)|((address&0xff00)|v);
  if(lo===0xe2)address=(address&0x300ff)|(v<<8);
  if(lo===0xe3)address=(address&65535)|((v&3)<<16);
  if(lo===0xe0){assert(address<98304);pages[regs[0x51]][address++]=v;writes++;}
 }};
 function invoke(name,keys=[],limit=100000){held=keys;const cpu=createZ80();cpu.pc=sym[name];cpu.sp=0xdfee;ram[0xdfee]=0;ram[0xdfef]=0xe0;const clock={tstates:0,stepAdded:0};while(cpu.pc!==0xe000&&cpu.pc!==0&&clock.tstates<limit)runZ80(cpu,bus,4,clock);assert.equal(cpu.pc,name==='keyboard'&&keys.some(k=>k[0]===7&&k[1]===0)?0:0xe000,name+' timeout');return clock.tstates;}
 const chord=[[0,0],[7,1]],at=n=>ram[sym[n]],put=(n,v)=>ram[sym[n]]=v;
 function press(key){invoke('keyboard',[...chord,key]);for(let i=0;i<9;i++)assert.equal(dock[0xb182+i],0,'local chord leaked to QL');}
 function tap(key){invoke('keyboard');press(key);}
 return {ram,dock,regs,pages,invoke,at,put,press,tap,chord,startRender:()=>{rendering=true;},state:()=>({hsr,ff,writes,flipAt,commands})};
}
for(const [profile,expected] of [[false,2],['legacy',7],['unknown',7],[true,7]]){
 const m=machine(profile);m.invoke('view_save');m.invoke('view_auto');assert.equal(m.at('view_backend'),expected);assert.equal(m.state().ff,expected);
}
const names=['ql/view_display.inc',dir+'/client.bin',dir+'/client.sym'];
fs.writeFileSync(path.join(root,'build/ql-storage/auto-results.json'),JSON.stringify({passed:true,checks:['no PicoVideo defaults ECM','V4 defaults Mode 7','4.6 defaults Mode 7','mode9-capable defaults Mode 7'],tested_artifacts:Object.fromEntries(names.map(n=>[n,crypto.createHash('sha256').update(fs.readFileSync(path.join(root,n))).digest('hex')]))},null,2)+'\n');console.log('PASS standard PicoVideo defaults Mode 7; absent defaults ECM');
