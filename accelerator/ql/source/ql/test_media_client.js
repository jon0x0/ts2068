const fs=require('fs'),path=require('path'),vm=require('vm'),assert=require('assert'),crypto=require('crypto');
const root=path.resolve(__dirname,'..'),dir='build/ajtaji/storage',ctx={};
vm.runInNewContext(fs.readFileSync(path.join(root,'third_party/z80/z80.js'),'utf8').replace(/^export /gm,'')+'\nthis.api={createZ80,runZ80}',ctx);
const symbols={};for(const m of fs.readFileSync(path.join(root,dir,'client.sym'),'utf8').matchAll(/(\w+)\s+EQU\s+0?([0-9A-F]+)H/g))symbols[m[1]]=parseInt(m[2],16);
function scenario(busy){
 const ram=new Uint8Array(65536),dock=new Uint8Array(65536);ram.set(fs.readFileSync(path.join(root,dir,'client.bin')),0xc000);
 for(let i=0;i<768;i++)ram[0x3d00+i]=i&255;
 let hsr=0x30,ff=2,selected=0,held=[[0,0],[7,1],[1,2]],folder='/QL',choice='',mounts=['',''],lease=false;
 const actions=[],folders=[];const keys=busy?[[2,0]]:[[6,0],[6,0],[3,1],[4,4],[6,0],[2,2],[3,0],[2,2],[7,4],[2,0]];
 const bus={read:a=>(hsr&(1<<(a>>13)))?dock[a]:ram[a],write:(a,v)=>{
  if(hsr&(1<<(a>>13))){dock[a]=v;if(a===0xb111){const command=dock[0xb110];dock[0xb104]=v;dock[0xb103]=0;
   if(command===3){
    const op=dock[0xb181],data=Buffer.alloc(512);data.write('QLP1');let status=0;
    if(op===27){folder=Buffer.from(dock.slice(0xb182,0xb1be)).toString().split('\0')[0];folders.push(folder);}
    if(op===25){data[72]=!!mounts[0];data[73]=!!mounts[1];data[74]=lease;data.write(mounts[0],80);data.write(mounts[1],176);}
    if(op===22){
     const index=dock[0xb182]|dock[0xb183]<<8,list=folder==='/QL'?[['GAMES',8]]:[['GAME.MDV',0],['OTHER.MDV',0]];
     if(busy)status=-6;else if(index>=list.length)status=3;else{lease=true;data.writeUInt32LE(index+1,68);data.writeUInt32LE(list[index][1],72);data.write(list[index][0],80);choice=folder+'/'+list[index][0];}
    }
    if(op===23){mounts[dock[0xb182]]=choice;actions.push(['mount',dock[0xb182],choice]);}
    if(op===24){const u=dock[0xb182];if(u===2)mounts=['',''];else mounts[u]='';if(!mounts.some(Boolean))lease=false;actions.push(['eject',u]);}
    data.writeInt32LE(status,64);dock.set(data,0x8000);
   }
  }}else ram[a]=v;
 },ioRead:p=>{let a=255;for(const [row,bit] of held)if(!(p&(1<<(8+row))))a&=~(1<<bit);return a;},ioWrite:(p,v)=>{if(p===0xbf3b)selected=v;if((p&255)===0xf4)hsr=v;if((p&255)===0xff)ff=v;}};
 const cpu=ctx.api.createZ80();cpu.pc=symbols.keyboard;cpu.sp=0xdfee;ram[0xdfee]=0;ram[0xdfef]=0xe0;
 const clock={tstates:0,stepAdded:0};let last=-1;
 while(cpu.pc!==0xe000&&clock.tstates<4000000){
  if(cpu.pc===symbols.media_release_keys)held=[];
  if(cpu.pc===symbols.media_wait&&last!==cpu.pc){assert(keys.length,'unexpected media wait');held=[keys.shift()];}
  if(cpu.pc===symbols.media_wait){for(let a=0x5940;a<0x5960;a++)assert.equal(ram[a],ram[symbols.media_valid]?0x70:7,'selection highlight');}
  last=cpu.pc;ctx.api.runZ80(cpu,bus,4,clock);
 }
 assert.equal(cpu.pc,0xe000);assert.equal(ff,2);assert.equal(hsr,0x30);assert(!lease);assert.equal(ram[symbols.view_dirty],1);
 for(let i=0;i<9;i++)assert.equal(dock[0xb182+i],0,'media key/argument leaked to guest');
 if(!busy){assert.deepEqual(actions.filter(a=>a[0]==='mount'),[['mount',0,'/QL/GAMES/GAME.MDV'],['mount',1,'/QL/GAMES/OTHER.MDV']]);assert.equal(folder,'/QL');assert(folders.includes('/QL/GAMES'));assert(!mounts.some(Boolean));}
}
scenario(false);scenario(true);
const names=[dir+'/client.bin',dir+'/client.sym','ql/media_client.inc'];
const report={passed:true,checks:['D chord','folder entry/parent','drive selection','mount/eject','busy volume','Q resumes','video restore','no guest-key leakage'],tested_artifacts:Object.fromEntries(names.map(n=>[n,crypto.createHash('sha256').update(fs.readFileSync(path.join(root,n))).digest('hex')]))};
fs.writeFileSync(path.join(root,'build/ql-storage/browser-results.json'),JSON.stringify(report,null,2)+'\n');console.log('PASS media browser:',report.checks.join(', '));
