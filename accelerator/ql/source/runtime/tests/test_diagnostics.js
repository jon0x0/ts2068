/* Actual Z80 instructions exchange mailbox images with actual ARM firmware.
 * TSRun is an external development-test dependency, not redistributed here. */
const fs=require('fs'),path=require('path'),vm=require('vm'),assert=require('assert');
const {spawn}=require('child_process');
const crypto=require('crypto');
const root=path.resolve(__dirname,'../..');
const firmwarePrefix=process.env.QL_RUNTIME_FIRMWARE?path.relative(root,path.resolve(process.env.QL_RUNTIME_FIRMWARE)).replace(/\\/g,'/'):'build/runtime/romemu';
const outputDir=process.env.QL_DIAGNOSTIC_OUTPUT||'build/runtime-tests';
const engine=process.env.TSRUN_Z80||path.join(root,'third_party/z80/z80.js');
if(!fs.existsSync(engine))throw Error('Set TSRUN_Z80 to TSRun z80.js; see BUILD.md');
const context={};vm.runInNewContext(fs.readFileSync(engine,'utf8').replace(/^export /gm,'')+'\nthis.api={createZ80,runZ80}',context);
const {createZ80,runZ80}=context.api;
const artifactNames=[firmwarePrefix+'.elf',firmwarePrefix+'.bin',
 ...['MEMTEST','RSCHECK'].flatMap(n=>['DCK','APC'].map(e=>'build/diagnostics/'+n+'.'+e))];
function hashes(){return Object.fromEntries(artifactNames.map(n=>[n,crypto.createHash('sha256').update(fs.readFileSync(path.join(root,n))).digest('hex')]))}
const tested_artifacts=hashes();
function linux(p){return '/mnt/'+p[0].toLowerCase()+p.slice(2).replace(/\\/g,'/');}
const symbols={};for(const m of fs.readFileSync(path.join(root,'build/diagnostic-client.sym'),'utf8').matchAll(/(\w+)\s+EQU\s+0?([0-9A-F]+)H/g))symbols[m[1]]=parseInt(m[2],16);
assert(symbols.status);
async function execute(name){
 const cart=fs.readFileSync(path.join(root,'build/diagnostics',name+'.DCK'));
 assert.equal(cart.length,16393);const dock=Buffer.alloc(65536),ram=new Uint8Array(65536);
 cart.copy(dock,0x8000,9);let hsr=0x30,ff=0,request=false,exiting=false,screenshot=null;
 let exe=path.join(root,'runtime/arm_runner/target/release/ql-runtime-runner');
 let args=[root,'--mailbox',path.join(root,'build/diagnostics',name+'.APC')],command=exe;
 const env={...process.env,QL_RUNTIME_HANDSHAKE:'1'};
 if(process.platform==='win32'){
   command='wsl';args=['--exec','env','QL_RUNTIME_HANDSHAKE=1','QL_RUNTIME_FIRMWARE='+linux(path.join(root,firmwarePrefix)),linux(exe),linux(root),'--mailbox',linux(args[2])];
 }
 const log=fs.openSync(path.join(root,outputDir,'diagnostics-arm.log'),'a');
 const child=spawn(command,args,{env,stdio:['pipe','pipe',log]});
 let pending=Buffer.alloc(0),waiter=null,dead=null,exchanges=0;
 child.stdout.on('data',chunk=>{pending=Buffer.concat([pending,chunk]);if(waiter){const fn=waiter;waiter=null;fn();}});
 child.on('error',e=>{dead=e;if(waiter){const fn=waiter;waiter=null;fn();}});
 child.on('exit',code=>{dead=Error('ARM runner exited '+code);if(waiter){const fn=waiter;waiter=null;fn();}});
 async function exchange(){
   child.stdin.write(dock);while(pending.length<65544){if(dead)throw dead;await new Promise(resolve=>{waiter=resolve;});}
   pending.copy(dock,0,0,65536);pending=pending.subarray(65544);exchanges++;request=false;
 }
 const bus={
   read:a=>hsr&(1<<(a>>13))?dock[a]:ram[a],
   write:(a,v)=>{if(hsr&(1<<(a>>13))){dock[a]=v;if(a===0xb111||a===0xb1ff)request=true;}else ram[a]=v;},
   ioRead:p=>exiting&&(p&65535)===0xbffe?0xef:255,
   ioWrite:(p,v)=>{if((p&255)===0xf4)hsr=v;if((p&255)===0xff)ff=v;}
 };
 const cpu=createZ80();cpu.pc=0x8008;cpu.sp=0xdff0;
 const clock={tstates:0,stepAdded:0};
 try{
   while(clock.tstates<30000000){
     runZ80(cpu,bus,4,clock);
     if(request)await exchange();
     if(ram[symbols.status]===2)throw Error(name+' printed FAIL, PC='+cpu.pc.toString(16));
     if(ram[symbols.status]===1&&!exiting&&cpu.pc===symbols.exit_loop){
       screenshot=Buffer.from(ram.slice(0x4000,0x5b00));exiting=true;
     }
     if(exiting&&cpu.pc===0)break;
   }
   assert(exiting&&cpu.pc===0,name+' did not finish / exit');assert.equal(hsr,0);assert.equal(ff,0);
   assert.equal(dock[0xb100],0,'standby cleared mailbox signature');
   fs.writeFileSync(path.join(root,outputDir,name+'.scr'),screenshot);
   return {cartridge:name,status:'PASS',returned_to_reset:true,mailbox_exchanges:exchanges,z80_tstates:clock.tstates};
 }finally{child.stdin.destroy();child.kill();fs.closeSync(log);}
}
(async()=>{
 fs.mkdirSync(path.join(root,outputDir),{recursive:true});
 const results=[];for(const name of ['MEMTEST','RSCHECK'])results.push(await execute(name));
 assert.deepEqual(tested_artifacts,hashes(),'artifacts changed during diagnostics');
 const report={tests:results,tested_artifacts,z80_engine_sha256:crypto.createHash('sha256').update(fs.readFileSync(engine)).digest('hex')};
 fs.writeFileSync(path.join(root,outputDir,'diagnostics-results.json'),JSON.stringify(report,null,2)+'\n');
 console.log(JSON.stringify(report,null,2));
})().catch(e=>{console.error(e);process.exitCode=1;});
