/* Actual assembled local controls and Mode 9 OTIR route; no guest CPU shim. */
const fs=require('fs'),path=require('path'),vm=require('vm'),assert=require('assert'),crypto=require('crypto');
const root=path.resolve(__dirname,'..'),dir=process.env.QL_TEST_CLIENT_DIR||'build/ajtaji/unified';
const context={};vm.runInNewContext(fs.readFileSync(path.join(root,'third_party/z80/z80.js'),'utf8').replace(/^export /gm,'')+'\nthis.api={createZ80,runZ80}',context);
const {createZ80,runZ80}=context.api,sym={};
for(const m of fs.readFileSync(path.join(root,dir,'client.sym'),'utf8').matchAll(/(\w+)\s+EQU\s+0?([0-9A-F]+)H/g))sym[m[1]]=parseInt(m[2],16);
function machine(present){
 const ram=new Uint8Array(65536),dock=new Uint8Array(65536),regs=new Uint8Array(256).fill(255),pages=[new Uint8Array(98304),new Uint8Array(98304)];
 ram.set(fs.readFileSync(path.join(root,dir,'client.bin')),0xc000);
 if(present){regs[0x7f]=0x47;regs[0x40]=0;regs[0x41]=0;regs[0x43]=0;regs[0x50]=0;regs[0x51]=0;}
 if(present==='legacy'){regs[0x7f]=0x46;regs[0x50]=regs[0x51]=255;}
 if(present==='unknown'){regs[0x7f]=0xff;regs[0x50]=regs[0x51]=255;}
 let hsr=0x30,ff=2,selected=0,held=[],address=0,writes=0,flipAt=-1,commands=[],rendering=false;
 const bus={read:a=>hsr&(1<<(a>>13))?dock[a]:ram[a],write:(a,v)=>{
  if(hsr&(1<<(a>>13))){dock[a]=v;if(a===0xb111){const cmd=dock[0xb110];commands.push(cmd);
   if(rendering&&cmd===3){
    const op=dock[0xb181],y=dock[0xb184];
    if(op===18){for(let i=0;i<8192;i++)dock[0x8000+i]=(y*512+i+(i>>9))&255;}
    else if(op===30){const first=dock[0xb184]|dock[0xb185]<<8,start=first>>2,n=Math.min(23,192-start),next=(start+n)*4;
     dock.set([81,57,84,49,n,next&255,next>>8,next===768?1:0],0x8000);
     for(let k=0;k<n;k++){const at=0x8040+k*514;dock[at]=start+k;dock[at+1]=12;for(let x=0;x<512;x++)dock[at+2+x]=(x+((start+k)&15))&255;}}
    else{assert.equal(op,29);const n=Math.min(23,192-y),next=y+n;dock.set([81,57,68,49,n,next,next===192?1:0],0x8000);
     for(let k=0;k<n;k++){const at=0x8040+k*513;dock[at]=y+k;for(let x=0;x<512;x++)dock[at+1+x]=(x+((y+k)&15))&255;}}
   }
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
for(const present of [false,true]){
 const m=machine(present);m.invoke('view_save');assert.equal(m.at('mode9_available'),present?1:0);m.invoke('view_auto');assert.equal(m.at('view_backend'),present?9:2);m.put('view_backend',2);
 m.press([0,4]);assert.equal(m.at('view_fit'),0);m.press([0,4]);assert.equal(m.at('view_fit'),0);m.tap([0,4]);assert.equal(m.at('view_fit'),3);
 m.tap([4,4]);assert.equal(m.at('view_fit'),0);assert.equal(m.at('view_top'),8);
 for(let i=0;i<12;i++)m.tap([4,4]);assert.equal(m.at('view_top'),64);
 for(let i=0;i<12;i++)m.tap([4,3]);assert.equal(m.at('view_top'),0);
 m.tap([4,2]);assert.equal(m.at('view_top'),64);m.tap([3,4]);assert.equal(m.at('view_top'),0);
 for(const mode of (present?[6,7,9,2]:[6,7,2])){m.tap([7,2]);assert.equal(m.at('view_backend'),mode);}
 if(present&&!process.env.QL_TEST_CONTROLS_ONLY){
  m.put('view_backend',9);m.startRender();m.invoke('view_render9',[],10000000);
  const s=m.state();assert.equal(s.writes,98304);assert.equal(s.flipAt,98304);assert.equal(m.regs[0x40],1);assert.equal(m.regs[0x41],9);
  for(let y=0;y<192;y++)for(let x=0;x<512;x++)assert.equal(m.pages[1][y*512+x],(x+(y&15))&255);
  assert(s.commands.every(c=>c===12||c===3));assert([18,24].includes(s.commands.length));
  m.invoke('view_restore');assert.equal(m.regs[0x40],0);assert.equal(m.regs[0x41],0);assert.equal(m.regs[0x50],0);assert.equal(m.regs[0x51],0);
 }
 m.invoke('keyboard',[...m.chord,[7,0]]);assert.equal(m.state().ff,0);assert.equal(m.state().hsr,0);
}
for(const [profile,expected] of [['legacy',7],['unknown',2]]){
 const m=machine(profile);m.invoke('view_save');m.invoke('view_auto');assert.equal(m.at('view_backend'),expected);
 m.put('view_backend',6);m.tap([1,0]);assert.equal(m.at('view_backend'),expected,'A returns to auto');
}
const artifacts=['ql/view_display.inc','video/presenter_client.inc',dir+'/client.bin',dir+'/client.sym'];
const checks=['automatic selection: absent/4.6/mode9/unknown','return to auto','local chord consumption/debounce','viewport bounds','fit toggle','4-mode cycle','absent mode9 skip','exit'];
if(!process.env.QL_TEST_CONTROLS_ONLY)checks.push('98304 pixel port writes','flip after complete upload','register restoration');
const report={passed:true,checks,tested_artifacts:Object.fromEntries(artifacts.map(n=>[n,crypto.createHash('sha256').update(fs.readFileSync(path.join(root,n))).digest('hex')]))};
fs.writeFileSync(path.join(root,dir,'view-controls-results.json'),JSON.stringify(report,null,2)+'\n');console.log('PASS:',report.checks.join(', '));
