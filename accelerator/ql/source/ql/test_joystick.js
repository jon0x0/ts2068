/* Execute the assembled Z80 client against modeled TS2068 AY joystick ports. */
const fs=require('fs'),path=require('path'),vm=require('vm'),assert=require('assert');
const root=path.resolve(__dirname,'..'),dir=process.env.QL_TEST_CLIENT_DIR||'build/ajtaji/storage',ctx={};
vm.runInNewContext(fs.readFileSync(path.join(root,'third_party/z80/z80.js'),'utf8').replace(/^export /gm,'')+'\nthis.api={createZ80,runZ80}',ctx);
const sym={};for(const m of fs.readFileSync(path.join(root,dir,'client.sym'),'utf8').matchAll(/(\w+)\s+EQU\s+0?([0-9A-F]+)H/g))sym[m[1]]=parseInt(m[2],16);
const ram=new Uint8Array(65536),dock=new Uint8Array(65536),ay=Uint8Array.from({length:16},(_,i)=>(i*17+73)&255);
ram.set(fs.readFileSync(path.join(root,dir,'client.bin')),0xc000);
const original=ay.slice(),sticks=[255,255],reads=[0,0];let index=0,held=[];
const bus={read:a=>a>=0x8000&&a<0xc000?dock[a]:ram[a],write:(a,v)=>{if(a>=0x8000&&a<0xc000){dock[a]=v;if(a===0xb111){dock[0xb104]=v;dock[0xb103]=0;}}else ram[a]=v;},
 ioRead:p=>{
  if((p&255)===0xf6){if(index!==14)return ay[index];assert.equal(ay[7]&64,0);let port=((p>>8)&3)-1;assert(port===0||port===1);reads[port]++;return sticks[port];}
  let v=255;for(const [r,b] of held)if(!(p&(1<<(r+8))))v&=~(1<<b);return v;
 },ioWrite:(p,v)=>{if((p&255)===0xf5)index=v&15;if((p&255)===0xf6){assert.equal(index,7);ay[index]=v;}}};
function invoke(name,keys=[]){held=keys;const cpu=ctx.api.createZ80();cpu.pc=sym[name];cpu.sp=0xdfee;ram[0xdfee]=0;ram[0xdfef]=0xe0;
 const clock={tstates:0,stepAdded:0};while(cpu.pc!==0xe000&&clock.tstates<200000)ctx.api.runZ80(cpu,bus,4,clock);assert.equal(cpu.pc,0xe000,name);
 return Buffer.from(dock.slice(0xb182,0xb18a));}
assert.equal(ram[sym.joystick_swap],1,'right socket defaults to CTL1');
invoke('joystick_save');assert.equal(ay[7],original[7]&191);
const raw=n=>255^((n&15)|((n&16)<<3));
const mapped=(n,ctl)=>[0,1,2,3,4].reduce((v,b)=>v|((n&(1<<b))?ctl[b]:0),0);
const ctl1=[4,128,2,16,64],ctl2=[1,8,2,16,32];
for(const swap of [1,0]){
 ram[sym.joystick_swap]=swap;
 for(let left=0;left<32;left++)for(let right=0;right<32;right++){
  sticks[0]=raw(left);sticks[1]=raw(right);let expected=Buffer.alloc(8);
  expected[1]=mapped(swap?right:left,ctl1);expected[0]=mapped(swap?left:right,ctl2);
  assert.deepEqual(invoke('keyboard'),expected);
 }
}
ram[sym.joystick_swap]=1;sticks[0]=255;sticks[1]=raw(1);
let expected=Buffer.alloc(8);expected[1]=4;expected[4]=32; // Up plus P key.
assert.deepEqual(invoke('keyboard',[[5,0]]),expected);
sticks.fill(255);assert.deepEqual(invoke('keyboard'),Buffer.alloc(8));
sticks.fill(raw(31));const chord=[[0,0],[7,1],[6,3]];
assert.deepEqual(invoke('keyboard',chord),Buffer.alloc(8));assert.equal(ram[sym.joystick_swap],0);
invoke('keyboard',chord);assert.equal(ram[sym.joystick_swap],0,'held J must not repeat');
invoke('keyboard');invoke('keyboard',chord);assert.equal(ram[sym.joystick_swap],1);
invoke('keyboard');
const turbo=[[0,0],[7,1],[2,4]];
assert.equal(ram[sym.view_fast],0);
assert.deepEqual(invoke('keyboard',turbo),Buffer.alloc(8));assert.equal(ram[sym.view_fast],1);
invoke('keyboard',turbo);assert.equal(ram[sym.view_fast],1,'held T must not repeat');
invoke('keyboard');invoke('keyboard',turbo);assert.equal(ram[sym.view_fast],0);
invoke('joystick_restore');assert.deepEqual(ay,original);assert(reads.every(n=>n>=2048));
console.log('PASS: 2048 two-port combinations, diagonals/fire, keyboard merge, release, local-chord suppression, swap debounce and AY restoration');
